/// @file        File/Conn.cpp
/// @brief       文件连接与日志文件状态
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <limits>
#include <mutex>
#include <shared_mutex>
#include <string>

#include "ConnInternal.h"
#include "File/Conn.h"
#include "ReturnCode.h"
#include "Utils.h"

namespace Utils::File::Conn
{
    namespace
    {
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
            std::shared_mutex mtx;         ///< 读写锁：写日志独占，读状态可共享
            std::string filePath;          ///< 当前日志文件完整路径
            std::string dir;               ///< 当前日志目录（用于感知 setLogsDir 变更）
            std::string fileDate;          ///< 当前文件对应的日期，用于跨天自动换文件
            bool dirReady = false;         ///< 目录是否已创建（避免每条日志都 create_directories）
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

    namespace Detail
    {
        /// @brief 追加一行日志（内部）
        /// @param[in] line       完整行
        /// @param[in] forceFlush 是否强制落盘
        void appendLine(const std::string& line, bool forceFlush)
        {
            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx);
            AppendLogLineLocked(state, line, forceFlush);
        }

        /// @brief 刷出内存缓冲与文件缓冲（内部）
        void flush()
        {
            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx);
            FlushBufferLocked(state);
            if (state.file.is_open())
            {
                state.file.flush();
            }
        }

        /// @brief 崩溃路径尽力落盘（内部）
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
    } // namespace Detail

    /// @brief      设置日志写缓冲区大小
    /// @param[in]  logBufferLen 写缓冲区大小，单位 KB，默认 64
    /// @return     成功 Success；传入 0 或换算后溢出返回 InvalidParam
    Utils::ReturnCode setLogsBufferLength(std::size_t logBufferLen)
    {
        if (logBufferLen == 0)
        {
            return Utils::ReturnCode::InvalidParam;
        }

        // KB → 字节，并防止乘法溢出
        constexpr std::size_t kBytesPerKb = 1024;
        if (logBufferLen > (std::numeric_limits<std::size_t>::max() / kBytesPerKb))
        {
            return Utils::ReturnCode::InvalidParam;
        }

        LogState& state = GetLogState();

        // 设置缓冲区大小
        {
            std::unique_lock<std::shared_mutex> lock(state.mtx); // 与写日志线程同步
            logBufferBytes = logBufferLen * kBytesPerKb;
        }

        return Utils::ReturnCode::Success;
    }

    /// @brief      设置自定义的日志文件目录
    /// @param[in]  dir 日志目录路径
    /// @return     成功 Success；路径为空/非法 InvalidParam；权限不足 PermissionDenied；
    ///             同名文件冲突 AlreadyExists；其他失败 IoError
    Utils::ReturnCode setLogsDir(const std::string dir)
    {
        // 提前确认目录可用（不存在则创建），避免把错误推迟到写日志时
        const Utils::ReturnCode dirResult = ensureDir(dir);
        if (dirResult != Utils::ReturnCode::Success)
        {
            return dirResult;
        }

        LogState& state = GetLogState();
        {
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

        return Utils::ReturnCode::Success;
    }

    /// @brief      检查目录
    /// @details    只检查不创建：目录存在且确实是目录才算成功
    /// @param[in]  dir 目录路径
    /// @return     存在且是目录 Success；不存在 NotFound；路径存在但不是目录 NotMatched；
    ///             路径为空 InvalidParam；文件系统错误 IoError
    Utils::ReturnCode checkDir(const std::string& dir)
    {
        if (dir.empty())
        {
            return Utils::ReturnCode::InvalidParam;
        }

        std::error_code ec;
        const bool dirExists = std::filesystem::exists(dir, ec);
        if (ec)
        {
            return Utils::ReturnCode::IoError;
        }
        if (!dirExists)
        {
            return Utils::ReturnCode::NotFound;
        }

        const bool isDir = std::filesystem::is_directory(dir, ec);
        if (ec)
        {
            return Utils::ReturnCode::IoError;
        }
        if (!isDir)
        {
            return Utils::ReturnCode::NotMatched; // 路存在，但不是目录
        }
        return Utils::ReturnCode::Success;
    }

    namespace
    {
        /// @brief 目录创建错误 → ReturnCode
        /// @param[in] ec 文件系统错误码
        Utils::ReturnCode MapDirError(const std::error_code& ec)
        {
            if (ec == std::errc::permission_denied)
            {
                return Utils::ReturnCode::PermissionDenied;
            }
            if (ec == std::errc::file_exists || ec == std::errc::is_a_directory)
            {
                return Utils::ReturnCode::AlreadyExists; // 同名文件/目录冲突
            }
            if (ec == std::errc::invalid_argument || ec == std::errc::filename_too_long)
            {
                return Utils::ReturnCode::InvalidParam;
            }
            return Utils::ReturnCode::IoError;
        }
    } // namespace

    /// @brief      确保目录存在
    /// @details    目录不存在则递归创建；已存在视为成功（幂等）
    /// @param[in]  dir 目录路径
    /// @return     成功 Success；参数为空 InvalidParam；权限不足 PermissionDenied；
    ///             同名文件冲突 AlreadyExists；其他失败 IoError
    Utils::ReturnCode ensureDir(const std::string& dir)
    {
        if (dir.empty())
        {
            return Utils::ReturnCode::InvalidParam;
        }

        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        if (!ec)
        {
            return Utils::ReturnCode::Success;
        }
        return MapDirError(ec);
    }

    /// @brief      严格创建目录
    /// @details    目录已存在不算成功；不存在则递归创建
    /// @param[in]  dir 待创建的目录
    /// @return     创建成功 Success；已存在 AlreadyExists；参数为空 InvalidParam；
    ///             权限不足 PermissionDenied；其他失败 IoError
    Utils::ReturnCode createDir(const std::string& dir)
    {
        if (dir.empty())
        {
            return Utils::ReturnCode::InvalidParam;
        }

        std::error_code ec;
        // create_directories 返回 false 表示目标目录本来就已经存在
        const bool created = std::filesystem::create_directories(dir, ec);
        if (ec)
        {
            return MapDirError(ec);
        }
        return created ? Utils::ReturnCode::Success : Utils::ReturnCode::AlreadyExists;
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
} // namespace Utils::File::Conn
