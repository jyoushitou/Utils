/// @file        Load.h
/// @brief       服务配置文件读取（内部使用，不安装）
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "ServiceID/Config.h"

namespace Utils::ServiceID
{
    /// @brief 读取并解析 JSON 配置文件
    /// @param[in]  path   配置文件路径
    /// @param[out] config 解析结果（含失败原因）
    /// @return 解析成功返回 true；失败返回 false
    bool LoadJsonServiceFile(const std::string& path, ServiceConfig& config);

    /// @brief 读取并解析配置文件
    /// @param[in]  path   配置文件路径
    /// @param[out] config 解析结果（含失败原因）
    /// @return 解析成功返回 true；此时全局 serviceID 已被更新
    bool LoadServiceFile(const std::string& path, ServiceConfig& config);
} // namespace Utils::ServiceID
