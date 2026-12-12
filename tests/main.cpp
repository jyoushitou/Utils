#include "Utils.h"
#include "ServiceID.h" // 2.0 起服务ID统一在 Utils::ServiceID 命名空间（不再有 Message.h 与全局枚举）
#include <iostream>
#include <atomic>
#include <fstream>
#include <filesystem>
#include <string>
#include <thread>
#include <chrono>
#include <regex>
#include <vector>

// Utils::ServiceID::serviceID 由库本体（source/ServiceID.cpp）定义并导出，这里不再重复定义，
// 否则静态库链接会出现重复符号、动态库链接会出现 C4273 链接不一致。
// 测试里按需改值即可： Utils::ServiceID::serviceID = Utils::ServiceID::Test;

// ── 自动化用例：微服务编号从 service.txt 读取 ──────────────────────────────
// 用显式计数代替 assert，保证 Release（NDEBUG）下也真正参与校验
static int g_failedCount = 0;

/// @brief 记录一条断言结果
/// @param[in] condition 是否通过
/// @param[in] what      用例说明
static void Check(bool condition, const std::string& what)
{
    if (condition)
    {
        std::cout << "[PASS] " << what << std::endl;
    }
    else
    {
        ++g_failedCount;
        std::cout << "[FAIL] " << what << std::endl;
    }
}

/// @brief 用指定内容覆盖写一个文本文件
/// @param[in] path    文件路径
/// @param[in] content 文件内容（按字节写入，便于构造 BOM/CRLF 用例）
static void WriteTextFile(const std::string& path, const std::string& content)
{
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << content;
}

/// @brief 测试微服务编号配置：各种文件格式、缺文件、非法内容、默认搜索
void testServiceConfig()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of service config in Utils" << std::endl;
    std::cout << "===================" << std::endl;

    const std::string caseFile = "service-case.txt";          // 用例专用临时文件
    const std::string defaultFile = Utils::ServiceID::kServiceConfigFile; // 默认文件名 service.txt

    // 1) 标准 key=value（配置里自定义名字）
    WriteTextFile(caseFile, "# 微服务编号\nid = 21\nname = Payment\n");
    Check(Utils::ServiceID::loadServiceConfig(caseFile), "读取 id=21 name=Payment");
    Check(static_cast<int>(Utils::ServiceID::serviceID.load()) == 21, "全局 serviceID 更新为 21");
    Check(Utils::ServiceID::serviceName() == "Payment", "serviceName() 返回配置名 Payment");
    Check(Utils::ServiceID::currentServiceConfig().fromFile, "currentServiceConfig().fromFile 为 true");

    // 2) 冒号分隔 + 下划线键名 + 行尾注释
    WriteTextFile(caseFile, "service_id: 9   # 服务控制台\nservice-name = ServiceConsole\n");
    Check(Utils::ServiceID::loadServiceConfig(caseFile), "读取 service_id=9 / service-name=ServiceConsole");
    Check(static_cast<int>(Utils::ServiceID::serviceID.load()) == 9 && Utils::ServiceID::serviceName() == "ServiceConsole",
          "编号 9 名称 ServiceConsole");

    // 3) 只写一行数字
    WriteTextFile(caseFile, "12\n");
    Check(Utils::ServiceID::loadServiceConfig(caseFile), "只写一行数字 12");
    Check(static_cast<int>(Utils::ServiceID::serviceID.load()) == 12, "编号解析为 12");

    // 4) 只写一行内置服务名
    WriteTextFile(caseFile, "Blog\n");
    Check(Utils::ServiceID::loadServiceConfig(caseFile), "只写一行名字 Blog");
    Check(static_cast<int>(Utils::ServiceID::serviceID.load()) == 13 && Utils::ServiceID::serviceName() == "Blog",
          "名字 Blog 自动推出编号 13");

    // 5) UTF-8 BOM + CRLF（记事本保存的典型形态）
    WriteTextFile(caseFile, "\xEF\xBB\xBFid = 3\r\nname = Registry\r\n");
    Check(Utils::ServiceID::loadServiceConfig(caseFile), "带 BOM 与 CRLF 的文件");
    Check(static_cast<int>(Utils::ServiceID::serviceID.load()) == 3 && Utils::ServiceID::serviceName() == "Registry",
          "编号 3 名称 Registry");

    // 6) 文件不存在：返回 false，且不改变已有编号
    Check(!Utils::ServiceID::loadServiceConfig("no-such-service.txt"), "文件不存在时返回 false");
    Check(static_cast<int>(Utils::ServiceID::serviceID.load()) == 3, "失败时保持原编号 3");

    // 7) 非法内容：返回 false，且不改变已有编号
    WriteTextFile(caseFile, "id = abc\n");
    Check(!Utils::ServiceID::loadServiceConfig(caseFile), "非法编号返回 false");
    Check(static_cast<int>(Utils::ServiceID::serviceID.load()) == 3, "非法内容时保持原编号 3");

    // 8) 默认搜索：当前目录下的 service.txt（临时创建，测完恢复现场）
    const bool hadDefault = std::filesystem::exists(defaultFile);
    const std::string backupFile = defaultFile + ".testbak";
    if (hadDefault)
    {
        std::filesystem::rename(defaultFile, backupFile);
    }
    WriteTextFile(defaultFile, "id = 11\n");
    Check(Utils::ServiceID::loadServiceConfig(), "留空路径时自动找到 service.txt");
    Check(Utils::ServiceID::currentServiceConfig().file == defaultFile, "默认搜索命中当前目录的 service.txt");
    std::filesystem::remove(defaultFile);
    if (hadDefault)
    {
        std::filesystem::rename(backupFile, defaultFile);
    }

    // 9) 枚举里没有的微服务：编号与名字都来自配置
    WriteTextFile(caseFile, "id = 101\nname = PaymentGateway\n");
    Check(Utils::ServiceID::loadServiceConfig(caseFile), "自定义编号 101 / 自定义名字 PaymentGateway");
    Check(Utils::ServiceID::serviceName() == "PaymentGateway", "日志显示配置里的自定义服务名");

    // 10) 未知编号且没写名字：兜底显示 ID:<编号>
    WriteTextFile(caseFile, "102\n");
    Check(Utils::ServiceID::loadServiceConfig(caseFile), "未知编号 102 只写数字");
    Check(Utils::ServiceID::serviceName() == "ID:102", "未知编号兜底显示为 ID:102");

    // 清理临时文件，编号恢复默认
    std::filesystem::remove(caseFile);
    Utils::ServiceID::serviceID = Utils::ServiceID::Test;

    std::cout << (g_failedCount == 0 ? "service config: all cases passed"
                                     : "service config: some cases failed")
              << std::endl;
    std::cout << "===================" << std::endl;
}

