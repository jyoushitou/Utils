/// @file        File/Out.cpp
/// @brief       文件与日志输出
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <cerrno>
#include <fstream>
#include <string>
#include <system_error>

#include "Detail.h"
#include "File/Out.h"

namespace Utils::File::Out
{
    /// @brief      追加写入文件
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容（已带换行时不会重复追加）
    /// @return     成功返回 Success；参数为空 InvalidParam；权限/空间/路径等失败按 ReturnCode 细分
    ReturnCode outFileAdd(const std::string& addr, const std::string& msg)
    {
        if (addr.empty())
        {
            return ReturnCode::InvalidParam;
        }

        std::ofstream out(addr.c_str(), std::ios::app);
        if (!out)
        {
            // errno 属于 C 运行库错误，必须使用 generic_category
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }

        out << msg;
        if (msg.empty() || msg.back() != '\n')
        {
            out.put('\n'); // 保证写入内容以且仅以一个换行结束
        }
        out.flush();
        if (!out)
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }
        return ReturnCode::Success;
    }

    /// @brief      覆写文件
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容（已带换行时不会重复追加）
    /// @return     成功返回 Success；参数为空 InvalidParam；权限/空间/路径等失败按 ReturnCode 细分
    ReturnCode outFileWirte(const std::string& addr, const std::string& msg)
    {
        if (addr.empty())
        {
            return ReturnCode::InvalidParam;
        }

        std::ofstream out(addr.c_str(), std::ios::trunc);
        if (!out)
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }

        out << msg;
        if (msg.empty() || msg.back() != '\n')
        {
            out.put('\n'); // 保证写入内容以且仅以一个换行结束
        }
        out.flush();
        if (!out)
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }
        return ReturnCode::Success;
    }

    /// @brief      写入日志
    /// @param[in]  msg 日志内容
    void outLog(const std::string msg)
    {
        Conn::Detail::appendLine(msg, false);
    }

    /// @brief      立即把日志缓冲区刷入文件
    void flushLog()
    {
        Conn::Detail::flush();
    }

    /// @brief      内部接口：把一整行追加到日志文件
    /// @param[in]  line       不含换行的完整日志行
    /// @param[in]  forceFlush 是否强制落盘
    void appendLogLine(const std::string& line, bool forceFlush)
    {
        Conn::Detail::appendLine(line, forceFlush);
    }

    /// @brief      崩溃前尽力落盘
    void flushOnCrash() noexcept
    {
        Conn::Detail::flushOnCrash();
    }
} // namespace Utils::File::Out
