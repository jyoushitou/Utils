/// @file        File/Conn.cpp
/// @brief       文件连接：公开配置与目录工具
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <filesystem>
#include <limits>
#include <string>

#include "Detail.h"
#include "File/Conn.h"
#include "ReturnCode.h"

namespace Utils::File::Conn
{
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
    } // namespace

    // =========================================================================
    // 目录工具：检查 / 确保存在 / 严格创建
    // =========================================================================
    /// @brief      检查目录
    /// @details    只检查不创建：目录存在且确实是目录才算成功
    /// @param[in]  dir 目录路径
    /// @return     存在且是目录 Success；不存在 NotFound；路径存在但不是目录 NotDirectory；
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
        return MapDirError(ec);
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
            return MapDirError(ec);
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
        if (logBufferLen > (std::numeric_limits<std::size_t>::max() / kBytesPerKb))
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
