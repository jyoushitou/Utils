/// @file        Time/Year.cpp
/// @brief       年份处理实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Time/Year.h"

#include "Detail.h"

namespace Utils::Time
{
    /// @brief      获取当前年份
    /// @param[in]  mode 取整方式
    /// @return     四位年份，如 2026
    int getNowYear(TimeRoundMode mode)
    {
        const Detail::NowParts now = Detail::GetNowParts();
        int year = now.local.tm_year + 1900;
        if (mode == TimeRoundMode::Ceil &&
            (now.local.tm_mon != 0 || now.local.tm_mday != 1 || now.local.tm_hour != 0 ||
             now.local.tm_min != 0 || now.local.tm_sec != 0 || now.millisecond != 0 ||
             now.hasSubMillisecond))
        {
            ++year;
        }
        return year;
    }
} // namespace Utils::Time
