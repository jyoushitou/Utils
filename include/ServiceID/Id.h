/// @file        Id.h
/// @brief       服务编号枚举、名称转换与当前服务编号
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#pragma once

#include <atomic>
#include <string_view>

#include "UtilsExport.h"
#include "ReturnCode.h"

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
    /// @note       实现单独放在 ServiceID/Id.cpp 中并导出，故不能声明为 constexpr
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
} // namespace Utils::ServiceID
