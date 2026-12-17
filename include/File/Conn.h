/// @file        File/Conn.h
/// @brief       文件连接与日志文件状态
/// @author      jyoushitou
/// @date        2026-12-12
/// @copyright   Copyright (c) 2026

#pragma once

#include <cstddef>
#include <string>

#include "ReturnCode.h"

// 由 CMake 的 generate_export_header() 生成（构建目录或安装目录的 include/ 下）：
// 静态库时 Utils_API 展开为空，动态库时展开为 __declspec(dllexport/dllimport)。
#include "UtilsExport.h"

namespace Utils::File::Conn
{
    /// @brief      日志的写入路径
    /// @details    日志文件存放的目录
    /// @note       含 inline 的变量每个翻译单元各有一份，无需导出宏
    inline std::string logsdir = "logs";

    /// @brief      日志写缓冲区大小（字节）
    /// @details    日志先攒在内存缓冲区，达到该大小或 128 行时一次性写入文件，
    ///             把多次 write/flush 合并成一次，减少 I/O 次数
    /// @note       仅正式发布（Release）生效：Debug 构建为保证崩溃/断点前可见，默认逐行直写并 flush；
    ///             设为 0 表示不缓冲（每行直接写文件）
    inline std::size_t logBufferBytes = 64 * 1024;

    /// @brief      设置日志写缓冲区大小
    /// @details    logBufferLen 以 KB 为单位，换算为字节后更新缓冲阈值
    /// @param[in]  logBufferLen 写缓冲区大小，单位 KB，默认 64
    /// @return     成功 Success；传入 0 或换算后溢出返回 InvalidParam
    /// @note       仅 Release 生效；Debug 构建仍逐行直写
    Utils_API Utils::ReturnCode setLogsBufferLength(std::size_t logBufferLen = 64);

    /// @brief      设置自定义的日志文件目录
    /// @details    修改日志文件存放目录；会关闭当前日志文件，下次写入时按新目录重开
    /// @param[in]  dir 日志目录路径
    /// @return     成功 Success；路径为空/非法 InvalidParam；权限不足 PermissionDenied；
    ///             同名文件冲突 AlreadyExists；路径过长 PathTooLong；只读文件系统 ReadOnlyFileSystem；
    ///             空间不足 NoSpaceLeft；打开文件数超限 TooManyOpenFiles；其他失败 IoError
    /// @warning    目录不存在时会尝试创建
    Utils_API Utils::ReturnCode setLogsDir(const std::string dir);

    /// @brief      判断文件/目录是否存在
    /// @details    只判断路径是否存在，不区分文件还是目录；文件系统错误映射为 ReturnCode
    /// @param[in]  path 路径
    /// @return     存在 Success；不存在 NotFound；参数为空 InvalidParam；其余按 ReturnCode 细分
    Utils_API Utils::ReturnCode exists(const std::string& path);

    /// @brief      判断路径是否为普通文件
    /// @details    跟随符号链接判断；目录等非普通文件返回 NotFile
    /// @param[in]  path 路径
    /// @return     是普通文件 Success；不存在 NotFound；存在但不是普通文件 NotFile；
    ///             参数为空 InvalidParam；其余文件系统错误按 ReturnCode 细分
    Utils_API Utils::ReturnCode isRegularFile(const std::string& path);

    /// @brief      获取文件大小
    /// @details    只对普通文件有效；跟随符号链接，返回字节数
    /// @param[in]  path 文件路径
    /// @param[out] size 文件大小（字节）；失败时不修改
    /// @return     成功 Success；路径为空 InvalidParam；不存在 NotFound；
    ///             不是普通文件 NotFile；其余文件系统错误按 ReturnCode 细分
    Utils_API Utils::ReturnCode fileSize(const std::string& path, std::size_t& size);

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

    /// @brief      获取当前日志文件路径
    /// @return     形如 `logs/2026-11-30-logs.txt`；尚未写入过日志时返回将要使用的路径
    Utils_API std::string currentLogFile();

    /// @brief      关闭日志文件
    /// @details    先 flush 再关闭；下次写日志时自动重新打开
    Utils_API void closeLog();
} // namespace Utils::File::Conn
