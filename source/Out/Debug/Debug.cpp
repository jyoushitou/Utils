/// @file        Out/Debug/Debug.cpp
/// @brief       调试输出
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <filesystem>
#include <string>

#include "Out/Debug/Debug.h"
#include "../OutInternal.h"

namespace Utils::Out::Debug
{
    /// @brief      输出调试信息
    /// @param[in]  msg 输出内容
    /// @return     已输出 Success；被当前日志级别过滤 Inactive
    ReturnCode outDebug(const std::string msg)
    {
        return Conn::Detail::emit(LogLevel::Debug, msg);
    }

    /// @brief      带源码位置的调试输出
    /// @param[in]  file 文件名
    /// @param[in]  line 行号
    /// @param[in]  msg  消息正文
    /// @return     已输出 Success；被当前日志级别过滤 Inactive
    ReturnCode outDebugAt(const char* file, int line, const std::string msg)
    {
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
        return Conn::Detail::emit(LogLevel::Debug, where + ":" + std::to_string(line) + " " + msg);
    }
} // namespace Utils::Out::Debug
