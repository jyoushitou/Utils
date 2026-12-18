/// @file        Apply.cpp
/// @brief       服务配置应用逻辑实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Apply.h"

#include <cmath>
#include <limits>
#include <mutex>
#include <string>

#include "File/Input/Input.h"
#include "Key.h"
#include "ServiceID/Config.h"
#include "ServiceID/Id.h"
#include "StringUtils.h"

namespace Utils::ServiceID
{
    namespace
    {
        /// @brief 保护未知裸值名称计数器
        std::mutex g_unknownNameMutex;
        /// @brief 下一个未知裸值名称序号
        int g_unknownNameCounter = 0;

        /// @brief 为未知裸值生成可读的服务名
        /// @return UnknownServiceName1、UnknownServiceName2……
        std::string NextUnknownServiceName()
        {
            std::lock_guard<std::mutex> lock(g_unknownNameMutex);
            return std::string(kUnknownServiceName) + std::to_string(++g_unknownNameCounter);
        }
    } // namespace

        /// @brief 处理 key = value 配置项
        /// @param[in]     key   原始键名
        /// @param[in]     value 已去注释/引号的值
        /// @param[in,out] state 解析中间状态
        /// @return true 继续；false 出错（state.error 已设置）
        bool ApplyKeyValue(const std::string& key, const std::string& value, ServiceParseState& state)
        {
            const std::string normalized = Utils::String::NormalizeKey(key);
            if (IsIdKey(normalized))
            {
                long parsed = 0;
                if (Utils::String::ParseIntStrict(value, parsed) != ReturnCode::Success)
                {
                    state.error = "服务编号不是合法整数: " + value;
                    return false;
                }
                state.id = static_cast<Id>(parsed);
                state.hasId = true;
                return true;
            }

            if (IsNameKey(normalized))
            {
                state.name = value;
                state.hasName = true;
                if (!state.hasId)
                {
                    Id byName = Id::Null;
                    if (ServiceIDFromName(value, byName) == ReturnCode::Success)
                    {
                        state.id = byName;
                        state.hasId = true;
                    }
                }
                return true;
            }

            if (IsIpKey(normalized))
            {
                state.ip = value;
                state.hasIp = true;
                return true;
            }

            if (IsPortKey(normalized))
            {
                long parsed = 0;
                if (Utils::String::ParseIntStrict(value, parsed) != ReturnCode::Success ||
                    parsed <= 0 || parsed > 65535)
                {
                    state.error = "服务端口不是合法端口（1-65535）: " + value;
                    return false;
                }
                state.port = static_cast<int>(parsed);
                state.hasPort = true;
                return true;
            }

            state.error = "未知配置项: " + key;
            return false;
        }

        /// @brief 处理没有 key 的裸值
        /// @param[in]     value 裸值文本
        /// @param[in,out] state 解析中间状态
        void ApplyBareValue(const std::string& value, ServiceParseState& state)
        {
            long parsed = 0;
            if (Utils::String::ParseIntStrict(value, parsed) == ReturnCode::Success)
            {
                state.id = static_cast<Id>(parsed);
                state.hasId = true;
                return;
            }

            Id byName = Id::Null;
            if (ServiceIDFromName(value, byName) == ReturnCode::Success)
            {
                state.id = byName;
                state.hasId = true;
                state.name = value;
            }
            else
            {
                state.name = NextUnknownServiceName();
            }
            state.hasName = true;
        }

        /// @brief 解析一行配置
        /// @param[in]     line  原始行文本
        /// @param[in,out] state 解析中间状态
        /// @return true 继续；false 出错（state.error 已设置）
        bool ParseConfigLine(const std::string& line, ServiceParseState& state)
        {
            const std::string text = Utils::String::TrimCopy(line);
            if (Utils::File::Input::isCommentLine(text))
            {
                return true;
            }

            std::string key;
            std::string value = text;
            const std::size_t assignPos = text.find_first_of("=:");
            if (assignPos != std::string::npos)
            {
                key = Utils::String::TrimCopy(text.substr(0, assignPos));
                value = Utils::String::TrimCopy(text.substr(assignPos + 1));
            }

            // 行尾注释：`id = 11   # 用户服务` 只取 `11`
            const std::size_t commentPos = value.find(" #");
            if (commentPos != std::string::npos)
            {
                value = Utils::String::TrimCopy(value.substr(0, commentPos));
            }
            value = Utils::String::Unquote(value);

            if (value.empty() && !key.empty())
            {
                return true; // 允许 `name =` 这种留空占位
            }
            if (key.empty())
            {
                ApplyBareValue(value, state);
                return true;
            }
            return ApplyKeyValue(key, value, state);
        }

