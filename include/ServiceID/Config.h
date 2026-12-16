/// @file        Config.h
/// @brief       服务配置结构与 service.txt/JSON 读取
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "UtilsExport.h"
#include "ReturnCode.h"
#include "ServiceID/Id.h"

namespace Utils::ServiceID
{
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
