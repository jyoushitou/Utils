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
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "File/Conn.h"
#include "File/Input.h"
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
            std::mutex mtx;      ///< 保护下面各字段
            Id id = Id::Test;    ///< 配置里读到的编号
            std::string name;    ///< 配置里的服务名（空表示未显式配置）
            std::string filePath;    ///< 最近一次成功读取的文件
            std::string error;   ///< 最近一次失败原因
            bool loaded = false; ///< 是否已有成功加载的配置
        };

        /// @brief 取全局状态对象
        /// @return 进程内唯一的状态引用
        ServiceState& GetServiceState()
        {
            static ServiceState state;
            return state;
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
            const std::string trimmed = Utils::String::TrimCopy(text);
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
                if (Utils::File::Conn::isRegularFile(candidate) == ReturnCode::Success)
                {
                    return candidate;
                }
            }
            return {};
        }

        /// @brief 读取并解析配置文件
        /// @param[in]  path   配置文件路径
        /// @param[out] config 解析结果（含失败原因）
        /// @return 解析成功返回 true；此时全局 serviceID 已被更新
        /// @note 支持格式：`id = 11`、`id: 11`、裸数字 `11`、裸名字 `User`、
        ///       `name = User`、UTF-8 BOM、CRLF、`#`/`;`/`//` 注释、行尾 ` # 注释`
        bool LoadServiceFile(const std::string& path, ServiceConfig& config)
        {
            config = ServiceConfig{};
            config.filePath = path;

            Utils::File::FileString lines;
            const ReturnCode readResult = Utils::File::Input::readAllLines(path, lines);
            if (readResult != ReturnCode::Success)
            {
                config.error = "无法读取文件: " + path + "（ReturnCode=" +
                               std::to_string(static_cast<int>(readResult)) + "）";
                return false;
            }

            Id id = Id::Test;
            bool hasId = false;

            std::string name;
            bool hasName = false;
            
            std::string parseError;
            bool firstLine = true;

            for (std::string line : lines)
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

                std::string text = Utils::String::TrimCopy(line);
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
                    continue; // 允许 `name =` 这种留空占位
                }

                if (!key.empty())
                {
                    const std::string normalized = Utils::String::NormalizeKey(key);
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
                            if (ServiceIDFromName(value, byName) == ReturnCode::Success)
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
                        if (ServiceIDFromName(value, byName) == ReturnCode::Success)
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
                if (hasName && ServiceIDFromName(name, byName) == ReturnCode::Success)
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
            state.filePath = path;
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
    Utils_API std::atomic<Id> serviceID{Id::Test};

    /// @brief      从配置文件读取服务编号
    /// @param[in]  path 配置文件路径；留空则按默认顺序查找
    /// @return     成功 Success；找不到文件 NotFound；解析失败 ConfigLoadFail
    ReturnCode loadServiceConfig(const std::string& path)
    {
        std::string filePath = path;
        if (filePath.empty())
        {
            filePath = FindDefaultServiceFile();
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
            state.error = "配置文件不可用: " + filePath + "（ReturnCode=" +
                          std::to_string(static_cast<int>(fileCheck)) + "）";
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
        config.filePath = state.filePath;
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
