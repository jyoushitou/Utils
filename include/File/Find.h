/// @file        File/Find.h
/// @brief       文件查找
/// @author      jyoushitou
/// @date        2026-12-14
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "UtilsExport.h"

namespace Utils::File::Find
{
    /// @brief      按默认顺序查找文件
    /// @details    搜索顺序：当前工作目录 → 可执行文件目录 → 可执行文件目录/config
    /// @param[in]  fileName 文件名（不含目录）
    /// @return     找到的文件路径；都没找到返回空串
    Utils_API std::string findFile(const std::string& fileName);
} // namespace Utils::File::Find
