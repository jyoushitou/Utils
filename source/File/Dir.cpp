/// @file        File/Dir.cpp
/// @brief       目录工具实现
/// @author      jyoushitou
/// @date        2026-12-17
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
#include "File/Dir.h"
#include "File/Query.h"
#include "ReturnCode.h"

namespace Utils::File::Dir
{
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
        const Utils::ReturnCode existResult = Utils::File::Query::exists(dir);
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
} // namespace Utils::File::Dir
