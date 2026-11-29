#include "Utils.h"
#include <iostream>
#include <atomic>
#include <fstream>
#include <filesystem>
#include <string>

// Utils::serviceID 由库本体（source/Utils.cpp）定义并导出，这里不再重复定义，
// 否则静态库链接会出现重复符号、动态库链接会出现 C4273 链接不一致。
// 测试里按需改值即可： Utils::serviceID = ServiceID::Test;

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
    const std::string defaultFile = Utils::kServiceConfigFile; // 默认文件名 service.txt

    // 1) 标准 key=value（配置里自定义名字）
    WriteTextFile(caseFile, "# 微服务编号\nid = 21\nname = Payment\n");
    Check(Utils::loadServiceConfig(caseFile), "读取 id=21 name=Payment");
    Check(static_cast<int>(Utils::serviceID.load()) == 21, "全局 serviceID 更新为 21");
    Check(Utils::serviceName() == "Payment", "serviceName() 返回配置名 Payment");
    Check(Utils::currentServiceConfig().fromFile, "currentServiceConfig().fromFile 为 true");

    // 2) 冒号分隔 + 下划线键名 + 行尾注释
    WriteTextFile(caseFile, "service_id: 9   # 服务控制台\nservice-name = ServiceConsole\n");
    Check(Utils::loadServiceConfig(caseFile), "读取 service_id=9 / service-name=ServiceConsole");
    Check(static_cast<int>(Utils::serviceID.load()) == 9 && Utils::serviceName() == "ServiceConsole",
          "编号 9 名称 ServiceConsole");

    // 3) 只写一行数字
    WriteTextFile(caseFile, "12\n");
    Check(Utils::loadServiceConfig(caseFile), "只写一行数字 12");
    Check(static_cast<int>(Utils::serviceID.load()) == 12, "编号解析为 12");

    // 4) 只写一行内置服务名
    WriteTextFile(caseFile, "Blog\n");
    Check(Utils::loadServiceConfig(caseFile), "只写一行名字 Blog");
    Check(static_cast<int>(Utils::serviceID.load()) == 13 && Utils::serviceName() == "Blog",
          "名字 Blog 自动推出编号 13");

    // 5) UTF-8 BOM + CRLF（记事本保存的典型形态）
    WriteTextFile(caseFile, "\xEF\xBB\xBFid = 3\r\nname = Registry\r\n");
    Check(Utils::loadServiceConfig(caseFile), "带 BOM 与 CRLF 的文件");
    Check(static_cast<int>(Utils::serviceID.load()) == 3 && Utils::serviceName() == "Registry",
          "编号 3 名称 Registry");

    // 6) 文件不存在：返回 false，且不改变已有编号
    Check(!Utils::loadServiceConfig("no-such-service.txt"), "文件不存在时返回 false");
    Check(static_cast<int>(Utils::serviceID.load()) == 3, "失败时保持原编号 3");

    // 7) 非法内容：返回 false，且不改变已有编号
    WriteTextFile(caseFile, "id = abc\n");
    Check(!Utils::loadServiceConfig(caseFile), "非法编号返回 false");
    Check(static_cast<int>(Utils::serviceID.load()) == 3, "非法内容时保持原编号 3");

    // 8) 默认搜索：当前目录下的 service.txt（临时创建，测完恢复现场）
    const bool hadDefault = std::filesystem::exists(defaultFile);
    const std::string backupFile = defaultFile + ".testbak";
    if (hadDefault)
    {
        std::filesystem::rename(defaultFile, backupFile);
    }
    WriteTextFile(defaultFile, "id = 11\n");
    Check(Utils::loadServiceConfig(), "留空路径时自动找到 service.txt");
    Check(Utils::currentServiceConfig().file == defaultFile, "默认搜索命中当前目录的 service.txt");
    std::filesystem::remove(defaultFile);
    if (hadDefault)
    {
        std::filesystem::rename(backupFile, defaultFile);
    }

    // 9) 枚举里没有的微服务：编号与名字都来自配置
    WriteTextFile(caseFile, "id = 101\nname = PaymentGateway\n");
    Check(Utils::loadServiceConfig(caseFile), "自定义编号 101 / 自定义名字 PaymentGateway");
    Check(Utils::serviceName() == "PaymentGateway", "日志显示配置里的自定义服务名");

    // 10) 未知编号且没写名字：兜底显示 ID:<编号>
    WriteTextFile(caseFile, "102\n");
    Check(Utils::loadServiceConfig(caseFile), "未知编号 102 只写数字");
    Check(Utils::serviceName() == "ID:102", "未知编号兜底显示为 ID:102");

    // 清理临时文件，编号恢复默认
    std::filesystem::remove(caseFile);
    Utils::serviceID = ServiceID::Test;

    std::cout << (g_failedCount == 0 ? "service config: all cases passed"
                                     : "service config: some cases failed")
              << std::endl;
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