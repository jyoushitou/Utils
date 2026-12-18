/// @file        File/Conn.cpp
/// @brief       文件连接：日志配置与日志文件状态
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <limits>
#include <string>

#include "Detail.h"
#include "File/Conn.h"
#include "File/Dir.h"
#include "ReturnCode.h"

namespace Utils::File::Conn
{
    // =========================================================================
    // 配置：缓冲区大小 / 日志目录
    // =========================================================================
    /// @brief      设置日志写缓冲区大小
    /// @param[in]  logBufferLen 写缓冲区大小，单位 KB，默认 64
    /// @return     成功 Success；传入 0 或换算后溢出返回 InvalidParam
    Utils::ReturnCode setLogsBufferLength(std::size_t logBufferLen)
    {
        if (logBufferLen == 0)
        {
            return Utils::ReturnCode::InvalidParam;
        }

        // KB → 字节，并防止乘法溢出
        constexpr std::size_t kBytesPerKb = 1024;
        if (logBufferLen > ((std::numeric_limits<std::size_t>::max)() / kBytesPerKb))
        {
            return Utils::ReturnCode::InvalidParam;
        }

        Detail::setLogBufferBytes(logBufferLen * kBytesPerKb);
        return Utils::ReturnCode::Success;
    }

    /// @brief      设置日志按行数触发落盘的阈值
    /// @param[in]  lines 行数；0 表示关闭按行数触发
    /// @return     成功 Success
    Utils::ReturnCode setLogsFlushEveryLines(std::size_t lines)
    {
        Detail::setLogFlushEveryLines(lines);
        return Utils::ReturnCode::Success;
    }

    /// @brief      设置自定义的日志文件目录
    /// @param[in]  dir 日志目录路径
    /// @return     成功 Success；路径为空/非法 InvalidParam；权限不足 PermissionDenied；
    ///             同名文件冲突 AlreadyExists；路径过长 PathTooLong；只读文件系统 ReadOnlyFileSystem；
    ///             空间不足 NoSpaceLeft；打开文件数超限 TooManyOpenFiles；其他失败 IoError
    Utils::ReturnCode setLogsDir(const std::string dir)
    {
        // 提前确认目录可用（不存在则创建），避免把错误推迟到写日志时
        const Utils::ReturnCode dirResult = Utils::File::Dir::ensureDir(dir);
        if (dirResult != Utils::ReturnCode::Success)
        {
            return dirResult;
        }

        Detail::setLogsDir(dir);
        return Utils::ReturnCode::Success;
    }

    // =========================================================================
    // 日志文件状态：当前路径 / 关闭
    // =========================================================================
    /// @brief      获取当前日志文件路径
    std::string currentLogFile()
    {
        return Detail::currentLogFile();
    }

    /// @brief      关闭日志文件
    void closeLog()
    {
        Detail::closeLog();
    }
} // namespace Utils::File::Conn
