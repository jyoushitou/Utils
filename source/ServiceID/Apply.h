/// @file        Apply.h
/// @brief       服务配置应用逻辑：键值、裸值、文本行与 JSON（内部使用，不安装）
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "File/Json.h"
#include "ServiceID/Id.h"

namespace Utils::ServiceID
{
    /// @brief 配置解析中间状态
    struct ServiceParseState
    {
        Id id = Id::Null;     ///< 解析出的编号
        bool hasId = false;   ///< 是否显式解析到编号
        std::string name;     ///< 解析出的服务名
        bool hasName = false; ///< 是否显式解析到服务名
        std::string ip;       ///< 解析出的 IP
        bool hasIp = false;   ///< 是否显式解析到 IP
        int port = 0;         ///< 解析出的端口
        bool hasPort = false; ///< 是否显式解析到端口
        std::string error;    ///< 解析错误；为空表示尚未出错
    };

    /// @brief 处理 key = value 配置项
    /// @return true 继续；false 出错（state.error 已设置）
    bool ApplyKeyValue(const std::string& key, const std::string& value, ServiceParseState& state);

    /// @brief 处理没有 key 的裸值
    void ApplyBareValue(const std::string& value, ServiceParseState& state);

    /// @brief 解析一行配置
    /// @return true 继续；false 出错（state.error 已设置）
    bool ParseConfigLine(const std::string& line, ServiceParseState& state);

    /// @brief 从 JSON 对象提取服务配置
    /// @return 成功返回 true；失败返回 false（state.error 已设置）
    bool ApplyJsonServiceConfig(const Utils::File::Json::JsonValue& root, ServiceParseState& state);
} // namespace Utils::ServiceID
