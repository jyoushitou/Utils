/// @file        demo.cpp
/// @brief       Utils 使用示例：文件读写、流式游标、查找、JSON、日志、字符串、并发、优雅退出
/// @author      jyoushitou
/// @date        2026-12-15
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
    const auto ensureRc = Utils::File::Dir::ensureDir("demo-dir");
    const auto createRc = Utils::File::Dir::createDir("demo-dir");
    const auto checkRc = Utils::File::Dir::checkDir("demo-dir");
    Utils::Out::Release::outMsg("目录：ensureDir=" + Rc(ensureRc) +
                       " createDir=" + Rc(createRc) + "（22=AlreadyExists）" +
                       " checkDir=" + Rc(checkRc));

    // 3) 文件输出：覆写一个三行文件
    const std::string demoPath = "demo-dir/lines.txt";
    const auto writeRc = Utils::File::Out::outFileWirte(demoPath, "第一行\n第二行\n第三行\n");
    Utils::Out::Release::outMsg("写文件：rc=" + Rc(writeRc) +
                       " exists=" + (Utils::File::Query::exists(demoPath) == Utils::ReturnCode::Success ? "true" : "false"));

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

    // 7) 流式游标：一次打开，逐行读取；可 rewind 回开头
    Utils::File::Stream::LineCursor cursor;
    const auto cursorOpenRc = cursor.open(demoPath);
    std::string streamLine;
    std::size_t streamLineCount = 0;
    while (cursor.nextLine(streamLine) == Utils::ReturnCode::Success)
    {
        ++streamLineCount;
    }
    const auto rewindRc = cursor.rewind();
    const auto firstStreamRc = cursor.nextLine(streamLine);
    Utils::Out::Release::outMsg("流式游标：open=" + Rc(cursorOpenRc) + " 行数=" + std::to_string(streamLineCount) +
                       " rewind=" + Rc(rewindRc) + " 首行rc=" + Rc(firstStreamRc) +
                       " lineNumber=" + std::to_string(cursor.lineNumber()));
    cursor.close();

    // 7.1) 游标缓冲模式：Enabled 强制缓冲，Disabled 强制流式
    Utils::File::Stream::LineCursor bufferedCursor;
    bufferedCursor.setBufferMode(Utils::File::Stream::BufferMode::Enabled);
    const auto bufferedOpenRc = bufferedCursor.open(demoPath);
    Utils::File::Stream::LineCursor streamingCursor;
    streamingCursor.setBufferMode(Utils::File::Stream::BufferMode::Disabled);
    const auto streamingOpenRc = streamingCursor.open(demoPath);
    Utils::Out::Release::outMsg("缓冲模式：Enabled open=" + Rc(bufferedOpenRc) +
                       " isBuffered=" + (bufferedCursor.isBuffered() ? "true" : "false") +
                       "，Disabled open=" + Rc(streamingOpenRc) +
                       " isBuffered=" + (streamingCursor.isBuffered() ? "true" : "false"));
    bufferedCursor.close();
    streamingCursor.close();

    // 8) 文件查找：当前目录 → 可执行目录 → 可执行目录/config
    Utils::Out::Release::outMsg("findFile：service.txt -> [" + Utils::File::Find::findFile("service.txt") +
                       "]，missing.txt -> [" + Utils::File::Find::findFile("missing.txt") + "]");

    // 9) JSON：解析、访问、序列化、文件读写
    Utils::File::Json::JsonValue json;
    std::string jsonError;
    const auto jsonParseRc = Utils::File::Json::parse(
        R"({"id":11,"name":"User","tags":["a","b"],"active":true})", json, &jsonError);
    const Utils::File::Json::JsonValue::Object& jsonObject =
        json.as<Utils::File::Json::JsonValue::Object>();
    const std::string jsonName = jsonObject.at("name").as<std::string>();
    const Utils::File::Json::JsonValue::Array& jsonTags =
        jsonObject.at("tags").as<Utils::File::Json::JsonValue::Array>();
    Utils::Out::Release::outMsg("JSON：parse=" + Rc(jsonParseRc) + " name=[" + jsonName +
                       "] tags=" + std::to_string(jsonTags.size()) +
                       " compact=" + Utils::File::Json::stringify(json, false));

    const std::string jsonPath = "demo-dir/config.json";
    const auto jsonWriteRc = Utils::File::Json::writeFile(jsonPath, json, true);
    Utils::File::Json::JsonValue jsonFromFile;
    const auto jsonReadRc = Utils::File::Json::parseFile(jsonPath, jsonFromFile, &jsonError);
    const Utils::File::Json::JsonValue::Object& fileObject =
        jsonFromFile.as<Utils::File::Json::JsonValue::Object>();
    Utils::Out::Release::outMsg("JSON 文件：write=" + Rc(jsonWriteRc) + " read=" + Rc(jsonReadRc) +
                       " id=" + std::to_string(static_cast<int>(
                           fileObject.at("id").as<double>())));

    // 10) 直接写日志文件（不经过 Out 的格式化）
    Utils::Out::Log::outLog("demo: 这条日志绕过 Out 格式化，直接写入日志文件");
    Utils::Out::Log::flushLog();

    // 11) 分级输出：被级别过滤时返回 Inactive，正常输出返回 Success
    Utils::Out::Conn::setLogLevel(Utils::LogLevel::Info);
    const auto debugRc = Utils::Out::Debug::outDebug("这条 DEBUG 默认不可见");
    Utils::Out::Release::outMsg("outDebug（Info 级别）rc=" + Rc(debugRc) + "（24=Inactive）");
    const auto debugWarnRc = Utils::Out::Debug::outWarn("这条 Debug 级警告在 Info 级别下不可见");
    Utils::Out::Release::outMsg("outWarn（Info 级别）rc=" + Rc(debugWarnRc) + "（24=Inactive）");

    Utils::Out::Conn::setLogLevel(Utils::LogLevel::Debug);
    const auto debugOnRc = Utils::Out::Debug::outDebug("切到 Debug 级别后可见");
    Utils::Out::Release::outMsg("outDebug（Debug 级别）rc=" + Rc(debugOnRc));
    const auto debugWarnOnRc = Utils::Out::Debug::outWarn("这条 Debug 级警告在 Debug 级别下可见");
    Utils::Out::Release::outMsg("outWarn（Debug 级别）rc=" + Rc(debugWarnOnRc));
    const auto debugWarnAtRc = Utils::Out::Debug::outWarnAt(__FILE__, __LINE__, "带源码位置的 Debug 级警告");
    Utils::Out::Release::outMsg("outWarnAt（Debug 级别）rc=" + Rc(debugWarnAtRc));
    Utils::Out::Conn::setLogLevel(Utils::LogLevel::Info);

    Utils::Out::Release::outMsg("这条是 INFO");
    Utils::Out::Release::outWarn("这条是 WARN");
    Utils::Out::Release::outErr("这条是 ERROR（立即落盘）");

    // 12) 字符串工具（Utils::String）
    Utils::Out::Release::outMsg("TrimCopy        : [" + Utils::String::TrimCopy("  hello  ") + "]");
    Utils::Out::Release::outMsg("NormalizeKey    : " + Utils::String::NormalizeKey("Service_ID"));
    Utils::Out::Release::outMsg("Unquote         : " + Utils::String::Unquote("\"quoted\""));
    Utils::Out::Release::outMsg(std::string("EqualsIgnoreCase: ") +
                       (Utils::String::EqualsIgnoreCase("uSeR", "User") == Utils::ReturnCode::Success ? "true" : "false"));
    Utils::Out::Release::outMsg("split           : " + std::to_string(Utils::String::split("a|b|c", 0, '|').size()) + " 段");

    long parsedInt = 0;
    const auto parseIntRc = Utils::String::ParseIntStrict("  -0b101 ", parsedInt);
    Utils::Out::Release::outMsg("ParseIntStrict : -0b101 rc=" + Rc(parseIntRc) +
                       " value=" + std::to_string(parsedInt));
    Utils::Out::Release::outMsg("DetectIntegerRadix: 0x1F=" + std::to_string(Utils::String::DetectIntegerRadix("0x1F")) +
                       " 1Fh=" + std::to_string(Utils::String::DetectIntegerRadix("1Fh")) +
                       " 101b=" + std::to_string(Utils::String::DetectIntegerRadix("101b")) +
                       " 17o=" + std::to_string(Utils::String::DetectIntegerRadix("17o")));
    std::string bomText = "\xEF\xBB\xBFid = 11";
    Utils::String::StripBom(bomText);
    Utils::Out::Release::outMsg("StripBom        : [" + bomText + "]");

    // 13) 并发日志：读写锁保证整行输出，不会互相穿插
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

    // 14) 时间与日志文件
    Utils::Out::Release::outMsg("当前时间：" + Utils::Time::getNowtime());
    Utils::Out::Release::outMsg("当前时间(毫秒截断)：" + Utils::Time::getNowtimeMs(Utils::Time::TimeRoundMode::Truncate));
    Utils::Out::Release::outMsg("当前时间(毫秒向上)：" + Utils::Time::getNowtimeMs(Utils::Time::TimeRoundMode::Ceil));
    Utils::Out::Release::outMsg("当前日期：" + Utils::Time::getNowDay());
    Utils::Out::Release::outMsg("日志文件：" + Utils::Out::Log::currentLogFile());

    // 15) 优雅退出：注册停止回调，触发时会先执行回调再落盘关闭日志
    Utils::Exit::registerStopCallback([]() { Utils::Out::Release::outMsg("停止回调：清理资源"); });
    Utils::Exit::gracefulShutdown();

    std::cout << "demo finished" << std::endl;
    return 0;
}
