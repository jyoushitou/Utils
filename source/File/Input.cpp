/// @file        File/Input.cpp
/// @brief       文件读取
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <cerrno>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <vector>

#include "Detail.h"
#include "File/Conn.h"
#include "File/Input.h"

namespace Utils::File::Input
{
    /// @brief      读取整个文件
    /// @param[in]  path    文件路径
    /// @param[out] content 文件内容
    /// @return     成功 Success；参数为空 InvalidParam；不存在 NotFound；其余按 ReturnCode 细分
    ReturnCode readFile(const std::string& path, std::string& content)
    {
        if (path.empty())
        {
            return ReturnCode::InvalidParam;
        }

        // 先判断路径是否存在，再打开：不存在返回 NotFound，存在但打不开才是 IO 错误
        const ReturnCode existResult = Conn::exists(path);
        if (existResult != ReturnCode::Success)
        {
            return existResult;
        }

        std::ifstream in(path.c_str(), std::ios::binary);
        if (!in)
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }

        content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        if (in.bad())
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }
        return ReturnCode::Success;
    }

    /// @brief      按行读取文件
    /// @param[in]  path 文件路径
    /// @return     行列表（去掉行尾 \r）；文件打不开返回空列表
    std::vector<std::string> readLines(const std::string& path)
    {
        std::vector<std::string> lines;
        std::ifstream in(path.c_str(), std::ios::binary);
        if (!in)
        {
            return lines;
        }

        std::string line;
        while (std::getline(in, line))
        {
            // 二进制读取不翻译 CRLF，统一去掉行尾 \r
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            lines.push_back(line);
        }
        return lines;
    }
} // namespace Utils::File::Input
