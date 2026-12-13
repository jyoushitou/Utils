/// @file        demo.cpp
/// @brief       Utils 使用示例：文件读写、日志、分级输出、字符串工具、并发、优雅退出
/// @author      jyoushitou
/// @date        2026-12-13
/// @copyright   Copyright (c) 2026

#include "Utils.h"

#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace
{
    /// @brief 返回码转成可打印的整数
    std::string Rc(Utils::ReturnCode code)
    {
        return std::to_string(static_cast<int>(code));
    }
} // namespace

int main()
{
    // 1) 初始化：控制台编码、退出处理，并自动读取 service.txt
    Utils::init();

    const Utils::ServiceID::ServiceConfig config = Utils::ServiceID::currentServiceConfig();
    Utils::Out::Release::outMsg("示例服务：id=" + std::to_string(static_cast<int>(config.id)) +
                       " name=" + Utils::ServiceID::serviceName() +
                       " fromFile=" + (config.fromFile ? "true" : "false"));

    // 2) 目录工具：ensureDir 幂等，createDir 严格，checkDir 只检查
    const auto ensureRc = Utils::File::Conn::ensureDir("demo-dir");
    const auto createRc = Utils::File::Conn::createDir("demo-dir");
    const auto checkRc = Utils::File::Conn::checkDir("demo-dir");
    Utils::Out::Release::outMsg("目录：ensureDir=" + Rc(ensureRc) +
                       " createDir=" + Rc(createRc) + "（22=AlreadyExists）" +
                       " checkDir=" + Rc(checkRc));

    // 3) 文件输出：覆写一个三行文件
    const std::string demoPath = "demo-dir/lines.txt";
    const auto writeRc = Utils::File::Out::outFileWirte(demoPath, "第一行\n第二行\n第三行\n");
    Utils::Out::Release::outMsg("写文件：rc=" + Rc(writeRc) +
                       " exists=" + (Utils::File::Conn::exists(demoPath) == Utils::ReturnCode::Success ? "true" : "false"));

    // 4) 整体读取：readFile 原样读取，readAllLines 按行拆分
    std::string content;
    const auto readFileRc = Utils::File::Input::readFile(demoPath, content);
    Utils::File::FileString lines;
    const auto allRc = Utils::File::Input::readAllLines(demoPath, lines);
    Utils::Out::Release::outMsg("整体读取：readFile rc=" + Rc(readFileRc) + " 字节数=" + std::to_string(content.size()) +
                       "，readAllLines rc=" + Rc(allRc) + " 行数=" + std::to_string(lines.size()));

    // 5) 单行与游标区间（行号从 0 开始）
    std::string secondLine;
    const auto lineRc = Utils::File::Input::readLine(demoPath, 1, secondLine);
    Utils::File::FileString range;
    const auto rangeRc = Utils::File::Input::readLines(demoPath, 1, 2, range);
    Utils::Out::Release::outMsg("单行：readLine(1) rc=" + Rc(lineRc) + " 内容=[" + secondLine + "]");
    Utils::Out::Release::outMsg("区间：readLines(1,2) rc=" + Rc(rangeRc) + " 行数=" + std::to_string(range.size()) +
                       (range.size() >= 2 ? " [" + range[0] + ", " + range[1] + "]" : ""));

    std::string outOfRange;
    const auto eofRc = Utils::File::Input::readLine(demoPath, 99, outOfRange);
    Utils::Out::Release::outMsg("越界：readLine(99) rc=" + Rc(eofRc) + "（25=EndOfFile）");

    // 6) 自动游标：map 按路径记录位置，FileString 便捷版直接返回行列表
    Utils::File::Input::resetCursor(demoPath);
    const auto first = Utils::File::Input::readLines(demoPath, 2);
    const auto firstPos = Utils::File::Input::cursorPosition(demoPath);
    const auto second = Utils::File::Input::readLines(demoPath, 2);
    const auto secondPos = Utils::File::Input::cursorPosition(demoPath);
    const auto third = Utils::File::Input::readLines(demoPath, 2);
    const auto thirdPos = Utils::File::Input::cursorPosition(demoPath);
    Utils::Out::Release::outMsg("自动游标：第一次 " + std::to_string(first.size()) + " 行(pos " + std::to_string(firstPos) +
                       ")，第二次 " + std::to_string(second.size()) + " 行(pos " + std::to_string(secondPos) +
                       ")，第三次 " + std::to_string(third.size()) + " 行(pos " + std::to_string(thirdPos) + ")");
    Utils::File::Input::resetCursor(demoPath);

    // 7) 直接写日志文件（不经过 Out 的格式化）
    Utils::Out::Log::outLog("demo: 这条日志绕过 Out 格式化，直接写入日志文件");
    Utils::Out::Log::flushLog();

    // 8) 分级输出：被级别过滤时返回 Inactive，正常输出返回 Success
    Utils::Out::Conn::setLogLevel(Utils::LogLevel::Info);
    const auto debugRc = Utils::Out::Debug::outDebug("这条 DEBUG 默认不可见");
    Utils::Out::Release::outMsg("outDebug（Info 级别）rc=" + Rc(debugRc) + "（24=Inactive）");

    Utils::Out::Conn::setLogLevel(Utils::LogLevel::Debug);
    const auto debugOnRc = Utils::Out::Debug::outDebug("切到 Debug 级别后可见");
    Utils::Out::Release::outMsg("outDebug（Debug 级别）rc=" + Rc(debugOnRc));
    Utils::Out::Conn::setLogLevel(Utils::LogLevel::Info);

    Utils::Out::Release::outMsg("这条是 INFO");
    Utils::Out::Release::outWarn("这条是 WARN");
    Utils::Out::Release::outErr("这条是 ERROR（立即落盘）");

    // 9) 字符串工具（Utils::String）
    Utils::Out::Release::outMsg("TrimCopy        : [" + Utils::String::TrimCopy("  hello  ") + "]");
    Utils::Out::Release::outMsg("NormalizeKey    : " + Utils::String::NormalizeKey("Service_ID"));
    Utils::Out::Release::outMsg("Unquote         : " + Utils::String::Unquote("\"quoted\""));
    Utils::Out::Release::outMsg(std::string("EqualsIgnoreCase: ") +
                       (Utils::String::EqualsIgnoreCase("uSeR", "User") == Utils::ReturnCode::Success ? "true" : "false"));
    Utils::Out::Release::outMsg("split           : " + std::to_string(Utils::String::split("a|b|c", 0, '|').size()) + " 段");

    // 10) 并发日志：读写锁保证整行输出，不会互相穿插
    std::vector<std::thread> workers;
    for (int t = 0; t < 4; ++t)
    {
        workers.emplace_back([t]() {
            for (int i = 0; i < 5; ++i)
            {
                Utils::Out::Release::outMsg("worker " + std::to_string(t) + " #" + std::to_string(i));
            }
        });
    }
    for (auto& worker : workers)
    {
        worker.join();
    }

    // 11) 时间与日志文件
    Utils::Out::Release::outMsg("当前时间：" + Utils::Time::getNowtime());
    Utils::Out::Release::outMsg("当前日期：" + Utils::Time::getNowDay());
    Utils::Out::Release::outMsg("日志文件：" + Utils::File::Conn::currentLogFile());

    // 12) 优雅退出：注册停止回调，触发时会先执行回调再落盘关闭日志
    Utils::Exit::registerStopCallback([]() { Utils::Out::Release::outMsg("停止回调：清理资源"); });
    Utils::Exit::gracefulShutdown();

    std::cout << "demo finished" << std::endl;
    return 0;
}
