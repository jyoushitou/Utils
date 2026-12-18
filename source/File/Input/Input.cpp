/// @file        File/Input/Input.cpp
/// @brief       整体读取：整个文件
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include <fstream>
#include <iterator>
#include <string>

#include "File/Input/Input.h"
#include "Internal.h"

namespace Utils::File::Input
{
    /// @brief      读取整个文件
    /// @details    以二进制方式整体读取，不翻译换行；调用前清空 content
    /// @param[in]  path    文件路径
    /// @param[out] content 文件内容
    /// @return     成功 Success；参数为空 InvalidParam；不存在 NotFound；其余按 ReturnCode 细分
    ReturnCode readFile(const std::string& path, std::string& content)
    {
        content.clear();

        std::ifstream in;
        const ReturnCode openResult = Detail::OpenRead(path, in);
        if (openResult != ReturnCode::Success)
        {
            return openResult;
        }

        //从in中直接获取原始字节
        content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        
        if (in.bad())
        {
            return Detail::MapLastError();
        }
        return ReturnCode::Success;
    }
} // namespace Utils::File::Input
