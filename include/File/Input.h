/// @file        File/Input.h
/// @brief       文件读取总入口
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "File/Input/Cursor.h"
#include "File/Input/FileString.h"
#include "File/Input/Line.h"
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
} // namespace Utils::File::Input
