/// @file        Time/Minute.h
/// @brief       分钟处理
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "UtilsExport.h"
#include "Time/Millisecond.h"

namespace Utils::Time
{
    /// @brief      获取当前分钟
    /// @param[in]  mode 取整方式；Ceil 在本分钟内还有更小单位时进位到下一分钟
    /// @return     分钟 0-59
    Utils_API int getNowMinute(TimeRoundMode mode = TimeRoundMode::Truncate);
} // namespace Utils::Time
