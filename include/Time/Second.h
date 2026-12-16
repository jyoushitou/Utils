/// @file        Time/Second.h
/// @brief       秒处理
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "UtilsExport.h"
#include "Time/Millisecond.h"

namespace Utils::Time
{
    /// @brief      获取当前秒
    /// @param[in]  mode 取整方式；Ceil 在本秒内还有更小单位时进位到下一分钟的第 0 秒
    /// @return     秒 0-59
    Utils_API int getNowSecond(TimeRoundMode mode = TimeRoundMode::Truncate);
} // namespace Utils::Time
