/// @file        File/Input/Input.h
/// @brief       文件读取总入口
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "File/Input/Cursor.h"
#include "File/Input/Line.h"
#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Input
{
    /// @brief      读取整个文件
    /// @details    以二进制方式整体读取，不翻译换行；调用前会清空 content
    /// @param[in]  path    文件路径
    /// @param[out] content 文件内容；失败时可能为空
    /// @return     成功 Success；参数为空 InvalidParam；不存在 NotFound；其余按 ReturnCode 细分
    Utils_API ReturnCode readFile(const std::string& path, std::string& content);
} // namespace Utils::File::Input
