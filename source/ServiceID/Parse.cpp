/// @file        Parse.cpp
/// @brief       服务配置解析：注释剥离、内容解析、行解析
/// @author      jyoushitou
/// @date        2026-12-21
/// @copyright   Copyright (c) 2026

#include "Parse.h"

#include <string>

#include "Apply.h"
#include "StringUtils.h"

namespace Utils::ServiceID
{
        /// @brief 去掉 // 行注释（不处理字符串内的 //）
        /// @param[in] line 原始行文本
        /// @return 去掉行注释后的内容
        std::string StripLineComment(const std::string& line)
        {
            std::string content;
            content.reserve(line.size());
            bool inString = false;
            bool escaped = false;
            for (std::size_t i = 0; i < line.size(); ++i)
            {
                const char ch = line[i];
                if (inString)
                {
                    content.push_back(ch);
                    if (escaped)
                    {
                        escaped = false;
                    }
                    else if (ch == '\\')
                    {
                        escaped = true;
                    }
                    else if (ch == '"')
                    {
                        inString = false;
                    }
                    continue;
                }
                if (ch == '"')
                {
                    inString = true;
                    content.push_back(ch);
                    continue;
                }
                if (ch == '/' && i + 1 < line.size() && line[i + 1] == '/')
                {
                    break; // 行注释
                }
                content.push_back(ch);
            }
            return content;
        }

        /// @brief 去掉 /* */ 块注释（可跨行，不处理字符串内的注释符）
        /// @param[in]     line  原始行文本
        /// @param[in,out] state 解析状态（维护跨行块注释状态）
        /// @return 去掉块注释后的内容
        std::string StripBlockComment(const std::string& line, ServiceParseState& state)
        {
            std::string content;
            content.reserve(line.size());
            bool inString = false;
            bool escaped = false;
            for (std::size_t i = 0; i < line.size(); ++i)
            {
                const char ch = line[i];
                if (state.inBlockComment)
                {
                    if (ch == '*' && i + 1 < line.size() && line[i + 1] == '/')
                    {
                        state.inBlockComment = false;
                        ++i;
                    }
                    continue;
                }
                if (inString)
                {
                    content.push_back(ch);
                    if (escaped)
                    {
                        escaped = false;
                    }
                    else if (ch == '\\')
                    {
                        escaped = true;
                    }
                    else if (ch == '"')
                    {
                        inString = false;
                    }
                    continue;
                }
                if (ch == '"')
                {
                    inString = true;
                    content.push_back(ch);
                    continue;
                }
                if (ch == '/' && i + 1 < line.size() && line[i + 1] == '*')
                {
                    state.inBlockComment = true;
                    ++i;
                    continue;
                }
                content.push_back(ch);
            }
            return content;
        }

        /// @brief 去掉 # 注释（同时保留整行 ; 注释）
        /// @param[in] line 原始行文本
        /// @return 去掉注释后的内容
        std::string StripHashComment(const std::string& line)
        {
            const std::string trimmed = Utils::String::TrimCopy(line);
            if (!trimmed.empty() && trimmed[0] == ';')
            {
                return {};
            }

            std::string content;
            content.reserve(line.size());
            bool inString = false;
            bool escaped = false;
            for (std::size_t i = 0; i < line.size(); ++i)
            {
                const char ch = line[i];
                if (inString)
                {
                    content.push_back(ch);
                    if (escaped)
                    {
                        escaped = false;
                    }
                    else if (ch == '\\')
                    {
                        escaped = true;
                    }
                    else if (ch == '"')
                    {
                        inString = false;
                    }
                    continue;
                }
                if (ch == '"')
                {
                    inString = true;
                    content.push_back(ch);
                    continue;
                }
                if (ch == '#')
                {
                    break; // 注释
                }
                content.push_back(ch);
            }
            return content;
        }

        /// @brief 去掉配置行中的注释
        /// @details 依次剥离块注释、// 行注释、# 注释，再去除首尾空白
        /// @param[in]     line  原始行文本
        /// @param[in,out] state 解析状态（维护跨行块注释状态）
        /// @return 去掉注释与首尾空白后的有效内容
        std::string StripConfigComments(const std::string& line, ServiceParseState& state)
        {
            std::string content = StripBlockComment(line, state);
            content = StripLineComment(content);
            content = StripHashComment(content);
            return Utils::String::TrimCopy(content);
        }

        /// @brief 处理已去掉注释的配置内容
        /// @param[in]     content 有效内容
        /// @param[in,out] state   解析中间状态
        /// @return true 继续；false 出错（state.error 已设置）
        bool ApplyConfigContent(const std::string& content, ServiceParseState& state)
        {
            if (content.empty())
            {
                return true;
            }

            std::string key;
            std::string value = content;
            const std::size_t assignPos = content.find_first_of("=:");
            if (assignPos != std::string::npos)
            {
                key = Utils::String::TrimCopy(content.substr(0, assignPos));
                value = Utils::String::TrimCopy(content.substr(assignPos + 1));
            }

            value = Utils::String::Unquote(value);

            if (value.empty() && !key.empty())
            {
                return true; // 允许 `name =` 这种留空占位
            }
            if (key.empty())
            {
                ApplyBareValue(value, state);
                return true;
            }
            return ApplyKeyValue(key, value, state);
        }

        /// @brief 解析一行配置
        /// @param[in]     line  原始行文本
        /// @param[in,out] state 解析中间状态
        /// @return true 继续；false 出错（state.error 已设置）
        bool ParseConfigLine(const std::string& line, ServiceParseState& state)
        {
            return ApplyConfigContent(StripConfigComments(line, state), state);
        }
} // namespace Utils::ServiceID