/// @brief 读取整个文本文件的所有行
/// @param[in] path 文件路径
/// @return 按行拆分的文本（不含换行符）
static std::vector<std::string> ReadLines(const std::string& path)
{
    std::vector<std::string> lines;
    std::ifstream in(path, std::ios::binary);
    std::string line;
    while (std::getline(in, line))
    {
        // 二进制读取不会翻译 CRLF：统一去掉行尾 \r，文本/二进制写出的文件都能比较
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        lines.push_back(line);
    }
    return lines;
}

/// @brief 测试日志：并发不交错、级别过滤、批量落盘性能、读写锁并发
void testLogging()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of logging in Utils" << std::endl;
    std::cout << "===================" << std::endl;

    const std::string interleaveDir = "logs-test";
    const std::string perfDir = "logs-perf";

    std::filesystem::remove_all(interleaveDir);
    std::filesystem::remove_all(perfDir);
    Utils::File::closeLog();
    Utils::File::setLogsDir(interleaveDir);
    Utils::Out::setConsoleEnabled(false); // 测试期间只写文件，避免上万行刷屏

    // 0) 构建模式：调试构建默认 DEBUG 级别，正式发布默认 INFO 级别
    const bool expectDebug =
#if defined(UTILS_DEBUG_BUILD) || defined(_DEBUG) || !defined(NDEBUG)
        true;
#else
        false;
