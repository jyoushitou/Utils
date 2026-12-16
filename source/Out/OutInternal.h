#pragma once

#include <string>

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
} // namespace Utils::Out::Conn::Detail
