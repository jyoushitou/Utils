/// @file        Time/Day.h
/// @brief       日期中的“日”处理
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "UtilsExport.h"
#include "Time/Millisecond.h"

namespace Utils::Time
{
    /// @brief      获取当前“日”部分
    /// @param[in]  mode 取整方式；Ceil 在当天还有更小单位时进位到下一天
    /// @return     当月日期 1-31
    /// @note       完整日期字符串 `YYYY-MM-DD` 仍使用 getNowDay()
    Utils_API int getNowDayOfMonth(TimeRoundMode mode = TimeRoundMode::Truncate);
} // namespace Utils::Time
