/// @file        File/Input.cpp
/// @brief       文件读取
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <cerrno>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "Detail.h"
#include "File/Conn.h"
#include "File/Input.h"

namespace Utils::File::Input
{
    namespace
    {
        /// @brief 去掉行尾 \r（二进制读取不会翻译 CRLF）
        void StripCr(std::string& line)
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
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

            const ReturnCode existResult = Conn::exists(path);
            if (existResult != ReturnCode::Success)
            {
                return existResult;
            }

            in.open(path.c_str(), std::ios::binary);
            if (!in)
            {
                return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
            }
            return ReturnCode::Success;
        }
    } // namespace

    /// @brief      读取整个文件
    /// @param[in]  path    文件路径
    /// @param[out] content 文件内容
    /// @return     成功 Success；参数为空 InvalidParam；不存在 NotFound；其余按 ReturnCode 细分
    ReturnCode readFile(const std::string& path, std::string& content)
    {
        content.clear();

        std::ifstream in;
        const ReturnCode openResult = OpenRead(path, in);
        if (openResult != ReturnCode::Success)
        {
            return openResult;
        }

        content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        if (in.bad())
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }
        return ReturnCode::Success;
    }

    /// @brief      读取全部行（带返回码）
    /// @param[in]  path  文件路径
    /// @param[out] lines 行列表（调用前清空）
    /// @return     成功 Success；参数为空 InvalidParam；不存在 NotFound；其余按 ReturnCode 细分
    ReturnCode readAllLines(const std::string& path, FileString& lines)
    {
        lines.clear();

        std::ifstream in;
        const ReturnCode openResult = OpenRead(path, in);
        if (openResult != ReturnCode::Success)
        {
            return openResult;
        }

        std::string line;
        while (std::getline(in, line))
        {
            StripCr(line);
            lines.push_back(line);
        }

        if (in.bad())
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }
        return ReturnCode::Success;
    }

    /// @brief      读取全部行
    /// @param[in]  path 文件路径
    /// @return     行列表；文件打不开返回空列表
    FileString readAllLines(const std::string& path)
    {
        FileString lines;
        (void)readAllLines(path, lines); // 便捷版本忽略具体错误原因
        return lines;
    }

    /// @brief      读取单行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  lineIndex 行号，0 表示第一行
    /// @param[out] line      行内容
    /// @return     成功 Success；参数为空 InvalidParam；文件或行不存在 NotFound；其余按 ReturnCode 细分
    ReturnCode readLine(const std::string& path, std::size_t lineIndex, std::string& line)
    {
        line.clear();

        std::ifstream in;
        const ReturnCode openResult = OpenRead(path, in);
        if (openResult != ReturnCode::Success)
        {
            return openResult;
        }

        std::string current;
        std::size_t index = 0;
        while (std::getline(in, current))
        {
            StripCr(current);
            if (index == lineIndex)
            {
                line = current;
                return ReturnCode::Success;
            }
            ++index;
        }

        if (in.bad())
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }
        return ReturnCode::NotFound; // 行号超过文件末尾
    }

    /// @brief      从游标位置读取若干行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  startLine 起始行号，0 表示第一行
    /// @param[in]  count     读取行数；0 表示不读
    /// @param[out] lines     行列表（调用前清空）
    /// @return     成功 Success；参数为空 InvalidParam；文件不存在 NotFound；其余按 ReturnCode 细分
    ReturnCode readLines(const std::string& path, std::size_t startLine, std::size_t count, FileString& lines)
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
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }
        return ReturnCode::Success; // 起始行超过末尾：成功但结果为空
    }
} // namespace Utils::File::Input
