/// @file        Time/Millisecond.h
/// @brief       毫秒处理
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "UtilsExport.h"

namespace Utils::Time
{
    /// @brief      毫秒取整方式
    enum class TimeRoundMode : unsigned int
    {
        Truncate = 0, ///< 直接截断不足 1 毫秒的部分（向零取整）
        Floor = 1,    ///< 向下取整（向负无穷方向）
        Ceil = 2,     ///< 向上取整（向正无穷方向）
    };

    /// @brief      获取当前毫秒部分
    /// @details    只返回毫秒 0-999，不包含完整日期时间
    /// @param[in]  mode 毫秒取整方式
    /// @return     毫秒 0-999
    Utils_API int getNowMillisecond(TimeRoundMode mode = TimeRoundMode::Truncate);
} // namespace Utils::Time
