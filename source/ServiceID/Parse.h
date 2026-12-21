/// @file        Parse.h
/// @brief       服务配置解析：注释剥离、内容解析、行解析（内部使用，不安装）
/// @author      jyoushitou
/// @date        2026-12-21
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "Apply.h"

namespace Utils::ServiceID
{
    /// @brief 去掉配置行中的注释（`//`、`/* */`、整行 `#`/`;`）
    /// @param[in]     line  原始行文本
    /// @param[in,out] state 解析状态（维护跨行块注释状态）
    /// @return 去掉注释与首尾空白后的有效内容
    std::string StripConfigComments(const std::string& line, ServiceParseState& state);

    /// @brief 去掉 `//` 行注释（不处理字符串内的 `//`）
    /// @param[in] line 原始行文本
    /// @return 去掉行注释后的内容
    std::string StripLineComment(const std::string& line);

    /// @brief 去掉 `/* */` 块注释（可跨行，不处理字符串内的注释符）
    /// @param[in]     line  原始行文本
    /// @param[in,out] state 解析状态（维护跨行块注释状态）
    /// @return 去掉块注释后的内容
    std::string StripBlockComment(const std::string& line, ServiceParseState& state);

    /// @brief 去掉 `#` 注释（同时保留整行 `;` 注释）
    /// @param[in] line 原始行文本
    /// @return 去掉注释后的内容
    std::string StripHashComment(const std::string& line);

    /// @brief 处理已去掉注释的配置内容
    /// @param[in]     content 有效内容
    /// @param[in,out] state   解析中间状态
    /// @return true 继续；false 出错（state.error 已设置）
    bool ApplyConfigContent(const std::string& content, ServiceParseState& state);

    /// @brief 解析一行配置
    /// @details 支持 `//` 行注释和 `/* */` 块注释（可跨行）
    /// @param[in]     line  原始行文本
    /// @param[in,out] state 解析中间状态
    /// @return true 继续；false 出错（state.error 已设置）
    bool ParseConfigLine(const std::string& line, ServiceParseState& state);
} // namespace Utils::ServiceID
