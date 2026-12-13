/// @file        File/Input.h
/// @brief       文件读取
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Input
{
    /// @brief 文件行集合：一行一个元素
    using FileString = std::vector<std::string>;

    /// @brief      读取整个文件
    /// @param[in]  path    文件路径
    /// @param[out] content 文件内容（二进制原样，不翻译换行）
    /// @return     成功返回 ReturnCode::Success；参数为空返回 InvalidParam；
    ///             文件不存在返回 NotFound；其余文件系统错误按 ReturnCode 细分
    Utils_API ReturnCode readFile(const std::string& path, std::string& content);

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

    /// @brief      读取单行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  lineIndex 行号，0 表示第一行
    /// @param[out] line      行内容（去掉行尾 \r）
    /// @return     成功 Success；参数为空 InvalidParam；文件/行不存在 NotFound；其余按 ReturnCode 细分
    Utils_API ReturnCode readLine(const std::string& path, std::size_t lineIndex, std::string& line);

    /// @brief      从游标位置读取若干行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  startLine 起始行号，0 表示第一行
    /// @param[in]  count     读取行数；0 表示不读
    /// @param[out] lines     行列表（调用前会清空）
    /// @return     成功 Success；参数为空 InvalidParam；文件不存在 NotFound；
    ///             起始行超过文件末尾时返回 Success 且 lines 为空；其余按 ReturnCode 细分
    Utils_API ReturnCode readLines(const std::string& path, std::size_t startLine, std::size_t count, FileString& lines);
} // namespace Utils::File::Input
