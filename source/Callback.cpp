/// @file        Callback.cpp
/// @brief       回调注册与触发
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#include <mutex>
#include <utility>
#include <vector>

#include "Callback.h"

namespace Utils::Callback
{
    namespace
    {
        /// @brief 保护回调列表的互斥锁
        std::mutex g_callbackMutex;
        /// @brief 已注册的停止回调（按注册顺序保存）
        std::vector<StopCallback> g_stopCallbacks;
    } // namespace

    /// @brief      注册停止回调
    /// @param[in]  cb 停止服务的回调函数
    void registerStopCallback(StopCallback cb)
    {
        if (!cb)
        {
            return; // 忽略空回调，避免触发时的无效调用
        }

        std::lock_guard<std::mutex> lock(g_callbackMutex);
        g_stopCallbacks.push_back(std::move(cb));
    }

    /// @brief      清空已注册的停止回调
    void clearStopCallbacks()
    {
        std::lock_guard<std::mutex> lock(g_callbackMutex);
        g_stopCallbacks.clear();
    }

    /// @brief      当前已注册的停止回调数量
    std::size_t stopCallbackCount()
    {
        std::lock_guard<std::mutex> lock(g_callbackMutex);
        return g_stopCallbacks.size();
    }

    /// @brief      依次执行全部停止回调
    void invokeStopCallbacks()
    {
        // 锁内拷贝：回调执行可能很慢，不能占着锁；也允许回调里继续注册
        std::vector<StopCallback> callbacks;
        {
            std::lock_guard<std::mutex> lock(g_callbackMutex);
            callbacks = g_stopCallbacks;
        }

        for (auto& callback : callbacks)
        {
            if (callback)
            {
                callback();
            }
        }
    }
} // namespace Utils::Callback
