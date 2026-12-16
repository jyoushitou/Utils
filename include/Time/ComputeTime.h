/// @file        Time/ComputeTime.h
/// @brief       时间差计算
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include <ctime>
#include <string>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::Time
{
    /// @brief      计算时间差
    /// @details    计算时间戳到当前的时间差
    /// @param[in]  oldtime 之前的时间戳
    /// @return     当前时间与 oldtime 的差值（秒）
    Utils_API time_t computeTime(const time_t& oldtime);

    /// @brief      计算字符串时间到当前的时间差
    /// @details    支持 `YYYY-MM-DD HH:MM:SS` 和 `YYYY-MM-DD` 两种格式
    /// @param[in]  oldtime 之前的时间字符串
    /// @return     当前时间与解析结果的差值（秒）；解析失败返回 -1
    Utils_API time_t computeTime(const std::string& oldtime);

    /// @brief      计算两个字符串时间的时间差
    /// @details    支持 `YYYY-MM-DD HH:MM:SS` 和 `YYYY-MM-DD` 两种格式
    /// @param[in]  from 起始时间字符串
    /// @param[in]  to   结束时间字符串
    /// @return     to 与 from 的差值（秒）；解析失败返回 -1
    Utils_API time_t computeTime(const std::string& from, const std::string& to);

    /// @brief      计算时间差（返回码版本）
    /// @param[in]  oldtime 之前的时间戳
    /// @param[out] result  当前时间与 oldtime 的差值（秒）
    /// @return     成功 Success；oldtime 为负数 InvalidParam
    Utils_API ReturnCode computeTime(const time_t& oldtime, time_t& result);

    /// @brief      计算字符串时间到当前的时间差（返回码版本）
    /// @param[in]  oldtime 之前的时间字符串；支持 `YYYY-MM-DD HH:MM:SS` / `YYYY-MM-DD`
    /// @param[out] result  差值（秒）；失败时不修改
    /// @return     成功 Success；空串 InvalidParam；格式错误 TimeParseFail
    Utils_API ReturnCode computeTime(const std::string& oldtime, time_t& result);

    /// @brief      计算两个字符串时间的时间差（返回码版本）
    /// @param[in]  from   起始时间字符串
    /// @param[in]  to     结束时间字符串
    /// @param[out] result to 与 from 的差值（秒）；失败时不修改
    /// @return     成功 Success；空串 InvalidParam；格式错误 TimeParseFail
    Utils_API ReturnCode computeTime(const std::string& from, const std::string& to, time_t& result);
} // namespace Utils::Time
