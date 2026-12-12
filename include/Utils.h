/// @file        Utils.h
/// @brief       I/O、时间、优雅退出
/// @author      jyoushitou
/// @date        2026-09-16
/// @copyright   Copyright (c) 2026

// 防止重复包含
#pragma once

#include <functional>

#include "ServiceID.h"
#include "StringUtils.h"
#include "Exit.h"
#include "File.h"
#include "ReturnCode.h"
#include "TimeUtils.h"
#include "LogLevel.h"
#include "Out.h"

// 由 CMake 的 generate_export_header() 生成（构建目录或安装目录的 include/ 下），
// 静态库时 Utils_API 展开为空，动态库时展开为 __declspec(dllexport/dllimport)。
// 用引号包含属于有意为之：它不在源码树里，由构建系统提供。
#include "UtilsExport.h"

#include <string>
#include <atomic>

#ifdef _WIN32

#include <windows.h>

#endif

namespace Utils
{
    /// @brief      库本体是否以调试模式构建
    /// @details    Debug 配置（UTILS_DEBUG_BUILD / _DEBUG / 未定义 NDEBUG）返回 Success
    /// @return     调试构建返回 Success，正式发布返回 Inactive
    /// @note       这是「库」的构建模式；使用方可用下面的宏判断「自己」的构建模式
    Utils_API ReturnCode debugBuild();

    /// @brief      库本体的构建模式名称
    /// @return     "Debug" 或 "Release"
    Utils_API const char* buildMode();



    /// @brief      初始化
    /// @details    初始化控制台，并注册退出相关的回调
    /// @warning    应在程序启动早期调用
    /// @note
    Utils_API void init();
} // namespace Utils


// ── 调试构建 vs 正式发布的日志开关 ───────────────────────────────────────────
// 调试构建（Debug 配置 / _DEBUG / 未定义 NDEBUG）下：
//   日志默认级别为 DEBUG，控制台逐行刷新，日志文件逐行落盘 —— 看得见、不丢
// 正式发布（Release）下：
//   日志默认级别为 INFO，按批落盘、控制台仅终端逐行刷新 —— 少 I/O、性能优先
//
// UTILS_DEBUG_LOG：调试构建下打印并自动带上 `文件:行号`；正式发布下编译为空语句，
//                 连字符串都不会生成，零开销。用法：
//                   UTILS_DEBUG_LOG("连接已建立: " + std::to_string(fd));
// UTILS_DEBUG_ONLY：只在调试构建下执行的语句块；正式发布下完全消失。
#if defined(UTILS_DEBUG_BUILD) || defined(_DEBUG) || !defined(NDEBUG)
#define UTILS_DEBUG_LOG(msg) ::Utils::Out::Debug::outDebugAt(__FILE__, __LINE__, (msg))
#define UTILS_DEBUG_ONLY(stmt) do { stmt; } while (false)
#else
#define UTILS_DEBUG_LOG(msg) ((void)0)
#define UTILS_DEBUG_ONLY(stmt) ((void)0)
#endif
