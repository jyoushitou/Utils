/// @file        File/Input/Line.cpp
/// @brief       按行读取：全部行 / 单行
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include <cstddef>
#include <fstream>
#include <string>
#include <utility>

#include "File/Input/Line.h"
#include "Internal.h"

namespace Utils::File::Input
{
    /// @brief      判断是否空行或注释行
    /// @param[in]  text 已去掉首尾空白的行文本
    /// @return     是空行或注释行返回 true
    bool isCommentLine(const std::string& text)
    {
        return text.empty() || text[0] == '#' || text[0] == ';' ||
               (text.size() >= 2 && text[0] == '/' && text[1] == '/');
    }

    /// @brief      读取全部行（带返回码）
    /// @param[in]  path  文件路径
    /// @param[out] lines 行列表（调用前清空）
    /// @return     成功 Success；参数为空 InvalidParam；不存在 NotFound；其余按 ReturnCode 细分
    ReturnCode readAllLines(const std::string& path, FileString& lines)
    {
        lines.clear();

        std::ifstream in;
        const ReturnCode openResult = Detail::OpenRead(path, in);
        if (openResult != ReturnCode::Success)
        {
            return openResult;
        }

        std::string line;
        while (std::getline(in, line))
        {
            Detail::StripCr(line);
            lines.push_back(line);
        }

        if (in.bad())
        {
            return Detail::MapLastError();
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

        FileString lines;
        const ReturnCode result = Detail::ReadRange(path, lineIndex, 1, lines);
        if (result != ReturnCode::Success)
        {
            return result;
        }
        if (lines.empty())
        {
            return ReturnCode::EndOfFile;
        }

        line = std::move(lines.front());
        return ReturnCode::Success;
    }
} // namespace Utils::File::Input
