/// @file        Time/Conn.h
/// @brief       时间基础接口：时间戳、时间差、完整时间/日期字符串与本地时间转换
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include <ctime>
#include <string>

#include "UtilsExport.h"

namespace Utils::Time
{
    /// @brief      时间取整方式
    /// @details    用于年/月/日/时/分/秒/毫秒的取整：
    ///             Truncate 截断不足一个单位的部分，Floor 向下取整，Ceil 向上取整（有更小单位值时进位）
    enum class TimeRoundMode : unsigned int
    {
        Truncate = 0, ///< 截断不足一个单位的部分（向零取整）
        Floor = 1,    ///< 向下取整（向负无穷方向）
        Ceil = 2,     ///< 向上取整（向正无穷方向，有更小单位值时进位）
    };

    /// @brief      获得当前时间
    /// @details    获得当前时间戳
    /// @return     当前 time_t
    Utils_API time_t nowTime();

    /// @brief      计算时间差
    /// @details    计算时间戳到当前的时间差
    /// @param[in]  oldtime 之前的时间戳
    /// @return     当前时间与 oldtime 的差值（秒）
    Utils_API time_t computeTime(const time_t& oldtime);

    /// @brief      获取当前时间
    /// @details    返回当前时刻的格式化字符串
    /// @return     形如 `2026-12-12 10:30:00`
    Utils_API std::string getNowtime();

    /// @brief      获取带毫秒的当前时间
    /// @details    返回年月日时分秒，并按指定方式对毫秒取整
    /// @param[in]  mode 毫秒取整方式
    /// @return     形如 `2026-12-16 18:10:44.123`
    /// @note       Ceil 可能进位到下一秒/下一分钟；Truncate 与 Floor 对当前正时间戳结果一致
    Utils_API std::string getNowtimeMs(TimeRoundMode mode = TimeRoundMode::Truncate);

    /// @brief      获取当前日期
    /// @details    返回当前日期的格式化字符串
    /// @return     形如 `2026-12-12`
    Utils_API std::string getNowDay();

    /// @brief      时间戳转本地 std::tm
    /// @details    内部工具：日志时间戳格式化也复用它
    /// @param[out] local 输出的本地时间结构
    /// @param[in]  now   待转换的时间戳
    /// @note       平台相关：Windows 用 localtime_s，Linux/macOS 用 localtime_r
    Utils_API void PushTimeToLocal(std::tm& local, time_t now);
} // namespace Utils::Time
