/// @file        ServiceID.cpp
/// @brief       服务ID与微服务编号配置
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#include <cctype>
#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "ServiceID.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <sys/types.h>
#include <unistd.h>
#endif

namespace Utils::ServiceID
{
    namespace
    {
        /// @brief 服务配置的运行时状态
        /// @details 只记录「配置里写了什么」，全局编号仍以 Utils::serviceID 为准
        /// @note 多线程访问需要加锁，故用函数内静态对象（C++11 起初始化是线程安全的）
        struct ServiceState
        {
            std::mutex mtx;                 ///< 保护下面各字段
            Id id = Id::Test; ///< 配置里读到的编号
            std::string name;               ///< 配置里的服务名（空表示未显式配置）
            std::string file;               ///< 最近一次成功读取的文件
            std::string error;              ///< 最近一次失败原因
            bool loaded = false;            ///< 是否已有成功加载的配置
        };

        /// @brief 取全局状态对象
        /// @return 进程内唯一的状态引用
        ServiceState& GetServiceState()
        {
            static ServiceState state;
            return state;
        }

        /// @brief 去掉首尾空白
        /// @param[in] text 原文本
        /// @return 去掉首尾空白后的副本（\r 也视为空白，兼容 Windows 换行）
        std::string TrimCopy(const std::string& text)
        {
            std::size_t begin = 0;
            while (begin < text.size() && std::isspace(static_cast<unsigned char>(text[begin])) != 0)
            {
                ++begin;
            }
            std::size_t end = text.size();
            while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0)
            {
                --end;
            }
            return text.substr(begin, end - begin);
        }

        /// @brief 判断是否普通文件
        /// @param[in] path 待检查路径
        /// @return 存在且是普通文件返回 true；目录或不存在返回 false
        /// @note 用 error_code 版本，避免权限等问题抛异常
        bool IsRegularFile(const std::string& path)
        {
            std::error_code ec;
            return std::filesystem::is_regular_file(std::filesystem::path(path), ec);
        }

        /// @brief 取可执行文件所在目录
        /// @return 目录路径；取不到时返回空串
        /// @note Windows 用 GetModuleFileNameA，Linux 用 /proc/self/exe
        std::string ExecutableDir()
        {
#ifdef _WIN32
            char buffer[MAX_PATH] = {0};
            const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
            if (length == 0 || length >= MAX_PATH)
            {
                return {};
            }
            return std::filesystem::path(buffer).parent_path().string();
#else
            char buffer[4096] = {0};
            const ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
            if (length <= 0)
            {
                return {};
            }
            buffer[length] = '\0';
            return std::filesystem::path(buffer).parent_path().string();
#endif
        }

        /// @brief 严格解析整数
        /// @param[in]  text  待解析文本，允许前后空白、正负号、0x 十六进制
        /// @param[out] value 解析结果
        /// @return 整串都是合法数字时返回 true
        /// @note 与 std::stoi 不同：不接受 "11abc" 这种半截数字，避免配错却悄悄生效
        bool ParseIntStrict(const std::string& text, long& value)
        {
            const std::string trimmed = TrimCopy(text);
            if (trimmed.empty())
            {
                return false;
            }

            std::size_t offset = 0;
            if (trimmed[offset] == '+' || trimmed[offset] == '-')
            {
                ++offset;
            }

            int base = 10;
            if (trimmed.size() >= offset + 2 && trimmed[offset] == '0' &&
                (trimmed[offset + 1] == 'x' || trimmed[offset + 1] == 'X'))
            {
                base = 16;
                offset += 2;
            }

            if (offset >= trimmed.size())
            {
                return false;
            }

            for (std::size_t i = offset; i < trimmed.size(); ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(trimmed[i]);
                const bool valid = (base == 10) ? (ch >= '0' && ch <= '9') : (std::isxdigit(ch) != 0);
                if (!valid)
                {
                    return false;
                }
            }

            errno = 0;
            char* end = nullptr;
            const long parsed = std::strtol(trimmed.c_str(), &end, base);
            if (errno != 0 || end == nullptr || *end != '\0')
            {
                return false;
            }
            value = parsed;
            return true;
        }

        /// @brief 规范化配置键名
        /// @param[in] key 原始键名，如 "Service_ID"
        /// @return 小写并去掉空格/制表符/下划线/连字符后的键名，如 "serviceid"
        std::string NormalizeKey(const std::string& key)
        {
            std::string normalized;
            normalized.reserve(key.size());
            for (const char ch : key)
            {
                const unsigned char c = static_cast<unsigned char>(ch);
                if (c == ' ' || c == '\t' || c == '_' || c == '-')
                {
                    continue;
                }
                normalized += static_cast<char>(std::tolower(c));
            }
            return normalized;
        }

