/// @file        File/Input/FileString.h
/// @brief       文件行集合类型
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>
#include <vector>

namespace Utils::File::Input
{
    /// @brief 文件行集合：一行一个元素
    using FileString = std::vector<std::string>;
} // namespace Utils::File::Input
