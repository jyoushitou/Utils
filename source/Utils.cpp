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

        /// @brief 日志引擎的共享状态
        /// @details 用 shared_mutex 保护：写日志取独占锁，查询/落盘取共享或独占锁
        struct LogState
        {
            std::shared_mutex mtx;   ///< 读写锁：写日志独占，读状态可共享
            std::ofstream file;      ///< 常开的日志文件：避免每条日志都开关文件
            std::string filePath;    ///< 当前日志文件完整路径
            std::string dir;         ///< 当前日志目录（用于感知 setLogsDir 变更）
            std::string fileDate;    ///< 当前文件对应的日期，用于跨天自动换文件
            bool dirReady = false;   ///< 目录是否已创建（避免每条日志都 create_directories）
            std::size_t pending = 0; ///< 距上次落盘写入的行数
        };

        /// @brief 取日志引擎的全局状态
        LogState& GetLogState()
        {
            static LogState state;
            return state;
        }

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
            const long long millis =
                duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000;

            std::tm local{};
            Time::PushTimeToLocal(local, seconds);

            char buffer[32] = {0};
            std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                          local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
                          local.tm_hour, local.tm_min, local.tm_sec, static_cast<int>(millis));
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

        /// @brief 确保日志目录与当天日志文件已就绪（调用方持独占锁）
        /// @param[in,out] state 日志引擎状态
        /// @return 文件可用返回 true
        /// @note 目录只在变化时创建一次；文件跨天时自动关闭重开
        bool EnsureLogFileLocked(LogState& state)
        {
            // 目录被 setLogsDir 改过：旧文件关闭，后续重新建目录/重开文件
            if (state.dir != File::logsdir)
            {
                state.dir = File::logsdir;
                state.filePath.clear();
                state.fileDate.clear();
                state.dirReady = false;
                if (state.file.is_open())
                {
                    state.file.close();
                }
            }

            if (!state.dirReady)
            {
                std::error_code ec;
                std::filesystem::create_directories(state.dir, ec);
                state.dirReady = true; // 创建失败也标记，避免每条日志都重试一次昂贵的系统调用
            }

            const std::string date = Time::getNowDay();
            if (!state.file.is_open() || state.fileDate != date)
            {
                if (state.file.is_open())
                {
                    state.file.close();
                }
                state.fileDate = date;
                state.filePath = state.dir + "/" + date + "-logs.txt";
                state.file.open(state.filePath.c_str(), std::ios::out | std::ios::app | std::ios::binary);
                state.pending = 0;
            }
            return state.file.is_open();
        }

        /// @brief 追加一行到日志文件（调用方持独占锁）
        /// @param[in,out] state      日志引擎状态
        /// @param[in]     line       完整行
        /// @param[in]     forceFlush 是否强制落盘（ERROR 级别强制，保证崩溃前不丢）
        void AppendLogLineLocked(LogState& state, const std::string& line, bool forceFlush)
        {
            if (!EnsureLogFileLocked(state))
            {
                return;
            }

            state.file.write(line.data(), static_cast<std::streamsize>(line.size()));
            state.file.put('\n');
            ++state.pending;

            // 批量落盘：正式发布每 128 行一次；调试构建逐行落盘，保证崩溃前每条都在文件里
            // ERROR 无论哪种构建都立即落盘
            constexpr std::size_t kFlushEvery = kDebugBuild ? 1 : 128;
            if (forceFlush || state.pending >= kFlushEvery)
            {
                state.file.flush();
                state.pending = 0;
            }
        }

        /// @brief 统一出口：级别过滤 → 组装 → 加锁 → 控制台 + 文件
        /// @param[in] level 日志级别
        /// @param[in] msg   消息正文
        void Emit(LogLevel level, const std::string& msg)
        {
            if (static_cast<int>(level) < LogLevelRef().load(std::memory_order_relaxed))
            {
                return; // 低于当前级别：直接丢弃，连时间戳/服务名都不拼
            }

            const std::string line = BuildLogLine(level, msg); // 格式化放在锁外，缩短临界区

            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx); // 写锁：整行原子写出
            if (ConsoleEnabledRef().load(std::memory_order_relaxed))
            {
                WriteConsoleLine(line, level);
            }
            AppendLogLineLocked(state, line, level == LogLevel::Error);
        }
    } // namespace

    /// @brief      库本体是否以调试模式构建
    bool debugBuild()
    {
        return kDebugBuild;
    }

    /// @brief      库本体的构建模式名称
    const char* buildMode()
    {
        return kDebugBuild ? "Debug" : "Release";
    }

    /// @namespace  Exit
    /// @brief      退出子模块
    /// @details    统一管理程序的优雅退出流程
    /// @note
    namespace Exit
    {

        /// @brief      退出标志
        /// @details    标识是否已触发退出
        /// @note
        inline std::atomic<bool> exit_flag(false);
        /// @brief      防止多次调用
        /// @details    保证退出流程仅执行一次
        /// @note
        inline std::atomic<bool> exit_called(false);
        /// @brief      运行标志
        /// @details    标识服务当前是否正在运行
        /// @note
        inline std::atomic<bool> running(true);
#ifdef _WIN32
        /// @brief      退出事件
        /// @details    统一退出事件：主线程 waitExit() 阻塞等待
        /// @note
        inline HANDLE exit_event = nullptr;

        /// @brief      Windows 控制台关闭事件处理
        /// @details    响应控制台关闭等系统事件
        /// @param[in] ctrlType 控制台事件类型
        /// @return    处理成功返回 TRUE
        /// @note
        BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType);
