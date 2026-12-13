/// @file        demo.cpp
/// @brief       Utils 使用示例：服务配置、分级日志、并发输出、字符串工具、优雅退出
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#include "Utils.h"

#include <iostream>
#include <string>
#include <thread>
#include <vector>

int main()
{
    // 1) 初始化：控制台编码、退出处理，并自动读取 service.txt
    Utils::init();

    const Utils::ServiceID::ServiceConfig config = Utils::ServiceID::currentServiceConfig();
    Utils::Out::Release::outMsg("示例服务：id=" + std::to_string(static_cast<int>(config.id)) +
                       " name=" + Utils::ServiceID::serviceName() +
                       " fromFile=" + (config.fromFile ? "true" : "false"));

    // 2) 文件输入：按行读取 service.txt（验证 File/Input 子模块）
    const std::vector<std::string> serviceLines = Utils::File::Input::readAllLines("service.txt");
    Utils::Out::Release::outMsg("service.txt 行数：" + std::to_string(serviceLines.size()) +
                       "，存在=" + (Utils::File::Conn::exists("service.txt") == Utils::ReturnCode::Success ? "true" : "false"));

    // 3) 分级日志：DEBUG 在 Release 下默认被过滤，可运行时调整
    Utils::Out::Debug::outDebug("这条 DEBUG 默认不可见（Release 默认级别 INFO）");
    Utils::Out::Conn::setLogLevel(Utils::LogLevel::Debug);
    Utils::Out::Debug::outDebug("切到 Debug 级别后可见");
    Utils::Out::Conn::setLogLevel(Utils::LogLevel::Info);
    Utils::Out::Conn::setLogLevel();

    Utils::Out::Release::outMsg("这条是 INFO");
    Utils::Out::Release::outWarn("这条是 WARN");
    Utils::Out::Release::outErr("这条是 ERROR（立即落盘）");

    // 3) 字符串工具（Utils::String）
    Utils::Out::Release::outMsg("TrimCopy       : [" + Utils::String::TrimCopy("  hello  ") + "]");
    Utils::Out::Release::outMsg("NormalizeKey   : " + Utils::String::NormalizeKey("Service_ID"));
    Utils::Out::Release::outMsg("Unquote        : " + Utils::String::Unquote("\"quoted\""));
    Utils::Out::Release::outMsg(std::string("EqualsIgnoreCase: ") +
                       (Utils::String::EqualsIgnoreCase("uSeR", "User") == Utils::ReturnCode::Success ? "true" : "false"));
    Utils::Out::Release::outMsg("split          : " + std::to_string(Utils::String::split("a|b|c", 0, '|').size()) + " 段");

    // 4) 并发日志：读写锁保证整行输出，不会互相穿插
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

    // 5) 时间与日志文件
    Utils::Out::Release::outMsg("当前时间：" + Utils::Time::getNowtime());
    Utils::Out::Release::outMsg("当前日期：" + Utils::Time::getNowDay());
    Utils::Out::Release::outMsg("日志文件：" + Utils::File::Conn::currentLogFile());

    // 6) 优雅退出：注册停止回调，触发时会先执行回调再落盘关闭日志
    Utils::Exit::registerStopCallback([]() { Utils::Out::Release::outMsg("停止回调：清理资源"); });
    Utils::Exit::gracefulShutdown();

    std::cout << "demo finished" << std::endl;
    return 0;
}
