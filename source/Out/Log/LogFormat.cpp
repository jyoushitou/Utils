/// @file        Out/Log/LogFormat.cpp
/// @brief       日志行拼接实现
/// @author      jyoushitou
/// @date        2026-12-21
/// @copyright   Copyright (c) 2026

#include "LogFormat.h"

#include <string>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <functional>
#endif

#include "Out/Log/Field.h"
#include "ServiceID.h"
#include "Time/TimeUtils.h"

namespace Utils::Out::Log::Detail
{
    namespace
    {
        /// @brief 级别标签：统一补齐到 5 字符
        const char* LevelTag(LogLevel level)
        {
            switch (level)
            {
            case LogLevel::Debug:
                return "DEBUG";
            case LogLevel::Info:
                return "INFO ";
            case LogLevel::Warn:
                return "WARN ";
            case LogLevel::Error:
                return "ERROR";
            }
            return "INFO ";
        }

        /// @brief 当前线程号：多线程日志里用于区分是哪个线程写的
        unsigned long long CurrentThreadId()
        {
#ifdef _WIN32
            return static_cast<unsigned long long>(GetCurrentThreadId());
#else
            return static_cast<unsigned long long>(std::hash<std::thread::id>{}(std::this_thread::get_id()) & 0xFFFFu);
#endif
        }
    } // namespace

    /// @brief 按字段开关拼接一行完整日志
    /// @param[in] level 日志级别
    /// @param[in] msg   消息体
    /// @return 拼接后的日志行
    std::string formatLogLine(LogLevel level, const std::string& msg)
    {
        const unsigned int fields = static_cast<unsigned int>(Utils::Out::Conn::logFields());
        const auto enabled = [fields](Utils::Out::Conn::LogField field) {
            return (fields & static_cast<unsigned int>(field)) != 0;
        };

        std::string line;
        if (enabled(Utils::Out::Conn::LogField::Time))
        {
            line += "[" + Utils::Time::getNowtimeMs(Utils::Time::TimeRoundMode::Truncate) + "]";
        }
        if (enabled(Utils::Out::Conn::LogField::Service))
        {
            line += "[" + Utils::ServiceID::serviceName() + "]";
        }
        if (enabled(Utils::Out::Conn::LogField::Level))
        {
            line += std::string("[") + LevelTag(level) + "]";
        }
        if (enabled(Utils::Out::Conn::LogField::Thread))
        {
            line += "[tid:" + std::to_string(CurrentThreadId()) + "]";
        }
        if (enabled(Utils::Out::Conn::LogField::Message))
        {
            if (!line.empty())
            {
                line.push_back(' ');
            }
            line += msg;
        }
        return line;
    }
} // namespace Utils::Out::Log::Detail
