/// @file        Out/Debug/Warn.h
/// @brief       Debug 级警告输出
/// @author      jyoushitou
/// @date        2026-12-21
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::Out::Debug
{
    /// @brief      输出 Debug 级警告
    /// @details    只在当前日志级别允许 Debug 时输出；输出内容按 WARN 级别记录（黄色）
    /// @param[in]  msg 警告内容
    /// @return     已输出 Success；当前日志级别高于 Debug 时返回 Inactive
    /// @note       适合只在调试阶段关注的警告；正式发布默认级别 Info 时不会输出
    Utils_API ReturnCode outWarn(const std::string msg);

    /// @brief      带源码位置的 Debug 级警告
    /// @param[in]  file 文件名（通常传 __FILE__）
    /// @param[in]  line 行号（通常传 __LINE__）
    /// @param[in]  msg  消息正文
    /// @return     已输出 Success；当前日志级别高于 Debug 时返回 Inactive
    Utils_API ReturnCode outWarnAt(const char* file, int line, const std::string msg);
} // namespace Utils::Out::Debug
