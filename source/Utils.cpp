/// @file        Utils.cpp
/// @brief       I/O、时间、优雅退出
/// @author      jyoushitou
/// @date        2026-09-16
/// @copyright   Copyright (c) 2026

// 头文件
#include "Utils.h"

#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <functional>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <vector>

#include <ctime>
#include <thread>
#include <sys/stat.h>
#include <filesystem>

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <string_view>
#include <shared_mutex>
#include <chrono>
#include <cstdio>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <io.h>
#else
#include <csignal>
#include <unistd.h>
#include <sys/types.h>
#endif

namespace Utils
{
    /// @namespace  Time
    /// @brief      时间工具子模块
    /// @details    提供当前时间与日期的格式化获取
    /// @note
    namespace Time
    {
        /// @brief      获取本地时间戳
        /// @details    将时间戳转换为本地 std::tm 结构
        /// @param[out] local 输出的本地时间结构
        /// @param[in]  now   待转换的时间戳
        /// @note       平台相关，Windows 使用 localtime_s，Linux/macOS 使用localtime_r
        static void PushTimeToLocal(std::tm& local, time_t now)
        {
#if _WIN32
            // 按照Windows编码的获取
            localtime_s(&local, &now);
#else
            // 按照Linux编码的获取
            localtime_r(&now, &local);
#endif
        }

        /// @brief 获得Local本地时间戳
        /// @details 创建后获得已经赋值过后的Local,now
        /// @return pair<tm,time_t>
        static std::pair<std::tm, time_t> GetLocalNow()
        {
            // 现在的时间的时间戳获得
            time_t now = std::time(nullptr);
            std::tm local{};

            // 获得local和now
            PushTimeToLocal(local, now);

            return std::pair<std::tm, time_t>{local, now};
        }

        /// @brief 获得当前时间
        /// @details 获得当前时间
        time_t nowTime()
        {
            return GetLocalNow().second;
        }

        /// @brief 获得Local本地时间戳
        /// @details 创建后获得已经赋值过后的Local
        static std::tm GetLocal()
        {
            return GetLocalNow().first;
        }

        /// @brief 计算时间差
        /// @details 计算时间戳到当前的时间差
        /// @param[in] oldtime 之前的时间戳
        /// @return 返回计算出来的时间
        time_t computeTime(const time_t& oldtime)
        {
            if (oldtime < 0)
            {
                Utils::Out::outMsg("传入时间错误");
            }

            // 获得当前的时间
            time_t now = nowTime();

            return now - oldtime;
        }

        /// @brief      获取当前时间
        /// @details    返回当前时刻的格式化字符串
        /// @return     格式化后的时间字符串
        /// @note
        std::string getNowtime()
        {
            std::tm local = GetLocal();
            std::ostringstream oss;
            oss << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
            return oss.str();
        }

        /// @brief      获取当前日期
        /// @details    返回当前日期的格式化字符串（形如 yyyy-m-d-logs）
        /// @return     格式化后的日期字符串
        /// @note
        std::string getNowDay()
        {
            // 现在的时间的时间戳
            std::tm local = GetLocal();

            // tm_year 从 1900 年开始算
            int year = local.tm_year + 1900;
            // tm_mon 范围是 0~11
            int month = local.tm_mon + 1;
            // 1~31
            int day = local.tm_mday;

            return std::to_string(year) + "-" + std::to_string(month) + "-" + std::to_string(day);
        }

    } // namespace Time

    // ── 日志引擎：读写锁 + 常开文件 + 批量落盘（内部实现）──────────────────────
    // 目标：
    //   1) 多线程同时打日志时，整行一次性写出，不会互相穿插成「糊在一团」
    //   2) 不因打印拖慢业务：级别过滤零成本、文件常开、按批落盘、控制台可关闭
    namespace
    {
        /// @brief 本库是否以调试模式构建
        /// @details Debug 配置由 CMake 注入 UTILS_DEBUG_BUILD；MSVC Debug 另有 _DEBUG；
        ///          GCC/Clang 调试构建通常不定义 NDEBUG
        constexpr bool kDebugBuild =
#if defined(UTILS_DEBUG_BUILD) || defined(_DEBUG) || !defined(NDEBUG)
            true;
#else
            false;
#endif

        /// @brief 当前日志级别
        /// @note 调试构建默认 Debug（调试信息直接可见），正式发布默认 Info（少打日志）
        std::atomic<int>& LogLevelRef()
        {
            static std::atomic<int> level{static_cast<int>(kDebugBuild ? LogLevel::Debug : LogLevel::Info)};
            return level;
        }

        /// @brief 控制台输出开关
        /// @note 原子量：只写文件时可关掉控制台，省掉终端 I/O
        std::atomic<bool>& ConsoleEnabledRef()
        {
            static std::atomic<bool> enabled{true};
            return enabled;
        }

        /// @brief 控制台写锁：保证整行不被其他线程打断
        std::mutex& ConsoleMutexRef()
        {
            static std::mutex mtx;
            return mtx;
        }

