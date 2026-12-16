/// @file        Time/Detail.h
/// @brief       Time 模块内部工具（不安装）
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include <chrono>
#include <ctime>

#include "Time/Conn.h"

namespace Utils::Time::Detail
{
    /// @brief 当前本地时间拆分结果
    struct NowParts
    {
        std::tm local{};            ///< 本地时间（秒精度）
        int millisecond = 0;        ///< 毫秒部分 0-999（截断）
        bool hasSubMillisecond = false; ///< 是否存在不足 1 毫秒的部分
    };

    /// @brief 获取当前本地时间及毫秒信息
    /// @return 当前时间拆分结果
    inline NowParts GetNowParts()
    {
        using namespace std::chrono;
        const long long totalNs =
            duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
        constexpr long long kNsPerMillisecond = 1000000;
        long long totalMilliseconds = totalNs / kNsPerMillisecond;
        NowParts parts;
        parts.millisecond = static_cast<int>(totalMilliseconds % 1000);
        if (parts.millisecond < 0)
        {
            parts.millisecond += 1000;
        }
        parts.hasSubMillisecond = (totalNs % kNsPerMillisecond) != 0;
        if (totalNs < 0 && (totalNs % kNsPerMillisecond) != 0)
        {
            --totalMilliseconds;
        }
        std::tm local{};
        PushTimeToLocal(local, static_cast<time_t>(totalMilliseconds / 1000));
        parts.local = local;
        return parts;
    }
} // namespace Utils::Time::Detail
