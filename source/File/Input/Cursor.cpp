/// @file        File/Input/Cursor.cpp
/// @brief       游标式读取
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include <cstddef>
#include <fstream>
#include <mutex>
#include <string>
#include <unordered_map>

#include "File/Input/Cursor.h"
#include "Internal.h"

namespace Utils::File::Input
{
    namespace
    {
        /// @brief 保护游标表的互斥锁
        std::mutex g_cursorMutex;
        /// @brief 路径 → 当前行号（0 基）
        std::unordered_map<std::string, std::size_t> g_cursorPositions;
    } // namespace

    /// @brief      从游标位置读取若干行（0 基）
    /// @param[in]  path      文件路径
    /// @param[in]  startLine 起始行号，0 表示第一行
    /// @param[in]  count     读取行数；0 表示不读
    /// @param[out] lines     行列表（调用前清空）
    /// @return     成功 Success；参数为空 InvalidParam；文件不存在 NotFound；
    ///             起始行超过末尾 EndOfFile；其余按 ReturnCode 细分
    ReturnCode readLines(const std::string& path, std::size_t startLine, std::size_t count, FileString& lines)
    {
        return Detail::ReadRange(path, startLine, count, lines);
    }

    /// @brief      从当前游标自动继续读取若干行（0 基）
    /// @param[in]  path  文件路径
    /// @param[in]  count 读取行数；0 表示不读
    /// @param[out] lines 行列表（调用前清空）
    /// @return     同 4 参数版本
    ReturnCode readLines(const std::string& path, std::size_t count, FileString& lines)
    {
        lines.clear();

        if (path.empty())
        {
            return ReturnCode::InvalidParam;
        }
        {
            std::lock_guard<std::mutex> lock(g_cursorMutex);
            
            //获取当前游标位置
            const auto it = g_cursorPositions.find(path);
            const std::size_t start = (it == g_cursorPositions.end()) ? 0 : it->second;

            const ReturnCode result = readLines(path, start, count, lines);
            if (result == ReturnCode::Success)
            {
                g_cursorPositions[path] = start + lines.size(); // 自动推进游标
            }
            return result;
        }
    }

    /// @brief      从当前游标自动继续读取若干行，直接返回行列表
    /// @param[in]  path  文件路径
    /// @param[in]  count 读取行数；0 表示不读
    /// @return     行列表；失败或已到末尾返回空列表
    FileString readLines(const std::string& path, std::size_t count)
    {
        FileString lines;
        (void)readLines(path, count, lines); // 便捷版本忽略具体错误原因
        return lines;
    }

    /// @brief      获取当前游标位置（0 基）
    /// @param[in]  path 文件路径
    /// @return     当前行号；从未读取过返回 0
    std::size_t cursorPosition(const std::string& path)
    {
        std::lock_guard<std::mutex> lock(g_cursorMutex);
        const auto it = g_cursorPositions.find(path);
        return (it == g_cursorPositions.end()) ? 0 : it->second;
    }

    /// @brief      重置单个文件的游标
    /// @param[in]  path 文件路径
    void resetCursor(const std::string& path)
    {
        std::lock_guard<std::mutex> lock(g_cursorMutex);
        g_cursorPositions.erase(path);
    }

    /// @brief      重置所有文件的游标
    void resetAllCursors()
    {
        std::lock_guard<std::mutex> lock(g_cursorMutex);
        g_cursorPositions.clear();
    }
} // namespace Utils::File::Input
