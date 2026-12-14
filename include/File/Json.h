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

        /// @brief 当前类型
        /// @return JsonType
        JsonType type() const noexcept;
        /// @brief 是否为 null
        /// @return 是 null 返回 true
        bool isNull() const noexcept;
        /// @brief 是否为布尔值
        /// @return 是 bool 返回 true
        bool isBool() const noexcept;
        /// @brief 是否为数字
        /// @return 是 number 返回 true
        bool isNumber() const noexcept;
        /// @brief 是否为字符串
        /// @return 是 string 返回 true
        bool isString() const noexcept;
        /// @brief 是否为数组
        /// @return 是 array 返回 true
        bool isArray() const noexcept;
        /// @brief 是否为对象
        /// @return 是 object 返回 true
        bool isObject() const noexcept;

        /// @brief 读取布尔值
        /// @return 布尔值；类型不匹配返回 false
        bool asBool() const noexcept;
        /// @brief 读取数字
        /// @return 数字；类型不匹配返回 0
        double asNumber() const noexcept;
        /// @brief 读取字符串
        /// @return 字符串引用；类型不匹配返回空串
        const std::string& asString() const;
        /// @brief 读取数组
        /// @return 数组引用；类型不匹配返回空数组
        const Array& asArray() const;
        /// @brief 读取对象
        /// @return 对象引用；类型不匹配返回空对象
        const Object& asObject() const;

        /// @brief 可变访问数组
        /// @details 类型不匹配时会转换为 Array
        /// @return 数组引用
        Array& asArray();
        /// @brief 可变访问对象
        /// @details 类型不匹配时会转换为 Object
        /// @return 对象引用
        Object& asObject();
        /// @brief 可变访问字符串
        /// @details 类型不匹配时会转换为 String
        /// @return 字符串引用
        std::string& asString();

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
                static_assert(!std::is_same_v<T, T>, "JsonValue: 不支持的设置类型");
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
        void setNullImpl();
        void setBoolImpl(bool value);
        void setNumberImpl(double value);
        void setStringImpl(std::string value);
        void setArrayImpl(Array value);
        void setObjectImpl(Object value);

        struct Impl;
        std::unique_ptr<Impl> impl_;
    };

    /// @brief      解析 JSON 文本
    /// @details    支持对象、数组、字符串、数字、bool、null；
    ///             字符串支持常见转义及 \uXXXX（含 UTF-16 代理对）
    /// @param[in]  text   JSON 文本
    /// @param[out] value  解析结果（仅成功时更新）
    /// @param[out] error  可选，解析失败时的原因
    /// @return     成功 Success；语法/结构错误 ParseFail
    /// @note       嵌套深度上限 256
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
