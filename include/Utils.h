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
    /// @brief      日志级别
    /// @details    级别越高越重要；低于当前级别的输出会被直接丢弃（不格式化、不加锁）
    /// @note       默认为 Info，可用 Out::setLogLevel() 调整
    enum class LogLevel : int
    {
        Debug = 0, ///< 调试细节，调试构建默认输出，正式构建默认丢弃
        Info = 1,  ///< 普通信息
        Warn = 2,  ///< 警告
        Error = 3, ///< 错误
    };

    /// @brief      库本体是否以调试模式构建
    /// @details    Debug 配置（UTILS_DEBUG_BUILD / _DEBUG / 未定义 NDEBUG）返回 Success
    /// @return     调试构建返回 Success，正式发布返回 Inactive
    /// @note       这是「库」的构建模式；使用方可用下面的宏判断「自己」的构建模式
    Utils_API ReturnCode debugBuild();

    /// @brief      库本体的构建模式名称
    /// @return     "Debug" 或 "Release"
    Utils_API const char* buildMode();

    /// @namespace  Time
    /// @brief      时间工具子模块
    /// @details    提供当前时间与日期的格式化获取
    /// @note
    namespace Time
    {
        /// @brief 获得当前时间
        /// @details 获得当前时间
        /// @warning 获得的是time_t
        Utils_API time_t nowTime();

        /// @brief 计算时间差
        /// @details 计算时间戳到当前的时间差
        /// @param[in] oldtime 之前的时间戳
        /// @return 返回计算出来的时间
        Utils_API time_t computeTime(const time_t& oldtime);

        /// @brief      获取当前时间
        /// @details    返回当前时刻的格式化字符串
        /// @return     格式化后的时间字符串
        /// @warning    获得的是字符串格式
        Utils_API std::string getNowtime();

        /// @brief      获取当前日期
        /// @details    返回当前日期的格式化字符串
        /// @return     格式化后的日期字符串
        /// @note
        Utils_API std::string getNowDay();

    } // namespace Time





    /// @namespace  Out
    /// @brief      输出子模块
    /// @details    统一控制台与网络的输出接口
    /// @note
    namespace Out
    {
        /// @brief      输出信息
        /// @details    普通信息输出
        /// @param[in] msg 输出内容
        /// @note
        Utils_API void outMsg(const std::string msg);
        /// @brief      输出错误信息
        /// @details    错误信息输出
        /// @param[in] msg 输出内容
        /// @note
        Utils_API void outErr(const std::string msg);

        /// @brief      网络输出
        /// @details    网络部分输出
        /// @param[in] msg_id 消息全局唯一ID
        /// @param[in] msg 消息内容
        /// @warning
        /// @note
        Utils_API void outNetMsg(unsigned long long msg_id, std::string msg);

        /// @brief      输出调试信息（默认被日志级别过滤掉）
        Utils_API void outDebug(const std::string msg);

        /// @brief      带源码位置的调试输出
        /// @details    日志里会追加 `文件名:行号`，方便定位；宏 UTILS_DEBUG_LOG 会自动带上这两个参数
        /// @param[in] file 文件名（通常传 __FILE__）
        /// @param[in] line 行号（通常传 __LINE__）
        /// @param[in] msg  消息正文
        Utils_API void outDebugAt(const char* file, int line, const std::string msg);

        /// @brief      输出警告信息
        Utils_API void outWarn(const std::string msg);

        /// @brief      设置日志级别
        /// @details    低于该级别的输出会被直接丢弃，连字符串格式化都不会做
        /// @param[in] level 目标级别
        Utils_API void setLogLevel(LogLevel level);

        /// @brief      获取当前日志级别
        Utils_API LogLevel logLevel();

        /// @brief      开关控制台输出
        /// @details    只写日志文件时关掉控制台可以显著提速（省掉终端 I/O）
        /// @param[in] enabled true 输出到控制台，false 只写文件
        Utils_API void setConsoleEnabled(bool enabled);

        /// @brief      控制台输出是否开启
        /// @return     开启返回 Success，关闭返回 Inactive
        Utils_API ReturnCode consoleEnabled();

        /// @brief      立即把日志刷入磁盘（等价于 File::Out::flushLog()）
        Utils_API void flush();
    } // namespace Out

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
#define UTILS_DEBUG_LOG(msg) ::Utils::Out::outDebugAt(__FILE__, __LINE__, (msg))
#define UTILS_DEBUG_ONLY(stmt) do { stmt; } while (false)
#else
#define UTILS_DEBUG_LOG(msg) ((void)0)
#define UTILS_DEBUG_ONLY(stmt) ((void)0)
#endif
