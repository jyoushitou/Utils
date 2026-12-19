#pragma once

#include <cstddef>
#include <string>
#include <system_error>

#include "ReturnCode.h"

// 文件模块内部接口：只允许 source/File/ 下的实现包含，不安装、不对外导出。
namespace Utils::File::Detail
{
    /// @brief 文件系统错误码 → ReturnCode
    /// @details Conn / Out / Input 共用：权限、路径过长、只读、空间不足等统一映射
    /// @param[in] ec 文件系统错误码
    Utils::ReturnCode MapFsError(const std::error_code& ec);
} // namespace Utils::File::Detail

// Conn 的日志状态/缓冲/文件切换内部接口
namespace Utils::File::Conn::Detail
{
    /// @brief 追加一行日志（加锁、缓冲、按阈值落盘）
    void appendLine(const std::string& line, bool forceFlush);

    /// @brief 把内存缓冲与文件缓冲刷出
    void flush();

    /// @brief 崩溃路径尽力落盘（非阻塞拿锁）
    void flushOnCrash() noexcept;

    /// @brief 设置写缓冲区大小（字节）
    void setLogBufferBytes(std::size_t bytes);

    /// @brief 设置按行数触发落盘的阈值
    /// @param[in] lines 行数；0 表示关闭
    /// @return 成功 Success
    ReturnCode setLogFlushEveryLines(std::size_t lines);

    /// @brief 切换日志目录（清空状态，下次写入时按新目录重开）
    void setLogsDir(const std::string& dir);

    /// @brief 获取当前日志文件路径
    std::string currentLogFile();

    /// @brief 关闭日志文件
    void closeLog();
} // namespace Utils::File::Conn::Detail
