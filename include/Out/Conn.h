/// @file        Out/Conn.h
/// @brief       输出控制台连接与配置
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include "Out/Log/LogLevel.h"
#include "Out/Log/Field.h"
#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::Out::Conn
{
    /// @brief      设置日志级别
    /// @details    低于该级别的输出会被直接丢弃，连字符串格式化都不会做
    /// @param[in]  level 目标级别
    Utils_API void setLogLevel(LogLevel level = Utils::LogLevel::Debug);

    /// @brief      获取当前日志级别
    /// @return     当前日志级别
    Utils_API LogLevel logLevel();

    /// @brief      开关控制台输出
    /// @details    只写日志文件时关掉控制台可以显著提速（省掉终端 I/O）
    /// @param[in]  enabled true 输出到控制台，false 只写文件
    Utils_API void setConsoleEnabled(bool enabled);

    /// @brief      控制台输出是否开启
    /// @return     开启返回 Success，关闭返回 Inactive
    Utils_API ReturnCode consoleEnabled();

    /// @brief      立即把日志刷入磁盘（等价于 File::Out::flushLog()）
    Utils_API void flush();

    /// @brief      开关异步日志队列
    /// @details    true 时日志先入队，由后台线程按 FIFO 写控制台和文件（默认）；
    ///             false 时每条日志会等待后台线程处理完成后再返回，便于需要即时可见的场景
    /// @param[in]  enabled true 开启队列，false 关闭队列
    /// @note       无论开关状态，输出顺序均由队列保证；outLog 等直接写入也会走同一队列
    Utils_API void setLogQueueEnabled(bool enabled);

    /// @brief      异步日志队列是否开启
    /// @return     开启返回 true，关闭返回 false
    Utils_API bool logQueueEnabled();
} // namespace Utils::Out::Conn
