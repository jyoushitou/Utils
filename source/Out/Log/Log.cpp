/// @file        Out/Log/Log.cpp
/// @brief       日志文件输出
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include <string>

#include "../../File/Detail.h"
#include "../OutInternal.h"
#include "Out/Log/Log.h"

namespace Utils::Out::Log
{
    /// @brief      写入日志
    /// @param[in]  msg 日志内容
    void outLog(const std::string msg)
    {
        const bool wait = !Utils::Out::Conn::Detail::queueEnabled();
        (void)Utils::Out::Conn::Detail::enqueueOutput(msg, LogLevel::Info, false, false, wait);
    }

    /// @brief      立即把日志缓冲区刷入文件
    void flushLog()
    {
        Utils::Out::Conn::Detail::flushOutputQueue();
        File::Conn::Detail::flush();
    }

    /// @brief      内部接口：把一整行追加到日志文件
    /// @param[in]  line       不含换行的完整日志行
    /// @param[in]  forceFlush 是否强制落盘
    void appendLogLine(const std::string& line, bool forceFlush)
    {
        File::Conn::Detail::appendLine(line, forceFlush);
    }

    /// @brief      崩溃前尽力落盘
    void flushOnCrash() noexcept
    {
        File::Conn::Detail::flushOnCrash();
    }
} // namespace Utils::Out::Log
