/// @file        Exit.h
/// @brief       优雅退出
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#pragma once

#include <functional>

// 由 CMake 的 generate_export_header() 生成（构建目录或安装目录的 include/ 下）：
// 静态库时 Utils_API 展开为空，动态库时展开为 __declspec(dllexport/dllimport)。
#include "UtilsExport.h"

namespace Utils::Exit
{
    /// @brief      注册停止回调
    /// @details    注册退出时需要回调的停止服务函数；可重复注册，按注册顺序执行
    /// @param[in]  cb 停止服务的回调函数（空回调会被忽略），默认nullptr
    /// @note       线程安全；回调在 gracefulShutdown() 中统一触发
    Utils_API void registerStopCallback(std::function<void()> cb = nullptr);

    /// @brief      安装平台退出处理
    /// @details    Windows：创建退出事件并注册控制台处理器；POSIX：注册 SIGINT/SIGTERM 等信号；
    ///             同时安装异常终止兜底（未捕获异常 / abort / SEH / 致命信号），崩溃前尽力落盘日志
    /// @note       由 Utils::init() 调用，单独使用本模块时才需要手动调用
    Utils_API void init();

    /// @brief      统一退出函数
    /// @details    执行优雅退出的完整流程：记录退出标志、执行停止回调、落盘日志
    /// @warning    应保证在退出过程中不被重复调用（内部已做幂等保护）
    /// @note
    Utils_API void gracefulShutdown();

    /// @brief      信号处理函数
    /// @details    按键/信号触发时的处理逻辑
    /// @param[in]  sig 信号编号
    /// @note       POSIX 的 signal() 要求 void(int) 签名，不能写成 void()
    Utils_API void onsignal(int sig);

    /// @brief      清理资源
    /// @details    清空已注册的停止回调，退出流程结束后调用可避免重复触发
    /// @note
    Utils_API void cleanUp();

    /// @brief      阻塞等待退出信号
    /// @details    阻塞当前线程直至收到退出信号
    /// @note
    Utils_API void waitExit();

    /// @brief      主动触发退出
    /// @details    由外部主动发起的退出请求
    /// @note
    Utils_API void recviceExit();
} // namespace Utils::Exit
