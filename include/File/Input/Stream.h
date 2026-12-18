/// @file        File/Input/Stream.h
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
    /// @brief 游标缓冲模式
    enum class BufferMode : unsigned int
    {
        Auto = 0,     ///< 文件大小超过阈值时自动缓冲
        Enabled = 1,  ///< 强制把整个文件读入内存
        Disabled = 2, ///< 强制流式读取（手动关闭自动缓冲）
    };

    /// @brief 默认自动缓冲阈值（64 KB）
    inline constexpr std::size_t kDefaultBufferThreshold = 64 * 1024;

    /// @brief      设置默认自动缓冲阈值
    /// @details    影响此后新构造的游标；已构造的游标保持自己的阈值
    /// @param[in]  bytes 阈值（字节）
    Utils_API void setDefaultBufferThreshold(std::size_t bytes) noexcept;

    /// @brief      获取默认自动缓冲阈值
    /// @return     当前默认阈值（字节）
    Utils_API std::size_t defaultBufferThreshold() noexcept;

    /// @brief 流式行游标
    /// @details 持有已打开的文件流，一行一行顺序读取；不依赖全局 map，也不重复从头扫描。
    ///          支持自动缓冲、强制缓冲、强制流式三种模式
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

        /// @brief      设置缓冲模式
        /// @details    默认 Auto；更改后在下一次 open() 时生效
        /// @param[in]  mode 缓冲模式
        Utils_API void setBufferMode(BufferMode mode) noexcept;

        /// @brief      获取缓冲模式
        /// @return     当前缓冲模式
        Utils_API BufferMode bufferMode() const noexcept;

        /// @brief      设置 Auto 模式的缓冲阈值
        /// @details    文件大小严格大于该值时自动缓冲；初始值取创建时的默认阈值，
        ///             可用本函数针对单个游标特化覆盖
        /// @param[in]  bytes 阈值（字节）
        Utils_API void setBufferThreshold(std::size_t bytes) noexcept;

        /// @brief      获取 Auto 模式的缓冲阈值
        /// @return     阈值（字节）
        Utils_API std::size_t bufferThreshold() const noexcept;

        /// @brief      当前是否以缓冲模式打开
        /// @return     缓冲模式返回 true，流式模式或未打开返回 false
        Utils_API bool isBuffered() const noexcept;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;
    };
} // namespace Utils::File::Stream
