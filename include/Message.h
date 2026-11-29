/// @brief       服务ID定义
/// @author      jyoushitou
/// @date        2026-09-16
/// @copyright   Copyright (c) 2026

// 防止重复包含
#pragma once

#include <cstddef>
#include <string_view>

/// @brief      服务ID
/// @details    唯一的服务寻址标识，会写入消息头，两端必须一致
/// @note       显式赋值，禁止依赖默认递增
enum ServiceID : int
{
    Test = 0,         ///< 无效/未指定
    RPCGateway = 1,      ///< RPC网关服务：请求转发与路由
    SQL = 2,             ///< SQL数据库服务：数据持久化
    Registry = 3,        ///< 注册中心服务：服务发现与注册
    ConfigCenter = 4,    ///< 配置中心服务：统一配置管理
    MonitorService = 5,  ///< 监控服务：运行状态监控
    SecurityService = 6, ///< 安全服务：访问控制与安全防护
    CertService = 7,     ///< 证书服务：证书签发与管理
    TracingService = 8,  ///< 链路追踪服务：分布式链路追踪
    ServiceConsole = 9,  ///< 服务控制台：服务管理界面
    AdminConsole = 10,   ///< 管理控制台：后台管理界面
    User = 11,           ///< 用户服务：用户信息与认证
    Article = 12,        ///< 文章服务：文章内容管理
    Blog = 13,           ///< 博客服务：博客业务逻辑
    Image = 14,          ///< 图片服务：图片上传与处理
    Video = 15,          ///< 视频服务：视频上传与处理
    Search = 16,         ///< 搜索服务：全文检索
};

/// @brief      全部已登记的服务ID
/// @details    供「按名称反查编号」使用；新增枚举值时请同步补进此表
/// @note       显式列出，避免依赖枚举取值的连续性
inline constexpr ServiceID kAllServiceIDs[] = {
    Test,           RPCGateway,     SQL,            Registry,       ConfigCenter,   MonitorService,
    SecurityService, CertService,   TracingService, ServiceConsole, AdminConsole,   User,
    Article,        Blog,           Image,          Video,          Search,
};

/// @brief      服务ID转名称
/// @details    仅用于日志与诊断
/// @param[in]  id 服务ID
/// @return     服务名称，无效/未知ID返回空
/// @warning    新增枚举值后必须在此补充 case
/// @note       编译期可求值，无堆分配
constexpr std::string_view ServiceName(ServiceID id) noexcept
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
/// @note       与 ServiceName() 互为反向操作
inline bool ServiceIDFromName(std::string_view name, ServiceID& id) noexcept
{
    for (const ServiceID candidate : kAllServiceIDs)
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
            const unsigned char lowerLeft = (left >= 'A' && left <= 'Z') ? static_cast<unsigned char>(left - 'A' + 'a') : left;
            const unsigned char lowerRight = (right >= 'A' && right <= 'Z') ? static_cast<unsigned char>(right - 'A' + 'a') : right;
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

