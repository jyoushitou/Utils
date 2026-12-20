/// @file        Out/Log/LogFormat.h
/// @brief       日志行拼接内部接口（不安装）
/// @author      jyoushitou
/// @date        2026-12-21
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "Out/Log/LogLevel.h"

namespace Utils::Out::Log::Detail
{
    /// @brief 按字段开关拼接一行完整日志
    /// @param[in] level 日志级别
    /// @param[in] msg   消息体
    /// @return 拼接后的日志行
    std::string formatLogLine(LogLevel level, const std::string& msg);
} // namespace Utils::Out::Log::Detail
