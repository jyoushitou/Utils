#pragma once

#include <string>

#include "Out/Color.h"
#include "Out/Log/LogLevel.h"
#include "ReturnCode.h"

// 输出模块内部接口：只允许 source/Out/ 下的实现包含，不安装、不对外导出
namespace Utils::Out::Conn::Detail
{
    /// @brief 统一输出入口：级别过滤 → 组装 → 控制台 + 日志文件
    /// @return 已输出 Success；被日志级别过滤 Inactive
    ReturnCode emit(LogLevel level, const std::string& msg);

    /// @brief 级别名称（不补空格）
    const char* levelName(LogLevel level) noexcept;

    /// @brief 本库是否以调试模式构建
    bool isDebugBuild() noexcept;

    /// @brief 入队一行输出
    /// @param[in] line       完整行文本
    /// @param[in] level      日志级别
    /// @param[in] toConsole  是否同时写控制台
    /// @param[in] forceFlush 是否强制刷新日志文件
    /// @param[in] wait       是否等待该行处理完成
    /// @return 入队成功 Success；队列已停止 Busy
    ReturnCode enqueueOutput(std::string line, LogLevel level, bool toConsole, bool forceFlush, bool wait);

    /// @brief 等待当前队列中的任务全部处理完成
    void flushOutputQueue();

    /// @brief 日志队列是否开启
    bool queueEnabled() noexcept;

    /// @brief 当前输出流是否可以使用颜色
    bool consoleColorAvailable(bool toStderr) noexcept;

    /// @brief 获取颜色对应的 ANSI 转义序列
    const char* consoleColorCode(Utils::Out::Color::ConsoleColor color) noexcept;
} // namespace Utils::Out::Conn::Detail