        /// @brief 级别名称：统一补齐到 5 字符，日志列对齐更好读
        /// @param[in] level 日志级别
        /// @return 固定宽度的级别字符串
        const char* LevelTag(LogLevel level)
        {
            switch (level)
            {
            case LogLevel::Debug:
                return "DEBUG";
            case LogLevel::Info:
                return "INFO ";
            case LogLevel::Warn:
                return "WARN ";
            case LogLevel::Error:
                return "ERROR";
            }
            return "INFO ";
        }

        /// @brief 级别名称（不补空格，用于启动信息等场合）
        /// @param[in] level 日志级别
        /// @return 级别名称
        const char* LevelName(LogLevel level)
        {
            switch (level)
            {
            case LogLevel::Debug:
                return "DEBUG";
            case LogLevel::Info:
                return "INFO";
            case LogLevel::Warn:
                return "WARN";
            case LogLevel::Error:
                return "ERROR";
            }
            return "INFO";
        }

        /// @brief 当前线程号：多线程日志里用于区分是哪个线程写的
        /// @return 线程号（Windows 为系统线程 ID，其它平台取线程 ID 的哈希低位）
        unsigned long long CurrentThreadId()
        {
#ifdef _WIN32
            return static_cast<unsigned long long>(GetCurrentThreadId());
#else
            return static_cast<unsigned long long>(std::hash<std::thread::id>{}(std::this_thread::get_id()) & 0xFFFFu);
#endif
        }

        /// @brief 生成带毫秒的时间戳
        /// @return 形如 2026-11-30 08:04:15.123
        std::string FormatTimestamp()
        {
            using namespace std::chrono;

            const auto now = system_clock::now();
            const std::time_t seconds = system_clock::to_time_t(now);
            const long long millis = duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000;

            std::tm local{};
            Time::PushTimeToLocal(local, seconds);

            char buffer[32] = {0};
            std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d.%03d", local.tm_year + 1900,
                          local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec,
                          static_cast<int>(millis));
            return buffer;
        }

        /// @brief 控制台是否接在终端上
        /// @return 接终端返回 true；输出被重定向到文件/管道时返回 false
        /// @note 只有接终端才逐行 flush（保证可见）；重定向时保持缓冲，避免每条一次系统调用
        bool ConsoleIsTerminal()
        {
#ifdef _WIN32
            static const bool terminal = _isatty(_fileno(stdout)) != 0;
#else
            static const bool terminal = isatty(STDOUT_FILENO) != 0;
#endif
            return terminal;
        }

        /// @brief 组装一行完整日志
        /// @details 格式：[时间(毫秒)][级别][服务名][线程号] 消息
        /// @param[in] level 日志级别
        /// @param[in] msg   消息正文
        /// @return 不含换行符的整行文本
        std::string BuildLogLine(LogLevel level, const std::string& msg)
        {
            return "[" + FormatTimestamp() + "][" + LevelTag(level) + "][" + ServiceID::serviceName() +
                   "][tid:" + std::to_string(CurrentThreadId()) + "] " + msg;
        }

        /// @brief 把整行写到控制台（调用方已持独占锁，保证多线程不交错）
        /// @param[in] line  完整行
        /// @param[in] level 日志级别（ERROR 走 stderr）
        void WriteConsoleLine(const std::string& line, LogLevel level)
        {
            std::ostream& out = (level == LogLevel::Error) ? std::cerr : std::cout;
            out.write(line.data(), static_cast<std::streamsize>(line.size()));
            out.put('\n');

            // 终端逐行刷新保证可见；调试构建即使重定向也逐行刷新（调试信息不能被缓冲吞掉）；
            // 正式发布且已重定向时保持缓冲，避免每条都触发一次系统调用
            if (level == LogLevel::Error || kDebugBuild || ConsoleIsTerminal())
            {
                out.flush();
            }
        }

