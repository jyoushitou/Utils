/// @file        ServiceID.cpp
/// @brief       服务ID与微服务编号配置
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#include <cmath>
#include <cstddef>
#include <iterator>
#include <limits>
#include <map>
#include <mutex>
#include <string>
#include <string_view>

#include "File/Conn.h"
#include "File/Find.h"
#include "File/Input.h"
#include "File/Json.h"
#include "File/Stream.h"
#include "ServiceID.h"

#include "StringUtils.h"

namespace Utils::ServiceID
{
    namespace
    {
        /// @brief 服务配置的运行时状态
        /// @details 只记录「配置里写了什么」，全局编号仍以 Utils::serviceID 为准
        /// @note 多线程访问需要加锁，故用函数内静态对象（C++11 起初始化是线程安全的）
        struct ServiceState
        {
            std::mutex mtx;       ///< 保护下面各字段
            Id id = Id::Null;     ///< 配置里读到的编号
            std::string name;     ///< 配置里的服务名（空表示未显式配置）
            std::string ip;       ///< 服务实例 IP
            int port = 0;         ///< 服务实例端口
            std::string filePath; ///< 最近一次成功读取的文件路径
            std::string error;    ///< 最近一次失败原因
            bool loaded = false;  ///< 是否已有成功加载的配置
        };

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

        /// @brief 自动分配服务编号的起始值（内置服务编号数量 + 1）
        constexpr int kFirstAutoServiceID = static_cast<int>(std::size(kAllServiceIDs)) + 1;
        /// @brief 保护自定义名称→编号映射
        std::mutex g_autoIdMutex;
        /// @brief 自定义服务名 → 自动分配编号
        std::map<std::string, Id> g_autoServiceIDs;
        /// @brief 已使用的编号（Id）→ 服务名（显式或自动分配）
        std::map<Id, std::string> g_usedServiceIDs;
        /// @brief 下一个待分配的编号
        int g_nextAutoServiceID = kFirstAutoServiceID;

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

        /// @brief 为未匹配到内置枚举的服务名分配编号
        /// @param[in] name 服务名
        /// @return 已分配或新分配的编号；同一名称重复调用返回同一编号
        Id AllocateAutoServiceID(const std::string& name)
        {
            std::lock_guard<std::mutex> lock(g_autoIdMutex);
            const auto it = g_autoServiceIDs.find(name);
            if (it != g_autoServiceIDs.end())
            {
                return it->second;
            }
            while (g_usedServiceIDs.find(static_cast<Id>(g_nextAutoServiceID)) != g_usedServiceIDs.end())
            {
                ++g_nextAutoServiceID; // 跳过已占用的编号
            }
            const int value = g_nextAutoServiceID++;
            const Id id = static_cast<Id>(value);
            g_autoServiceIDs.emplace(name, id);
            g_usedServiceIDs.emplace(id, name);
            return id;
        }

        /// @brief 取全局状态对象
        /// @return 进程内唯一的状态引用
        ServiceState& GetServiceState()
        {
            // 全局固定状态对象
            static ServiceState state;

            return state;
        }

        /// @brief 是否 id 的别名
        /// @param[in] normalized 已规范化的键名
        /// @return 是 id 的别名返回 true
        bool IsIdKey(const std::string& normalized)
        {
            return normalized == "id" || normalized == "serviceid" || normalized == "servicenumber" ||
                   normalized == "number" || normalized == "num" || normalized == "code" || normalized == "servicecode";
        }

        /// @brief 是否 name 的别名
        /// @param[in] normalized 已规范化的键名
        /// @return 是 name 的别名返回 true
        bool IsNameKey(const std::string& normalized)
        {
            return normalized == "name" || normalized == "servicename" || normalized == "title";
        }

        /// @brief 是否 ip 的别名
        /// @param[in] normalized 已规范化的键名
        /// @return 是 ip 的别名返回 true
        bool IsIpKey(const std::string& normalized)
        {
            return normalized == "ip" || normalized == "host" || normalized == "hostname" ||
                   normalized == "address" || normalized == "ipaddress";
        }

        /// @brief 是否 port 的别名
        /// @param[in] normalized 已规范化的键名
        /// @return 是 port 的别名返回 true
        bool IsPortKey(const std::string& normalized)
        {
            return normalized == "port" || normalized == "serviceport" || normalized == "listenport";
        }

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