        /// @brief 去掉值两端的成对引号
        /// @param[in] value 原始值
        /// @return 去引号后的值（没有引号则只去首尾空白）
        std::string Unquote(const std::string& value)
        {
            std::string trimmed = TrimCopy(value);
            if (trimmed.size() >= 2 && ((trimmed.front() == '"' && trimmed.back() == '"') ||
                                        (trimmed.front() == '\'' && trimmed.back() == '\'')))
            {
                trimmed = trimmed.substr(1, trimmed.size() - 2);
            }
            return trimmed;
        }

        /// @brief 按默认顺序查找配置文件
        /// @return 找到的文件路径；都没找到返回空串
        /// @note 顺序：当前工作目录 → 可执行文件目录 → 可执行文件目录/config
        std::string FindDefaultServiceFile()
        {
            std::vector<std::string> candidates;
            candidates.emplace_back(kServiceConfigFile);

            const std::string exeDir = ExecutableDir();
            if (!exeDir.empty())
            {
                candidates.push_back(exeDir + "/" + kServiceConfigFile);
                candidates.push_back(exeDir + "/config/" + kServiceConfigFile);
            }

            for (const std::string& candidate : candidates)
            {
                if (IsRegularFile(candidate))
                {
                    return candidate;
                }
            }
            return {};
        }

        /// @brief 读取并解析配置文件
        /// @param[in]  file   配置文件路径
        /// @param[out] config 解析结果（含失败原因）
        /// @return 解析成功返回 true；此时全局 serviceID 已被更新
        /// @note 支持格式：`id = 11`、`id: 11`、裸数字 `11`、裸名字 `User`、
        ///       `name = User`、UTF-8 BOM、CRLF、`#`/`;`/`//` 注释、行尾 ` # 注释`
        bool LoadServiceFile(const std::string& file, ServiceConfig& config)
        {
            config = ServiceConfig{};
            config.file = file;

            std::ifstream input(file.c_str(), std::ios::binary);
            if (!input)
            {
                config.error = "无法打开文件: " + file;
                return false;
            }

            Id id = Id::Test;
            bool hasId = false;
            std::string name;
            bool hasName = false;
            std::string parseError;
            std::string line;
            bool firstLine = true;

            while (std::getline(input, line))
            {
                if (firstLine)
                {
                    firstLine = false;
                    // 去掉 UTF-8 BOM：记事本保存的文件常带，否则第一项键名会解析失败
                    if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                        static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF)
                    {
                        line.erase(0, 3);
                    }
                }

                std::string text = TrimCopy(line);
                if (text.empty() || text[0] == '#' || text[0] == ';' ||
                    (text.size() >= 2 && text[0] == '/' && text[1] == '/'))
                {
                    continue;
                }

                std::string key;
                std::string value = text;
                const std::size_t assignPos = text.find_first_of("=:");
                if (assignPos != std::string::npos)
                {
                    key = TrimCopy(text.substr(0, assignPos));
                    value = TrimCopy(text.substr(assignPos + 1));
                }

                // 行尾注释：`id = 11   # 用户服务` 只取 `11`
                const std::size_t commentPos = value.find(" #");
                if (commentPos != std::string::npos)
                {
                    value = TrimCopy(value.substr(0, commentPos));
                }
                value = Unquote(value);

                if (value.empty() && !key.empty())
                {
                    continue; // 允许 `name =` 这种留空占位
                }

                if (!key.empty())
                {
                    const std::string normalized = NormalizeKey(key);
                    if (normalized == "id" || normalized == "serviceid" || normalized == "servicenumber" ||
                        normalized == "number" || normalized == "num" || normalized == "code" ||
                        normalized == "servicecode")
                    {
                        long parsed = 0;
                        if (!ParseIntStrict(value, parsed))
                        {
                            parseError = "服务编号不是合法整数: " + value;
                            break;
                        }
                        id = static_cast<Id>(parsed);
                        hasId = true;
                    }
                    else if (normalized == "name" || normalized == "servicename" || normalized == "title")
                    {
                        name = value;
                        hasName = true;
                        if (!hasId)
                        {
                            Id byName = Id::Test;
                            if (ServiceIDFromName(value, byName))
                            {
                                id = byName;
                                hasId = true;
                            }
                        }
                    }
                    else
                    {
                        parseError = "未知配置项: " + key;
                        break;
                    }
                }
                else
                {
                    // 裸值：数字当编号，其余当名字
                    long parsed = 0;
                    if (ParseIntStrict(value, parsed))
                    {
                        id = static_cast<Id>(parsed);
                        hasId = true;
                    }
                    else
                    {
                        Id byName = Id::Test;
                        if (ServiceIDFromName(value, byName))
                        {
                            id = byName;
                            hasId = true;
                        }
                        name = value;
                        hasName = true;
                    }
                }
            }

