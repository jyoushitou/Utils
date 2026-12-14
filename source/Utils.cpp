/// @file        Utils.cpp
/// @brief       库总入口：构建模式 / 初始化
/// @author      jyoushitou
/// @date        2026-09-16
/// @copyright   Copyright (c) 2026

#include "Utils.h"

#include "Out/OutInternal.h"

#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace Utils
{
    /// @brief      库本体是否以调试模式构建
    ReturnCode debugBuild()
    {
        return Out::Conn::Detail::isDebugBuild() ? ReturnCode::Success : ReturnCode::Inactive;
    }

    /// @brief      库本体的构建模式名称
    const char* buildMode()
    {
        return Out::Conn::Detail::isDebugBuild() ? "Debug" : "Release";
    }

    /// @brief      初始化
    /// @details    初始化控制台、退出处理，并读取 service.txt
    /// @warning    应在程序启动早期调用
    void init()
    {
        // 退出事件 / 信号处理统一由 Exit 模块安装
        Exit::init();

        // 设置控制台的编码格式
#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
#endif

        // 微服务编号：从 service.txt 读取，不再在代码里写死
        // 找不到文件不算错误：沿用默认编号，并把原因提示到日志里，方便部署时排查
        // 若调用方在 init() 之前已自行 loadServiceConfig(指定路径)，这里不再用默认文件覆盖
        ServiceID::ServiceConfig serviceConfig = ServiceID::currentServiceConfig();

        // 判断是否来自文件
        if (!serviceConfig.fromFile)
        {
            const ReturnCode loadResult = ServiceID::loadServiceConfig();
            serviceConfig.fromFile = (loadResult == ReturnCode::Success);
            serviceConfig = ServiceID::currentServiceConfig();
        }

        const std::string serviceIdText = std::to_string(static_cast<int>(serviceConfig.id));

        if (serviceConfig.fromFile)
        {
            Out::Release::outMsg("service: id=" + serviceIdText + " name=" + ServiceID::serviceName() + "（来源 " +
                                 serviceConfig.filePath + "）");
        }
        else
        {
            Out::Release::outMsg(std::string("service: 未加载 ") + ServiceID::kServiceConfigFile +
                                 "，沿用默认 id=" + serviceIdText + " name=" + ServiceID::serviceName() + "（原因：" +
                                 serviceConfig.error + "）");
        }

        // 版本自述：控制台里能直接看出「哪一版 + 哪种构建 + 当前日志级别」
        // UTILS_VERSION 由 CMakeLists.txt 的 target_compile_definitions 注入
#ifndef UTILS_VERSION
#define UTILS_VERSION "unknown"
#endif
        Out::Release::outMsg(std::string("Utils version ") + UTILS_VERSION + " (" + buildMode() +
                             " build, log level=" + Out::Conn::Detail::levelName(Out::Conn::logLevel()) + ")");
    }
} // namespace Utils