        /// @brief 从 JSON 对象提取服务配置
        /// @param[in]     root  JSON 根节点
        /// @param[in,out] state 解析中间状态
        /// @return 成功返回 true；失败返回 false（state.error 已设置）
        bool ApplyJsonServiceConfig(const Utils::File::Json::JsonValue& root, ServiceParseState& state)
        {
            using Utils::File::Json::JsonType;
            using Utils::File::Json::JsonValue;

            if (!root.is(JsonType::Object))
            {
                state.error = "JSON 根节点必须是对象";
                return false;
            }

            const JsonValue::Object& object = root.as<JsonValue::Object>();
            for (const auto& item : object)
            {
                const std::string normalized = Utils::String::NormalizeKey(item.first);
                if (IsIdKey(normalized))
                {
                    if (item.second.is(JsonType::String))
                    {
                        const std::string text = item.second.as<std::string>();
                        long parsed = 0;
                        if (Utils::String::ParseIntStrict(text, parsed) != ReturnCode::Success)
                        {
                            state.error = "服务编号不是合法整数: " + text;
                            return false;
                        }
                        state.id = static_cast<Id>(parsed);
                        state.hasId = true;
                    }
                    else if (item.second.is(JsonType::Number))
                    {
                        const double number = item.second.as<double>();
                        if (!std::isfinite(number) || std::floor(number) != number ||
                            number < static_cast<double>(std::numeric_limits<int>::min()) ||
                            number > static_cast<double>(std::numeric_limits<int>::max()))
                        {
                            state.error = "服务编号不是合法整数: " + item.first;
                            return false;
                        }
                        state.id = static_cast<Id>(static_cast<int>(number));
                        state.hasId = true;
                    }
                    else
                    {
                        state.error = "服务编号类型非法: " + item.first;
                        return false;
                    }
                }
                else if (IsNameKey(normalized))
                {
                    if (!item.second.is(JsonType::String))
                    {
                        state.error = "服务名必须是字符串: " + item.first;
                        return false;
                    }
                    const std::string value = item.second.as<std::string>();
                    state.name = value;
                    state.hasName = true;
                    if (!state.hasId)
                    {
                        Id byName = Id::Null;
                        if (ServiceIDFromName(value, byName) == ReturnCode::Success)
                        {
                            state.id = byName;
                            state.hasId = true;
                        }
                    }
                }
                else if (IsIpKey(normalized))
                {
                    if (!item.second.is(JsonType::String))
                    {
                        state.error = "服务 IP 必须是字符串: " + item.first;
                        return false;
                    }
                    state.ip = item.second.as<std::string>();
                    state.hasIp = true;
                }
                else if (IsPortKey(normalized))
                {
                    long parsed = 0;
                    if (item.second.is(JsonType::Number))
                    {
                        const double number = item.second.as<double>();
                        if (!std::isfinite(number) || std::floor(number) != number ||
                            number < 1 || number > 65535)
                        {
                            state.error = "服务端口不是合法端口（1-65535）: " + item.first;
                            return false;
                        }
                        parsed = static_cast<long>(number);
                    }
                    else if (item.second.is(JsonType::String))
                    {
                        if (Utils::String::ParseIntStrict(item.second.as<std::string>(), parsed) !=
                                ReturnCode::Success ||
                            parsed < 1 || parsed > 65535)
                        {
                            state.error = "服务端口不是合法端口（1-65535）: " + item.first;
                            return false;
                        }
                    }
                    else
                    {
                        state.error = "服务端口类型非法: " + item.first;
                        return false;
                    }
                    state.port = static_cast<int>(parsed);
                    state.hasPort = true;
                }
                else
                {
                    state.error = "未知配置项: " + item.first;
                    return false;
                }
            }
            return true;
        }
} // namespace Utils::ServiceID
