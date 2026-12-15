/// @file        StringUtils.cpp
/// @brief       字符串处理
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#include <cctype>
#include <cerrno>
#include <cstddef>
#include <cstdlib>

#include "StringUtils.h"

namespace Utils::String
{
    /// @brief      去掉首尾空白
    /// @param[in]  text 原文本
    /// @return     去掉首尾空白后的副本（\r 也视为空白，兼容 Windows 换行）
    std::string TrimCopy(const std::string& text)
    {
        std::size_t begin = 0;
        while (begin < text.size() && std::isspace(static_cast<unsigned char>(text[begin])) != 0)
        {
            ++begin;
        }
        std::size_t end = text.size();
        while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0)
        {
            --end;
        }
        return text.substr(begin, end - begin);
    }

    /// @brief      规范化键名
    /// @details    转小写，并去掉空格、制表符、下划线、连字符
    /// @param[in]  key 原始键名，如 "Service_ID"
    /// @return     规范化后的键名，如 "serviceid"
    std::string NormalizeKey(const std::string& key)
    {
        std::string normalized;
        normalized.reserve(key.size());
        for (const char ch : key)
        {
            const unsigned char c = static_cast<unsigned char>(ch);
            if (c == ' ' || c == '\t' || c == '_' || c == '-')
            {
                continue;
            }
            normalized += static_cast<char>(std::tolower(c));
        }
        return normalized;
    }

    /// @brief      去掉值两端的成对引号
    /// @param[in]  value 原始值（可带首尾空白）
    /// @return     去引号后的值（没有引号则只去首尾空白）
    std::string Unquote(const std::string& value)
    {
        std::string trimmed = TrimCopy(value);
        if (trimmed.size() >= 2 && ((trimmed.front() == '"' && trimmed.back() == '"') ||
                                    (trimmed.front() == '\'' && trimmed.back() == '\'')))
        {
            trimmed = trimmed.substr(1, trimmed.size() - 2);
        }
        return trimmed;
    }

    /// @brief      忽略大小写的 ASCII 比较
    /// @param[in]  left  左值
    /// @param[in]  right 右值
    /// @return     长度与内容（忽略大小写）都相同返回 Success，否则 NotMatched
    ReturnCode EqualsIgnoreCase(std::string_view left, std::string_view right) noexcept
    {
        if (left.size() != right.size())
        {
            return ReturnCode::NotMatched;
        }

        for (std::size_t i = 0; i < left.size(); ++i)
        {
            const unsigned char a = static_cast<unsigned char>(left[i]);
            const unsigned char b = static_cast<unsigned char>(right[i]);
            const unsigned char lowerA = (a >= 'A' && a <= 'Z') ? static_cast<unsigned char>(a - 'A' + 'a') : a;
            const unsigned char lowerB = (b >= 'A' && b <= 'Z') ? static_cast<unsigned char>(b - 'A' + 'a') : b;
            if (lowerA != lowerB)
            {
                return ReturnCode::NotMatched;
            }
        }
        return ReturnCode::Success;
    }

    /// @brief      数据分词
    /// @details    按指定分隔符切分字符串，默认以 | 为区分
    /// @param[in]  str  待切分的字符串
    /// @param[in]  post 起始位置（负数按 0 处理）
    /// @param[in]  c    分隔字符
    /// @return     切分后的字符串集合（含末尾空段）
    std::vector<std::string> split(const std::string& str, const int& post, const char& c)
    {
        std::vector<std::string> returnVector;
        std::string temp;

        // post 作为起始位置：负数按 0 处理，避免 signed/unsigned 混用
        const std::size_t start = (post > 0) ? static_cast<std::size_t>(post) : 0;

        for (std::size_t i = start; i < str.size(); ++i)
        {
            if (str[i] == c)
            {
                returnVector.push_back(temp);
                temp.clear();
            }
            else
            {
                temp += str[i];
            }
        }

        // 收尾：最后一个分隔符之后的词也要加入
        returnVector.push_back(temp);
        return returnVector;
    }

    /// @brief      去掉 UTF-8 BOM
    /// @param[in,out] line 待处理文本
    void StripBom(std::string& line)
    {
        if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF)
        {
            line.erase(0, 3);
        }
    }

    namespace
    {
        /// @brief 进制识别结果
        struct IntegerRadix
        {
            int base = 10;         ///< 进制：2 / 8 / 10 / 16
            std::size_t begin = 0; ///< 有效数字起始位置
            std::size_t end = 0;   ///< 有效数字结束位置（不含）
            bool valid = false;    ///< 是否识别到有效数字
        };

        /// @brief 进制前缀识别结果
        struct IntegerPrefix
        {
            int base = 10;         ///< 识别到的进制
            std::size_t begin = 0; ///< 有效数字起始位置
            bool found = false;    ///< 是否识别到前缀
        };

        /// @brief 识别进制前缀
        /// @details 支持 0x/0X 十六进制、0b/0B 二进制、0o/0O 八进制
        /// @param[in] text   已去首尾空白的文本
        /// @param[in] offset 数字起始位置（已跳过正负号）
        /// @return 前缀识别结果
        IntegerPrefix DetectIntegerPrefix(const std::string& text, std::size_t offset)
        {
            IntegerPrefix result;
            result.begin = offset;
            if (text.size() >= offset + 2 && text[offset] == '0')
            {
                const char prefix = text[offset + 1];
                if (prefix == 'x' || prefix == 'X')
                {
                    result.base = 16;
                    result.begin = offset + 2;
                    result.found = true;
                }
                else if (prefix == 'b' || prefix == 'B')
                {
                    result.base = 2;
                    result.begin = offset + 2;
                    result.found = true;
                }
                else if (prefix == 'o' || prefix == 'O')
                {
                    result.base = 8;
                    result.begin = offset + 2;
                    result.found = true;
                }
            }
            return result;
        }

        /// @brief 进制后缀识别结果
        struct IntegerSuffix
        {
            int base = 10;       ///< 识别到的进制
            std::size_t end = 0; ///< 有效数字结束位置（不含）
            bool found = false;  ///< 是否识别到后缀
        };

        /// @brief 识别进制后缀
        /// @details 支持 h/H 十六进制、b/B 二进制、o/O 八进制
        /// @param[in] text   已去首尾空白的文本
        /// @param[in] offset 数字起始位置（已跳过正负号）
        /// @param[in] end    数字结束位置（不含）
        /// @return 后缀识别结果
        IntegerSuffix DetectIntegerSuffix(const std::string& text, std::size_t offset, std::size_t end)
        {
            IntegerSuffix result;
            result.end = end;
            if (end > offset + 1)
            {
                const char suffix = text[end - 1];
                if (suffix == 'h' || suffix == 'H')
                {
                    result.base = 16;
                    result.end = end - 1;
                    result.found = true;
                }
                else if (suffix == 'b' || suffix == 'B')
                {
                    result.base = 2;
                    result.end = end - 1;
                    result.found = true;
                }
                else if (suffix == 'o' || suffix == 'O')
                {
                    result.base = 8;
                    result.end = end - 1;
                    result.found = true;
                }
            }
            return result;
        }

        /// @brief 识别整数进制（统一入口）
        /// @details 优先识别前缀，未命中时再识别后缀；都没有则按十进制
        /// @param[in] text 已去首尾空白的文本（可含正负号）
        /// @return 进制与有效数字范围
        IntegerRadix DetectIntegerRadixParts(const std::string& text)
        {
            IntegerRadix result;
            if (text.empty())
            {
                return result;
            }

            std::size_t offset = 0;
            if (text[0] == '+' || text[0] == '-')
            {
                ++offset;
            }
            if (offset >= text.size())
            {
                return result;
            }

            result.begin = offset;
            result.end = text.size();

            const IntegerPrefix prefix = DetectIntegerPrefix(text, offset);
            if (prefix.found)
            {
                result.base = prefix.base;
                result.begin = prefix.begin;
            }
            else
            {
                const IntegerSuffix suffix = DetectIntegerSuffix(text, offset, text.size());
                if (suffix.found)
                {
                    result.base = suffix.base;
                    result.end = suffix.end;
                }
            }

            result.valid = (result.begin < result.end);
            return result;
        }
    } // namespace

    /// @brief      严格解析整数
    /// @param[in]  text  待解析文本，支持 0x/0b/0o 前缀与 h/b/o 后缀
    /// @param[out] value 解析结果
    /// @return     成功 Success；参数为空 InvalidParam；格式非法或溢出 NotMatched
    /// @note       与 std::stoi 不同：不接受 "11abc" 这种半截数字，避免配错却悄悄生效
    ReturnCode ParseIntStrict(const std::string& text, long& value)
    {
        const std::string trimmed = TrimCopy(text);
        if (trimmed.empty())
        {
            return ReturnCode::InvalidParam;
        }

        const IntegerRadix radix = DetectIntegerRadixParts(trimmed);
        if (!radix.valid)
        {
            return ReturnCode::NotMatched;
        }

        for (std::size_t i = radix.begin; i < radix.end; ++i)
        {
            const unsigned char ch = static_cast<unsigned char>(trimmed[i]);
            bool valid = false;
            switch (radix.base)
            {
            case 2:
                valid = (ch == '0' || ch == '1');
                break;
            case 8:
                valid = (ch >= '0' && ch <= '7');
                break;
            case 10:
                valid = (ch >= '0' && ch <= '9');
                break;
            case 16:
                valid = (std::isxdigit(ch) != 0);
                break;
            default:
                break;
            }
            if (!valid)
            {
                return ReturnCode::NotMatched;
            }
        }

        // 去掉进制标记并保留符号，strtol 本身不认识 0b / 0o / 后缀
        std::string parseText;
        if (!trimmed.empty() && (trimmed[0] == '+' || trimmed[0] == '-'))
        {
            parseText.push_back(trimmed[0]);
        }
        parseText += trimmed.substr(radix.begin, radix.end - radix.begin);

        errno = 0;
        char* end = nullptr;
        const long parsed = std::strtol(parseText.c_str(), &end, radix.base);
        if (errno != 0 || end == nullptr || end == parseText.c_str() || *end != '\0')
        {
            return ReturnCode::NotMatched;
        }
        value = parsed;
        return ReturnCode::Success;
    }

    /// @brief      识别整数进制
    /// @details    支持前缀 0x/0b/0o、后缀 h/b/o；无标记按十进制；
    ///             允许前后空白与正负号
    /// @param[in]  text 待识别文本
    /// @return     2 / 8 / 10 / 16；无法识别返回 0
    /// @note       只识别进制标记，不校验数字内容是否属于该进制
    int DetectIntegerRadix(const std::string& text)
    {
        const std::string trimmed = TrimCopy(text);
        const IntegerRadix radix = DetectIntegerRadixParts(trimmed);
        return radix.valid ? radix.base : 0;
    }
} // namespace Utils::String
