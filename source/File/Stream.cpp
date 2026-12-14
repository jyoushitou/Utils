/// @file        File/Stream.cpp
/// @brief       流式游标读取
/// @author      jyoushitou
/// @date        2026-12-14
/// @copyright   Copyright (c) 2026

#include <cerrno>
#include <fstream>
#include <system_error>
#include <utility>

#include "Detail.h"
#include "File/Conn.h"
#include "File/Stream.h"

namespace Utils::File::Stream
{
    struct LineCursor::Impl
    {
        std::ifstream in;          ///< 打开的文件流
        std::string path;          ///< 当前文件路径
        bool open = false;         ///< 是否已打开
        std::size_t lineNumber = 0; ///< 已读行数 / 下一行行号
    };

    /// @brief 构造
    LineCursor::LineCursor() : impl_(std::make_unique<Impl>())
    {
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

        const ReturnCode checkResult = Utils::File::Conn::isRegularFile(path);
        if (checkResult != ReturnCode::Success)
        {
            return checkResult;
        }

        impl_->in.open(path.c_str(), std::ios::binary);
        if (!impl_->in)
        {
            return Utils::File::Detail::MapFsError(std::error_code(errno, std::generic_category()));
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
        impl_->path.clear();
        impl_->open = false;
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
} // namespace Utils::File::Stream