        /// @brief 校验并补全解析结果
        /// @param[in,out] state 解析中间状态
        /// @return true 成功；false 失败（state.error 已设置）
        bool FinalizeParseState(ServiceParseState& state)
        {
            // 未显式给编号时，先按基础名称反查内置编号
            if (state.error.empty() && !state.hasId)
            {
                Id byName = Id::Null;
                if (state.hasName && ServiceIDFromName(state.name, byName) == ReturnCode::Success)
                {
                    state.id = byName;
                    state.hasId = true;
                }
                else if (!state.hasName)
                {
                    state.error = "缺少服务编号（写 id = 11，或直接写一行数字）";
                }
            }
            if (state.error.empty() && state.hasId && static_cast<int>(state.id) < 0)
            {
                state.error = "服务编号不能为负数";
            }
            if (state.error.empty() && state.hasId && state.id == Id::Null)
            {
                state.error = "服务编号不能为 Null（id = 0 无效）";
            }
            if (state.error.empty() && (state.hasIp != state.hasPort))
            {
                state.error = "ip 和 port 需要同时配置";
            }
            if (state.error.empty() && state.hasIp && state.ip.empty())
            {
                state.error = "ip 不能为空";
            }
            if (!state.error.empty())
            {
                return false;
            }

            // 配置里没写名字时回退到内置枚举名；未知编号用 UnknownServiceName
            if (state.name.empty())
            {
                state.name.assign(ServiceName(state.id));
                if (state.name.empty())
                {
                    state.name = kUnknownServiceName;
                }
            }

            // 配置了 ip/port 时拼接实例名：基础名@ip:port
            if (state.hasIp && state.hasPort)
            {
                state.name += "@" + state.ip + ":" + std::to_string(state.port);
            }

            // 仍未分配编号（自定义名称，可能带实例后缀）→ 自动分配
            if (!state.hasId)
            {
                state.id = AllocateAutoServiceID(state.name);
                state.hasId = true;
            }
            return true;
        }

        /// @brief 是否内置固定编号
        /// @param[in] id 服务编号
        /// @return 在 kAllServiceIDs 中返回 true
        bool IsBuiltinServiceID(Id id)
        {
            for (const Id candidate : kAllServiceIDs)
            {
                if (candidate == id)
                {
                    return true;
                }
            }
            return false;
        }

