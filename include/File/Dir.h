/// @file        File/Dir.h
/// @brief       目录工具：检查 / 确保存在 / 严格创建 / 可执行目录
/// @author      jyoushitou
/// @date        2026-12-17
/// @copyright   Copyright (c) 2026

#pragma once

#include <string>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Dir
{
    /// @brief      获取当前可执行文件所在目录
    /// @return     目录路径；获取失败返回空串
    Utils_API std::string executableDir();

    /// @brief      检查目录
    /// @details    只检查不创建：目录存在且确实是目录才算成功
    /// @param[in]  dir 目录路径
    /// @return     存在且是目录 Success；不存在 NotFound；路径存在但不是目录 NotDirectory；
    ///             路径为空 InvalidParam；其他文件系统错误按 ReturnCode 细分（IoError/PathTooLong 等）
    Utils_API Utils::ReturnCode checkDir(const std::string& dir);

    /// @brief      确保目录存在
    /// @details    目录不存在则递归创建；已存在视为成功（幂等）
    /// @param[in]  dir 目录路径
    /// @return     成功 Success；参数为空 InvalidParam；权限不足 PermissionDenied；
    ///             同名文件冲突 AlreadyExists；路径过长 PathTooLong；只读文件系统 ReadOnlyFileSystem；
    ///             空间不足 NoSpaceLeft；打开文件数超限 TooManyOpenFiles；其他失败 IoError
    Utils_API Utils::ReturnCode ensureDir(const std::string& dir);

    /// @brief      严格创建目录
    /// @details    目录已存在不算成功；不存在则递归创建
    /// @param[in]  dir 待创建的目录
    /// @return     创建成功 Success；已存在 AlreadyExists；参数为空 InvalidParam；
    ///             权限不足 PermissionDenied；路径过长 PathTooLong；只读文件系统 ReadOnlyFileSystem；
    ///             空间不足 NoSpaceLeft；打开文件数超限 TooManyOpenFiles；其他失败 IoError
    Utils_API Utils::ReturnCode createDir(const std::string& dir);
} // namespace Utils::File::Dir
