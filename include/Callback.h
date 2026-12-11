/// @file        Callback.h
/// @brief       回调注册与触发
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#pragma once

#include <cstddef>
#include <functional>

// 由 CMake 的 generate_export_header() 生成（构建目录或安装目录的 include/ 下）：
// 静态库时 Utils_API 展开为空，动态库时展开为 __declspec(dllexport/dllimport)。
#include "UtilsExport.h"

namespace Utils::Callback
{
    /// @brief      停止回调类型
    /// @details    退出流程中需要执行的清理/停止动作
    using StopCallback = std::function<void()>;

    /// @brief      注册停止回调
    /// @details    可重复注册，按注册顺序执行；空回调会被忽略
    /// @param[in]  cb 停止服务的回调函数
    /// @note       线程安全；回调在 invokeStopCallbacks() 中统一触发
    Utils_API void registerStopCallback(StopCallback cb);

    /// @brief      清空已注册的停止回调
    /// @note       主要用于测试或退出后重新初始化
    Utils_API void clearStopCallbacks();

    /// @brief      当前已注册的停止回调数量
    /// @return     已注册回调个数
    Utils_API std::size_t stopCallbackCount();

    /// @brief      依次执行全部停止回调
    /// @details    先在锁内拷贝一份回调列表，再在锁外调用，避免回调中注册造成死锁/迭代失效
    /// @note       由 Exit::gracefulShutdown() 调用；执行后不会自动清空列表
    Utils_API void invokeStopCallbacks();
} // namespace Utils::Callback