#endif
    Check(Utils::Out::logLevel() == (expectDebug ? Utils::LogLevel::Debug : Utils::LogLevel::Info),
          "调试构建默认 DEBUG 级别 / 正式发布默认 INFO 级别");

    Utils::Out::setLogLevel(Utils::LogLevel::Info);

    // 1) 多线程并发写：整行一次性加锁写出，行与行不能交错
    constexpr int kThreads = 8;
    constexpr int kPerThread = 500;
    std::vector<std::thread> workers;
    workers.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t)
    {
        workers.emplace_back([t, kPerThread]() {
            for (int i = 0; i < kPerThread; ++i)
            {
                Utils::Out::outMsg("MT" + std::to_string(t) + "-" + std::to_string(i));
            }
        });
    }
    for (auto& worker : workers)
    {
        worker.join();
    }
    Utils::File::flushLog();

    const std::string logFile = Utils::File::currentLogFile();
    const std::vector<std::string> lines = ReadLines(logFile);
    Check(static_cast<int>(lines.size()) == kThreads * kPerThread, "并发写 4000 行一条不少");

    const std::regex pattern(
        R"(^\[\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\.\d{3}\]\[INFO \]\[[^\]]*\]\[tid:\d+\] MT(\d+)-(\d+)$)");
    int malformed = 0;
    std::vector<std::vector<int>> seen(kThreads, std::vector<int>(kPerThread, 0));
    for (const std::string& line : lines)
    {
        std::smatch match;
        if (!std::regex_match(line, match, pattern))
        {
            ++malformed;
            continue;
        }
        const int threadIndex = std::stoi(match[1].str());
        const int messageIndex = std::stoi(match[2].str());
        if (threadIndex >= 0 && threadIndex < kThreads && messageIndex >= 0 && messageIndex < kPerThread)
        {
            ++seen[threadIndex][messageIndex];
        }
    }
    Check(malformed == 0, "每行结构完整（时间/级别/服务/线程号齐全，未被截断）");

    int duplicated = 0;
    int missing = 0;
    for (int t = 0; t < kThreads; ++t)
    {
        for (int i = 0; i < kPerThread; ++i)
        {
            if (seen[t][i] > 1)
            {
                ++duplicated;
            }
            else if (seen[t][i] == 0)
            {
                ++missing;
            }
        }
    }
    Check(duplicated == 0 && missing == 0, "每条消息恰好写一次（无重复、无丢失）");

    // 2) 级别过滤：低于当前级别的输出直接丢弃
    const int beforeFilter = static_cast<int>(ReadLines(logFile).size());
    Utils::Out::setLogLevel(Utils::LogLevel::Warn);
    Utils::Out::outDebug("DBG-should-drop");
    Utils::Out::outMsg("INFO-should-drop");
    Utils::Out::outWarn("WARN-kept");
    Utils::Out::outErr("ERROR-kept");
    Utils::File::flushLog();
    const int afterFilter = static_cast<int>(ReadLines(logFile).size());
    Check(afterFilter == beforeFilter + 2, "级别过滤只放行 WARN/ERROR");
    Utils::Out::setLogLevel(Utils::LogLevel::Info);

    // 3) 读写锁并发：一边写日志，一边读服务名/配置，验证不阻塞、不死锁
    std::atomic<bool> stopReaders{false};
    std::vector<std::thread> readers;
    for (int i = 0; i < 4; ++i)
    {
        readers.emplace_back([&stopReaders]() {
            while (!stopReaders.load())
            {
                (void)Utils::ServiceID::serviceName();
                (void)Utils::ServiceID::currentServiceConfig();
                std::this_thread::yield();
            }
        });
    }
    constexpr int kRwLines = 2000;
    std::thread writer([kRwLines]() {
        for (int i = 0; i < kRwLines; ++i)
        {
            Utils::Out::outWarn("RW-" + std::to_string(i));
        }
    });
    writer.join();
    stopReaders.store(true);
    for (auto& reader : readers)
    {
        reader.join();
    }
    Utils::File::flushLog();
    Check(static_cast<int>(ReadLines(logFile).size()) == afterFilter + kRwLines,
          "读写锁并发下日志条数正确（无死锁、无丢行）");

    // 4) 性能：关控制台 + 批量落盘，2 万条不应成为慢路径
    Utils::File::closeLog();
    Utils::File::setLogsDir(perfDir);
    constexpr int kPerfLines = 20000;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kPerfLines; ++i)
    {
        Utils::Out::outMsg("perf-line-" + std::to_string(i));
    }
    const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                               std::chrono::steady_clock::now() - start)
                               .count();
    Utils::File::flushLog();
    const double linesPerSecond = elapsedMs > 0 ? (kPerfLines * 1000.0 / static_cast<double>(elapsedMs)) : 0.0;
    std::cout << "[INFO] logging perf: " << kPerfLines << " lines in " << elapsedMs
              << " ms (~" << static_cast<long long>(linesPerSecond) << " lines/s)" << std::endl;
    Check(elapsedMs < 5000, "2 万条日志 5 秒内写完（批量落盘生效）");
    Check(static_cast<int>(ReadLines(Utils::File::currentLogFile()).size()) == kPerfLines,
          "性能用例的日志条数正确");

    // 5) 调试构建 vs 正式发布：构建模式、调试宏、带源码位置的输出
    Check(Utils::debugBuild() == expectDebug, "库构建模式与编译宏一致");
    Check(std::string(Utils::buildMode()) == (expectDebug ? "Debug" : "Release"), "构建模式名称正确");

    Utils::Out::setLogLevel(Utils::LogLevel::Info);
    Utils::Out::outDebugAt(__FILE__, __LINE__, "direct-at-filtered");
    Utils::File::flushLog();
    Check(static_cast<int>(ReadLines(Utils::File::currentLogFile()).size()) == kPerfLines,
          "INFO 级别下 outDebugAt 被过滤");

    Utils::Out::setLogLevel(Utils::LogLevel::Debug);
    const std::string macroLog = Utils::File::currentLogFile();
    const int beforeMacro = static_cast<int>(ReadLines(macroLog).size());
    UTILS_DEBUG_LOG("macro-debug-line"); // 调试构建：输出并带 文件:行号；正式发布：编译为空
    Utils::File::flushLog();
    const std::vector<std::string> afterMacroLines = ReadLines(macroLog);

    if (expectDebug)
    {
        Check(static_cast<int>(afterMacroLines.size()) == beforeMacro + 1, "调试构建下 UTILS_DEBUG_LOG 会输出");
        Check(!afterMacroLines.empty() && afterMacroLines.back().find("main.cpp:") != std::string::npos,
              "调试日志带 文件名:行号");
    }
    else
    {
        Check(static_cast<int>(afterMacroLines.size()) == beforeMacro,
              "正式发布下 UTILS_DEBUG_LOG 编译为空（零输出）");
    }

    int debugOnlyCounter = 0;
    UTILS_DEBUG_ONLY(++debugOnlyCounter; ++debugOnlyCounter);
    Check(debugOnlyCounter == (expectDebug ? 2 : 0), "UTILS_DEBUG_ONLY 仅在调试构建执行");
    std::cout << "[INFO] build mode: " << Utils::buildMode() << " (UTILS_DEBUG_LOG "
              << (expectDebug ? "enabled" : "compiled out") << ")" << std::endl;

    // 收尾：恢复默认，清理临时目录
    Utils::File::closeLog();
    Utils::File::setLogsDir("logs");
    Utils::Out::setConsoleEnabled(true);
    Utils::Out::setLogLevel(Utils::LogLevel::Info);
    std::filesystem::remove_all(interleaveDir);
    std::filesystem::remove_all(perfDir);

    std::cout << "===================" << std::endl;
    std::cout << "logging test over" << std::endl;
    std::cout << "===================" << std::endl;
}

