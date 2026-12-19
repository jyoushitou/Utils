#pragma once

#include <system_error>

#include "ReturnCode.h"

// 文件模块内部接口：只允许 source/File/ 下的实现包含，不安装、不对外导出。
namespace Utils::File::Detail
{
    /// @brief 文件系统错误码 → ReturnCode
    /// @details File 各子模块共用：权限、路径过长、只读、空间不足等统一映射
    /// @param[in] ec 文件系统错误码
    Utils::ReturnCode MapFsError(const std::error_code& ec);
} // namespace Utils::File::Detail
