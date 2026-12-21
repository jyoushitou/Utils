/// @file        Out.h
/// @brief       输出模块总入口
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

// 输出模块按职责拆成几组：
//   Conn    —— 控制台连接/日志级别/控制台开关/落盘
//   Debug/  —— 调试输出与 Debug 级警告
//   Color   —— 控制台输出颜色
//   Log/    —— 日志文件输出与字段开关
//   Release —— 普通输出（Info/Warn/Error/Net）
#include "Out/Conn.h"
#include "Out/Color.h"
#include "Out/Debug/Debug.h"
#include "Out/Debug/Warn.h"
#include "Out/Log/Field.h"
#include "Out/Log/Log.h"
#include "Out/Release.h"