/// @brief 测试 ServiceID 模块：名称转换、按名反查、登记表覆盖
void testServiceIDModule()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of ServiceID module" << std::endl;
    std::cout << "===================" << std::endl;

    using namespace Utils::ServiceID;

    Check(ServiceName(User) == "User", "ServiceName(User) 返回 User");
    Check(ServiceName(static_cast<Id>(999)).empty(), "未知编号返回空名称");
    Check((sizeof(kAllServiceIDs) / sizeof(kAllServiceIDs[0])) == 17, "kAllServiceIDs 覆盖 17 个已登记服务");

    Id id = Test;
    Check(ServiceIDFromName("uSeR", id) && id == User, "按名反查忽略大小写");
    Check(ServiceIDFromName("Blog", id) && id == Blog, "按名反查 Blog");
    Check(!ServiceIDFromName("PaymentGateway", id), "未知名称返回 false");
    Check(!ServiceIDFromName("", id), "空名称返回 false");

    std::cout << "===================" << std::endl;
    std::cout << "ServiceID module test over" << std::endl;
    std::cout << "===================" << std::endl;
}

/// @brief 测试字符串工具：trim / normalizeKey / unquote / 忽略大小写比较 / 分词
void testStringHelpers()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of string helpers" << std::endl;
    std::cout << "===================" << std::endl;

    using namespace Utils::String;

    Check(TrimCopy("  hi \r\n") == "hi", "TrimCopy 去掉首尾空白（含 CRLF）");
    Check(TrimCopy("") == "", "TrimCopy 空串返回空串");
    Check(NormalizeKey("Service_ID ") == "serviceid", "NormalizeKey 去分隔符并转小写");
    Check(Unquote("\"User\"") == "User", "Unquote 去掉双引号");
    Check(Unquote("'x'") == "x", "Unquote 去掉单引号");
    Check(Unquote("  plain ") == "plain", "Unquote 无引号时去空白");
    Check(EqualsIgnoreCase("uSeR", "User"), "EqualsIgnoreCase 忽略大小写");
    Check(!EqualsIgnoreCase("User", "Users"), "EqualsIgnoreCase 长度不同返回 false");

    const auto parts = split("a|b||c", 0, '|');
    Check(parts.size() == 4 && parts[0] == "a" && parts[1] == "b" && parts[2].empty() && parts[3] == "c",
          "split 正确保留空段");
    Check(split("").size() == 1, "split 空串返回一个空段");

    std::cout << "===================" << std::endl;
    std::cout << "string helpers test over" << std::endl;
    std::cout << "===================" << std::endl;
}

