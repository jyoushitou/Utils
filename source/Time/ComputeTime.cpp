/// @file        Time/ComputeTime.cpp
/// @brief       时间差计算实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Time/ComputeTime.h"

#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

#include "Time/Conn.h"
#include "Utils.h"

namespace Utils::Time
{
    namespace
    {
        /// @brief 解析时间字符串
        /// @details 支持 `YYYY-MM-DD HH:MM:SS` 与 `YYYY-MM-DD`
        /// @param[in]  text 待解析时间字符串
        /// @param[out] value 解析得到的时间戳
        /// @return 解析成功返回 true
        bool ParseTimeString(const std::string& text, time_t& value)
        {
            std::tm local{};
            std::istringstream withTime(text);
            withTime >> std::get_time(&local, "%Y-%m-%d %H:%M:%S");
            if (withTime.fail())
            {
                local = std::tm{};
                std::istringstream withDate(text);
                withDate >> std::get_time(&local, "%Y-%m-%d");
                if (withDate.fail() || !withDate.eof())
                {
                    return false;
                }
            }
            else if (!withTime.eof())
            {
                return false;
            }

            local.tm_isdst = -1;
            value = std::mktime(&local);
            return value != static_cast<time_t>(-1);
        }
    } // namespace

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

    /// @brief      计算时间差（返回码版本）
    /// @param[in]  oldtime 之前的时间戳
    /// @param[out] result  差值（秒）
    /// @return     成功 Success；oldtime 为负数 InvalidParam
    ReturnCode computeTime(const time_t& oldtime, time_t& result)
    {
        if (oldtime < 0)
        {
            return ReturnCode::InvalidParam;
        }
        result = nowTime() - oldtime;
        return ReturnCode::Success;
    }

    /// @brief      计算字符串时间到当前的时间差（返回码版本）
    /// @param[in]  oldtime 之前的时间字符串
    /// @param[out] result  差值（秒）
    /// @return     成功 Success；空串 InvalidParam；格式错误 ParseFail
    ReturnCode computeTime(const std::string& oldtime, time_t& result)
    {
        if (oldtime.empty())
        {
            return ReturnCode::InvalidParam;
        }
        time_t parsed = 0;
        if (!ParseTimeString(oldtime, parsed))
        {
            return ReturnCode::TimeParseFail;
        }
        result = nowTime() - parsed;
        return ReturnCode::Success;
    }

    /// @brief      计算两个字符串时间的时间差（返回码版本）
    /// @param[in]  from   起始时间字符串
    /// @param[in]  to     结束时间字符串
    /// @param[out] result to 与 from 的差值（秒）
    /// @return     成功 Success；空串 InvalidParam；格式错误 ParseFail
    ReturnCode computeTime(const std::string& from, const std::string& to, time_t& result)
    {
        if (from.empty() || to.empty())
        {
            return ReturnCode::InvalidParam;
        }
        time_t fromValue = 0;
        time_t toValue = 0;
        if (!ParseTimeString(from, fromValue) || !ParseTimeString(to, toValue))
        {
            return ReturnCode::TimeParseFail;
        }
        result = toValue - fromValue;
        return ReturnCode::Success;
    }

    /// @brief      计算字符串时间到当前的时间差
    /// @param[in]  oldtime 之前的时间字符串
    /// @return     差值（秒）；解析失败返回 -1
    time_t computeTime(const std::string& oldtime)
    {
        time_t result = 0;
        if (computeTime(oldtime, result) != ReturnCode::Success)
        {
            Utils::Out::Release::outMsg("传入时间错误");
            return static_cast<time_t>(-1);
        }
        return result;
    }

    /// @brief      计算两个字符串时间的时间差
    /// @param[in]  from 起始时间字符串
    /// @param[in]  to   结束时间字符串
    /// @return     to 与 from 的差值（秒）；解析失败返回 -1
    time_t computeTime(const std::string& from, const std::string& to)
    {
        time_t result = 0;
        if (computeTime(from, to, result) != ReturnCode::Success)
        {
            Utils::Out::Release::outMsg("传入时间错误");
            return static_cast<time_t>(-1);
        }
        return result;
    }
} // namespace Utils::Time
