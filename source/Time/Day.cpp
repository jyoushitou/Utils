/// @file        Time/Day.cpp
/// @brief       日期中的“日”处理实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Time/Day.h"

#include "Detail.h"

namespace Utils::Time
{
    /// @brief      获取当前“日”部分
    /// @param[in]  mode 取整方式
    /// @return     当月日期 1-31
    int getNowDayOfMonth(TimeRoundMode mode)
    {
        const Detail::NowParts now = Detail::GetNowParts();
        int day = now.local.tm_mday;
        if (mode == TimeRoundMode::Ceil &&
            (now.local.tm_hour != 0 || now.local.tm_min != 0 || now.local.tm_sec != 0 ||
             now.millisecond != 0 || now.hasSubMillisecond))
        {
            const int year = now.local.tm_year + 1900;
            const int month = now.local.tm_mon + 1;
            static const int kDaysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            int days = kDaysInMonth[month - 1];
            if (month == 2 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)))
            {
                days = 29;
            }
            ++day;
            if (day > days)
            {
                day = 1;
            }
        }
        return day;
    }
} // namespace Utils::Time
