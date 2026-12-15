/// @file        String.h
/// @brief       字符串处理
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>
#include <string_view>
#include <vector>

// 由 CMake 的 generate_export_header() 生成（构建目录或安装目录的 include/ 下）：
// 静态库时 Utils_API 展开为空，动态库时展开为 __declspec(dllexport/dllimport)。
#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::String
{
    /// @brief      去掉首尾空白
    /// @param[in]  text 原文本
    /// @return     去掉首尾空白后的副本（\r 也视为空白，兼容 Windows 换行）
    Utils_API std::string TrimCopy(const std::string& text);

    /// @brief      规范化键名
    /// @details    转小写，并去掉空格、制表符、下划线、连字符
    /// @param[in]  key 原始键名，如 "Service_ID"
    /// @return     规范化后的键名，如 "serviceid"
    Utils_API std::string NormalizeKey(const std::string& key);

    /// @brief      去掉值两端的成对引号
    /// @param[in]  value 原始值（可带首尾空白）
    /// @return     去引号后的值（没有引号则只去首尾空白）
    Utils_API std::string Unquote(const std::string& value);

    /// @brief      去掉 UTF-8 BOM
    /// @details    仅当字符串以 UTF-8 BOM（EF BB BF）开头时删除这 3 个字节
    /// @param[in,out] line 待处理文本
    Utils_API void StripBom(std::string& line);

    /// @brief      忽略大小写的 ASCII 比较
    /// @param[in]  left  左值
    /// @param[in]  right 右值
    /// @return     长度与内容（忽略大小写）都相同返回 Success，否则返回 NotMatched
    Utils_API ReturnCode EqualsIgnoreCase(std::string_view left, std::string_view right) noexcept;

    /// @brief      严格解析整数
    /// @details    允许前后空白、正负号；进制可用前缀 0x/0b/0o 或后缀 h/b/o 标记；
    ///             整串必须都是合法数字
    /// @param[in]  text  待解析文本
    /// @param[out] value 解析结果
    /// @return     成功 Success；参数为空 InvalidParam；格式非法或溢出 NotMatched
    /// @note       与 std::stoi 不同：不接受 "11abc" 这种半截数字，避免配错却悄悄生效
    Utils_API ReturnCode ParseIntStrict(const std::string& text, long& value);

    /// @brief      识别整数进制
    /// @details    支持前缀 0x/0b/0o、后缀 h/b/o；无标记按十进制；
    ///             允许前后空白与正负号
    /// @param[in]  text 待识别文本
    /// @return     2 / 8 / 10 / 16；无法识别返回 0
    /// @note       只识别进制标记，不校验数字内容是否属于该进制
    Utils_API int DetectIntegerRadix(const std::string& text);

    /// @brief      数据分词
    /// @details    按指定分隔符切分字符串，默认以 | 为区分
    /// @param[in]  str  待切分的字符串
    /// @param[in]  post 起始位置（负数按 0 处理）
    /// @param[in]  c    分隔字符
    /// @return     切分后的字符串集合（含末尾空段）
    /// @note       最后一个分隔符之后的词也会加入结果
    Utils_API std::vector<std::string> split(const std::string& str = "", const int& post = 0, const char& c = '|');
} // namespace Utils::String
