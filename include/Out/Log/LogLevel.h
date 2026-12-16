/// @file        Out/Log/LogLevel.h
/// @brief       日志级别
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

namespace Utils
{
    /// @brief      日志级别
    /// @details    级别越高越重要；低于当前级别的输出会被直接丢弃（不格式化、不加锁）
    /// @note       默认为 Info，可用 Out::Conn::setLogLevel() 调整
    enum class LogLevel : int
    {
        Debug = 0, ///< 调试细节，调试构建默认输出，正式构建默认丢弃
        Info = 1,  ///< 普通信息
        Warn = 2,  ///< 警告
        Error = 3, ///< 错误
    };
} // namespace Utils
