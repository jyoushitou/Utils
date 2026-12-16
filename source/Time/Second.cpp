/// @file        Time/Second.cpp
/// @brief       秒处理实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Time/Second.h"

#include "Detail.h"

namespace Utils::Time
{
    /// @brief      获取当前秒
    /// @param[in]  mode 取整方式
    /// @return     秒 0-59
    int getNowSecond(TimeRoundMode mode)
    {
        const Detail::NowParts now = Detail::GetNowParts();
        int second = now.local.tm_sec;
        if (mode == TimeRoundMode::Ceil &&
            (now.millisecond != 0 || now.hasSubMillisecond))
        {
            second = (second + 1) % 60;
        }
        return second;
    }
} // namespace Utils::Time
