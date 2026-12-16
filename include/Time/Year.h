/// @file        Time/Year.h
/// @brief       年份处理
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "UtilsExport.h"
#include "Time/Millisecond.h"

namespace Utils::Time
{
    /// @brief      获取当前年份
    /// @param[in]  mode 取整方式；Ceil 在年内还有更小单位时进位到下一年的 1 月 1 日
    /// @return     四位年份，如 2026
    Utils_API int getNowYear(TimeRoundMode mode = TimeRoundMode::Truncate);
} // namespace Utils::Time
