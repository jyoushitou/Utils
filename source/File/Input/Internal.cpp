/// @file        File/Input/Internal.cpp
/// @brief       文件读取内部工具
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include <cerrno>
#include <system_error>
#include <utility>

#include "../Detail.h"
#include "File/Conn.h"
#include "File/Query.h"
#include "Internal.h"

namespace Utils::File::Input::Detail
{
    namespace
    {
        /// @brief 从 startLine（0 基）开始读 count 行并交给回调
        /// @param[in]  path      文件路径
        /// @param[in]  startLine 起始行号，0 表示第一行
        /// @param[in]  count     读取行数；0 表示不读
        /// @param[in]  consume   每读到一行调用一次，接收该行内容
        /// @return     成功 Success；起始行超过末尾 EndOfFile；其余按 ReturnCode 细分
        template <typename Consumer>
        ReturnCode ReadRangeCore(const std::string& path, std::size_t startLine, std::size_t count,
                                 Consumer&& consume)
        {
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
            std::size_t emitted = 0;
            while (std::getline(in, current))
            {
                StripCr(current);
                if (index >= startLine)
                {
                    consume(std::move(current));
                    ++emitted;
                    if (emitted == count)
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
            if (emitted == 0 && startLine >= index)
            {
                return ReturnCode::EndOfFile; // 起始行已经超过文件末尾
            }
            return ReturnCode::Success;
        }
    } // namespace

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

        const ReturnCode existResult = Utils::File::Query::exists(path);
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
        return ReadRangeCore(path, startLine, count,
                             [&lines](std::string&& line) { lines.push_back(std::move(line)); });
    }

    /// @brief 读取指定单行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  lineIndex 行号，0 表示第一行
    /// @param[out] line      行内容
    /// @return     成功 Success；起始行超过末尾 EndOfFile；其余按 ReturnCode 细分
    ReturnCode ReadLineAt(const std::string& path, std::size_t lineIndex, std::string& line)
    {
        line.clear();
        return ReadRangeCore(path, lineIndex, 1,
                             [&line](std::string&& value) { line = std::move(value); });
    }
} // namespace Utils::File::Input::Detail
