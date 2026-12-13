/// @file        File/Input/Cursor.h
/// @brief       游标式读取：从指定行开始读若干行
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#pragma once

#include <cstddef>
#include <string>

#include "File/Input/FileString.h"
#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Input
{
    /// @brief      从游标位置读取若干行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  startLine 起始行号，0 表示第一行
    /// @param[in]  count     读取行数；0 表示不读
    /// @param[out] lines     行列表（调用前会清空）
    /// @return     成功 Success；参数为空 InvalidParam；文件不存在 NotFound；
    ///             起始行超过文件末尾时返回 Success 且 lines 为空；其余按 ReturnCode 细分
    Utils_API ReturnCode readLines(const std::string& path, std::size_t startLine, std::size_t count, FileString& lines);
} // namespace Utils::File::Input
