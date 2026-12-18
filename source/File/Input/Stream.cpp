/// @file        File/Input/Stream.cpp
/// @brief       流式游标读取
/// @author      jyoushitou
/// @date        2026-12-14
/// @copyright   Copyright (c) 2026

#include <cerrno>
#include <atomic>
#include <fstream>
#include <system_error>
#include <utility>

#include "../Detail.h"
#include "File/Conn.h"
#include "File/Input/Input.h"
#include "File/Query.h"
#include "File/Input/Stream.h"

namespace Utils::File::Stream
{
    namespace
    {
        /// @brief 全局默认自动缓冲阈值
        std::atomic<std::size_t>& DefaultBufferThresholdRef()
        {
            static std::atomic<std::size_t> threshold{kDefaultBufferThreshold};
            return threshold;
        }
    } // namespace

    /// @brief      设置默认自动缓冲阈值
    /// @param[in]  bytes 阈值（字节）
    void setDefaultBufferThreshold(std::size_t bytes) noexcept
    {
        DefaultBufferThresholdRef().store(bytes, std::memory_order_relaxed);
    }

    /// @brief      获取默认自动缓冲阈值
    /// @return     当前默认阈值（字节）
    std::size_t defaultBufferThreshold() noexcept
    {
        return DefaultBufferThresholdRef().load(std::memory_order_relaxed);
    }

    struct LineCursor::Impl
    {
        std::ifstream in;          ///< 打开的文件流
        std::string buffer;        ///< 缓冲模式下保存整个文件内容
        std::size_t offset = 0;    ///< 缓冲模式下下一行的起始位置
        std::string path;          ///< 当前文件路径
        bool open = false;         ///< 是否已打开
        bool buffered = false;     ///< 当前是否使用缓冲模式
        BufferMode mode = BufferMode::Auto; ///< 缓冲模式（下次 open 生效）
        std::size_t threshold = kDefaultBufferThreshold; ///< Auto 阈值
        std::size_t lineNumber = 0; ///< 已读行数 / 下一行行号
    };

    /// @brief 构造
    LineCursor::LineCursor() : impl_(std::make_unique<Impl>())
    {
        impl_->threshold = defaultBufferThreshold();
    }

    /// @brief 析构
    LineCursor::~LineCursor() = default;

    /// @brief 移动构造
    LineCursor::LineCursor(LineCursor&&) noexcept = default;

    /// @brief 移动赋值
    LineCursor& LineCursor::operator=(LineCursor&&) noexcept = default;

    /// @brief 打开文件
    /// @param[in] path 文件路径
    /// @return 成功 Success；路径为空 InvalidParam；不存在 NotFound；
    ///         不是普通文件 NotFile；其余按 ReturnCode 细分
    ReturnCode LineCursor::open(const std::string& path)
    {
        close();

        if (path.empty())
        {
            return ReturnCode::InvalidParam;
        }

        const ReturnCode checkResult = Utils::File::Query::isRegularFile(path);
        if (checkResult != ReturnCode::Success)
        {
            return checkResult;
        }

        std::size_t fileSize = 0;
        const ReturnCode sizeResult = Utils::File::Query::fileSize(path, fileSize);
        if (sizeResult != ReturnCode::Success)
        {
            return sizeResult;
        }

        const bool useBuffer =
            impl_->mode == BufferMode::Enabled ||
            (impl_->mode == BufferMode::Auto && fileSize > impl_->threshold);
        if (useBuffer)
        {
            std::string content;
            const ReturnCode readResult = Utils::File::Input::readFile(path, content);
            if (readResult != ReturnCode::Success)
            {
                return readResult;
            }
            impl_->in.clear();
            impl_->buffer = std::move(content);
            impl_->offset = 0;
            impl_->buffered = true;
        }
        else
        {
            impl_->in.open(path.c_str(), std::ios::binary);
            if (!impl_->in)
            {
                return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
            }
            impl_->buffer.clear();
            impl_->offset = 0;
            impl_->buffered = false;
        }

        impl_->path = path;
        impl_->open = true;
        impl_->lineNumber = 0;
        return ReturnCode::Success;
    }

