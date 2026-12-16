/// @file        Id.cpp
/// @brief       服务编号枚举、名称转换与当前服务编号实现
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#include "ServiceID/Id.h"

#include <atomic>
#include <string_view>

#include "StringUtils.h"

namespace Utils::ServiceID
{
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
} // namespace Utils::ServiceID
