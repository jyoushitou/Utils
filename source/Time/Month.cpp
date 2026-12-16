/// @file        Time/Month.cpp
/// @brief       月份处理实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Time/Month.h"

#include "Detail.h"

namespace Utils::Time
{
    /// @brief      获取当前月份
    /// @param[in]  mode 取整方式
    /// @return     月份 1-12
    int getNowMonth(TimeRoundMode mode)
    {
        const Detail::NowParts now = Detail::GetNowParts();
        int month = now.local.tm_mon + 1;
        if (mode == TimeRoundMode::Ceil &&
            (now.local.tm_mday != 1 || now.local.tm_hour != 0 || now.local.tm_min != 0 ||
             now.local.tm_sec != 0 || now.millisecond != 0 || now.hasSubMillisecond))
        {
            ++month;
            if (month > 12)
            {
                month = 1;
            }
        }
        return month;
    }
} // namespace Utils::Time