        /// @brief 将解析结果写回全局状态
        /// @param[in]  path  配置文件路径
        /// @param[in]  state 解析中间状态（会被补全）
        /// @param[out] config 配置快照
        /// @return 成功返回 true；校验失败返回 false（config.error 已设置）
        bool CommitServiceConfig(const std::string& path, ServiceParseState& state, ServiceConfig& config)
        {
            if (!FinalizeParseState(state))
            {
                config.error = state.error;
                return false;
            }

            if (!IsBuiltinServiceID(state.id))
            {
                std::lock_guard<std::mutex> lock(g_autoIdMutex);
                const auto it = g_usedServiceIDs.find(state.id);
                if (it != g_usedServiceIDs.end() &&
                    Utils::String::EqualsIgnoreCase(it->second, state.name) != ReturnCode::Success)
                {
                    config.error = "服务编号 " + std::to_string(static_cast<int>(state.id)) +
                                   " 已被服务 " + it->second + " 占用";
                    return false;
                }
                g_usedServiceIDs[state.id] = state.name;
            }

            config.id = state.id;
            config.name = state.name;
            config.ip = state.ip;
            config.port = state.port;
            config.fromFile = true;
            config.error.clear();

            // 关键：全局编号以配置文件为准，使用方无需再写 serviceID = RPCGateway;
            serviceID.store(state.id);

            ServiceState& serviceState = GetServiceState();
            std::lock_guard<std::mutex> lock(serviceState.mtx);
            serviceState.id = state.id;
            serviceState.name = state.name;
            serviceState.ip = state.ip;
            serviceState.port = state.port;
            serviceState.filePath = path;
            serviceState.error.clear();
            serviceState.loaded = true;
            return true;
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

        /// @brief 读取并解析 JSON 配置文件
        /// @param[in]  path   配置文件路径
        /// @param[out] config 解析结果（含失败原因）
        /// @return 解析成功返回 true；失败返回 false
        bool LoadJsonServiceFile(const std::string& path, ServiceConfig& config)
        {
            Utils::File::Json::JsonValue root;
            std::string error;
            const ReturnCode parseResult = Utils::File::Json::parseFile(path, root, &error);
            if (parseResult != ReturnCode::Success)
            {
                config.error = "JSON 解析失败: " + path;
                if (!error.empty())
                {
                    config.error += "（" + error + "）";
                }
                return false;
            }

            ServiceParseState state;
            if (!ApplyJsonServiceConfig(root, state))
            {
                config.error = state.error;
                return false;
            }
            return CommitServiceConfig(path, state, config);
        }

        /// @brief 读取并解析配置文件
        /// @param[in]  path   配置文件路径
        /// @param[out] config 解析结果（含失败原因）
        /// @return 解析成功返回 true；此时全局 serviceID 已被更新
        /// @note 支持格式：
        ///       - 文本：`id = 11`、`id: 11`、裸数字 `11`、裸名字 `User`、`name = User`、
        ///         UTF-8 BOM、CRLF、`#`/`;`/`//` 注释、行尾 ` # 注释`
        ///       - JSON 对象：`{"id": 11, "name": "User"}`（根节点必须是对象）
        bool LoadServiceFile(const std::string& path, ServiceConfig& config)
        {
            config = ServiceConfig{};
            config.filePath = path;

            Utils::File::Stream::LineCursor cursor;
            const ReturnCode openResult = cursor.open(path);
            if (openResult != ReturnCode::Success)
            {
                config.error =
                    "无法打开文件: " + path + "（ReturnCode=" + std::to_string(static_cast<int>(openResult)) + "）";
                return false;
            }

            ServiceParseState state;
            bool firstLine = true;
            bool sawContent = false;
            std::string line;
            ReturnCode readResult = cursor.nextLine(line);
            while (readResult == ReturnCode::Success)
            {
                if (firstLine)
                {
                    firstLine = false;
                    Utils::String::StripBom(line);
                }

                const std::string trimmed = Utils::String::TrimCopy(line);
                if (!sawContent)
                {
                    if (trimmed.empty() || Utils::File::Input::isCommentLine(trimmed))
                    {
                        if (!ParseConfigLine(line, state))
                        {
                            break;
                        }
                        readResult = cursor.nextLine(line);
                        continue;
                    }
                    if (trimmed[0] == '{' || trimmed[0] == '[')
                    {
                        cursor.close();
                        return LoadJsonServiceFile(path, config);
                    }
                    sawContent = true;
                }

                if (!ParseConfigLine(line, state))
                {
                    break;
                }
                readResult = cursor.nextLine(line);
            }

            if (readResult != ReturnCode::Success && readResult != ReturnCode::EndOfFile)
            {
                config.error =
                    "读取文件失败: " + path + "（ReturnCode=" + std::to_string(static_cast<int>(readResult)) + "）";
                return false;
            }

            return CommitServiceConfig(path, state, config);
        }
    } // namespace

    /// @brief      服务ID转名称
    /// @details    仅用于日志与诊断
    /// @param[in]  id 服务ID
    /// @return     服务名称，无效/未知ID返回空
    /// @warning    新增枚举值后必须在此补充 case
    /// @note       导出宏已写在头文件声明上；这里不能再写 constexpr（constexpr 函数必须在每个使用它的
    ///             翻译单元里可见，单独放 .cpp 会导致链接期找不到符号）
    std::string_view ServiceName(Id id) noexcept
    {
        switch (id)
        {
        case Null:
            return {};
        case Test:
            return "Test";
        case RPCGateway:
            return "RPCGateway";
        case SQL:
            return "SQL";
        case Registry:
            return "Registry";
        case ConfigCenter:
            return "ConfigCenter";
        case MonitorService:
            return "MonitorService";
        case SecurityService:
            return "SecurityService";
        case CertService:
            return "CertService";
        case TracingService:
            return "TracingService";
        case ServiceConsole:
            return "ServiceConsole";
        case AdminConsole:
            return "AdminConsole";
        case User:
            return "User";
        case Article:
            return "Article";
        case Blog:
            return "Blog";
        case Image:
            return "Image";
        case Video:
            return "Video";
        case Search:
            return "Search";
        }
        // 枚举已全覆盖；兜底返回以应对非法强转值
        return {};
    }

