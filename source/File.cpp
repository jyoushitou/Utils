/// @file        File.cpp
/// @brief       文件读写与日志文件
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <string>

#include "File.h"
#include "Utils.h"

namespace Utils::File
{
    namespace
    {
        /// @brief 本库是否以调试模式构建
        /// @details 与日志引擎保持一致：调试构建逐行落盘，正式发布按批落盘
        constexpr bool kDebugBuild =
#if defined(UTILS_DEBUG_BUILD) || defined(_DEBUG) || !defined(NDEBUG)
            true;
#else
            false;
#endif

        /// @brief 日志文件的共享状态
        /// @details 用 shared_mutex 保护：写日志取独占锁，查询/落盘取共享或独占锁
        struct LogState
        {
            std::shared_mutex mtx;          ///< 读写锁：写日志独占，读状态可共享
            std::ofstream file;             ///< 常开的日志文件：避免每条日志都开关文件
            std::string filePath;           ///< 当前日志文件完整路径
            std::string dir;                ///< 当前日志目录（用于感知 setLogsDir 变更）
            std::string fileDate;           ///< 当前文件对应的日期，用于跨天自动换文件
            bool dirReady = false;          ///< 目录是否已创建（避免每条日志都 create_directories）
            std::string buffer;             ///< 待写入文件的内容：攒批后一次 write，减少 I/O 次数
            std::size_t bufferedBytes = 0;  ///< 缓冲区当前字节数
            std::size_t pendingLines = 0;   ///< 缓冲区当前行数

            /// @brief 正常退出且没走 gracefulShutdown 时，把剩余缓冲写掉
            ~LogState()
            {
                if (!buffer.empty() && file.is_open())
                {
                    file.write(buffer.data(), static_cast<std::streamsize>(buffer.size()));
                    buffer.clear();
                }
            }
        };

        /// @brief 取日志状态的全局对象
        LogState& GetLogState()
        {
            static LogState state;
            return state;
        }

        /// @brief 把内存缓冲区一次性写入日志文件（调用方持独占锁）
        /// @param[in,out] state 日志状态
        /// @note 整批只调用一次 write + flush，把多条日志的 I/O 合并
        void FlushBufferLocked(LogState& state)
        {
            if (state.buffer.empty())
            {
                return;
            }

            if (!state.file.is_open())
            {
                return; // 文件不可用：保留缓冲区，等下次成功打开后再整批落盘
            }

            state.file.write(state.buffer.data(), static_cast<std::streamsize>(state.buffer.size()));
            state.file.flush(); // 每批写完整批落盘，保持「最多丢一批」的既有语义

            state.buffer.clear();
            state.bufferedBytes = 0;
            state.pendingLines = 0;
        }

        /// @brief 确保日志目录与当天日志文件已就绪（调用方持独占锁）
        /// @param[in,out] state 日志状态
        /// @return 文件可用返回 true
        /// @note 目录只在变化时创建一次；文件跨天时自动关闭重开
        bool EnsureLogFileLocked(LogState& state)
        {
            // 目录被 setLogsDir 改过：先把缓冲写入旧文件再关闭，后续重新建目录/重开文件
            if (state.dir != logsdir)
            {
                FlushBufferLocked(state);
                state.dir = logsdir;
                state.filePath.clear();
                state.fileDate.clear();
                state.dirReady = false;
                if (state.file.is_open())
                {
                    state.file.close();
                }
            }

            if (!state.dirReady)
            {
                std::error_code ec;
                std::filesystem::create_directories(state.dir, ec);
                state.dirReady = true; // 创建失败也标记，避免每条日志都重试一次昂贵的系统调用
            }

            const std::string date = Time::getNowDay();
            if (!state.file.is_open() || state.fileDate != date)
            {
                FlushBufferLocked(state); // 跨天：先落盘旧文件，再切新文件
                if (state.file.is_open())
                {
                    state.file.close();
                }
                state.fileDate = date;
                state.filePath = state.dir + "/" + date + "-logs.txt";
                state.file.open(state.filePath.c_str(), std::ios::out | std::ios::app | std::ios::binary);
            }
            return state.file.is_open();
        }

