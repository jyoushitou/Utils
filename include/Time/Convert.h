/// @file        Time/Convert.h
/// @brief       时间单位换算
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::Time
{
    /// @brief 固定时长单位
    /// @note  年/月受日历影响不是固定长度，未列入换算
    enum class TimeUnit : unsigned int
    {
        Millisecond = 0, ///< 毫秒
        Second = 1,      ///< 秒
        Minute = 2,      ///< 分
        Hour = 3,        ///< 时
        Day = 4,         ///< 天
        Week = 5,        ///< 周
    };

    /// @brief      时间单位换算
    /// @details    按固定时长换算，结果向零取整（直接丢弃不足 1 个单位的部分）
    /// @param[in]  value 数值
    /// @param[in]  from  原单位
    /// @param[in]  to    目标单位
    /// @return     换算结果
    /// @note       超出 long long 范围的结果不做溢出检查
    Utils_API long long convertTime(long long value, TimeUnit from, TimeUnit to);

    /// @brief      时间单位换算（返回码版本）
    /// @param[in]  value  数值
    /// @param[in]  from   原单位
    /// @param[in]  to     目标单位
    /// @param[out] result 换算结果；失败时不修改
    /// @return     成功 Success；单位非法 TimeUnitInvalid；结果溢出 TimeOverflow
    Utils_API ReturnCode convertTime(long long value, TimeUnit from, TimeUnit to, long long& result);
} // namespace Utils::Time
