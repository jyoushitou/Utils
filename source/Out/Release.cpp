/// @file        Out/Release.cpp
/// @brief       普通输出
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <string>

#include "OutInternal.h"
#include "Out/Release.h"

namespace Utils::Out::Release
{
    /// @brief      输出信息
    /// @param[in]  msg 输出内容
    void outMsg(const std::string msg)
    {
        Conn::Detail::emit(LogLevel::Info, msg);
    }

    /// @brief      输出错误信息
    /// @param[in]  msg 输出内容
    void outErr(const std::string msg)
    {
        Conn::Detail::emit(LogLevel::Error, msg);
    }

    /// @brief      输出警告信息
    /// @param[in]  msg 输出内容
    void outWarn(const std::string msg)
    {
        Conn::Detail::emit(LogLevel::Warn, msg);
    }

    /// @brief      网络输出
    /// @param[in]  msg_id 消息全局唯一ID
    /// @param[in]  msg    消息内容
    void outNetMsg(unsigned long long msg_id, std::string msg)
    {
        Conn::Detail::emit(LogLevel::Info, "[信息ID:" + std::to_string(msg_id) + "]" + msg);
    }
} // namespace Utils::Out::Release