    /// @brief 读取下一行
    /// @param[out] line 行内容
    /// @return 读到一行 Success；已到末尾 EndOfFile；未打开 NotOpen；
    ///         读取失败按 ReturnCode 细分
    ReturnCode LineCursor::nextLine(std::string& line)
    {
        line.clear();

        if (!impl_ || !impl_->open)
        {
            return ReturnCode::NotOpen;
        }

        if (impl_->buffered)
        {
            if (impl_->offset >= impl_->buffer.size())
            {
                return ReturnCode::EndOfFile;
            }

            std::size_t lineEnd = impl_->buffer.find('\n', impl_->offset);
            std::size_t nextOffset = 0;
            if (lineEnd == std::string::npos)
            {
                lineEnd = impl_->buffer.size();
                nextOffset = lineEnd;
            }
            else
            {
                nextOffset = lineEnd + 1;
            }

            std::size_t length = lineEnd - impl_->offset;
            if (length > 0 && impl_->buffer[impl_->offset + length - 1] == '\r')
            {
                --length;
            }
            line.assign(impl_->buffer, impl_->offset, length);
            impl_->offset = nextOffset;
            ++impl_->lineNumber;
            return ReturnCode::Success;
        }

        std::string current;
        if (!std::getline(impl_->in, current))
        {
            if (impl_->in.eof())
            {
                return ReturnCode::EndOfFile;
            }
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }

        if (!current.empty() && current.back() == '\r')
        {
            current.pop_back();
        }
        line = std::move(current);
        ++impl_->lineNumber;
        return ReturnCode::Success;
    }

    /// @brief 回到文件开头
    /// @return 成功 Success；未打开 NotOpen；定位失败按 ReturnCode 细分
    ReturnCode LineCursor::rewind()
    {
        if (!impl_ || !impl_->open)
        {
            return ReturnCode::NotOpen;
        }

        if (impl_->buffered)
        {
            impl_->offset = 0;
            impl_->lineNumber = 0;
            return ReturnCode::Success;
        }

        impl_->in.clear();
        impl_->in.seekg(0, std::ios::beg);
        if (!impl_->in)
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
        }
        impl_->lineNumber = 0;
        return ReturnCode::Success;
    }

    /// @brief 关闭文件
    void LineCursor::close()
    {
        if (!impl_)
        {
            return;
        }
        if (impl_->in.is_open())
        {
            impl_->in.close();
        }
        impl_->in.clear();
        impl_->buffer.clear();
        impl_->offset = 0;
        impl_->path.clear();
        impl_->open = false;
        impl_->buffered = false;
        impl_->lineNumber = 0;
    }

    /// @brief 是否已打开
    bool LineCursor::isOpen() const noexcept
    {
        return impl_ && impl_->open;
    }

    /// @brief 已成功读取的行数
    std::size_t LineCursor::lineNumber() const noexcept
    {
        return impl_ ? impl_->lineNumber : 0;
    }

    /// @brief 当前打开的文件路径
    const std::string& LineCursor::path() const noexcept
    {
        static const std::string empty;
        return impl_ ? impl_->path : empty;
    }

    /// @brief      设置缓冲模式
    /// @param[in]  mode 缓冲模式
    void LineCursor::setBufferMode(BufferMode mode) noexcept
    {
        if (impl_)
        {
            impl_->mode = mode;
        }
    }

    /// @brief      获取缓冲模式
    /// @return     当前缓冲模式
    BufferMode LineCursor::bufferMode() const noexcept
    {
        return impl_ ? impl_->mode : BufferMode::Auto;
    }

    /// @brief      设置 Auto 模式缓冲阈值
    /// @param[in]  bytes 阈值（字节）
    void LineCursor::setBufferThreshold(std::size_t bytes) noexcept
    {
        if (impl_)
        {
            impl_->threshold = bytes;
        }
    }

    /// @brief      获取 Auto 模式缓冲阈值
    /// @return     阈值（字节）
    std::size_t LineCursor::bufferThreshold() const noexcept
    {
        return impl_ ? impl_->threshold : kDefaultBufferThreshold;
    }

    /// @brief      当前是否以缓冲模式打开
    /// @return     缓冲模式返回 true，否则返回 false
    bool LineCursor::isBuffered() const noexcept
    {
        return impl_ && impl_->open && impl_->buffered;
    }
} // namespace Utils::File::Stream
