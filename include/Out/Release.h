/// @file        Out/Release.h
/// @brief       普通输出
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::Out::Release
{
    /// @brief      输出信息（INFO 级别）
    /// @param[in]  msg 输出内容
    /// @return     已输出 Success；被当前日志级别过滤 Inactive
    Utils_API ReturnCode outMsg(const std::string msg);

    /// @brief      输出错误信息（ERROR 级别：强制落盘，并走 stderr）
    /// @param[in]  msg 输出内容
    /// @return     已输出 Success；被当前日志级别过滤 Inactive
    Utils_API ReturnCode outErr(const std::string msg);

    /// @brief      输出警告信息（WARN 级别）
    /// @param[in]  msg 输出内容
    /// @return     已输出 Success；被当前日志级别过滤 Inactive
    Utils_API ReturnCode outWarn(const std::string msg);

    /// @brief      网络输出（INFO 级别）
    /// @param[in]  msg_id 消息全局唯一ID
    /// @param[in]  msg    消息内容
    /// @return     已输出 Success；被当前日志级别过滤 Inactive
    Utils_API ReturnCode outNetMsg(unsigned long long msg_id, std::string msg);
} // namespace Utils::Out::Release
