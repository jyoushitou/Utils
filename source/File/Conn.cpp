/// @file        File/Conn.cpp
/// @brief       文件连接：公开配置与目录工具
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <filesystem>
#include <limits>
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
#include <sys/types.h>
#include <unistd.h>
#endif

#include "Detail.h"
#include "File/Conn.h"
#include "ReturnCode.h"

namespace Utils::File::Conn
{
    // =========================================================================
    // 路径与目录工具：存在性 / 检查 / 确保存在 / 严格创建
    // =========================================================================
    /// @brief      判断文件/目录是否存在
    /// @param[in]  path 路径
    /// @return     存在 Success；不存在 NotFound；参数为空 InvalidParam；其余按 ReturnCode 细分
    Utils::ReturnCode exists(const std::string& path)
    {
        if (path.empty())
        {
            return Utils::ReturnCode::InvalidParam;
        }

        std::error_code ec;
        const bool fileExists = std::filesystem::exists(path, ec);
        if (ec)
        {
            return Utils::File::Detail::MapFsError(ec);
        }
        return fileExists ? Utils::ReturnCode::Success : Utils::ReturnCode::NotFound;
    }

    /// @brief      判断路径是否为普通文件
    /// @param[in]  path 路径
    /// @return     是普通文件 Success；不存在 NotFound；存在但不是普通文件 NotFile；
    ///             参数为空 InvalidParam；其余文件系统错误按 ReturnCode 细分
    Utils::ReturnCode isRegularFile(const std::string& path)
    {
        if (path.empty())
        {
            return Utils::ReturnCode::InvalidParam;
        }

        std::error_code ec;
        const std::filesystem::file_status status = std::filesystem::status(path, ec);
        if (ec)
        {
            return Utils::File::Detail::MapFsError(ec);
        }
        if (!std::filesystem::exists(status))
        {
            return Utils::ReturnCode::NotFound;
        }
        if (!std::filesystem::is_regular_file(status))
        {
            return Utils::ReturnCode::NotFile;
        }
        return Utils::ReturnCode::Success;
    }

    /// @brief      获取文件大小
    /// @param[in]  path 文件路径
    /// @param[out] size 文件大小（字节）
    /// @return     成功 Success；路径为空 InvalidParam；不存在 NotFound；
    ///             不是普通文件 NotFile；其余文件系统错误按 ReturnCode 细分
    Utils::ReturnCode fileSize(const std::string& path, std::size_t& size)
    {
        if (path.empty())
        {
            return Utils::ReturnCode::InvalidParam;
        }

        const Utils::ReturnCode checkResult = isRegularFile(path);
        if (checkResult != Utils::ReturnCode::Success)
        {
            return checkResult;
        }

        std::error_code ec;
        const std::uintmax_t bytes = std::filesystem::file_size(path, ec);
        if (ec)
        {
            return Utils::File::Detail::MapFsError(ec);
        }
        if (bytes > static_cast<std::uintmax_t>((std::numeric_limits<std::size_t>::max)()))
        {
            return Utils::ReturnCode::InvalidParam;
        }
        size = static_cast<std::size_t>(bytes);
        return Utils::ReturnCode::Success;
    }

    /// @brief      获取当前可执行文件所在目录
    /// @return     目录路径；获取失败返回空串
    /// @note       Windows 用 GetModuleFileNameA，Linux 用 /proc/self/exe
    std::string executableDir()
    {
#ifdef _WIN32
        char buffer[MAX_PATH] = {0};
        const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
        {
            return {};
        }
        return std::filesystem::path(buffer).parent_path().string();
#else
        char buffer[4096] = {0};
        const ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
        if (length <= 0)
        {
            return {};
        }
        buffer[length] = '\0';
        return std::filesystem::path(buffer).parent_path().string();
#endif
    }

    /// @brief      检查目录
    /// @details    只检查不创建：目录存在且确实是目录才算成功
    /// @param[in]  dir 目录路径
    /// @return     存在且是目录 Success；不存在 NotFound；路径存在但不是目录 NotDirectory；
    ///             路径为空 InvalidParam；其他文件系统错误按 ReturnCode 细分
    Utils::ReturnCode checkDir(const std::string& dir)
    {
        const Utils::ReturnCode existResult = exists(dir);
        if (existResult != Utils::ReturnCode::Success)
        {
            return existResult;
        }

        std::error_code ec;
        if (!std::filesystem::is_directory(dir, ec))
        {
            if (ec)
            {
                return Utils::File::Detail::MapFsError(ec);
            }
            return Utils::ReturnCode::NotDirectory; // 路径存在，但不是目录
        }
        return Utils::ReturnCode::Success;
    }

    /// @brief      确保目录存在
    /// @details    目录不存在则递归创建；已存在视为成功（幂等）
    /// @param[in]  dir 目录路径
    /// @return     成功 Success；参数为空 InvalidParam；权限不足 PermissionDenied；
    ///             同名文件冲突 AlreadyExists；路径过长 PathTooLong；只读文件系统 ReadOnlyFileSystem；
    ///             空间不足 NoSpaceLeft；打开文件数超限 TooManyOpenFiles；其他失败 IoError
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
        return Utils::File::Detail::MapFsError(ec);
    }

    /// @brief      严格创建目录
    /// @details    目录已存在不算成功；不存在则递归创建
    /// @param[in]  dir 待创建的目录
    /// @return     创建成功 Success；已存在 AlreadyExists；参数为空 InvalidParam；
    ///             权限不足 PermissionDenied；路径过长 PathTooLong；只读文件系统 ReadOnlyFileSystem；
    ///             空间不足 NoSpaceLeft；打开文件数超限 TooManyOpenFiles；其他失败 IoError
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
            return Utils::File::Detail::MapFsError(ec);
        }
        return created ? Utils::ReturnCode::Success : Utils::ReturnCode::AlreadyExists;
    }

    // =========================================================================
    // 配置：缓冲区大小 / 日志目录
    // =========================================================================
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
        if (logBufferLen > ((std::numeric_limits<std::size_t>::max)() / kBytesPerKb))
        {
            return Utils::ReturnCode::InvalidParam;
        }

        Detail::setLogBufferBytes(logBufferLen * kBytesPerKb);
        return Utils::ReturnCode::Success;
    }

    /// @brief      设置自定义的日志文件目录
    /// @param[in]  dir 日志目录路径
    /// @return     成功 Success；路径为空/非法 InvalidParam；权限不足 PermissionDenied；
    ///             同名文件冲突 AlreadyExists；路径过长 PathTooLong；只读文件系统 ReadOnlyFileSystem；
    ///             空间不足 NoSpaceLeft；打开文件数超限 TooManyOpenFiles；其他失败 IoError
    Utils::ReturnCode setLogsDir(const std::string dir)
    {
        // 提前确认目录可用（不存在则创建），避免把错误推迟到写日志时
        const Utils::ReturnCode dirResult = ensureDir(dir);
        if (dirResult != Utils::ReturnCode::Success)
        {
            return dirResult;
        }

        Detail::setLogsDir(dir);
        return Utils::ReturnCode::Success;
    }

    // =========================================================================
    // 日志文件状态：当前路径 / 关闭
    // =========================================================================
    /// @brief      获取当前日志文件路径
    std::string currentLogFile()
    {
        return Detail::currentLogFile();
    }

    /// @brief      关闭日志文件
    void closeLog()
    {
        Detail::closeLog();
    }
} // namespace Utils::File::Conn
