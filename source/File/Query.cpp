/// @file        File/Query.cpp
/// @brief       文件查询实现
/// @author      jyoushitou
/// @date        2026-12-17
/// @copyright   Copyright (c) 2026

#include <filesystem>
#include <limits>
#include <string>

#include "Detail.h"
#include "File/Query.h"
#include "ReturnCode.h"

namespace Utils::File::Query
{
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
} // namespace Utils::File::Query
