/// @file        File.h
/// @brief       文件模块总入口
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>
#include <vector>

namespace Utils::File
{
    /// @brief 文件行集合：一行一个元素
    /// @details 文件模块各子组共用，避免每组各自定义
    using FileString = std::vector<std::string>;
} // namespace Utils::File

// 文件模块按职责拆成三组：
//   Conn  —— 文件连接/日志文件状态与缓冲区
//   Out   —— 文件与日志输出
//   Input —— 文件读取
#include "File/Conn.h"
#include "File/Out.h"
#include "File/Input.h"
