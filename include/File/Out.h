/// @file        File/Out.h
/// @brief       文件输出
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Out
{
    /// @brief      追加写入文件
    /// @details    以追加方式向指定文件写入内容
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容
    /// @return     成功返回 ReturnCode::Success；参数为空返回 InvalidParam；
    ///             打开/写入失败按 ReturnCode 细分（IoError/PathTooLong/PermissionDenied/NoSpaceLeft 等）
    Utils_API ReturnCode outFileAdd(const std::string& addr, const std::string& msg);

    /// @brief      覆写文件
    /// @details    以覆盖方式向指定文件写入内容
    /// @param[in]  addr 文件路径
    /// @param[in]  msg  待写入内容
    /// @return     成功返回 ReturnCode::Success；参数为空返回 InvalidParam；
    ///             打开/写入失败按 ReturnCode 细分（IoError/PathTooLong/PermissionDenied/NoSpaceLeft 等）
    Utils_API ReturnCode outFileWirte(const std::string& addr, const std::string& msg);

} // namespace Utils::File::Out
