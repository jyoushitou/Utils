/// @file        File/Input.h
/// @brief       文件读取
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>
#include <vector>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Input
{
    /// @brief      读取整个文件
    /// @param[in]  path    文件路径
    /// @param[out] content 文件内容（二进制原样，不翻译换行）
    /// @return     成功返回 ReturnCode::Success；参数为空返回 InvalidParam；
    ///             文件不存在返回 NotFound；其余文件系统错误按 ReturnCode 细分
    Utils_API ReturnCode readFile(const std::string& path, std::string& content);

    /// @brief      按行读取文件
    /// @param[in]  path 文件路径
    /// @return     行列表（去掉行尾 \r，兼容 CRLF）；文件打不开返回空列表
    Utils_API std::vector<std::string> readLines(const std::string& path);

    /// @brief      判断文件/目录是否存在
    /// @param[in]  path 路径
    /// @return     存在 Success；不存在 NotFound；参数为空 InvalidParam；其余按 ReturnCode 细分
    Utils_API ReturnCode exists(const std::string& path);
} // namespace Utils::File::Input