        /// @brief 追加一行到日志文件（调用方持独占锁）
        /// @param[in,out] state      日志状态
        /// @param[in]     line       完整行
        /// @param[in]     forceFlush 是否强制落盘（ERROR 级别强制，保证崩溃前不丢）
        void AppendLogLineLocked(LogState& state, const std::string& line, bool forceFlush)
        {
            if (!EnsureLogFileLocked(state))
            {
                return;
            }

            // Debug 构建（以及 logBufferBytes == 0）默认不进缓冲区：
            // 每行直接写文件并 flush，保证崩溃/断点前一定能看到最后一行。
            const bool noBuffer = kDebugBuild || (logBufferBytes == 0);
            if (noBuffer)
            {
                state.file.write(line.data(), static_cast<std::streamsize>(line.size()));
                state.file.put('\n');
                state.file.flush();
                return;
            }

            // 先攒在内存缓冲区：整行 + 换行
            state.buffer.append(line);
            state.buffer.push_back('\n');
            state.bufferedBytes += line.size() + 1;
            ++state.pendingLines;

            // 落盘条件：
            //   1) ERROR 等强制落盘
            //   2) 缓冲区达到 logBufferBytes
            //   3) 攒满 128 行
            constexpr std::size_t kFlushEveryLines = 128;
            const bool bufferFull = (state.bufferedBytes >= logBufferBytes);
            if (forceFlush || bufferFull || state.pendingLines >= kFlushEveryLines)
            {
                FlushBufferLocked(state);
            }
        }
    } // namespace

    /// @brief      设置自定义的日志文件目录
    /// @param[in]  dir 日志目录路径
    void setLogsDir(const std::string dir)
    {
        LogState& state = GetLogState();
        std::unique_lock<std::shared_mutex> lock(state.mtx);
        FlushBufferLocked(state); // 切目录前先把缓冲写入旧文件
        logsdir = dir;
        state.dir.clear(); // 清空后，下一次写日志会重新建目录/重开文件
        state.filePath.clear();
        state.fileDate.clear();
        state.dirReady = false;
        if (state.file.is_open())
        {
            state.file.close();
        }
    }

    /// @brief      检查日志目录
    /// @param[in]  dir 待创建的目录
    void createDir(std::string dir)
    {
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
    }

    /// @brief      追加写入文件
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容
    /// @return     写入成功返回 true
    bool outFileAdd(const std::string addr, const std::string msg)
    {
        std::ofstream out(addr.c_str(), std::ios::app);
        if (!out)
        {
            std::cerr << "打开文件失败: " << addr << std::endl;
            return false;
        }
        out << msg << std::endl;
        return true;
    }

    /// @brief      覆写文件
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容
    /// @return     写入成功返回 true
    bool outFileWirte(const std::string addr, const std::string msg)
    {
        std::ofstream out(addr.c_str(), std::ios::trunc);
        if (!out)
        {
            std::cerr << "打开文件失败: " << addr << std::endl;
            return false;
        }
        out << msg << std::endl;
        return true;
    }

    /// @brief      写入日志
    /// @param[in]  msg 日志内容
    void outLog(const std::string msg)
    {
        LogState& state = GetLogState();
        std::unique_lock<std::shared_mutex> lock(state.mtx);
        AppendLogLineLocked(state, msg, false);
    }

    /// @brief      立即把日志缓冲区刷入磁盘
    void flushLog()
    {
        LogState& state = GetLogState();
        std::unique_lock<std::shared_mutex> lock(state.mtx);
        FlushBufferLocked(state); // 先把内存缓冲整批写入
        if (state.file.is_open())
        {
            state.file.flush();
        }
    }

    /// @brief      关闭日志文件
    void closeLog()
    {
        LogState& state = GetLogState();
        std::unique_lock<std::shared_mutex> lock(state.mtx);
        FlushBufferLocked(state); // 关闭前保证缓冲不丢
        if (state.file.is_open())
        {
            state.file.flush();
            state.file.close();
        }
        state.fileDate.clear();
    }

    /// @brief      获取当前日志文件路径
    std::string currentLogFile()
    {
        LogState& state = GetLogState();
        std::string dir;
        {
            std::shared_lock<std::shared_mutex> lock(state.mtx);
            if (state.file.is_open() && !state.filePath.empty())
            {
                return state.filePath;
            }
            dir = logsdir;
        }
        return dir + "/" + Time::getNowDay() + "-logs.txt";
    }

    /// @brief      内部接口：把一整行追加到日志文件
    /// @param[in]  line       不含换行的完整日志行
    /// @param[in]  forceFlush 是否强制落盘
    void appendLogLine(const std::string& line, bool forceFlush)
    {
        LogState& state = GetLogState();
        std::unique_lock<std::shared_mutex> lock(state.mtx);
        AppendLogLineLocked(state, line, forceFlush);
    }

    /// @brief      崩溃前尽力落盘
    void flushOnCrash() noexcept
    {
        try
        {
            LogState& state = GetLogState();
            // 崩溃线程可能正持有日志锁：用 try_lock，拿不到就放弃，绝不能在这里死锁
            std::unique_lock<std::shared_mutex> lock(state.mtx, std::try_to_lock);
            if (!lock.owns_lock())
            {
                return;
            }

            FlushBufferLocked(state);
            if (state.file.is_open())
            {
                state.file.flush();
            }
        }
        catch (...)
        {
            // 崩溃路径上不允许再抛出任何异常
        }
    }
} // namespace Utils::File
