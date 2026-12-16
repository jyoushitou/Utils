/// @file        Key.cpp
/// @brief       服务配置键名别名判断实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Key.h"

namespace Utils::ServiceID
{
    /// @brief 是否 id 的别名
    /// @param[in] normalized 已规范化的键名
    /// @return 是 id 的别名返回 true
    bool IsIdKey(const std::string& normalized)
    {
        return normalized == "id" || normalized == "serviceid" || normalized == "servicenumber" ||
               normalized == "number" || normalized == "num" || normalized == "code" || normalized == "servicecode";
    }

    /// @brief 是否 name 的别名
    /// @param[in] normalized 已规范化的键名
    /// @return 是 name 的别名返回 true
    bool IsNameKey(const std::string& normalized)
    {
        return normalized == "name" || normalized == "servicename" || normalized == "title";
    }

    /// @brief 是否 ip 的别名
    /// @param[in] normalized 已规范化的键名
    /// @return 是 ip 的别名返回 true
    bool IsIpKey(const std::string& normalized)
    {
        return normalized == "ip" || normalized == "host" || normalized == "hostname" ||
               normalized == "address" || normalized == "ipaddress";
    }

    /// @brief 是否 port 的别名
    /// @param[in] normalized 已规范化的键名
    /// @return 是 port 的别名返回 true
    bool IsPortKey(const std::string& normalized)
    {
        return normalized == "port" || normalized == "serviceport" || normalized == "listenport";
    }
} // namespace Utils::ServiceID
