/// @file        Out/Log/Field.cpp
/// @brief       日志输出字段开关实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Out/Log/Field.h"

#include <atomic>

namespace Utils::Out::Conn
{
    namespace
    {
        /// @brief 日志字段开关掩码
        std::atomic<unsigned int>& LogFieldsRef()
        {
            static std::atomic<unsigned int> fields{static_cast<unsigned int>(LogField::All)};
            return fields;
        }
    } // namespace

    void setLogFields(LogField fields)
    {
        LogFieldsRef().store(static_cast<unsigned int>(fields), std::memory_order_relaxed);
    }

    LogField logFields()
    {
        return static_cast<LogField>(LogFieldsRef().load(std::memory_order_relaxed));
    }

    void setLogFieldEnabled(LogField field, bool enabled)
    {
        const unsigned int mask = static_cast<unsigned int>(field);
        if (enabled)
        {
            LogFieldsRef().fetch_or(mask, std::memory_order_relaxed);
        }
        else
        {
            LogFieldsRef().fetch_and(~mask, std::memory_order_relaxed);
        }
    }

    bool logFieldEnabled(LogField field)
    {
        const unsigned int fields = LogFieldsRef().load(std::memory_order_relaxed);
        const unsigned int mask = static_cast<unsigned int>(field);
        return mask != 0 && (fields & mask) == mask;
    }
} // namespace Utils::Out::Conn