/// @brief 测试文件模块：追加/覆写、目录创建、日志文件路径与写入
void testFileModule()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of file module" << std::endl;
    std::cout << "===================" << std::endl;

    const std::string dir = "file-test";
    std::filesystem::remove_all(dir);
    Utils::File::closeLog();
    Utils::File::setLogsDir(dir);
    Utils::File::createDir(dir); // 写文件前先确保目录存在（ofstream 不会自动建目录）

    Check(Utils::File::outFileAdd(dir + "/add.txt", "line1"), "outFileAdd 写入成功");
    Check(Utils::File::outFileAdd(dir + "/add.txt", "line2"), "outFileAdd 追加成功");
    const std::vector<std::string> addLines = ReadLines(dir + "/add.txt");
    Check(addLines.size() == 2 && addLines[0] == "line1" && addLines[1] == "line2", "追加内容正确");

    Check(Utils::File::outFileWirte(dir + "/write.txt", "overwritten"), "outFileWirte 写入成功");
    const std::vector<std::string> writeLines = ReadLines(dir + "/write.txt");
    Check(writeLines.size() == 1 && writeLines[0] == "overwritten", "覆写后只有一行");

    Utils::File::outLog("raw log line");
    Utils::File::flushLog();
    const std::string logFile = Utils::File::currentLogFile();
    Check(logFile.find(dir) != std::string::npos, "currentLogFile 指向自定义目录");
    Check(!ReadLines(logFile).empty(), "outLog 写入日志文件");

    Utils::File::createDir(dir + "/nested");
    Check(std::filesystem::exists(dir + "/nested"), "createDir 创建目录");

    Utils::File::closeLog();
    Utils::File::setLogsDir("logs");
    std::filesystem::remove_all(dir);

    std::cout << "===================" << std::endl;
    std::cout << "file module test over" << std::endl;
    std::cout << "===================" << std::endl;
}

void testTime()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of time in Utils" << std::endl;
    std::cout << "===================" << std::endl;

    std::cout << std::endl << "Now time is " << Utils::Time::nowTime() << std::endl << std::endl;

    time_t nowTime = Utils::Time::nowTime();

    std::cout << std::endl << "Now time is " << Utils::Time::getNowtime() << std::endl << std::endl;

    std::cout << std::endl << "Now day is " << Utils::Time::getNowDay() << std::endl << std::endl;

    std::cout << std::endl << "last time is " << Utils::Time::computeTime(nowTime) << std::endl << std::endl;

    std::cout << "===================" << std::endl;
    std::cout << "time in Utils over" << std::endl;
    std::cout << "===================" << std::endl;
}

void testFile()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of file in Utils" << std::endl;
    std::cout << "===================" << std::endl;

    std::cout << "you can the dir ,in dir have TEST.txt" << std::endl;
    Utils::File::outFileAdd("TEST.txt", "测试");

    std::cout << "you can test create dir! enter you go to dir" << std::endl;
    std::string dir;
    std::cin >> dir;
    Utils::File::createDir(dir);

    std::cout << "you can test create log! enter you write log" << std::endl;

    std::string logs;
    std::cin >> logs;

    Utils::File::outLog(logs);

    std::cout << "===================" << std::endl;
    std::cout << "file in Utils over" << std::endl;
    std::cout << "===================" << std::endl;
}

