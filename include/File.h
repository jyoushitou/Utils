/// @file        File.h
/// @brief       文件模块总入口
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

// 文件模块按职责拆成三组：
//   Conn  —— 文件连接/日志文件状态与缓冲区
//   Out   —— 文件与日志输出
//   Input —— 文件读取
#include "File/Conn.h"
#include "File/Out.h"
#include "File/Input.h"
