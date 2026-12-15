/// @file        File/Json.h
/// @brief       JSON 读写与解析
/// @author      jyoushitou
/// @date        2026-12-15
/// @copyright   Copyright (c) 2026

#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "ReturnCode.h"
#include "UtilsExport.h"

namespace Utils::File::Json
{
    /// @brief JSON 值类型
    enum class JsonType
    {
        Null,   ///< 空值
        Bool,   ///< 布尔值
        Number, ///< 数字（内部以 double 存储）
        String, ///< 字符串（UTF-8）
        Array,  ///< 数组
        Object  ///< 对象（键按字典序存储）
    };

    /// @brief JSON 值
    /// @details 支持 null / bool / number / string / array / object，可嵌套
    /// @note 值语义：拷贝是深拷贝；移动后源对象不应再使用
    class Utils_API JsonValue
    {
    public:
        /// @brief JSON 数组
        using Array = std::vector<JsonValue>;
        /// @brief JSON 对象
        using Object = std::map<std::string, JsonValue>;

        /// @brief 构造 null
        JsonValue();
        /// @brief 构造任意受支持的 JSON 值
        /// @details 支持 bool、所有算术类型（统一转为 double）、std::string、C 字符串、
        ///          Array、Object 与 nullptr；字符串/容器支持移动
        /// @param[in] value 值
        template <typename T,
                  std::enable_if_t<!std::is_same_v<std::decay_t<T>, JsonValue>, int> = 0>
        JsonValue(T&& value) : JsonValue()
        {
            set(std::forward<T>(value));
        }
        /// @brief 析构
        ~JsonValue();

        /// @brief 拷贝构造（深拷贝）
        /// @param[in] other 源对象
        JsonValue(const JsonValue& other);
        /// @brief 拷贝赋值（深拷贝）
        /// @param[in] other 源对象
        /// @return 自身引用
        JsonValue& operator=(const JsonValue& other);
        /// @brief 移动构造
        /// @param[in] other 源对象
        JsonValue(JsonValue&& other) noexcept;
        /// @brief 移动赋值
        /// @param[in] other 源对象
        /// @return 自身引用
        JsonValue& operator=(JsonValue&& other) noexcept;

        /// @brief 当前类型（类型查询统一入口）
        /// @return JsonType
        JsonType type() const noexcept;
        /// @brief 是否为指定类型
        /// @param[in] expected 目标类型
        /// @return 类型一致返回 true
        bool is(JsonType expected) const noexcept;

        /// @brief 读取指定类型的值
        /// @tparam T bool / double / std::string / Array / Object
        /// @return 类型匹配时返回内部值的 const 引用；不匹配时返回默认空值
        /// @note   T 不支持时编译期报错
        template <typename T>
        const T& as() const
        {
            if constexpr (std::is_same_v<T, bool>)
            {
                return boolRef();
            }
            else if constexpr (std::is_same_v<T, double>)
            {
                return numberRef();
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                return stringRef();
            }
            else if constexpr (std::is_same_v<T, Array>)
            {
                return arrayRef();
            }
            else if constexpr (std::is_same_v<T, Object>)
            {
                return objectRef();
            }
            else
            {
                static_assert(AlwaysFalse<T>::value, "JsonValue: 不支持的 as 类型");
            }
        }

        /// @brief 可变读取字符串 / 数组 / 对象
        /// @details 类型不匹配时会转换为对应类型
        /// @tparam T std::string / Array / Object
        /// @return 内部值的引用
        template <typename T,
                  std::enable_if_t<std::is_same_v<T, std::string> || std::is_same_v<T, Array> ||
                                   std::is_same_v<T, Object>, int> = 0>
        T& as()
        {
            if constexpr (std::is_same_v<T, std::string>)
            {
                return stringRef();
            }
            else if constexpr (std::is_same_v<T, Array>)
            {
                return arrayRef();
            }
            else
            {
                return objectRef();
            }
        }

        /// @brief 设置任意受支持的 JSON 值
        /// @details 支持 bool、所有算术类型（统一转为 double）、std::string、C 字符串、
        ///          Array、Object 与 nullptr；字符串/容器支持移动
        /// @param[in] value 值
        template <typename T,
                  std::enable_if_t<!std::is_same_v<std::decay_t<T>, JsonValue>, int> = 0>
        void set(T&& value)
        {
            using U = std::decay_t<T>;
            if constexpr (std::is_same_v<U, std::nullptr_t>)
            {
                setNullImpl();
            }
            else if constexpr (std::is_same_v<U, bool>)
            {
                setBoolImpl(value);
            }
            else if constexpr (std::is_arithmetic_v<U>)
            {
                setNumberImpl(static_cast<double>(value));
            }
            else if constexpr (std::is_same_v<U, std::string>)
            {
                setStringImpl(std::forward<T>(value));
            }
            else if constexpr (std::is_same_v<U, const char*> || std::is_same_v<U, char*>)
            {
                const char* text = value;
                setStringImpl(text != nullptr ? std::string(text) : std::string());
            }
            else if constexpr (std::is_same_v<U, Array>)
            {
                setArrayImpl(std::forward<T>(value));
            }
            else if constexpr (std::is_same_v<U, Object>)
            {
                setObjectImpl(std::forward<T>(value));
            }
            else
            {
                static_assert(AlwaysFalse<T>::value, "JsonValue: 不支持的设置类型");
            }
        }

