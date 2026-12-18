/// @brief       服务返回码
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#pragma once

namespace Utils
{
    /// @brief 服务业务返回码
    enum class ReturnCode : int
    {
        Success = 0,           ///< 运行正确
        InvalidParam = 11,     ///< 参数非法
        ParamMissing = 12,     ///< 缺少必填参数
        NullPointer = 13,      ///< 空指针
        NotFound = 21,         ///< 资源不存在
        AlreadyExists = 22,    ///< 资源已存在
        NotMatched = 23,       ///< 比较/匹配不成立（如忽略大小写比较不相等）
        Inactive = 24,         ///< 功能/状态未启用（如非调试构建、控制台关闭）
        EndOfFile = 25,        ///< 已到文件末尾（如起始行超过末尾、没有可读行）
        NotOpen = 26,          ///< 文件/游标尚未打开（如 LineCursor 未 open 就读取）
        PermissionDenied = 31, ///< 权限不足
        Unauthorized = 32,     ///< 未登录 / 身份校验失败
        InternalError = 51,    ///< 服务内部未知异常
        ConfigLoadFail = 52,   ///< 配置加载失败
        IoError = 53,          ///< 文件读写、IO 失败
        PathTooLong = 54,      ///< 路径/文件名过长
        NotDirectory = 55,     ///< 路径不是目录
        ReadOnlyFileSystem = 56, ///< 只读文件系统
        NoSpaceLeft = 57,      ///< 磁盘空间不足
        TooManyOpenFiles = 58, ///< 打开文件数超限
        NotFile = 59,          ///< 路径存在但不是普通文件（如目录）
        ParseFail = 60,        ///< 文本解析失败（如 JSON 语法错误）
        Timeout = 61,          ///< 请求超时
        Busy = 62,             ///< 服务繁忙、限流
        TimeParseFail = 63,    ///< 时间字符串解析失败
        TimeUnitInvalid = 64,  ///< 时间单位非法
        TimeOverflow = 65,     ///< 时间计算或单位换算溢出
        NotChecked = 66        ///< 尚未检查/尚未初始化
    };

} // namespace Utils
