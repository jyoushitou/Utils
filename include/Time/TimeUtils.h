/// @file        Time/TimeUtils.h
/// @brief       时间模块总入口
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

// 时间模块总入口：基础接口 + 年/月/日/时/分/秒/毫秒
//   Conn        —— 时间戳、完整时间/日期字符串、本地时间转换
//   ComputeTime —— 时间差计算（时间戳/时间字符串）
//   Convert     —— 时间单位换算
//   Year        —— 年
//   Month       —— 月
//   Day         —— 日
//   Hour        —— 时
//   Minute      —— 分
//   Second      —— 秒
//   Millisecond —— 毫秒
#include "Time/Conn.h"
#include "Time/ComputeTime.h"
#include "Time/Convert.h"
#include "Time/Year.h"
#include "Time/Month.h"
#include "Time/Day.h"
#include "Time/Hour.h"
#include "Time/Minute.h"
#include "Time/Second.h"
#include "Time/Millisecond.h"