        /// @brief 统一出口：级别过滤 → 组装 → 控制台 + 文件（两个接收端各自加锁）
        /// @param[in] level 日志级别
        /// @param[in] msg   消息正文
        void Emit(LogLevel level, const std::string& msg)
        {
            if (static_cast<int>(level) < LogLevelRef().load(std::memory_order_relaxed))
            {
                return; // 低于当前级别：直接丢弃，连时间戳/服务名都不拼
            }

            const std::string line = BuildLogLine(level, msg); // 格式化放在锁外，缩短临界区

            if (ConsoleEnabledRef().load(std::memory_order_relaxed))
            {
                std::lock_guard<std::mutex> consoleLock(ConsoleMutexRef()); // 整行原子写控制台
                WriteConsoleLine(line, level);
            }

            // 日志文件由 Utils::File 模块负责：内部持有自己的读写锁
            File::Out::appendLogLine(line, level == LogLevel::Error);
        }
    } // namespace

    /// @brief      库本体是否以调试模式构建
    ReturnCode debugBuild()
    {
        return kDebugBuild ? ReturnCode::Success : ReturnCode::Inactive;
    }

    /// @brief      库本体的构建模式名称
    const char* buildMode()
    {
        return kDebugBuild ? "Debug" : "Release";
    }

    /// @brief      初始化
    /// @details    初始化控制台，并注册退出相关的回调
    /// @warning    应在程序启动早期调用
    /// @note
    void init()
    {
        // 退出事件 / 信号处理统一由 Exit 模块安装
        Exit::init();

        // 设置控制台的编码格式
        SetConsoleOutputCP(CP_UTF8);

        // 微服务编号：从 service.txt 读取，不再在代码里写死
        // 找不到文件不算错误：沿用默认编号，并把原因提示到日志里，方便部署时排查
        // 若调用方在 init() 之前已自行 loadServiceConfig(指定路径)，这里不再用默认文件覆盖
        ServiceID::ServiceConfig serviceConfig = ServiceID::currentServiceConfig();
        bool serviceLoaded = serviceConfig.fromFile;
        if (!serviceLoaded)
        {
            const ReturnCode loadResult = ServiceID::loadServiceConfig();
            serviceLoaded = (loadResult == ReturnCode::Success);
            serviceConfig = ServiceID::currentServiceConfig();
        }
        const std::string serviceIdText = std::to_string(static_cast<int>(serviceConfig.id));
        if (serviceLoaded)
        {
            Out::outMsg("service: id=" + serviceIdText + " name=" + ServiceID::serviceName() + "（来源 " +
                        serviceConfig.file + "）");
        }
        else
        {
            Out::outMsg(std::string("service: 未加载 ") + ServiceID::kServiceConfigFile + "，沿用默认 id=" +
                        serviceIdText + " name=" + ServiceID::serviceName() + "（原因：" + serviceConfig.error + "）");
        }

        // 版本自述：控制台里能直接看出「哪一版 + 哪种构建 + 当前日志级别」
        // UTILS_VERSION 由 CMakeLists.txt 的 target_compile_definitions 注入
#ifndef UTILS_VERSION
#define UTILS_VERSION "unknown"
#endif
        Out::outMsg(std::string("Utils version ") + UTILS_VERSION + " (" + buildMode() +
                    " build, log level=" + LevelName(Out::logLevel()) + ")");
    }



    /// @namespace  Out
    /// @brief      输出子模块
    /// @details    统一控制台与网络的输出接口
    /// @note
    namespace Out
    {

        /// @brief      输出信息
        /// @details    普通信息输出（INFO 级别）
        /// @param[in] msg 输出内容
        /// @note
        void outMsg(const std::string msg)
        {
            Emit(LogLevel::Info, msg);
        }

        /// @brief      输出错误信息
        /// @details    错误信息输出（ERROR 级别：强制落盘，并走 stderr）
        /// @param[in] msg 输出内容
        /// @note
        void outErr(const std::string msg)
        {
            Emit(LogLevel::Error, msg);
        }

        /// @brief      输出警告信息
        /// @param[in] msg 输出内容
        /// @note
        void outWarn(const std::string msg)
        {
            Emit(LogLevel::Warn, msg);
        }

        /// @brief      输出调试信息
        /// @param[in] msg 输出内容
        /// @note       调试构建默认级别为 Debug（会输出）；正式发布默认 Info（被丢弃）
        void outDebug(const std::string msg)
        {
            Emit(LogLevel::Debug, msg);
        }

        /// @brief      带源码位置的调试输出
        /// @details    日志里追加 `文件名:行号`；UTILS_DEBUG_LOG 宏会自动传入 __FILE__/__LINE__
        /// @param[in] file 文件名
        /// @param[in] line 行号
        /// @param[in] msg  消息正文
        void outDebugAt(const char* file, int line, const std::string msg)
        {
            std::string where = "?";
            if (file != nullptr && *file != '\0')
            {
                const std::filesystem::path path(file);
                where = path.filename().string();
                if (where.empty())
                {
                    where = file;
                }
            }
            Emit(LogLevel::Debug, where + ":" + std::to_string(line) + " " + msg);
        }

        /// @brief      网络输出
        /// @details    网络部分输出
        /// @param[in] msg_id 消息全局唯一ID
        /// @param[in] msg 消息内容
        /// @warning
        /// @note
        void outNetMsg(unsigned long long msg_id, std::string msg)
        {
            Emit(LogLevel::Info, "[信息ID:" + std::to_string(msg_id) + "]" + msg);
        }

        /// @brief      设置日志级别
        void setLogLevel(LogLevel level)
        {
            LogLevelRef().store(static_cast<int>(level), std::memory_order_relaxed);
        }

        /// @brief      获取当前日志级别
        LogLevel logLevel()
        {
            return static_cast<LogLevel>(LogLevelRef().load(std::memory_order_relaxed));
        }

        /// @brief      开关控制台输出
        void setConsoleEnabled(bool enabled)
        {
            ConsoleEnabledRef().store(enabled, std::memory_order_relaxed);
        }

        /// @brief      控制台输出是否开启
        ReturnCode consoleEnabled()
        {
            return ConsoleEnabledRef().load(std::memory_order_relaxed) ? ReturnCode::Success : ReturnCode::Inactive;
        }

        /// @brief      立即把日志刷入磁盘（等价于 File::Out::flushLog()）
        void flush()
        {
            File::Out::flushLog();
        }
    } // namespace Out

} // namespace Utils
