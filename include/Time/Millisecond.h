/// @file        Time/Millisecond.h
/// @brief       毫秒处理
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "UtilsExport.h"
#include "Time/Conn.h"

namespace Utils::Time
{
    /// @brief      获取当前毫秒部分
    /// @details    只返回毫秒 0-999，不包含完整日期时间
    /// @param[in]  mode 毫秒取整方式
    /// @return     毫秒 0-999
    Utils_API int getNowMillisecond(TimeRoundMode mode = TimeRoundMode::Truncate);
} // namespace Utils::Time
