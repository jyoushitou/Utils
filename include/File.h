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

// 文件模块按输入/输出分文件夹管理：
//   Conn     —— 公共日志配置与日志文件状态
//   Dir      —— 目录工具：检查/确保存在/严格创建/可执行目录
//   Query    —— 文件查询：存在性/普通文件/文件大小
//   Find     —— 文件查找
//   Detail   —— 日志输出内部实现（不安装）
//   Output/：
//     Out    —— 文件输出
//   Input/：
//     Stream —— 流式游标读取
//     Input  —— 文件读取
//   Json     —— JSON 读写与解析
#include "File/Conn.h"
#include "File/Dir.h"
#include "File/Query.h"
#include "File/Output/Out.h"
#include "File/Find.h"
#include "File/Input/Stream.h"
#include "File/Input/Input.h"
#include "File/Json.h"
