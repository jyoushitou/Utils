/// @file        File/Detail.cpp
/// @brief       文件系统错误码映射
/// @author      jyoushitou
/// @date        2026-12-19
/// @copyright   Copyright (c) 2026

#include <system_error>

#include "Detail.h"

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