#else
        /// @brief      退出互斥锁
        /// @details    保护退出条件变量
        /// @note
        inline std::mutex exit_mutex;
        /// @brief      退出条件变量
        /// @details    用于唤醒等待退出的线程
        /// @note
        inline std::condition_variable exit_cv;
        /// @brief      退出信号标志
        /// @details    标识是否已发出退出信号
        /// @note
        inline bool exit_signaled = false;
#endif

        /// @brief      停止回调列表
        /// @details    保存所有已注册的停止回调
        /// @note
        inline std::vector<std::function<void()>> stop_callbacks;
        /// @brief      回调互斥锁
        /// @details    保护停止回调列表的互斥锁
        /// @note
        inline std::mutex callbacks_mutex;

        /// @brief      注册停止回调
        /// @details    注册退出时需要回调的停止服务函数
        /// @param[in] cb 停止服务的回调函数
        /// @note
        void registerStopCallback(std::function<void()> cb)
        {
            std::lock_guard<std::mutex> lock(callbacks_mutex);
            stop_callbacks.push_back(std::move(cb));
        }

        /// @brief      统一退出函数
        /// @details    执行优雅退出的完整流程
        /// @warning    应保证在退出过程中不被重复调用
        /// @note
        void gracefulShutdown()
        {

            bool expected = false;

            if (exit_called.compare_exchange_strong(expected, true))
            {
                Out::outMsg("收到退出信号，正在停止服务器...");

                exit_flag = true;

                running = false;

                // 遍历所有已注册的停止回调（每个服务只注册一个汇总回调）
                std::vector<std::function<void()>> callbacks;
                {
                    std::lock_guard<std::mutex> lock(callbacks_mutex);
                    callbacks = stop_callbacks;
                }
                for (auto& cb : callbacks)
                {
                    if (cb)
                        cb();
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

        /// @brief      阻塞等待退出信号
        /// @details    阻塞当前线程直至收到退出信号
        /// @note
        void waitExit()
        {
#ifdef _WIN32
            if (!exit_event)
                exit_event = CreateEvent(nullptr, TRUE, FALSE, nullptr);
            WaitForSingleObject(exit_event, INFINITE);
#else
            while (running.load())
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
#endif
        }

        /// @brief      主动触发退出
        /// @details    由外部主动发起的退出请求
        /// @note
        void recviceExit()
        {
            gracefulShutdown();
        }

        /// @brief      信号处理函数
        /// @details    按键/信号触发时的处理逻辑
        /// @param[in] sig 信号编号
        /// @note       POSIX 的 `signal()` 要求 `void(int)` 签名：
        ///             写成 `void()` 在 Linux 上是硬错误（invalid conversion），
        ///             在 Windows 上因为走 `SetConsoleCtrlHandler` 不会用到它，所以一直没暴露
        void onsignal(int sig)
        {
            (void)sig;
            gracefulShutdown();
        }

#ifdef _WIN32
        /// @brief      Windows 控制台关闭事件处理
        /// @details    响应控制台关闭等系统事件
        /// @param[in] ctrlType 控制台事件类型
        /// @return    处理成功返回 TRUE
        /// @note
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
    } // namespace Exit

    /// @brief      初始化
    /// @details    初始化控制台，并注册退出相关的回调
    /// @warning    应在程序启动早期调用
    /// @note
    void init()
    {
#ifdef _WIN32

        // 检验退出事件是否已创建，未创建时手动重置
        if (!Exit::exit_event)
            // 手动重置
            Exit::exit_event = CreateEvent(nullptr, TRUE, FALSE, nullptr);
        // 设置控制台的编码格式
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCtrlHandler(Exit::ConsoleCtrlHandler, TRUE);
#else
        // Linux/macOS：注册信号处理器，Ctrl+C 或 kill 时触发优雅退出
        std::signal(SIGINT, Exit::onsignal);
        std::signal(SIGTERM, Exit::onsignal);
        // 可选：忽略 SIGPIPE 防止写入已关闭 socket 导致进程崩溃
        std::signal(SIGPIPE, SIG_IGN);
#endif

        // 微服务编号：从 service.txt 读取，不再在代码里写死
        // 找不到文件不算错误：沿用默认编号，并把原因提示到日志里，方便部署时排查
        // 若调用方在 init() 之前已自行 loadServiceConfig(指定路径)，这里不再用默认文件覆盖
        ServiceID::ServiceConfig serviceConfig = ServiceID::currentServiceConfig();
        bool serviceLoaded = serviceConfig.fromFile;
        if (!serviceLoaded)
        {
            serviceLoaded = ServiceID::loadServiceConfig();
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
            Out::outMsg(std::string("service: 未加载 ") + ServiceID::kServiceConfigFile + "，沿用默认 id=" + serviceIdText +
                        " name=" + ServiceID::serviceName() + "（原因：" + serviceConfig.error + "）");
        }

        // 版本自述：控制台里能直接看出「哪一版 + 哪种构建 + 当前日志级别」
        // UTILS_VERSION 由 CMakeLists.txt 的 target_compile_definitions 注入
#ifndef UTILS_VERSION
#define UTILS_VERSION "unknown"
#endif
        Out::outMsg(std::string("Utils version ") + UTILS_VERSION + " (" + buildMode() + " build, log level=" +
                    LevelName(Out::logLevel()) + ")");
    }

    /// @namespace  File
    /// @brief      文件子模块
    /// @details    负责日志与普通文件的读写
    /// @note
    namespace File
    {
        /// @brief      设置自定义的日志文件目录
        /// @details    修改日志文件存放目录；会关闭当前日志文件，下次写入时按新目录重开
        /// @param[in] dir 日志目录路径
        /// @warning    须保证目录已存在或可创建
        /// @note       加写锁，避免与正在写日志的线程改同一份状态
        void setLogsDir(const std::string dir)
        {
            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx);
            logsdir = dir;
            state.dir.clear(); // 清空后，下一次写日志会重新建目录/重开文件
            state.filePath.clear();
            state.fileDate.clear();
            state.dirReady = false;
            state.pending = 0;
            if (state.file.is_open())
            {
                state.file.close();
            }
        }

        /// @brief 检查是否有对应的目录（不存在则创建）
        /// @param[in] dir 检查的目录
        void createDir(std::string dir)
        {
            std::error_code ec;
            std::filesystem::create_directories(dir, ec);
        }

        /// @brief      追加写入文件
        /// @details    以追加方式向指定文件写入内容
        /// @param[in] addr 文件路径
        /// @param[in] msg  待写入内容
        /// @return     写入成功返回 true，否则返回 false
        /// @note
        bool outFileAdd(const std::string addr, const std::string msg)
        {
            // 默认打开模式是覆盖写
            std::ofstream out(addr.c_str(), std::ios::app);
            if (!out)
            {
                std::cerr << "打开文件失败" << std::endl;
                return 1;
            }
            out << msg << std::endl;
            out.close();
            return 0;
        }

        /// @brief      写入日志
        /// @details    把消息原样追加到当天日志文件（不加时间戳/前缀；要格式化请用 Out::outMsg）
        /// @param[in] msg 日志内容
        /// @note       与 Out 共用同一把读写锁，保证一行不会被别的线程截断
        void outLog(const std::string msg)
        {
            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx);
            AppendLogLineLocked(state, msg, false);
        }

        /// @brief      立即把日志缓冲区刷入磁盘
        /// @details    正常按批落盘（每 128 行，ERROR 立即落盘），需要「写完立刻可见」时调用
        /// @note       退出流程会自动调用
        void flushLog()
        {
            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx);
            if (state.file.is_open())
            {
                state.file.flush();
            }
            state.pending = 0;
        }

        /// @brief      关闭日志文件
        /// @details    先 flush 再关闭；下次写日志时自动重新打开
        void closeLog()
        {
            LogState& state = GetLogState();
            std::unique_lock<std::shared_mutex> lock(state.mtx);
            if (state.file.is_open())
            {
                state.file.flush();
                state.file.close();
            }
            state.pending = 0;
            state.fileDate.clear();
        }

        /// @brief      获取当前日志文件路径
        /// @return     形如 `logs/2026-11-30-logs.txt`；尚未写入过日志时返回将要使用的路径
        /// @note       用共享读锁：多个线程同时查询不会互相阻塞
        std::string currentLogFile()
        {
            LogState& state = GetLogState();
            std::string dir;
            {
                std::shared_lock<std::shared_mutex> lock(state.mtx);
                if (state.file.is_open() && !state.filePath.empty())
                {
                    return state.filePath;
                }
                dir = logsdir;
            }
            return dir + "/" + Time::getNowDay() + "-logs.txt";
        }
    } // namespace File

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
        bool consoleEnabled()
        {
            return ConsoleEnabledRef().load(std::memory_order_relaxed);
        }

        /// @brief      立即把日志刷入磁盘（等价于 File::flushLog()）
        void flush()
        {
            File::flushLog();
        }
    } // namespace Out

    /// @namespace  String
    /// @brief      字符串子模块
    /// @details    提供字符串分词等相关工具
    /// @note
    namespace String
    {
        /// @brief      数据分词
        /// @details    按指定分隔符切分字符串
        /// @param[in] str  待切分的字符串
        /// @param[in] post 起始位置
        /// @param[in] c    分隔字符
        /// @return     切分后的字符串集合
        /// @warning    当前函数体为空，尚未实现
        /// @note
        std::vector<std::string> split(const std::string& str, const int& post, const char& c)
        {
            std::vector<std::string> returnVector;
            std::string temp;

            // post 作为起始位置：负数按 0 处理，避免 signed/unsigned 混用
            const std::size_t start = (post > 0) ? static_cast<std::size_t>(post) : 0;

            for (std::size_t i = start; i < str.size(); ++i)
            {
                if (str[i] == c)
                {
                    returnVector.push_back(temp);
                    temp.clear();
                }
                else
                {
                    temp += str[i];
                }
            }

            // 收尾：最后一个分隔符之后的词也要加入
            returnVector.push_back(temp);
            return returnVector;
        }

    } // namespace String
} // namespace Utils
