/// @file        File/Query.h
/// @brief       文件查询：存在性 / 是否普通文件 / 文件大小
/// @author      jyoushitou
/// @date        2026-12-17
/// @copyright   Copyright (c) 2026

#pragma once

#include <cstddef>
#include <string>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Query
{
    /// @brief      判断文件/目录是否存在
    /// @details    只判断路径是否存在，不区分文件还是目录；文件系统错误映射为 ReturnCode
    /// @param[in]  path 路径
    /// @return     存在 Success；不存在 NotFound；参数为空 InvalidParam；其余按 ReturnCode 细分
    Utils_API Utils::ReturnCode exists(const std::string& path);

    /// @brief      判断路径是否为普通文件
    /// @details    跟随符号链接判断；目录等非普通文件返回 NotFile
    /// @param[in]  path 路径
    /// @return     是普通文件 Success；不存在 NotFound；存在但不是普通文件 NotFile；
    ///             参数为空 InvalidParam；其余文件系统错误按 ReturnCode 细分
    Utils_API Utils::ReturnCode isRegularFile(const std::string& path);

    /// @brief      获取文件大小
    /// @details    只对普通文件有效；跟随符号链接，返回字节数
    /// @param[in]  path 文件路径
    /// @param[out] size 文件大小（字节）；失败时不修改
    /// @return     成功 Success；路径为空 InvalidParam；不存在 NotFound；
    ///             不是普通文件 NotFile；其余文件系统错误按 ReturnCode 细分
    Utils_API Utils::ReturnCode fileSize(const std::string& path, std::size_t& size);
} // namespace Utils::File::Query
