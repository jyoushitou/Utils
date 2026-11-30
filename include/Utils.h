/// @file        Utils.h
/// @brief       I/O、时间、优雅退出
/// @author      jyoushitou
/// @date        2026-09-16
/// @copyright   Copyright (c) 2026

// 防止重复包含
#pragma once

#include <functional>

#include "Message.h"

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
    /// @brief      当前服务器ID
    /// @details    存储本服务进程的全局唯一ID
    /// @note       使用原子属性
    /// @warning    动态库场景必须带导出宏，否则使用方链接时找不到符号
    extern Utils_API std::atomic<ServiceID> serviceID;

    // ── 微服务编号：从配置文件读取，不在代码里写死 ─────────────────────────────

    /// @brief      默认的服务配置文件名
    /// @details    放在「当前工作目录」或「可执行文件所在目录」即可被 init() 自动读取
    /// @note       编号写在文件里，换部署环境只需改文件，不用重新编译
    inline constexpr const char* kServiceConfigFile = "service.txt";

    /// @brief      服务配置快照
    /// @details    记录编号从哪个文件读来、当时配置了什么，便于日志输出与排查
    struct ServiceConfig
    {
        ServiceID id = ServiceID::Test; ///< 当前生效的服务编号
        std::string name;               ///< 配置里的服务名；为空表示未显式配置
        std::string file;               ///< 实际读取到的配置文件路径；为空表示未读到
        bool fromFile = false;          ///< 当前生效的编号是否来自配置文件（成功加载过就为 true）
        std::string error;              ///< 失败原因；成功时为空
    };

    /// @brief      从配置文件读取服务编号
    /// @details    读取 id / name 两项并写入全局 serviceID，实现「编号不写死」
    /// @param[in]  path 配置文件路径；留空则按默认顺序查找
    /// @return     读取并解析成功返回 true；失败时保持原有编号不变
    /// @note       默认查找顺序：当前工作目录 → 可执行文件目录 → 可执行文件目录/config
    Utils_API bool loadServiceConfig(const std::string& path = "");

    /// @brief      获取当前服务配置快照
    /// @return     最近一次加载结果；从未加载时 fromFile 为 false、error 说明原因
    Utils_API ServiceConfig currentServiceConfig();

    /// @brief      获取当前服务名
    /// @details    优先用配置里的 name，其次用内置枚举名，最后回退成 "ID:<编号>"
    /// @return     可直接用于日志显示的服务名称
    Utils_API std::string serviceName();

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
    /// @details    Debug 配置（UTILS_DEBUG_BUILD / _DEBUG / 未定义 NDEBUG）返回 true
    /// @return     调试构建返回 true，正式发布返回 false
    /// @note       这是「库」的构建模式；使用方可用下面的宏判断「自己」的构建模式
    Utils_API bool debugBuild();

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

    /// @namespace  Exit
    /// @brief      退出子模块
    /// @details    统一管理程序的优雅退出流程
    /// @note
    namespace Exit
    {
        /// @brief      注册停止回调
        /// @details    注册退出时需要回调的停止服务函数
        /// @param[in] cb 停止服务的回调函数
        /// @note
        Utils_API void registerStopCallback(std::function<void()> cb);

        /// @brief      统一退出函数
        /// @details    执行优雅退出的完整流程
        /// @warning    应保证在退出过程中不被重复调用
        /// @note
        Utils_API void gracefulShutdown();

        /// @brief      信号处理函数
        /// @details    按键/信号触发时的处理逻辑
        /// @param[in] sig 信号编号
        /// @note
        Utils_API void onsignal();

        /// @brief      清理资源
        /// @details    释放退出过程中占用的资源
        /// @warning    TODO
        Utils_API void cleanUp();

        /// @brief      阻塞等待退出信号
        /// @details    阻塞当前线程直至收到退出信号
        /// @note
        Utils_API void waitExit();

        /// @brief      主动触发退出
        /// @details    由外部主动发起的退出请求
        /// @note
        Utils_API void recviceExit();
    } // namespace Exit

    /// @namespace  File
    /// @brief      文件子模块
    /// @details    负责日志与普通文件的读写
    /// @note
    namespace File
    {
        /// @brief      日志的写入路径
        /// @details    日志文件存放的目录
        /// @note       含 inline 的变量每个翻译单元各有一份，无需导出宏
        inline std::string logsdir = "logs";

        /// @brief      设置自定义的日志文件目录
        /// @details    修改日志文件存放目录
        /// @param[in] dir 日志目录路径
        /// @warning    须保证目录已存在或可创建
        /// @note
        Utils_API void setLogsDir(const std::string dir);

        /// @brief      检查日志目录
        /// @details    检查是否有logs文件夹，没有则创建
        /// @return     目录可用返回 true，否则返回 false
        /// @note
        Utils_API void createDir(std::string dir);

        /// @brief      追加写入文件
        /// @details    以追加方式向指定文件写入内容
        /// @param[in] addr 文件路径
        /// @param[in] msg  待写入内容
        /// @return     写入成功返回 true，否则返回 false
        /// @note
        Utils_API bool outFileAdd(const std::string addr, const std::string msg);
        /// @brief      覆写文件
        /// @details    以覆盖方式向指定文件写入内容
        /// @param[in] addr 文件路径
        /// @param[in] msg  待写入内容
        /// @return     写入成功返回 true，否则返回 false
        /// @note
        Utils_API bool outFileWirte(const std::string addr, const std::string msg);

        /// @brief      写入日志
        /// @details    将消息写入日志文件
        /// @param[in] msg 日志内容
        /// @note
        Utils_API void outLog(const std::string msg);

        /// @brief      立即把日志缓冲区刷入磁盘
        /// @details    正常运行时日志按批落盘（每 128 行、以及每条 ERROR 都会落盘），
        ///             需要「写完马上能在文件里看到」时调用本函数
        /// @note       退出流程会自动调用，平时无需手动调用
        Utils_API void flushLog();

        /// @brief      关闭日志文件
        /// @details    先 flush 再关闭；下次写日志时会自动重新打开
        Utils_API void closeLog();

        /// @brief      获取当前日志文件路径
        /// @return     形如 `logs/2026-11-30-logs.txt`；尚未写入过日志时返回将要使用的路径
        Utils_API std::string currentLogFile();
    } // namespace File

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
        Utils_API bool consoleEnabled();

        /// @brief      立即把日志刷入磁盘（等价于 File::flushLog()）
        Utils_API void flush();
    } // namespace Out

    /// @namespace  String
    /// @brief      字符串子模块
    /// @details    提供字符串分词等相关工具
    /// @note
    namespace String
    {
        /// @brief      数据分词
        /// @details    按指定分隔符切分字符串，默认以 | 为区分
        /// @param[in] str  待切分的字符串
        /// @param[in] post 起始位置
        /// @param[in] c    分隔字符
        /// @return     切分后的字符串集合
        /// @warning    分隔符参数默认值存在书写问题，使用前请确认
        /// @note
        Utils_API std::vector<std::string> split(const std::string& str = "", const int& post = 0, const char& c = '|');
    } // namespace String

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
