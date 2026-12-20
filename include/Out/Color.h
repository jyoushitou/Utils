/// @file        Out/Color.h
/// @brief       控制台输出颜色
/// @author      jyoushitou
/// @date        2026-12-18
/// @copyright   Copyright (c) 2026

#pragma once

#include <string_view>

#include "Out/Log/LogLevel.h"
#include "UtilsExport.h"

namespace Utils::Out::Color
{
    /// @brief 控制台颜色
    enum class ConsoleColor : unsigned int
    {
        Default = 0,      ///< 终端默认颜色
        Black = 1,        ///< 黑色
        Red = 2,          ///< 红色
        Green = 3,        ///< 绿色
        Yellow = 4,       ///< 黄色
        Blue = 5,         ///< 蓝色
        Magenta = 6,      ///< 品红
        Cyan = 7,         ///< 青色
        White = 8,        ///< 白色
        BrightBlack = 9,  ///< 亮黑（灰）
        BrightRed = 10,   ///< 亮红
        BrightGreen = 11, ///< 亮绿
        BrightYellow = 12,///< 亮黄
        BrightBlue = 13,  ///< 亮蓝
        BrightMagenta = 14,///< 亮品红
        BrightCyan = 15,  ///< 亮青
        BrightWhite = 16, ///< 亮白
    };

    /// @brief      设置指定日志级别的控制台颜色
    /// @param[in]  level 日志级别
    /// @param[in]  color 控制台颜色
    Utils_API void setLogLevelColor(LogLevel level, ConsoleColor color);

    /// @brief      获取指定日志级别的控制台颜色
    /// @param[in]  level 日志级别
    /// @return     当前颜色
    Utils_API ConsoleColor logLevelColor(LogLevel level);

    /// @brief      恢复默认日志级别颜色
    /// @details    Debug=默认、Info=默认、Warn=黄、Error=红
    Utils_API void resetLogLevelColors();

    /// @brief      开关控制台颜色
    /// @param[in]  enabled true 启用颜色，false 关闭颜色
    Utils_API void setEnabled(bool enabled);

    /// @brief      控制台颜色是否启用
    /// @return     启用返回 true
    Utils_API bool enabled();

    /// @brief      直接向控制台输出带颜色的文本
    /// @details    不经过日志队列，也不写日志文件；仅在终端且颜色启用时加颜色码，
    ///             重定向到文件/管道时输出原文
    /// @param[in]  text     待输出文本
    /// @param[in]  color    颜色
    /// @param[in]  toStderr true 写 stderr，false 写 stdout
    Utils_API void writeColored(std::string_view text, ConsoleColor color, bool toStderr = false) noexcept;
} // namespace Utils::Out::Color
