/// @file        File/Stream.h
/// @brief       流式游标读取
/// @author      jyoushitou
/// @date        2026-12-14
/// @copyright   Copyright (c) 2026

#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Stream
{
    /// @brief 流式行游标
    /// @details 持有已打开的文件流，一行一行顺序读取；不依赖全局 map，也不重复从头扫描
    class Utils_API LineCursor
    {
    public:
        LineCursor();
        ~LineCursor();
        LineCursor(LineCursor&&) noexcept;
        LineCursor& operator=(LineCursor&&) noexcept;
        LineCursor(const LineCursor&) = delete;
        LineCursor& operator=(const LineCursor&) = delete;

        /// @brief      打开文件，游标置于第一行之前
        /// @param[in]  path 文件路径
        /// @return     成功 Success；路径为空 InvalidParam；不存在 NotFound；
        ///             不是普通文件 NotFile；其余按 ReturnCode 细分
        ReturnCode open(const std::string& path);

        /// @brief      读取下一行
        /// @param[out] line 行内容（调用前清空；去掉行尾 \r）
        /// @return     读到一行 Success；已到末尾 EndOfFile；未打开 NotOpen；
        ///             读取失败按 ReturnCode 细分
        ReturnCode nextLine(std::string& line);

        /// @brief      回到文件开头
        /// @return     成功 Success；未打开 NotOpen；定位失败按 ReturnCode 细分
        ReturnCode rewind();

        /// @brief      关闭文件
        void close();

        /// @brief      是否已打开
        bool isOpen() const noexcept;

        /// @brief      已成功读取的行数（同时也是下一行的 0 基行号）
        std::size_t lineNumber() const noexcept;

        /// @brief      当前打开的文件路径
        const std::string& path() const noexcept;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;
    };
} // namespace Utils::File::Stream
