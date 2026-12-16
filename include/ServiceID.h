/// @file        ServiceID.h
/// @brief       服务ID与微服务编号配置
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

// 防止重复包含
#pragma once

#include <atomic>
#include <string>
#include <string_view>

// 由 CMake 的 generate_export_header() 生成（构建目录或安装目录的 include/ 下）：
// 静态库时 Utils_API 展开为空，动态库时展开为 __declspec(dllexport/dllimport)。
#include "UtilsExport.h"
#include "ReturnCode.h"

// 2.0 起服务ID相关内容全部收进 Utils::ServiceID 命名空间：
//   - 编号枚举与名称转换（ServiceName / ServiceIDFromName）
//   - 当前生效编号 Utils::ServiceID::serviceID
//   - service.txt 配置读取（loadServiceConfig / currentServiceConfig / serviceName）
namespace Utils::ServiceID
{
    /// @brief      服务ID
    /// @details    唯一的服务寻址标识，会写入消息头，两端必须一致
    /// @note       类型名用 Id 而不是 ServiceID：避免与所在命名空间 Utils::ServiceID 同名，
    ///             否则部分编译器/IntelliSense 会把它解析成命名空间而报「不是类型名」
    enum Id : int
    {
        Null = 0,            ///< 无效/未指定
        RPCGateway = 1,      ///< RPC网关服务：请求转发与路由
        SQL = 2,             ///< SQL数据库服务：数据持久化
        Registry = 3,        ///< 注册中心服务：服务发现与注册
        ConfigCenter = 4,    ///< 配置中心服务：统一配置管理
        MonitorService = 5,  ///< 监控服务：运行状态监控
        SecurityService = 6, ///< 安全服务：访问控制与安全防护
        CertService = 7,     ///< 证书服务：证书签发与管理
        TracingService = 8,  ///< 链路追踪服务：分布式链路追踪
        ServiceConsole = 9,  ///< 服务控制台：服务管理界面
        AdminConsole = 10,   ///< 管理控制台：后台管理界面
        User = 11,           ///< 用户服务：用户信息与认证
        Article = 12,        ///< 文章服务：文章内容管理
        Blog = 13,           ///< 博客服务：博客业务逻辑
        Image = 14,          ///< 图片服务：图片上传与处理
        Video = 15,          ///< 视频服务：视频上传与处理
        Search = 16,         ///< 搜索服务：全文检索
        Test = 17,           ///< 测试服务：测试服务器实例
    };

    /// @brief      全部已登记的服务ID
    /// @details    供「按名称反查编号」使用；新增枚举值时请同步补进此表
    /// @note       显式列出，避免依赖枚举取值的连续性
    inline constexpr Id kAllServiceIDs[] = {
        RPCGateway,      ///< RPC网关服务：请求转发与路由
        SQL,             ///< SQL数据库服务：数据持久化
        Registry,        ///< 注册中心服务：服务发现与注册
        ConfigCenter,    ///< 配置中心服务：统一配置管理
        MonitorService,  ///< 监控服务：运行状态监控
        SecurityService, ///< 安全服务：访问控制与安全防护
        CertService,     ///< 证书服务：证书签发与管理
        TracingService,  ///< 链路追踪服务：分布式链路追踪
        ServiceConsole,  ///< 服务控制台：服务管理界面
        AdminConsole,    ///< 管理控制台：后台管理界面
        User,            ///< 用户服务：用户信息与认证
        Article,         ///< 文章服务：文章内容管理
        Blog,            ///< 博客服务：博客业务逻辑
        Image,           ///< 图片服务：图片上传与处理
        Video,           ///< 视频服务：视频上传与处理
        Search,          ///< 搜索服务：全文检索
        Test,            ///< 测试服务：测试服务器实例
    };

    /// @brief      服务ID转名称
    /// @details    仅用于日志与诊断
    /// @param[in]  id 服务ID
    /// @return     服务名称，无效/未知ID返回空
    /// @warning    新增枚举值后必须在此补充 case
    /// @note       实现单独放在 ServiceID.cpp 中并导出，故不能声明为 constexpr
    Utils_API std::string_view ServiceName(Id id) noexcept;

    /// @brief      按名称反查服务ID
    /// @details    忽略大小写的 ASCII 比较，便于配置文件里写 User / user / USER
    /// @param[in]  name 服务名称
    /// @param[out] id   查到则写入对应编号
    /// @return     查到返回 Success；名称为空返回 InvalidParam；未知名称返回 NotFound
    /// @note       与 ServiceName() 互为反向操作；实现导出，不能声明为 inline
    Utils_API ReturnCode ServiceIDFromName(std::string_view name, Id& id) noexcept;

    /// @brief      当前服务器ID
    /// @details    存储本服务进程的全局唯一ID
    /// @note       使用原子属性
    /// @warning    动态库场景必须带导出宏，否则使用方链接时找不到符号
    extern Utils_API std::atomic<Id> serviceID;

    /// @brief      默认的服务配置文件名
    /// @details    放在「当前工作目录」或「可执行文件所在目录」即可被 init() 自动读取
    /// @note       编号写在文件里，换部署环境只需改文件，不用重新编译
    inline constexpr const char* kServiceConfigFile = "service.txt";

    /// @brief      未知服务名默认值
    /// @details    配置里没有可识别的服务名时使用
    inline constexpr const char* kUnknownServiceName = "UnknownServiceName";

    /// @brief      服务配置快照
    /// @details    记录编号从哪个文件读来、当时配置了什么，便于日志输出与排查
    struct ServiceConfig
    {
        Id id = Id::Null;               ///< 当前生效的服务编号
        std::string name;               ///< 服务名；配置了 ip+port 时为“基础名@ip:port”
        std::string ip;                 ///< 服务实例 IP；未配置时为空
        int port = 0;                   ///< 服务实例端口；未配置时为 0
        std::string filePath;           ///< 实际读取到的配置文件路径；为空表示未读到
        bool fromFile = false;          ///< 当前生效的编号是否来自配置文件（成功加载过就为 true）
        std::string error;              ///< 失败原因；成功时为空
    };

    /// @brief      从配置文件读取服务编号
    /// @details    支持文本键值格式与 JSON 对象格式；读取 id / name 两项并写入全局 serviceID，
    ///             实现「编号不写死」；只写 name 且不是内置服务名时，会从内置最大值之后
    ///             自动分配编号（进程内，同名复用）
    /// @note       配置 ip / port 后，服务名会拼接为“基础名@ip:port”；同一内置服务的
    ///             多个实例共享内置枚举编号，用实例名区分
    /// @param[in]  path 配置文件路径；留空则按默认顺序查找
    /// @return     成功 Success；找不到文件 NotFound；解析失败 ConfigLoadFail；
    ///             失败时保持原有编号不变
    /// @note       默认查找顺序：当前工作目录 → 可执行文件目录 → 可执行文件目录/config
    Utils_API ReturnCode loadServiceConfig(const std::string& path = "");

    /// @brief      获取当前服务配置快照
    /// @return     最近一次加载结果；从未加载时 fromFile 为 false、error 说明原因
    Utils_API ServiceConfig currentServiceConfig();

    /// @brief      获取当前服务名
    /// @details    优先用配置里的 name，其次用内置枚举名，最后回退成 "ID:<编号>"
    /// @return     可直接用于日志显示的服务名称
    Utils_API std::string serviceName();
} // namespace Utils::ServiceID
