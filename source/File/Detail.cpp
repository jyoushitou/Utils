/// @file        File/Detail.cpp
/// @brief       文件模块内部实现（日志状态、缓冲、文件切换）
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <shared_mutex>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "Detail.h"
#include "File/Conn.h"
#include "Utils.h"

namespace Utils::File::Conn
{
    namespace
    {
        /// @brief 崩溃路径向控制台输出醒目的错误信息
        /// @details 红色加粗；不经过日志队列，也不写日志文件
        void ReportFlushExceptionToConsole() noexcept
        {
            const char* const message = "\n"
                                        "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n"
                                        "[Utils] 日志刷盘异常\n"
                                        "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n\n";
#ifdef _WIN32
            HANDLE handle = GetStdHandle(STD_ERROR_HANDLE);
            CONSOLE_SCREEN_BUFFER_INFO info{};
            const bool console = handle != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(handle, &info) != 0;
            if (console)
            {
                SetConsoleTextAttribute(handle, FOREGROUND_RED | FOREGROUND_INTENSITY);
            }
            std::fputs(message, stderr);
            if (console)
            {
                SetConsoleTextAttribute(handle, info.wAttributes);
            }
#else
            const bool terminal = isatty(STDERR_FILENO) != 0;
            if (terminal)
            {
                std::fputs("\x1b[1;31m", stderr);
            }
            std::fputs(message, stderr);
            if (terminal)
            {
                std::fputs("\x1b[0m", stderr);
            }
#endif
            std::fflush(stderr);
        }

        /// @brief 本库是否以调试模式构建
        /// @details 与日志引擎保持一致：Debug 不进缓冲区，逐行直写；Release 攒批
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
            std::shared_mutex mtx; ///< 读写锁：写日志独占，读状态可共享
            std::string filePath;  ///< 当前日志文件完整路径
            std::string dir;       ///< 当前日志目录（用于感知 setLogsDir 变更）
            std::string fileDate;  ///< 当前文件对应的日期，用于跨天自动换文件
            ReturnCode dirStatus =
                ReturnCode::NotChecked;    ///< 目录状态：NotChecked 未检查，Success 已就绪，其他为失败原因
            std::string buffer;            ///< 待写入文件的内容：攒批后一次 write，减少 I/O 次数
            std::size_t bufferedBytes = 0; ///< 缓冲区当前字节数
            std::size_t pendingLines = 0;  ///< 缓冲区当前行数
            std::ofstream file;            ///< 常开的日志文件：避免每条日志都开关文件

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
        /// @return 返回全局的静态日志结构变量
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
                state.dirStatus = ReturnCode::NotChecked;
                if (state.file.is_open())
                {
                    state.file.close();
                }
            }

            if (state.dirStatus != ReturnCode::Success)
            {
                std::error_code ec;
                std::filesystem::create_directories(state.dir, ec);
                state.dirStatus = ec ? Utils::File::Detail::MapFsError(ec) : ReturnCode::Success;
            }
            if (state.dirStatus != ReturnCode::Success)
            {
                return false; // 目录创建失败，保留失败返回码，下次日志再重试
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
            //   3) 攒满 lineFull 行
            const bool bufferFull = (state.bufferedBytes >= logBufferBytes);
            const bool lineFull = (logFlushEveryLines != 0 && state.pendingLines >= logFlushEveryLines);
            if (forceFlush || bufferFull || lineFull)
            {
                FlushBufferLocked(state);
            }
        }
    } // namespace

    namespace Detail
    {
        /// @brief 追加一行日志（内部）
        /// @param[in] line       完整行
        /// @param[in] forceFlush 是否强制落盘
        void appendLine(const std::string& line, bool forceFlush)
        {
            LogState& state = GetLogState();
            {
                std::unique_lock<std::shared_mutex> lock(state.mtx);
                AppendLogLineLocked(state, line, forceFlush);
            }
        }

        /// @brief 刷出内存缓冲与文件缓冲（内部）
        void flush()
        {
            LogState& state = GetLogState();
            {
                std::unique_lock<std::shared_mutex> lock(state.mtx);
                FlushBufferLocked(state);
                if (state.file.is_open())
                    state.file.flush();
            }
        }

        /// @brief 崩溃路径尽力落盘（内部）
        void flushOnCrash() noexcept
        {
            try
            {
                LogState& state = GetLogState();
                {
                    // 崩溃线程可能正持有日志锁：用 try_lock，拿不到就放弃，绝不能在这里死锁
                    std::unique_lock<std::shared_mutex> lock(state.mtx, std::try_to_lock);
                    // 判断是否拿到锁了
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
            }
            catch (...)
            {
                // 崩溃路径上不允许再抛出任何异常；只写控制台，不再走日志队列/文件
                ReportFlushExceptionToConsole();
            }
        }

        /// @brief 设置写缓冲区大小（内部）
        /// @param[in] bytes 缓冲区字节数
        void setLogBufferBytes(std::size_t bytes)
        {
            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx); // 与写日志线程同步
            logBufferBytes = bytes;
        }

        /// @brief 设置按行数触发落盘的阈值（内部）
        /// @param[in] lines 行数；0 表示关闭
        void setLogFlushEveryLines(std::size_t lines)
        {
            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx); // 与写日志线程同步
            logFlushEveryLines = lines;
        }

        /// @brief 切换日志目录（内部）
        /// @param[in] dir 新目录
        void setLogsDir(const std::string& dir)
        {
            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx);
            FlushBufferLocked(state); // 切目录前先把缓冲写入旧文件
            logsdir = dir;
            state.dir.clear(); // 清空后，下一次写日志会重新建目录/重开文件
            state.filePath.clear();
            state.fileDate.clear();
            state.dirStatus = ReturnCode::NotChecked;
            if (state.file.is_open())
            {
                state.file.close();
            }
        }

        /// @brief 获取当前日志文件路径（内部）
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

        /// @brief 关闭日志文件（内部）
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
    } // namespace Detail
} // namespace Utils::File::Conn

namespace Utils::File::Detail
{
    /// @brief 文件系统错误码 → ReturnCode
    /// @details Conn / Out / Input 共用：权限、路径过长、只读、空间不足等统一映射
    /// @param[in] ec 文件系统错误码
    Utils::ReturnCode MapFsError(const std::error_code& ec)
    {
        if (ec == std::errc::permission_denied)
        {
            return Utils::ReturnCode::PermissionDenied;
        }
        if (ec == std::errc::file_exists)
        {
            return Utils::ReturnCode::AlreadyExists; // 同名文件/目录冲突
        }
        if (ec == std::errc::is_a_directory)
        {
            return Utils::ReturnCode::NotDirectory; // 需要文件，但路径是目录
        }
        if (ec == std::errc::no_such_file_or_directory)
        {
            return Utils::ReturnCode::NotFound;
        }
        if (ec == std::errc::filename_too_long)
        {
            return Utils::ReturnCode::PathTooLong;
        }
        if (ec == std::errc::invalid_argument)
        {
            return Utils::ReturnCode::InvalidParam;
        }
        if (ec == std::errc::not_a_directory)
        {
            return Utils::ReturnCode::NotDirectory;
        }
        if (ec == std::errc::read_only_file_system)
        {
            return Utils::ReturnCode::ReadOnlyFileSystem;
        }
        if (ec == std::errc::no_space_on_device)
        {
            return Utils::ReturnCode::NoSpaceLeft;
        }
        if (ec == std::errc::too_many_files_open)
        {
            return Utils::ReturnCode::TooManyOpenFiles;
        }
        return Utils::ReturnCode::IoError;
    }
} // namespace Utils::File::Detail
