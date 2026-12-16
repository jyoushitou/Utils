/// @file        Out/Log/Field.h
/// @brief       日志输出字段开关
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include "UtilsExport.h"

namespace Utils::Out::Conn
{
    /// @brief      日志输出字段开关
    /// @details    按位组合，供上层项目选择日志行里需要打印的内容
    enum class LogField : unsigned int
    {
        None = 0,                                          ///< 不打印任何字段
        Time = 1u << 0,                                    ///< 时间（毫秒）
        Service = 1u << 1,                                 ///< 实例名/服务名
        Level = 1u << 2,                                   ///< 日志级别
        Thread = 1u << 3,                                  ///< 线程号
        Message = 1u << 4,                                 ///< 消息体
        All = (1u << 0) | (1u << 1) | (1u << 2) | (1u << 3) | (1u << 4), ///< 全部字段
    };

    /// @brief      字段开关按位或
    /// @details    把两个字段组合取并集，例如 Time | Message
    /// @param[in]  left  左侧字段组合
    /// @param[in]  right 右侧字段组合
    /// @return     合并后的字段组合
    inline constexpr LogField operator|(LogField left, LogField right) noexcept
    {
        return static_cast<LogField>(static_cast<unsigned int>(left) | static_cast<unsigned int>(right));
    }

    /// @brief      字段开关按位与
    /// @details    取两个字段组合的交集，可用于判断/提取共同字段
    /// @param[in]  left  左侧字段组合
    /// @param[in]  right 右侧字段组合
    /// @return     交集字段组合
    inline constexpr LogField operator&(LogField left, LogField right) noexcept
    {
        return static_cast<LogField>(static_cast<unsigned int>(left) & static_cast<unsigned int>(right));
    }

    /// @brief      字段开关按位取反
    /// @details    翻转全部字段位；未定义的位也会被置 1，通常配合 & 使用
    /// @param[in]  value 字段组合
    /// @return     取反后的字段组合
    inline constexpr LogField operator~(LogField value) noexcept
    {
        return static_cast<LogField>(~static_cast<unsigned int>(value));
    }

    /// @brief      字段开关按位或并赋值
    /// @details    等价于 left = left | right
    /// @param[in,out] left  被修改的字段组合
    /// @param[in]     right 要加入的字段组合
    /// @return        修改后的 left 引用
    inline LogField& operator|=(LogField& left, LogField right) noexcept
    {
        left = left | right;
        return left;
    }

    /// @brief      设置要打印的日志字段
    /// @details    整体覆盖，默认 All；传入 LogField::None 将只输出空行
    /// @param[in]  fields 字段组合
    Utils_API void setLogFields(LogField fields);

    /// @brief      获取当前日志字段开关
    /// @return     当前字段组合
    Utils_API LogField logFields();

    /// @brief      开关指定日志字段
    /// @details    可按位传入多个字段；只影响传入的位
    /// @param[in]  field   字段组合
    /// @param[in]  enabled true 打开，false 关闭
    Utils_API void setLogFieldEnabled(LogField field, bool enabled);

    /// @brief      查询日志字段是否开启
    /// @param[in]  field 字段组合；组合时要求所有位都开启
    /// @return     全部开启返回 true，否则返回 false
    Utils_API bool logFieldEnabled(LogField field);
} // namespace Utils::Out::Conn
