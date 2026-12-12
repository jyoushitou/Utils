/// @file        File/Input.cpp
/// @brief       文件读取
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "File/Input.h"

namespace Utils::File::Input
{
    /// @brief      读取整个文件
    /// @param[in]  path    文件路径
    /// @param[out] content 文件内容
    /// @return     打开并读取成功返回 true
    bool readFile(const std::string& path, std::string& content)
    {
        std::ifstream in(path.c_str(), std::ios::binary);
        if (!in)
        {
            return false;
        }

        content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        return true;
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

    /// @brief      判断文件/目录是否存在
    /// @param[in]  path 路径
    /// @return     存在返回 true
    bool exists(const std::string& path)
    {
        std::error_code ec;
        return std::filesystem::exists(path, ec);
    }
} // namespace Utils::File::Input
