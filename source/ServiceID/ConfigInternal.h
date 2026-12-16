/// @file        ConfigInternal.h
/// @brief       服务配置内部接口：Finalize / Commit（内部使用，不安装）
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "Apply.h"
#include "ServiceID/Config.h"

namespace Utils::ServiceID
{
    /// @brief 校验并补全解析结果
    /// @return true 成功；false 失败（state.error 已设置）
    bool FinalizeParseState(ServiceParseState& state);

    /// @brief 将解析结果写回全局状态
    /// @return 成功返回 true；校验失败返回 false（config.error 已设置）
    bool CommitServiceConfig(const std::string& path, ServiceParseState& state, ServiceConfig& config);
} // namespace Utils::ServiceID
