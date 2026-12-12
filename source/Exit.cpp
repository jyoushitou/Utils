/// @file        Exit.cpp
/// @brief       优雅退出
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <csignal>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

#include "Exit.h"
#include "Utils.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace Utils::Exit
{
    namespace
    {
        /// @brief      退出标志
        /// @details    标识是否已触发退出
        std::atomic<bool> exit_flag(false);
        /// @brief      防止多次调用
        /// @details    保证退出流程仅执行一次
        std::atomic<bool> exit_called(false);
        /// @brief      运行标志
        /// @details    标识服务当前是否正在运行
        std::atomic<bool> running(true);
#ifdef _WIN32
        /// @brief      退出事件
        /// @details    统一退出事件：主线程 waitExit() 阻塞等待
        HANDLE exit_event = nullptr;
#else
        /// @brief      退出互斥锁
        /// @details    保护退出条件变量
        std::mutex exit_mutex;
        /// @brief      退出条件变量
        /// @details    用于唤醒等待退出的线程
        std::condition_variable exit_cv;
        /// @brief      退出信号标志
        /// @details    标识是否已发出退出信号
        bool exit_signaled = false;
#endif

        /// @brief      停止回调列表
        /// @details    保存所有已注册的停止回调
        std::vector<std::function<void()>> stop_callbacks;
        /// @brief      回调互斥锁
        /// @details    保护停止回调列表的互斥锁
        std::mutex callbacks_mutex;

#ifdef _WIN32
        /// @brief      Windows 控制台关闭事件处理
        /// @details    响应控制台关闭等系统事件
        /// @param[in]  ctrlType 控制台事件类型
        /// @return     处理成功返回 TRUE
        BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType)
        {
            switch (ctrlType)
            {
            case CTRL_C_EVENT:
            case CTRL_BREAK_EVENT:
            case CTRL_CLOSE_EVENT:
            case CTRL_LOGOFF_EVENT:
            case CTRL_SHUTDOWN_EVENT:
                running = false;
                gracefulShutdown();
                return TRUE;
            default:
                return FALSE;
            }
        }
#endif
    } // namespace

    /// @brief      注册停止回调
    /// @param[in]  cb 停止服务的回调函数
    void registerStopCallback(std::function<void()> cb)
    {
        if (!cb)
        {
            return; // 忽略空回调，避免触发时的无效调用
        }

        std::lock_guard<std::mutex> lock(callbacks_mutex);
        stop_callbacks.push_back(std::move(cb));
    }

    /// @brief      安装平台退出处理
    void init()
    {
#ifdef _WIN32
        // 检验退出事件是否已创建，未创建时手动重置
        if (!exit_event)
        {
            exit_event = CreateEvent(nullptr, TRUE, FALSE, nullptr);
        }
        // 设置控制台的编码格式
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);
#else
        // Linux/macOS：注册信号处理器，Ctrl+C 或 kill 时触发优雅退出
        std::signal(SIGINT, onsignal);
        std::signal(SIGTERM, onsignal);
        // 可选：忽略 SIGPIPE 防止写入已关闭 socket 导致进程崩溃
        std::signal(SIGPIPE, SIG_IGN);
#endif
    }

    /// @brief      统一退出函数
    void gracefulShutdown()
    {
        bool expected = false;

        if (exit_called.compare_exchange_strong(expected, true))
        {
            Out::outMsg("收到退出信号，正在停止服务器...");

            exit_flag = true;

            running = false;

            // 锁内拷贝回调列表，锁外执行：回调执行可能很慢，也允许回调里继续注册
            std::vector<std::function<void()>> callbacks;
            {
                std::lock_guard<std::mutex> lock(callbacks_mutex);
                callbacks = stop_callbacks;
            }
            for (auto& callback : callbacks)
            {
                if (callback)
                {
                    callback();
                }
            }

            // 退出前把日志缓冲区落盘并关闭，避免最后几行丢失
            File::flushLog();
            File::closeLog();
        }

#ifdef _WIN32
        if (exit_event)
        {
            SetEvent(exit_event);
        }
#else
        {
            // Linux/macOS：通知 waitExit() 返回
            std::lock_guard<std::mutex> lock(exit_mutex);
            exit_signaled = true;
        }
        exit_cv.notify_all();
#endif
    }

    /// @brief      信号处理函数
    /// @param[in]  sig 信号编号
    void onsignal(int sig)
    {
        (void)sig;
        gracefulShutdown();
    }

    /// @brief      清理资源
    void cleanUp()
    {
        std::lock_guard<std::mutex> lock(callbacks_mutex);
        stop_callbacks.clear();
    }

    /// @brief      阻塞等待退出信号
    void waitExit()
    {
#ifdef _WIN32
        if (!exit_event)
        {
            exit_event = CreateEvent(nullptr, TRUE, FALSE, nullptr);
        }
        WaitForSingleObject(exit_event, INFINITE);
#else
        while (running.load())
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
#endif
    }

    /// @brief      主动触发退出
    void recviceExit()
    {
        gracefulShutdown();
    }
} // namespace Utils::Exit
