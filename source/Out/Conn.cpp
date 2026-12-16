/// @file        Out/Conn.cpp
/// @brief       输出控制台连接与配置
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <ctime>
#include <functional>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

#include "File/Out.h"
#include "Out/Log/Log.h"
#include "Out/Conn.h"
#include "Out/Log/Field.h"
#include "OutInternal.h"
#include "ServiceID.h"
#include "Time/TimeUtils.h"

namespace Utils::Out::Conn
{
    namespace
    {
        /// @brief 本库是否以调试模式构建
        /// @details Debug 配置由 CMake 注入 UTILS_DEBUG_BUILD；MSVC Debug 另有 _DEBUG；
        ///          GCC/Clang 调试构建通常不定义 NDEBUG
        constexpr bool kDebugBuild =
#if defined(UTILS_DEBUG_BUILD) || defined(_DEBUG) || !defined(NDEBUG)
            true;
#else
            false;
#endif

        /// @brief 当前日志级别
        /// @note 调试构建默认 Debug（调试信息直接可见），正式发布默认 Info（少打日志）
        std::atomic<int>& LogLevelRef()
        {
            static std::atomic<int> level{static_cast<int>(kDebugBuild ? LogLevel::Debug : LogLevel::Info)};
            return level;
        }

        /// @brief 控制台输出开关
        std::atomic<bool>& ConsoleEnabledRef()
        {
            static std::atomic<bool> enabled{true};
            return enabled;
        }

        /// @brief 控制台写锁：保证整行不被其他线程打断
        std::mutex& ConsoleMutexRef()
        {
            static std::mutex mtx;
            return mtx;
        }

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

        /// @brief 级别名称（不补空格，用于启动信息等场合）
        const char* LevelName(LogLevel level)
        {
            switch (level)
            {
            case LogLevel::Debug:
                return "DEBUG";
            case LogLevel::Info:
                return "INFO";
            case LogLevel::Warn:
                return "WARN";
            case LogLevel::Error:
                return "ERROR";
            }
            return "INFO";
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

        /// @brief 生成带毫秒的时间戳（形如 2026-11-30 08:04:15.123）
        std::string FormatTimestamp()
        {
            using namespace std::chrono;

            const auto now = system_clock::now();
            const std::time_t seconds = system_clock::to_time_t(now);
            const long long millis = duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000;

            std::tm local{};
            Time::PushTimeToLocal(local, seconds);

            char buffer[32] = {0};
            std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d.%03d", local.tm_year + 1900,
                          local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec,
                          static_cast<int>(millis));
            return buffer;
        }

        /// @brief 控制台是否接在终端上
        bool ConsoleIsTerminal()
        {
#ifdef _WIN32
            static const bool terminal = _isatty(_fileno(stdout)) != 0;
#else
            static const bool terminal = isatty(STDOUT_FILENO) != 0;
#endif
            return terminal;
        }

        /// @brief 组装一行完整日志
        std::string BuildLogLine(LogLevel level, const std::string& msg)
        {
            const unsigned int fields = static_cast<unsigned int>(logFields());
            const auto enabled = [fields](LogField field) {
                return (fields & static_cast<unsigned int>(field)) != 0;
            };

            std::string line;
            if (enabled(LogField::Time))
            {
                line += "[" + FormatTimestamp() + "]";
            }
            if (enabled(LogField::Service))
            {
                line += "[" + ServiceID::serviceName() + "]";
            }
            if (enabled(LogField::Level))
            {
                line += std::string("[") + LevelTag(level) + "]";
            }
            if (enabled(LogField::Thread))
            {
                line += "[tid:" + std::to_string(CurrentThreadId()) + "]";
            }
            if (enabled(LogField::Message))
            {
                if (!line.empty())
                {
                    line.push_back(' ');
                }
                line += msg;
            }
            return line;
        }

        /// @brief 把整行写到控制台（调用方持锁，保证多线程不交错）
        void WriteConsoleLine(const std::string& line, LogLevel level)
        {
            std::ostream& out = (level == LogLevel::Error) ? std::cerr : std::cout;
            out.write(line.data(), static_cast<std::streamsize>(line.size()));
            out.put('\n');

            // 终端逐行刷新保证可见；调试构建即使重定向也逐行刷新
            if (level == LogLevel::Error || kDebugBuild || ConsoleIsTerminal())
            {
                out.flush();
            }
        }

        /// @brief 统一出口：级别过滤 → 组装 → 控制台 + 文件（两个接收端各自加锁）
        ReturnCode Emit(LogLevel level, const std::string& msg)
        {
            if (static_cast<int>(level) < LogLevelRef().load(std::memory_order_relaxed))
            {
                return ReturnCode::Inactive; // 低于当前级别：直接丢弃
            }

            const std::string line = BuildLogLine(level, msg);

            if (ConsoleEnabledRef().load(std::memory_order_relaxed))
            {
                std::lock_guard<std::mutex> consoleLock(ConsoleMutexRef()); // 整行原子写控制台
                WriteConsoleLine(line, level);
            }

            // 日志文件由 Utils::File 模块负责：内部持有自己的读写锁，将整行写入file
            Log::appendLogLine(line, level == LogLevel::Error);
            return ReturnCode::Success;
        }
    } // namespace

    namespace Detail
    {
        /// @brief 统一输出入口（内部）
        ReturnCode emit(LogLevel level, const std::string& msg)
        {
            return Emit(level, msg);
        }

        /// @brief 级别名称（内部）
        const char* levelName(LogLevel level) noexcept
        {
            return LevelName(level);
        }

        /// @brief 是否调试构建（内部）
        bool isDebugBuild() noexcept
        {
            return kDebugBuild;
        }
    } // namespace Detail

    /// @brief      设置日志级别
    void setLogLevel(LogLevel level)
    {
        LogLevelRef().store(static_cast<int>(level), std::memory_order_relaxed);
    }

    /// @brief      获取当前日志级别
    LogLevel logLevel()
    {
        return static_cast<LogLevel>(LogLevelRef().load(std::memory_order_relaxed));
    }


    /// @brief      开关控制台输出
    void setConsoleEnabled(bool enabled)
    {
        ConsoleEnabledRef().store(enabled, std::memory_order_relaxed);
    }

    /// @brief      控制台输出是否开启
    ReturnCode consoleEnabled()
    {
        return ConsoleEnabledRef().load(std::memory_order_relaxed) ? ReturnCode::Success : ReturnCode::Inactive;
    }

    /// @brief      立即把日志刷入磁盘
    void flush()
    {
        Log::flushLog();
    }
} // namespace Utils::Out::Conn
