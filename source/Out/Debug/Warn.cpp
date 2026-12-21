/// @file        Out/Debug/Warn.cpp
/// @brief       Debug 级警告输出实现
/// @author      jyoushitou
/// @date        2026-12-21
/// @copyright   Copyright (c) 2026

#include "Out/Debug/Warn.h"

#include <filesystem>
#include <string>

#include "Out/Conn.h"
#include "Out/Log/LogLevel.h"
#include "../OutInternal.h"

namespace Utils::Out::Debug
{
    /// @brief      输出 Debug 级警告
    /// @param[in]  msg 警告内容
    /// @return     已输出 Success；当前日志级别高于 Debug 时返回 Inactive
    ReturnCode outWarn(const std::string msg)
    {
        if (static_cast<int>(Utils::Out::Conn::logLevel()) > static_cast<int>(LogLevel::Debug))
        {
            return ReturnCode::Inactive;
        }
        return Conn::Detail::emit(LogLevel::Warn, msg);
    }

    /// @brief      带源码位置的 Debug 级警告
    /// @param[in]  file 文件名
    /// @param[in]  line 行号
    /// @param[in]  msg  消息正文
    /// @return     已输出 Success；当前日志级别高于 Debug 时返回 Inactive
    ReturnCode outWarnAt(const char* file, int line, const std::string msg)
    {
        if (static_cast<int>(Utils::Out::Conn::logLevel()) > static_cast<int>(LogLevel::Debug))
        {
            return ReturnCode::Inactive;
        }
        std::string where = "?";
        if (file != nullptr && *file != '\0')
        {
            const std::filesystem::path path(file);
            where = path.filename().string();
            if (where.empty())
            {
                where = file;
            }
        }
        return Conn::Detail::emit(LogLevel::Warn, where + ":" + std::to_string(line) + " " + msg);
    }
} // namespace Utils::Out::Debug
