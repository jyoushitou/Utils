/// @file        Out/Log/Log.cpp
/// @brief       日志文件输出
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include <string>
#include <limits>

#include "LogDetail.h"
#include "../OutInternal.h"
#include "File/Dir.h"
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
        Detail::flush();
    }

    /// @brief      内部接口：把一整行追加到日志文件
    /// @param[in]  line       不含换行的完整日志行
    /// @param[in]  forceFlush 是否强制落盘
    void appendLogLine(const std::string& line, bool forceFlush)
    {
        Detail::appendLine(line, forceFlush);
    }

    /// @brief      崩溃前尽力落盘
    void flushOnCrash() noexcept
    {
        Detail::flushOnCrash();
    }

    /// @brief      设置日志文件目录
    /// @param[in]  dir 日志目录路径
    /// @return     成功 Success；失败返回具体错误码
    ReturnCode setLogsDir(const std::string& dir)
    {
        const ReturnCode dirResult = Utils::File::Dir::ensureDir(dir);
        if (dirResult != ReturnCode::Success)
        {
            return dirResult;
        }
        Utils::Out::Conn::Detail::flushOutputQueue();
        Detail::setLogsDir(dir);
        return ReturnCode::Success;
    }

    /// @brief      设置日志写缓冲区大小
    /// @param[in]  logBufferLen 写缓冲区大小，单位 KB
    /// @return     成功 Success；传入 0 或换算后溢出返回 InvalidParam
    ReturnCode setLogsBufferLength(std::size_t logBufferLen)
    {
        if (logBufferLen == 0)
        {
            return ReturnCode::InvalidParam;
        }
        constexpr std::size_t kBytesPerKb = 1024;
        if (logBufferLen > ((std::numeric_limits<std::size_t>::max)() / kBytesPerKb))
        {
            return ReturnCode::InvalidParam;
        }
        Detail::setLogBufferBytes(logBufferLen * kBytesPerKb);
        return ReturnCode::Success;
    }

    /// @brief      设置日志按行数触发落盘的阈值
    /// @param[in]  lines 行数；0 表示关闭
    /// @return     成功 Success
    ReturnCode setLogsFlushEveryLines(std::size_t lines)
    {
        return Detail::setLogFlushEveryLines(lines);
    }

    /// @brief      获取当前日志文件路径
    /// @return     当前日志文件路径
    std::string currentLogFile()
    {
        return Detail::currentLogFile();
    }

    /// @brief      关闭日志文件
    void closeLog()
    {
        Utils::Out::Conn::Detail::flushOutputQueue();
        Detail::closeLog();
    }
} // namespace Utils::Out::Log
