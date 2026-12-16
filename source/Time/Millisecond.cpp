/// @file        Time/Millisecond.cpp
/// @brief       毫秒处理实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Time/Millisecond.h"

#include <chrono>
#include <ctime>

namespace Utils::Time
{
    namespace
    {
        /// @brief 按指定方式把当前时间转换为总毫秒数
        /// @param[in] mode 毫秒取整方式
        /// @return 自 Unix 纪元以来的整数毫秒
        long long CurrentTotalMilliseconds(TimeRoundMode mode)
        {
            using namespace std::chrono;
            const long long totalNs =
                duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
            constexpr long long kNsPerMillisecond = 1000000;
            long long milliseconds = totalNs / kNsPerMillisecond;
            const long long remainder = totalNs % kNsPerMillisecond;
            if (mode == TimeRoundMode::Floor)
            {
                if (remainder < 0)
                {
                    --milliseconds;
                }
            }
            else if (mode == TimeRoundMode::Ceil)
            {
                if (remainder > 0)
                {
                    ++milliseconds;
                }
            }
            return milliseconds;
        }
    } // namespace

    /// @brief      获取当前毫秒部分
    /// @param[in]  mode 毫秒取整方式
    /// @return     毫秒 0-999
    int getNowMillisecond(TimeRoundMode mode)
    {
        const long long totalMilliseconds = CurrentTotalMilliseconds(mode);
        long long milliseconds = totalMilliseconds % 1000;
        if (milliseconds < 0)
        {
            milliseconds += 1000;
        }
        return static_cast<int>(milliseconds);
    }
} // namespace Utils::Time
