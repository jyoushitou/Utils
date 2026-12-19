/// @file        Out/Log/Log.h
/// @brief       日志文件输出
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>
#include <cstddef>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::Out::Log
{
    /// @brief      写入日志
    /// @details    把消息原样追加到当天日志文件（不加时间戳/前缀；要格式化请用 Utils::Out::Release::outMsg）
    /// @note       与格式化日志共用输出队列，保证调用顺序
    /// @param[in]  msg 日志内容
    Utils_API void outLog(const std::string msg);

    /// @brief      立即把日志缓冲区刷入文件
    /// @details    会先等待输出队列排空，再刷新文件缓冲
    Utils_API void flushLog();

    /// @brief      内部接口：把一整行追加到日志文件
    /// @details    由 Utils::Out 在写完控制台后调用；带换行符，整行原子写入
    /// @param[in]  line       不含换行的完整日志行
    /// @param[in]  forceFlush 是否强制落盘（ERROR 级别传 true）
    /// @warning    不属于对外稳定 API，业务代码请使用 Utils::Out::Release::outMsg / Utils::Out::Log::outLog
    Utils_API void appendLogLine(const std::string& line, bool forceFlush);

    /// @brief      崩溃前尽力落盘
    /// @details    由 Exit 模块在 terminate / abort / SEH / 致命信号处理器里调用；
    ///             非阻塞拿锁，拿不到直接返回，避免崩溃处理器死锁
    /// @note       不处理断电
    Utils_API void flushOnCrash() noexcept;

    /// @brief      设置日志文件目录
    /// @details    修改日志文件存放目录；会关闭当前日志文件，下次写入时按新目录重开
    /// @param[in]  dir 日志目录路径
    /// @return     成功 Success；路径为空/非法 InvalidParam；权限不足 PermissionDenied；
    ///             同名文件冲突 AlreadyExists；路径过长 PathTooLong；只读文件系统 ReadOnlyFileSystem；
    ///             空间不足 NoSpaceLeft；打开文件数超限 TooManyOpenFiles；其他失败 IoError
    /// @warning    目录不存在时会尝试创建
    Utils_API ReturnCode setLogsDir(const std::string& dir);

    /// @brief      设置日志写缓冲区大小
    /// @details    logBufferLen 以 KB 为单位，换算为字节后更新缓冲阈值
    /// @param[in]  logBufferLen 写缓冲区大小，单位 KB，默认 64
    /// @return     成功 Success；传入 0 或换算后溢出返回 InvalidParam
    /// @note       仅 Release 生效；Debug 构建仍逐行直写
    Utils_API ReturnCode setLogsBufferLength(std::size_t logBufferLen = 64);

    /// @brief      设置日志按行数触发落盘的阈值
    /// @details    缓冲区攒满该行数时落盘；设为 0 表示关闭按行数触发
    /// @param[in]  lines 行数，默认 128
    /// @return     成功 Success
    Utils_API ReturnCode setLogsFlushEveryLines(std::size_t lines = 128);

    /// @brief      获取当前日志文件路径
    /// @return     形如 `logs/2026-11-30-logs.txt`；尚未写入过日志时返回将要使用的路径
    Utils_API std::string currentLogFile();

    /// @brief      关闭日志文件
    /// @details    先排空输出队列并 flush，再关闭文件；下次写日志时自动重新打开
    Utils_API void closeLog();
} // namespace Utils::Out::Log
