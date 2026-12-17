#pragma once

#include <cstddef>
#include <fstream>
#include <string>
#include <vector>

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

    /// @brief 从 startLine（0 基）开始读 count 行
    /// @param[in]  path      文件路径
    /// @param[in]  startLine 起始行号，0 表示第一行
    /// @param[in]  count     读取行数；0 表示不读
    /// @param[out] lines     行列表（调用前清空）
    /// @return     成功 Success；起始行超过末尾 EndOfFile；其余按 ReturnCode 细分
    ReturnCode ReadRange(const std::string& path, std::size_t startLine, std::size_t count,
                         std::vector<std::string>& lines);

    /// @brief 读取指定单行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  lineIndex 行号，0 表示第一行
    /// @param[out] line      行内容（调用前清空；去掉行尾 \r）
    /// @return     成功 Success；起始行超过末尾 EndOfFile；其余按 ReturnCode 细分
    ReturnCode ReadLineAt(const std::string& path, std::size_t lineIndex, std::string& line);
} // namespace Utils::File::Input::Detail
