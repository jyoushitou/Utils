/// @file        File/Input/Cursor.cpp
/// @brief       游标式读取
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include <cstddef>
#include <fstream>
#include <string>

#include "File/Input/Cursor.h"
#include "Internal.h"

namespace Utils::File::Input
{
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
        const ReturnCode openResult = Detail::OpenRead(path, in);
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
            Detail::StripCr(current);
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
            return Detail::MapLastError();
        }
        return ReturnCode::Success; // 起始行超过末尾：成功但结果为空
    }
} // namespace Utils::File::Input