        /// @brief 对象中是否存在指定键
        /// @param[in] key 键名
        /// @return 是对象且存在该键返回 true
        bool contains(const std::string& key) const;

        /// @brief 查找对象成员
        /// @param[in] key 键名
        /// @return 找到返回成员指针；非对象或不存在返回 nullptr
        const JsonValue* find(const std::string& key) const;
        /// @brief 查找对象成员
        /// @param[in] key 键名
        /// @return 找到返回成员指针；非对象或不存在返回 nullptr
        JsonValue* find(const std::string& key);

    private:
        /// @brief 恒假类型，用于在 if constexpr 的 else 分支触发 static_assert
        template <typename>
        struct AlwaysFalse : std::false_type
        {
        };

        /// @brief 读取 bool 引用（类型不匹配返回 false）
        const bool& boolRef() const;
        /// @brief 读取数字引用（类型不匹配返回 0）
        const double& numberRef() const;
        /// @brief 读取字符串引用（类型不匹配返回空串）
        const std::string& stringRef() const;
        /// @brief 读取数组引用（类型不匹配返回空数组）
        const Array& arrayRef() const;
        /// @brief 读取对象引用（类型不匹配返回空对象）
        const Object& objectRef() const;
        /// @brief 可变访问字符串（类型不匹配会转换为 String）
        std::string& stringRef();
        /// @brief 可变访问数组（类型不匹配会转换为 Array）
        Array& arrayRef();
        /// @brief 可变访问对象（类型不匹配会转换为 Object）
        Object& objectRef();

        /// @brief 重置为 null
        void setNullImpl();
        /// @brief 设置为布尔值
        /// @param[in] value 布尔值
        void setBoolImpl(bool value);
        /// @brief 设置为数字
        /// @param[in] value 数字
        void setNumberImpl(double value);
        /// @brief 设置为字符串
        /// @param[in] value 字符串（移动）
        void setStringImpl(std::string value);
        /// @brief 设置为数组
        /// @param[in] value 数组（移动）
        void setArrayImpl(Array value);
        /// @brief 设置为对象
        /// @param[in] value 对象（移动）
        void setObjectImpl(Object value);

        /// @brief 内部实现（pimpl）
        struct Impl;
        /// @brief 内部实现指针
        std::unique_ptr<Impl> impl_;
    };

    /// @brief      解析 JSON 文本
    /// @details    支持对象、数组、字符串、数字、bool、null；
    ///             字符串支持常见转义及 \uXXXX（含 UTF-16 代理对）
    /// @param[in]  text   JSON 文本
    /// @param[out] value  解析结果（仅成功时更新）
    /// @param[out] error  可选，解析失败时的原因
    /// @return     成功 Success；语法/结构错误 ParseFail
    /// @note       支持 UTF-8 BOM；嵌套深度上限 256
    Utils_API ReturnCode parse(const std::string& text, JsonValue& value, std::string* error = nullptr);

    /// @brief      读取并解析 JSON 文件
    /// @param[in]  path  文件路径
    /// @param[out] value 解析结果（仅成功时更新）
    /// @param[out] error 可选，读取/解析失败时的原因
    /// @return     成功 Success；文件读取错误按 ReturnCode 细分；解析错误 ParseFail
    Utils_API ReturnCode parseFile(const std::string& path, JsonValue& value, std::string* error = nullptr);

    /// @brief      序列化为 JSON 文本
    /// @param[in]  value  待序列化的值
    /// @param[in]  pretty 是否格式化缩进（2 空格）
    /// @return     JSON 文本
    /// @note       对象键按字典序输出，数字使用最短表示
    Utils_API std::string stringify(const JsonValue& value, bool pretty = false);

    /// @brief      将 JSON 写入文件
    /// @param[in]  path   文件路径
    /// @param[in]  value  待写入的值
    /// @param[in]  pretty 是否格式化缩进
    /// @return     成功 Success；路径/IO 错误按 ReturnCode 细分
    Utils_API ReturnCode writeFile(const std::string& path, const JsonValue& value, bool pretty = true);
} // namespace Utils::File::Json
