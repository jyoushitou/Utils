/// @file        File/Input/Line.h
/// @brief       按行读取：全部行 / 单行
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#pragma once

#include <cstddef>
#include <string>

#include "File.h"
#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Input
{
    /// @brief      读取全部行
    /// @param[in]  path 文件路径
    /// @return     行列表（去掉行尾 \r，兼容 CRLF）；文件打不开返回空列表
    /// @note       需要区分失败原因时用下面的带返回码重载
    Utils_API FileString readAllLines(const std::string& path);

    /// @brief      读取全部行（带返回码）
    /// @param[in]  path  文件路径
    /// @param[out] lines 行列表（调用前会清空；失败时可能为空）
    /// @return     成功 Success；参数为空 InvalidParam；不存在 NotFound；其余按 ReturnCode 细分
    Utils_API ReturnCode readAllLines(const std::string& path, FileString& lines);

    /// @brief      判断是否空行或注释行
    /// @details    空行、`#` 开头、`;` 开头、`//` 开头、`/*` 开头都视为注释行
    /// @param[in]  text 已去掉首尾空白的行文本
    /// @return     是空行或注释行返回 true
    Utils_API bool isCommentLine(const std::string& text);

    /// @brief      读取单行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  lineIndex 行号，0 表示第一行
    /// @param[out] line      行内容（去掉行尾 \r）
    /// @return     成功 Success；参数为空 InvalidParam；文件不存在 NotFound；
    ///             行号超过文件末尾 EndOfFile；其余按 ReturnCode 细分
    Utils_API ReturnCode readLine(const std::string& path, std::size_t lineIndex, std::string& line);
} // namespace Utils::File::Input
