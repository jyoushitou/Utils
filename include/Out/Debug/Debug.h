/// @file        Out/Debug/Debug.h
/// @brief       调试输出
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::Out::Debug
{
    /// @brief      输出调试信息（默认被日志级别过滤掉）
    /// @param[in]  msg 输出内容
    /// @return     已输出 Success；被当前日志级别过滤 Inactive
    /// @note       调试构建默认级别为 Debug（会输出）；正式发布默认 Info（被丢弃）
    Utils_API ReturnCode outDebug(const std::string msg);

    /// @brief      带源码位置的调试输出
    /// @details    日志里会追加 `文件名:行号`，方便定位；宏 UTILS_DEBUG_LOG 会自动带上这两个参数
    /// @param[in]  file 文件名（通常传 __FILE__）
    /// @param[in]  line 行号（通常传 __LINE__）
    /// @param[in]  msg  消息正文
    /// @return     已输出 Success；被当前日志级别过滤 Inactive
    Utils_API ReturnCode outDebugAt(const char* file, int line, const std::string msg);
} // namespace Utils::Out::Debug
