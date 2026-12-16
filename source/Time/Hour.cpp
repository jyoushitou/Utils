/// @file        Time/Hour.cpp
/// @brief       小时处理实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Time/Hour.h"

#include "Detail.h"

namespace Utils::Time
{
    /// @brief      获取当前小时
    /// @param[in]  mode 取整方式
    /// @return     小时 0-23
    int getNowHour(TimeRoundMode mode)
    {
        const Detail::NowParts now = Detail::GetNowParts();
        int hour = now.local.tm_hour;
        if (mode == TimeRoundMode::Ceil &&
            (now.local.tm_min != 0 || now.local.tm_sec != 0 || now.millisecond != 0 ||
             now.hasSubMillisecond))
        {
            hour = (hour + 1) % 24;
        }
        return hour;
    }
} // namespace Utils::Time