void testOut()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of out in Utils" << std::endl;
    std::cout << "===================" << std::endl;

    std::cout << "you can test out msg! enter you test msg" << std::endl;
    std::string msg;
    std::cin >> msg;
    Utils::Out::outMsg(msg);

    std::cout << "you can test out error msg! enter you test msg" << std::endl;
    std::string msg1;
    std::cin >> msg1;
    Utils::Out::outErr(msg1);

    std::cout << "you can test out net msg! enter you test msg" << std::endl;
    std::string msg2;
    std::cin >> msg2;
    Utils::Out::outNetMsg(1, msg2);

    std::cout << "===================" << std::endl;
    std::cout << "out in Utils over" << std::endl;
    std::cout << "===================" << std::endl;
}

void testExit()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of exit in Utils" << std::endl;
    std::cout << "===================" << std::endl;

    Utils::Exit::registerStopCallback([]() { Utils::Out::outMsg("收到退出信号，开始清理资源..."); });

    // 主线程在此阻塞，直到收到系统退出信号或外部调用 recviceExit()
    Utils::Exit::waitExit();

    // 退出流程（waitExit 返回后触发，或手动调用）
    Utils::Exit::gracefulShutdown();

    std::cout << "===================" << std::endl;
    std::cout << "exit in Utils over" << std::endl;
    std::cout << "===================" << std::endl;
}

void testString()
{
    std::cout << "===================" << std::endl;
    std::cout << "This test of exit in Utils" << std::endl;
    std::cout << "===================" << std::endl;

    std::cout << "you can test split string!you enter you wang to split string"<<std::endl;
    std::string str;
    std::getline(std::cin,str);

    auto vec = Utils::String::split(str, 0, '|');

    std::cout << "you splited string :" << std::endl;

    for (auto i : vec)
    {
        std::cout<<i<<std::endl;
    }

    std::cout << "===================" << std::endl;
    std::cout << "exit in Utils over" << std::endl;
    std::cout << "===================" << std::endl;
}

/// @brief 程序的启动函数
/// @return 返回程序的执行码
int main()
{
    Utils::init();

    // 启动即跑一遍自动化用例：ctest 无需交互就能发现回归
    testServiceConfig();
    testServiceIDModule();
    testStringHelpers();
    testFileModule();
    testLogging();

    std::cout << "===================" << std::endl;
    std::cout << "This test of Utils" << std::endl;
    std::cout << "Init is over" << std::endl;
    std::cout << "===================" << std::endl;
    std::cout << "Go to you test?" << std::endl;
    while (1)
    {
        std::cout << "0.close Test" << std::endl;
        std::cout << "1.Test time" << std::endl;
        std::cout << "2.Test File" << std::endl;
        std::cout << "3.Test Out" << std::endl;
        std::cout << "4.Test Exit" << std::endl;
        std::cout << "5.Test string" << std::endl;
        std::cout << "6.Test service config" << std::endl;
        std::cout << "7.Test logging" << std::endl;
        std::cout << "8.Test ServiceID module" << std::endl;
        std::cout << "9.Test string helpers" << std::endl;
        std::cout << "10.Test file module" << std::endl;
        int key = 0;
        std::cin >> key;
        switch (key)
        {
        case 0:
        {
            goto close;
        }
        case 1:
        {
            testTime();
            break;
        }
        case 2:
        {
            testFile();
            break;
        }
        case 3:
        {
            testOut();
            break;
        }
        case 4:
        {
            testExit();
            break;
        }
        case 5:{
            testString();
            break;
        }
        case 6:
        {
            testServiceConfig();
            break;
        }
        case 7:
        {
            testLogging();
            break;
        }
        case 8:
        {
            testServiceIDModule();
            break;
        }
        case 9:
        {
            testStringHelpers();
            break;
        }
        case 10:
        {
            testFileModule();
            break;
        }
        default:
        {
            continue;
        }
        }
    }
close:
    std::cout << "===================" << std::endl;
    std::cout << "Utils test over" << std::endl;
    std::cout << "===================" << std::endl;
    return g_failedCount == 0 ? 0 : 1; // 有用例失败时让 ctest 也失败
}