            if (parseError.empty() && !hasId)
            {
                Id byName = Id::Test;
                if (hasName && ServiceIDFromName(name, byName))
                {
                    id = byName;
                    hasId = true;
                }
                else if (hasName)
                {
                    parseError = "无法识别的服务名: " + name + "（请改成 id = <编号>，或使用内置服务名）";
                }
                else
                {
                    parseError = "缺少服务编号（写 id = 11，或直接写一行数字）";
                }
            }
            if (parseError.empty() && static_cast<int>(id) < 0)
            {
                parseError = "服务编号不能为负数";
            }

            if (!parseError.empty())
            {
                config.error = parseError;
                return false;
            }

            // 配置里没写名字时回退到内置枚举名；未知编号留空，展示时再兜底成 ID:<编号>
            if (name.empty())
            {
                name.assign(ServiceName(id));
            }

            config.id = id;
            config.name = name;
            config.fromFile = true;
            config.error.clear();

            // 关键：全局编号以配置文件为准，使用方无需再写 serviceID = RPCGateway;
            serviceID.store(id);

            ServiceState& state = GetServiceState();
            std::lock_guard<std::mutex> lock(state.mtx);
            state.id = id;
            state.name = name;
            state.file = file;
            state.error.clear();
            state.loaded = true;
            return true;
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
    /// @details    忽略大小写的 ASCII 比较，便于配置文件里写 User / user / USER
    /// @param[in]  name 服务名称
    /// @param[out] id   查到则写入对应编号
    /// @return     查到时返回 true，未知名称返回 false
    /// @note       实现单独放在本文件；头文件里声明为导出函数，不能标 inline
    bool ServiceIDFromName(std::string_view name, Id& id) noexcept
    {
        // 遍历
        for (const Id candidate : kAllServiceIDs)
        {
            const std::string_view candidateName = ServiceName(candidate);
            if (candidateName.size() != name.size())
            {
                continue;
            }

            bool same = true;
            for (std::size_t i = 0; i < name.size(); ++i)
            {
                const unsigned char left = static_cast<unsigned char>(candidateName[i]);
                const unsigned char right = static_cast<unsigned char>(name[i]);
                const unsigned char lowerLeft =
                    (left >= 'A' && left <= 'Z') ? static_cast<unsigned char>(left - 'A' + 'a') : left;
                const unsigned char lowerRight =
                    (right >= 'A' && right <= 'Z') ? static_cast<unsigned char>(right - 'A' + 'a') : right;
                if (lowerLeft != lowerRight)
                {
                    same = false;
                    break;
                }
            }

            if (same)
            {
                id = candidate;
                return true;
            }
        }
        return false;
    }

    /// @brief      当前服务器ID
    /// @details    存储本服务进程的全局唯一ID
    /// @note       在 .cpp 中定义，头文件仅作 extern 声明
    Utils_API std::atomic<Id> serviceID{Id::Test};

    /// @brief      从配置文件读取服务编号
    bool loadServiceConfig(const std::string& path)
    {
        std::string file = path;
        if (file.empty())
        {
            file = FindDefaultServiceFile();
        }

        if (file.empty() || !IsRegularFile(file))
        {
            ServiceState& state = GetServiceState();
            std::lock_guard<std::mutex> lock(state.mtx);
            state.error = file.empty() ? (std::string("未找到 ") + kServiceConfigFile) : ("文件不存在: " + file);
            return false;
        }

        ServiceConfig config;
        if (!LoadServiceFile(file, config))
        {
            ServiceState& state = GetServiceState();
            std::lock_guard<std::mutex> lock(state.mtx);
            state.error = config.error;
            return false;
        }
        return true;
    }

    /// @brief      获取当前服务配置快照
    ServiceConfig currentServiceConfig()
    {
        ServiceConfig config;
        config.id = serviceID.load(); // 以当前生效编号为准：使用方可能已手动赋值

        ServiceState& state = GetServiceState();
        std::lock_guard<std::mutex> lock(state.mtx);
        config.name = state.name;
        config.file = state.file;
        config.fromFile = state.loaded;
        config.error = state.error;
        return config;
    }

    /// @brief      获取当前服务名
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
