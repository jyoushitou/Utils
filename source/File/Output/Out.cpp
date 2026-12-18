/// @file        File/Output/Out.cpp
/// @brief       文件输出
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <cerrno>
#include <fstream>
#include <string>
#include <system_error>

#include "../Detail.h"
#include "File/Output/Out.h"

namespace Utils::File::Out
{
    /// @brief      追加写入文件
    /// @details    以追加方式写入；msg 末尾没有换行时自动补一个 '\n'
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容（已带换行时不会重复追加）
    /// @return     成功 Success；参数为空 InvalidParam；其余按 ReturnCode 细分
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
    /// @details    以覆盖方式写入；msg 末尾没有换行时自动补一个 '\n'
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容（已带换行时不会重复追加）
    /// @return     成功 Success；参数为空 InvalidParam；其余按 ReturnCode 细分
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

} // namespace Utils::File::Out
