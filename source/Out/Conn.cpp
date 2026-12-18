/// @file        Out/Conn.cpp
/// @brief       输出控制台连接与配置
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <ctime>
#include <deque>
#include <functional>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

#include "File/Output/Out.h"
#include "File/Conn.h"
#include "Out/Log/Log.h"
#include "Out/Conn.h"
#include "Out/Color.h"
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

        /// @brief 异步日志队列开关
        std::atomic<bool>& QueueEnabledRef()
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
            const Utils::Out::Color::ConsoleColor color = Utils::Out::Color::logLevelColor(level);
            const bool useColor = color != Utils::Out::Color::ConsoleColor::Default &&
                                  Detail::consoleColorAvailable(level == LogLevel::Error);
            if (useColor)
            {
                out << Detail::consoleColorCode(color);
            }
            out.write(line.data(), static_cast<std::streamsize>(line.size()));
            out.put('\n');
            if (useColor)
            {
                out << Detail::consoleColorCode(Utils::Out::Color::ConsoleColor::Default);
            }

            // 终端逐行刷新保证可见；调试构建即使重定向也逐行刷新
            if (level == LogLevel::Error || kDebugBuild || ConsoleIsTerminal())
            {
                out.flush();
            }
        }

        /// @brief 输出队列项
        struct OutputItem
        {
            std::string line;              ///< 完整行文本
            LogLevel level = LogLevel::Info; ///< 日志级别（决定输出流和刷盘）
            bool toConsole = false;        ///< 是否写控制台
            bool forceFlush = false;       ///< 是否强制刷新日志文件
        };

        /// @brief 单消费者 FIFO 输出队列
        /// @details 生产者只做入队；后台线程按入队顺序写控制台和日志文件
        class OutputQueue
        {
        public:
            OutputQueue() : worker_([this]() { Run(); })
            {
            }

            ~OutputQueue()
            {
                Shutdown();
            }

            OutputQueue(const OutputQueue&) = delete;
            OutputQueue& operator=(const OutputQueue&) = delete;

            /// @brief 入队一行输出
            ReturnCode Enqueue(std::string line, LogLevel level, bool toConsole, bool forceFlush, bool wait)
            {
                std::unique_lock<std::mutex> lock(mutex_);
                if (stopping_)
                {
                    return ReturnCode::Busy;
                }

                queue_.push_back(OutputItem{std::move(line), level, toConsole, forceFlush});
                const std::uint64_t sequence = ++nextSequence_;
                condition_.notify_one();

                if (wait)
                {
                    condition_.wait(lock, [this, sequence]() { return processedSequence_ >= sequence; });
                }
                return ReturnCode::Success;
            }

            /// @brief 等待当前已入队任务全部处理完成
            void Flush()
            {
                std::unique_lock<std::mutex> lock(mutex_);
                const std::uint64_t target = nextSequence_;
                condition_.wait(lock, [this, target]() { return processedSequence_ >= target; });
            }

            /// @brief 停止后台线程（先处理完剩余任务）
            void Shutdown() noexcept
            {
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    if (stopping_)
                    {
                        return;
                    }
                    stopping_ = true;
                }
                condition_.notify_all();
                if (worker_.joinable())
                {
                    if (worker_.get_id() == std::this_thread::get_id())
                    {
                        worker_.detach();
                    }
                    else
                    {
                        worker_.join();
                    }
                }
            }

        private:
            /// @brief 后台线程入口
            void Run()
            {
                for (;;)
                {
                    OutputItem item;
                    {
                        std::unique_lock<std::mutex> lock(mutex_);
                        condition_.wait(lock, [this]() { return stopping_ || !queue_.empty(); });
                        if (queue_.empty())
                        {
                            if (stopping_)
                            {
                                return;
                            }
                            continue;
                        }
                        item = std::move(queue_.front());
                        queue_.pop_front();
                    }

                    try
                    {
                        if (item.toConsole)
                        {
                            std::lock_guard<std::mutex> consoleLock(ConsoleMutexRef());
                            WriteConsoleLine(item.line, item.level);
                        }
                        Log::appendLogLine(item.line, item.forceFlush);
                    }
                    catch (...)
                    {
                        // 后台线程不允许异常逃逸
                    }

                    {
                        std::lock_guard<std::mutex> lock(mutex_);
                        ++processedSequence_;
                    }
                    condition_.notify_all();
                }
            }

            std::mutex mutex_;                  ///< 保护队列与序号
            std::condition_variable condition_; ///< 队列唤醒/等待
            std::deque<OutputItem> queue_;      ///< FIFO 队列
            std::uint64_t nextSequence_ = 0;    ///< 下一个入队序号
            std::uint64_t processedSequence_ = 0; ///< 已完成处理的序号
            bool stopping_ = false;             ///< 是否正在停止
            std::thread worker_;                ///< 后台消费线程
        };

        /// @brief 获取全局输出队列
        /// @details 先初始化 File 日志状态，保证静态析构顺序：队列先于 File 状态析构
        OutputQueue& GetOutputQueue()
        {
            static const bool fileStateReady = []() {
                (void)Utils::File::Conn::currentLogFile();
                return true;
            }();
            (void)fileStateReady;
            static OutputQueue queue;
            return queue;
        }

        /// @brief 统一出口：级别过滤 → 组装 → 入队
        ReturnCode Emit(LogLevel level, const std::string& msg)
        {
            if (static_cast<int>(level) < LogLevelRef().load(std::memory_order_relaxed))
            {
                return ReturnCode::Inactive; // 低于当前级别：直接丢弃
            }

            const std::string line = BuildLogLine(level, msg);
            const bool toConsole = ConsoleEnabledRef().load(std::memory_order_relaxed);
            const bool wait = !QueueEnabledRef().load(std::memory_order_relaxed);
            return GetOutputQueue().Enqueue(line, level, toConsole, level == LogLevel::Error, wait);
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

        /// @brief 入队一行输出
        ReturnCode enqueueOutput(std::string line, LogLevel level, bool toConsole, bool forceFlush, bool wait)
        {
            return GetOutputQueue().Enqueue(std::move(line), level, toConsole, forceFlush, wait);
        }

        /// @brief 等待当前队列中的任务全部处理完成
        void flushOutputQueue()
        {
            GetOutputQueue().Flush();
        }

        /// @brief 日志队列是否开启
        bool queueEnabled() noexcept
        {
            return QueueEnabledRef().load(std::memory_order_relaxed);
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

    /// @brief      开关异步日志队列
    /// @param[in]  enabled true 开启队列，false 关闭队列
    void setLogQueueEnabled(bool enabled)
    {
        QueueEnabledRef().store(enabled, std::memory_order_relaxed);
    }

    /// @brief      异步日志队列是否开启
    /// @return     开启返回 true，关闭返回 false
    bool logQueueEnabled()
    {
        return QueueEnabledRef().load(std::memory_order_relaxed);
    }
} // namespace Utils::Out::Conn
