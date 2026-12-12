/// @file        TimeUtils.h
/// @brief       时间处理
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <ctime>
#include <string>

// 由 CMake 的 generate_export_header() 生成（构建目录或安装目录的 include/ 下）：
// 静态库时 Utils_API 展开为空，动态库时展开为 __declspec(dllexport/dllimport)。
#include "UtilsExport.h"

namespace Utils::Time
{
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
