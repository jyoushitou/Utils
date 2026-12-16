/// @file        Time/Convert.cpp
/// @brief       时间单位换算实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Time/Convert.h"

#include <limits>

namespace Utils::Time
{
    namespace
    {
        /// @brief 获取单位对应的毫秒数
        /// @param[in] unit 时间单位
        /// @return 1 个单位包含的毫秒数
        long long UnitToMilliseconds(TimeUnit unit)
        {
            switch (unit)
            {
            case TimeUnit::Millisecond:
                return 1;
            case TimeUnit::Second:
                return 1000;
            case TimeUnit::Minute:
                return 60 * 1000;
            case TimeUnit::Hour:
                return 60 * 60 * 1000;
            case TimeUnit::Day:
                return 24 * 60 * 60 * 1000;
            case TimeUnit::Week:
                return 7 * 24 * 60 * 60 * 1000;
            }
            return 1;
        }
    } // namespace

    /// @brief      时间单位换算
    /// @param[in]  value 数值
    /// @param[in]  from  原单位
    /// @param[in]  to    目标单位
    /// @return     换算结果；向零取整
    long long convertTime(long long value, TimeUnit from, TimeUnit to)
    {
        long long result = 0;
        if (convertTime(value, from, to, result) != ReturnCode::Success)
        {
            return 0;
        }
        return result;
    }

    /// @brief      时间单位换算（返回码版本）
    /// @param[in]  value  数值
    /// @param[in]  from   原单位
    /// @param[in]  to     目标单位
    /// @param[out] result 换算结果
    /// @return     成功 Success；单位非法或结果溢出 InvalidParam
    ReturnCode convertTime(long long value, TimeUnit from, TimeUnit to, long long& result)
    {
        if (static_cast<unsigned int>(from) > static_cast<unsigned int>(TimeUnit::Week) ||
            static_cast<unsigned int>(to) > static_cast<unsigned int>(TimeUnit::Week))
        {
            return ReturnCode::TimeUnitInvalid;
        }
        if (from == to)
        {
            result = value;
            return ReturnCode::Success;
        }

        const long long fromFactor = UnitToMilliseconds(from);
        const long long toFactor = UnitToMilliseconds(to);
        if (fromFactor >= toFactor)
        {
            const long long multiplier = fromFactor / toFactor;
            if (value > 0 && multiplier > std::numeric_limits<long long>::max() / value)
            {
                return ReturnCode::TimeOverflow;
            }
            if (value == std::numeric_limits<long long>::min() && multiplier > 1)
            {
                return ReturnCode::TimeOverflow;
            }
            if (value < 0 && multiplier > std::numeric_limits<long long>::max() / (-value))
            {
                return ReturnCode::TimeOverflow;
            }
            result = value * multiplier;
            return ReturnCode::Success;
        }
        result = value / (toFactor / fromFactor);
        return ReturnCode::Success;
    }
} // namespace Utils::Time
