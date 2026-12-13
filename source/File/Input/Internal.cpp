/// @file        File/Input/Internal.cpp
/// @brief       文件读取内部工具
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include <cerrno>
#include <system_error>

#include "../Detail.h"
#include "File/Conn.h"
#include "Internal.h"

namespace Utils::File::Input::Detail
{
    /// @brief 去掉行尾 \r
    /// @param[in,out] line 待处理的行
    void StripCr(std::string& line)
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
    }

    /// @brief 把当前 errno 映射为 ReturnCode
    ReturnCode MapLastError()
    {
        return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
    }

    /// @brief 校验路径并打开读取流
    /// @param[in]  path 文件路径
    /// @param[out] in   已打开的输入流
    /// @return     成功 Success；参数为空 InvalidParam；不存在 NotFound；打开失败按 ReturnCode 细分
    ReturnCode OpenRead(const std::string& path, std::ifstream& in)
    {
        if (path.empty())
        {
            return ReturnCode::InvalidParam;
        }

        const ReturnCode existResult = Utils::File::Conn::exists(path);
        if (existResult != ReturnCode::Success)
        {
            return existResult;
        }

        in.open(path.c_str(), std::ios::binary);
        if (!in)
        {
            return MapLastError();
        }
        return ReturnCode::Success;
    }

    /// @brief 从 startLine（0 基）开始读 count 行
    /// @param[in]  path      文件路径
    /// @param[in]  startLine 起始行号，0 表示第一行
    /// @param[in]  count     读取行数；0 表示不读
    /// @param[out] lines     行列表（调用前清空）
    /// @return     成功 Success；起始行超过末尾 EndOfFile；其余按 ReturnCode 细分
    ReturnCode ReadRange(const std::string& path, std::size_t startLine, std::size_t count,
                         std::vector<std::string>& lines)
    {
        lines.clear();

        std::ifstream in;
        const ReturnCode openResult = OpenRead(path, in);
        if (openResult != ReturnCode::Success)
        {
            return openResult;
        }

        if (count == 0)
        {
            return ReturnCode::Success;
        }

        std::string current;
        std::size_t index = 0;
        while (std::getline(in, current))
        {
            StripCr(current);
            if (index >= startLine)
            {
                lines.push_back(current);
                if (lines.size() == count)
                {
                    return ReturnCode::Success;
                }
            }
            ++index;
        }

        if (in.bad())
        {
            return MapLastError();
        }
        if (lines.empty() && startLine >= index)
        {
            return ReturnCode::EndOfFile; // 起始行已经超过文件末尾
        }
        return ReturnCode::Success;
    }
} // namespace Utils::File::Input::Detail
