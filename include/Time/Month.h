/// @file        Time/Month.h
/// @brief       月份处理
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "UtilsExport.h"
#include "Time/Millisecond.h"

namespace Utils::Time
{
    /// @brief      获取当前月份
    /// @param[in]  mode 取整方式；Ceil 在月内还有更小单位时进位到下一月
    /// @return     月份 1-12
    Utils_API int getNowMonth(TimeRoundMode mode = TimeRoundMode::Truncate);
} // namespace Utils::Time
