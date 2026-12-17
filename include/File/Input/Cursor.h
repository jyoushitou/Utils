/// @file        File/Input/Cursor.h
/// @brief       游标式读取：从指定行开始读若干行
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
    /// @brief      从游标位置读取若干行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  startLine 起始行号，0 表示第一行
    /// @param[in]  count     读取行数；0 表示不读
    /// @param[out] lines     行列表（调用前会清空）
    /// @return     成功 Success；参数为空 InvalidParam；文件不存在 NotFound；
    ///             起始行超过文件末尾时返回 EndOfFile 且 lines 为空；其余按 ReturnCode 细分
    Utils_API ReturnCode readLines(const std::string& path, std::size_t startLine, std::size_t count, FileString& lines);

    /// @brief      从当前游标自动继续读取若干行（0 基）
    /// @param[in]  path  文件路径
    /// @param[in]  count 读取行数；0 表示不读
    /// @param[out] lines 行列表（调用前会清空）
    /// @return     同 4 参数版本
    /// @note       游标是进程内状态，路径字符串相同即视为同一个游标；文件被替换后请手动 resetCursor
    Utils_API ReturnCode readLines(const std::string& path, std::size_t count, FileString& lines);

    /// @brief      从当前游标自动继续读取若干行，直接返回行列表
    /// @param[in]  path  文件路径
    /// @param[in]  count 读取行数；0 表示不读
    /// @return     行列表；失败或已到末尾时返回空列表
    /// @note       需要区分 NotFound / EndOfFile 等原因时用 3 参数版本
    Utils_API FileString readLines(const std::string& path, std::size_t count);

    /// @brief      获取当前游标位置（0 基）
    /// @param[in]  path 文件路径
    /// @return     当前行号；从未读取过返回 0
    /// @note       只读查询，不加锁；与其他线程的 readLines/resetCursor 并发时需由调用方同步
    Utils_API std::size_t cursorPosition(const std::string& path);

    /// @brief      重置单个文件的游标
    /// @param[in]  path 文件路径
    Utils_API void resetCursor(const std::string& path);

    /// @brief      重置所有文件的游标
    Utils_API void resetAllCursors();
} // namespace Utils::File::Input
