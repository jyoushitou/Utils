/// @file        Out/Color.cpp
/// @brief       控制台输出颜色实现
/// @author      jyoushitou
/// @date        2026-12-18
/// @copyright   Copyright (c) 2026

#include "Out/Color.h"

#include <atomic>
#include <cstdio>
#include <string_view>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

#include "OutInternal.h"

namespace Utils::Out::Color
{
    namespace
    {
        /// @brief 按日志级别取对应的原子颜色槽
        std::atomic<unsigned int>& ColorSlot(LogLevel level) noexcept
        {
            static std::atomic<unsigned int> debug{static_cast<unsigned int>(ConsoleColor::BrightBlack)};
            static std::atomic<unsigned int> info{static_cast<unsigned int>(ConsoleColor::Default)};
            static std::atomic<unsigned int> warn{static_cast<unsigned int>(ConsoleColor::Yellow)};
            static std::atomic<unsigned int> error{static_cast<unsigned int>(ConsoleColor::BrightRed)};
            switch (level)
            {
            case LogLevel::Debug:
                return debug;
            case LogLevel::Info:
                return info;
            case LogLevel::Warn:
                return warn;
            case LogLevel::Error:
                return error;
            }
            return info;
        }

        /// @brief 颜色开关
        std::atomic<bool>& EnabledRef() noexcept
        {
            static std::atomic<bool> enabled{true};
            return enabled;
        }

    } // namespace

    /// @brief      设置指定日志级别的控制台颜色
    /// @param[in]  level 日志级别
    /// @param[in]  color 控制台颜色
    void setLogLevelColor(LogLevel level, ConsoleColor color)
    {
        ColorSlot(level).store(static_cast<unsigned int>(color), std::memory_order_relaxed);
    }

    /// @brief      获取指定日志级别的控制台颜色
    /// @param[in]  level 日志级别
    /// @return     当前颜色
    ConsoleColor logLevelColor(LogLevel level)
    {
        return static_cast<ConsoleColor>(ColorSlot(level).load(std::memory_order_relaxed));
    }

    /// @brief      恢复默认日志级别颜色
    void resetLogLevelColors()
    {
        setLogLevelColor(LogLevel::Debug, ConsoleColor::BrightBlack);
        setLogLevelColor(LogLevel::Info, ConsoleColor::Default);
        setLogLevelColor(LogLevel::Warn, ConsoleColor::Yellow);
        setLogLevelColor(LogLevel::Error, ConsoleColor::BrightRed);
    }

    /// @brief      开关控制台颜色
    /// @param[in]  enabled true 启用颜色，false 关闭颜色
    void setEnabled(bool enabled)
    {
        EnabledRef().store(enabled, std::memory_order_relaxed);
    }

    /// @brief      控制台颜色是否启用
    /// @return     启用返回 true
    bool enabled()
    {
        return EnabledRef().load(std::memory_order_relaxed);
    }
} // namespace Utils::Out::Color

namespace Utils::Out::Conn::Detail
{
    /// @brief 是否连接到终端
    bool IsTerminal(bool toStderr) noexcept
    {
#ifdef _WIN32
        return _isatty(_fileno(toStderr ? stderr : stdout)) != 0;
#else
        return isatty(toStderr ? STDERR_FILENO : STDOUT_FILENO) != 0;
#endif
    }

    /// @brief 当前输出流是否可以使用颜色
    /// @details 仅在启用颜色且连接终端时返回 true；Windows 下同时开启 VT 处理
    bool consoleColorAvailable(bool toStderr) noexcept
    {
        if (!Utils::Out::Color::enabled())
        {
            return false;
        }
        if (!IsTerminal(toStderr))
        {
            return false;
        }
#ifdef _WIN32
        HANDLE handle = GetStdHandle(toStderr ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (handle == INVALID_HANDLE_VALUE || !GetConsoleMode(handle, &mode))
        {
            return false;
        }
        if ((mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) == 0)
        {
            if (!SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
            {
                return false;
            }
        }
#endif
        return true;
    }

    /// @brief 获取颜色对应的 ANSI 转义序列
    /// @param[in] color 控制台颜色
    /// @return ANSI 转义序列
    const char* consoleColorCode(Utils::Out::Color::ConsoleColor color) noexcept
    {
        using Utils::Out::Color::ConsoleColor;
        switch (color)
        {
        case ConsoleColor::Black:
            return "\x1b[30m";
        case ConsoleColor::Red:
            return "\x1b[31m";
        case ConsoleColor::Green:
            return "\x1b[32m";
        case ConsoleColor::Yellow:
            return "\x1b[33m";
        case ConsoleColor::Blue:
            return "\x1b[34m";
        case ConsoleColor::Magenta:
            return "\x1b[35m";
        case ConsoleColor::Cyan:
            return "\x1b[36m";
        case ConsoleColor::White:
            return "\x1b[37m";
        case ConsoleColor::BrightBlack:
            return "\x1b[90m";
        case ConsoleColor::BrightRed:
            return "\x1b[91m";
        case ConsoleColor::BrightGreen:
            return "\x1b[92m";
        case ConsoleColor::BrightYellow:
            return "\x1b[93m";
        case ConsoleColor::BrightBlue:
            return "\x1b[94m";
        case ConsoleColor::BrightMagenta:
            return "\x1b[95m";
        case ConsoleColor::BrightCyan:
            return "\x1b[96m";
        case ConsoleColor::BrightWhite:
            return "\x1b[97m";
        case ConsoleColor::Default:
        default:
            return "\x1b[0m";
        }
    }
} // namespace Utils::Out::Conn::Detail

namespace Utils::Out::Color
{
    /// @brief      直接向控制台输出带颜色的文本
    /// @param[in]  text     待输出文本
    /// @param[in]  color    颜色
    /// @param[in]  toStderr true 写 stderr，false 写 stdout
    void writeColored(std::string_view text, ConsoleColor color, bool toStderr) noexcept
    {
        std::FILE* stream = toStderr ? stderr : stdout;
        const bool useColor = color != ConsoleColor::Default &&
                              Utils::Out::Conn::Detail::consoleColorAvailable(toStderr);
        if (useColor)
        {
            std::fputs(Utils::Out::Conn::Detail::consoleColorCode(color), stream);
        }
        std::fwrite(text.data(), 1, text.size(), stream);
        if (useColor)
        {
            std::fputs(Utils::Out::Conn::Detail::consoleColorCode(ConsoleColor::Default), stream);
        }
        std::fflush(stream);
    }
} // namespace Utils::Out::Color
