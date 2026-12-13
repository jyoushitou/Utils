#pragma once

#include <fstream>
#include <string>

#include "ReturnCode.h"

// 文件读取内部工具：只允许 source/File/Input/ 下的实现包含，不安装
namespace Utils::File::Input::Detail
{
    /// @brief 去掉行尾 \r（二进制读取不会翻译 CRLF）
    void StripCr(std::string& line);

    /// @brief 校验路径并打开读取流
    ReturnCode OpenRead(const std::string& path, std::ifstream& in);

    /// @brief 把当前 errno 映射为 ReturnCode
    ReturnCode MapLastError();
} // namespace Utils::File::Input::Detail
