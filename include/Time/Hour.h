/// @file        Time/Hour.h
/// @brief       小时处理
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "UtilsExport.h"
#include "Time/Millisecond.h"

namespace Utils::Time
{
    /// @brief      获取当前小时
    /// @param[in]  mode 取整方式；Ceil 在本小时内还有更小单位时进位到下一小时
    /// @return     小时 0-23
    Utils_API int getNowHour(TimeRoundMode mode = TimeRoundMode::Truncate);
} // namespace Utils::Time