    /// @brief      按名称反查服务ID
    /// @param[in]  name 服务名称
    /// @param[out] id   查到则写入对应编号
    /// @return     查到返回 Success；名称为空返回 InvalidParam；未知名称返回 NotFound
    /// @note       实现单独放在本文件；头文件里声明为导出函数，不能标 inline
    ReturnCode ServiceIDFromName(std::string_view name, Id& id) noexcept
    {
        if (name.empty())
        {
            return ReturnCode::InvalidParam;
        }

        // 遍历
        for (const Id candidate : kAllServiceIDs)
        {
            if (Utils::String::EqualsIgnoreCase(ServiceName(candidate), name) == ReturnCode::Success)
            {
                id = candidate;
                return ReturnCode::Success;
            }
        }
        return ReturnCode::NotFound;
    }

    /// @brief      当前服务器ID
    /// @details    存储本服务进程的全局唯一ID
    /// @note       在 .cpp 中定义，头文件仅作 extern 声明
    Utils_API std::atomic<Id> serviceID{Id::Null};

    /// @brief      从配置文件读取服务编号
    /// @param[in]  path 配置文件路径；留空则按默认顺序查找
    /// @return     成功 Success；找不到文件 NotFound；解析失败 ConfigLoadFail
    ReturnCode loadServiceConfig(const std::string& path)
    {
        std::string filePath = path;
        if (filePath.empty())
        {
            filePath = Utils::File::Find::findFile(kServiceConfigFile);
        }

        if (filePath.empty())
        {
            ServiceState& state = GetServiceState();
            std::lock_guard<std::mutex> lock(state.mtx);
            state.error = std::string("未找到 ") + kServiceConfigFile;
            return ReturnCode::NotFound;
        }

        const ReturnCode fileCheck = Utils::File::Conn::isRegularFile(filePath);
        if (fileCheck != ReturnCode::Success)
        {
            ServiceState& state = GetServiceState();
            std::lock_guard<std::mutex> lock(state.mtx);
            state.error =
                "配置文件不可用: " + filePath + "（ReturnCode=" + std::to_string(static_cast<int>(fileCheck)) + "）";
            return ReturnCode::NotFound;
        }

        ServiceConfig config;
        if (!LoadServiceFile(filePath, config))
        {
            ServiceState& state = GetServiceState();
            std::lock_guard<std::mutex> lock(state.mtx);
            state.error = config.error;
            return ReturnCode::ConfigLoadFail;
        }
        return ReturnCode::Success;
    }

    /// @brief      获取当前服务配置快照
    /// @return     配置快照；未加载过时 fromFile 为 false、error 说明原因
    ServiceConfig currentServiceConfig()
    {
        ServiceConfig config;
        // 以当前生效编号为准：使用方可能已手动赋值
        config.id = serviceID.load();

        // 获取服务器信息快照
        ServiceState& state = GetServiceState();
        // 对快照上锁，然后赋值避免重复
        std::lock_guard<std::mutex> lock(state.mtx);
        config.name = state.name;
        config.ip = state.ip;
        config.port = state.port;
        config.filePath = state.filePath;
        config.fromFile = state.loaded;
        config.error = state.error;

        return config;
    }

    /// @brief      获取当前服务名
    /// @return     可直接用于日志显示的服务名称
    std::string serviceName()
    {
        const Id currentId = serviceID.load();

        ServiceState& state = GetServiceState();
        {
            std::lock_guard<std::mutex> lock(state.mtx);
            // 只有编号与配置一致时才用配置名：使用方手动改写 serviceID 后回退到枚举名
            if (state.loaded && state.id == currentId && !state.name.empty())
            {
                return state.name;
            }
        }

        const std::string_view enumName = ServiceName(currentId);
        if (!enumName.empty())
        {
            return std::string(enumName);
        }
        return "ID:" + std::to_string(static_cast<int>(currentId));
    }
} // namespace Utils::ServiceID
