/// @file        Time/Minute.cpp
/// @brief       分钟处理实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Time/Minute.h"

#include "Detail.h"

namespace Utils::Time
{
    /// @brief      获取当前分钟
    /// @param[in]  mode 取整方式
    /// @return     分钟 0-59
    int getNowMinute(TimeRoundMode mode)
    {
        const Detail::NowParts now = Detail::GetNowParts();
        int minute = now.local.tm_min;
        if (mode == TimeRoundMode::Ceil &&
            (now.local.tm_sec != 0 || now.millisecond != 0 || now.hasSubMillisecond))
        {
            minute = (minute + 1) % 60;
        }
        return minute;
    }
} // namespace Utils::Time
