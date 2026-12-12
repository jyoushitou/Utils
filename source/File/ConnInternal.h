#pragma once

#include <string>

// 文件模块内部接口：只允许 source/File/ 下的实现包含，不安装、不对外导出
namespace Utils::File::Conn::Detail
{
    /// @brief 追加一行日志（内部：加锁、缓冲、按阈值落盘）
    void appendLine(const std::string& line, bool forceFlush);

    /// @brief 把内存缓冲与文件缓冲刷出
    void flush();

    /// @brief 崩溃路径尽力落盘（非阻塞拿锁）
    void flushOnCrash() noexcept;
} // namespace Utils::File::Conn::Detail
