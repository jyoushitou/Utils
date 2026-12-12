/// @file        TimeUtils.cpp
/// @brief       时间处理
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>

#include "TimeUtils.h"
#include "Utils.h"

namespace Utils::Time
{
    namespace
    {
        /// @brief 获得本地时间戳与 tm
        /// @return pair<tm, time_t>
        std::pair<std::tm, time_t> GetLocalNow()
        {
            time_t now = std::time(nullptr);
            std::tm local{};
            PushTimeToLocal(local, now);
            return std::pair<std::tm, time_t>{local, now};
        }

        /// @brief 获得当前本地 tm
        std::tm GetLocal()
        {
            return GetLocalNow().first;
        }
    } // namespace

    /// @brief      时间戳转本地 std::tm
    /// @param[out] local 输出的本地时间结构
    /// @param[in]  now   待转换的时间戳
    void PushTimeToLocal(std::tm& local, time_t now)
    {
#if _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
    }

    /// @brief      获得当前时间
    /// @return     当前 time_t
    time_t nowTime()
    {
        return GetLocalNow().second;
    }

    /// @brief      计算时间差
    /// @param[in]  oldtime 之前的时间戳
    /// @return     当前时间与 oldtime 的差值（秒）
    time_t computeTime(const time_t& oldtime)
    {
        if (oldtime < 0)
        {
            Utils::Out::Release::outMsg("传入时间错误");
        }

        return nowTime() - oldtime;
    }

    /// @brief      获取当前时间
    /// @return     形如 `2026-12-12 10:30:00`
    std::string getNowtime()
    {
        const std::tm local = GetLocal();
        std::ostringstream oss;
        oss << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    /// @brief      获取当前日期
    /// @return     形如 `2026-12-12`
    std::string getNowDay()
    {
        const std::tm local = GetLocal();

        // tm_year 从 1900 年开始算，tm_mon 范围 0~11
        const int year = local.tm_year + 1900;
        const int month = local.tm_mon + 1;
        const int day = local.tm_mday;

        return std::to_string(year) + "-" + std::to_string(month) + "-" + std::to_string(day);
    }
} // namespace Utils::Time
