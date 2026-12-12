/// @file        File.h
/// @brief       文件读写与日志文件
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <cstddef>
#include <string>

// 由 CMake 的 generate_export_header() 生成（构建目录或安装目录的 include/ 下）：
// 静态库时 Utils_API 展开为空，动态库时展开为 __declspec(dllexport/dllimport)。
#include "UtilsExport.h"

namespace Utils::File
{
    /// @brief      日志的写入路径
    /// @details    日志文件存放的目录
    /// @note       含 inline 的变量每个翻译单元各有一份，无需导出宏
    inline std::string logsdir = "logs";

    /// @brief      日志写缓冲区大小（字节）
    /// @details    日志先攒在内存缓冲区，达到该大小或 128 行时一次性写入文件，
    ///             把多次 write/flush 合并成一次，减少 I/O 次数
    /// @note       仅正式发布（Release）生效：Debug 构建为保证崩溃/断点前可见，默认逐行直写并 flush；
    ///             设为 0 表示不缓冲（每行直接写文件）
    inline std::size_t logBufferBytes = 64 * 1024;

    /// @brief      设置自定义的日志文件目录
    /// @details    修改日志文件存放目录；会关闭当前日志文件，下次写入时按新目录重开
    /// @param[in]  dir 日志目录路径
    /// @warning    须保证目录已存在或可创建
    /// @note       加写锁，避免与正在写日志的线程改同一份状态
    Utils_API void setLogsDir(const std::string dir);

    /// @brief      检查日志目录
    /// @details    检查是否有指定文件夹，没有则创建
    /// @param[in]  dir 待创建的目录
    Utils_API void createDir(std::string dir);

    /// @brief      追加写入文件
    /// @details    以追加方式向指定文件写入内容
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容
    /// @return     写入成功返回 true，否则返回 false
    Utils_API bool outFileAdd(const std::string addr, const std::string msg);

    /// @brief      覆写文件
    /// @details    以覆盖方式向指定文件写入内容
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容
    /// @return     写入成功返回 true，否则返回 false
    Utils_API bool outFileWirte(const std::string addr, const std::string msg);

    /// @brief      写入日志
    /// @details    把消息原样追加到当天日志文件（不加时间戳/前缀；要格式化请用 Out::outMsg）
    /// @param[in]  msg 日志内容
    /// @note       与 Out 共用同一把读写锁，保证一行不会被别的线程截断
    Utils_API void outLog(const std::string msg);

    /// @brief      立即把日志缓冲区刷入磁盘
    /// @details    正常按批落盘（每 128 行，ERROR 立即落盘），需要「写完立刻可见」时调用
    /// @note       退出流程会自动调用
    Utils_API void flushLog();

    /// @brief      关闭日志文件
    /// @details    先 flush 再关闭；下次写日志时自动重新打开
    Utils_API void closeLog();

    /// @brief      获取当前日志文件路径
    /// @return     形如 `logs/2026-11-30-logs.txt`；尚未写入过日志时返回将要使用的路径
    /// @note       用共享读锁：多个线程同时查询不会互相阻塞
    Utils_API std::string currentLogFile();

    /// @brief      内部接口：把一整行追加到日志文件
    /// @details    由 Out 模块在写完控制台后调用；带换行符，整行原子写入
    /// @param[in]  line       不含换行的完整日志行
    /// @param[in]  forceFlush 是否强制落盘（ERROR 级别传 true）
    /// @warning    不属于对外稳定 API，业务代码请使用 Out::outMsg / outLog
    Utils_API void appendLogLine(const std::string& line, bool forceFlush);

    /// @brief      崩溃前尽力落盘
    /// @details    仅用于异常终止路径（未捕获异常 / abort / SEH / 致命信号）：
    ///             尝试非阻塞拿锁，把内存缓冲和文件缓冲刷出
    /// @note       拿不到锁（例如崩溃发生在写日志途中）会直接返回，避免死锁；
    ///             不处理断电，也不要在业务代码里当 flushLog 用
    Utils_API void flushOnCrash() noexcept;
} // namespace Utils::File
