/// @file        File/Out.h
/// @brief       文件与日志输出
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Out
{
    /// @brief      追加写入文件
    /// @details    以追加方式向指定文件写入内容
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容
    /// @return     成功返回 ReturnCode::Success；参数为空返回 InvalidParam；
    ///             打开/写入失败按 ReturnCode 细分（IoError/PathTooLong/PermissionDenied/NoSpaceLeft 等）
    Utils_API ReturnCode outFileAdd(const std::string& addr, const std::string& msg);

    /// @brief      覆写文件
    /// @details    以覆盖方式向指定文件写入内容
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容
    /// @return     成功返回 ReturnCode::Success；参数为空返回 InvalidParam；
    ///             打开/写入失败按 ReturnCode 细分（IoError/PathTooLong/PermissionDenied/NoSpaceLeft 等）
    Utils_API ReturnCode outFileWirte(const std::string& addr, const std::string& msg);

    /// @brief      写入日志
    /// @details    把消息原样追加到当天日志文件（不加时间戳/前缀；要格式化请用 Utils::Out::Release::outMsg）
    /// @param[in]  msg 日志内容
    Utils_API void outLog(const std::string msg);

    /// @brief      立即把日志缓冲区刷入文件
    Utils_API void flushLog();

    /// @brief      内部接口：把一整行追加到日志文件
    /// @details    由 Utils::Out 在写完控制台后调用；带换行符，整行原子写入
    /// @param[in]  line       不含换行的完整日志行
    /// @param[in]  forceFlush 是否强制落盘（ERROR 级别传 true）
    /// @warning    不属于对外稳定 API，业务代码请使用 Utils::Out::Release::outMsg / Utils::File::Out::outLog
    Utils_API void appendLogLine(const std::string& line, bool forceFlush);

    /// @brief      崩溃前尽力落盘
    /// @details    由 Exit 模块在 terminate / abort / SEH / 致命信号处理器里调用；
    ///             非阻塞拿锁，拿不到直接返回，避免崩溃处理器死锁
    /// @note       不处理断电
    Utils_API void flushOnCrash() noexcept;
} // namespace Utils::File::Out
