/// @file        File/Json.cpp
/// @brief       JSON 读写与解析
/// @author      jyoushitou
/// @date        2026-12-15
/// @copyright   Copyright (c) 2026

#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <system_error>
#include <utility>

#include "File/Input.h"
#include "File/Json.h"
#include "File/Out.h"

namespace Utils::File::Json
{
    /// @brief JsonValue 的内部实现
    struct JsonValue::Impl
    {
        JsonType type = JsonType::Null; ///< 当前类型
        bool boolValue = false;         ///< bool 值
        double numberValue = 0.0;       ///< number 值
        std::string stringValue;        ///< string 值
        JsonValue::Array arrayValue;    ///< array 值
        JsonValue::Object objectValue;  ///< object 值
    };

    /// @brief 构造 null
    JsonValue::JsonValue() : impl_(std::make_unique<Impl>())
    {
    }

    /// @brief 构造 null
    JsonValue::JsonValue(std::nullptr_t) : JsonValue()
    {
    }

    /// @brief 构造布尔值
    /// @param[in] value 布尔值
    JsonValue::JsonValue(bool value) : JsonValue()
    {
        setBool(value);
    }

    /// @brief 构造数字
    /// @param[in] value 数字
    JsonValue::JsonValue(double value) : JsonValue()
    {
        setNumber(value);
    }

    /// @brief 构造数字
    /// @param[in] value 整数（转为 double 存储）
    JsonValue::JsonValue(int value) : JsonValue()
    {
        setNumber(static_cast<double>(value));
    }

    /// @brief 构造字符串
    /// @param[in] value 字符串（移动）
    JsonValue::JsonValue(std::string value) : JsonValue()
    {
        setString(std::move(value));
    }

    /// @brief 构造字符串
    /// @param[in] value C 字符串；nullptr 视作空串
    JsonValue::JsonValue(const char* value) : JsonValue()
    {
        setString(value != nullptr ? std::string(value) : std::string());
    }

    /// @brief 构造数组
    /// @param[in] value 数组（移动）
    JsonValue::JsonValue(Array value) : JsonValue()
    {
        setArray(std::move(value));
    }

    /// @brief 构造对象
    /// @param[in] value 对象（移动）
    JsonValue::JsonValue(Object value) : JsonValue()
    {
        setObject(std::move(value));
    }

    /// @brief 析构
    JsonValue::~JsonValue() = default;

    /// @brief 拷贝构造（深拷贝）
    /// @param[in] other 源对象
    JsonValue::JsonValue(const JsonValue& other)
        : impl_(other.impl_ ? std::make_unique<Impl>(*other.impl_) : std::make_unique<Impl>())
    {
    }

    /// @brief 拷贝赋值（深拷贝）
    /// @param[in] other 源对象
    /// @return 自身引用
    JsonValue& JsonValue::operator=(const JsonValue& other)
    {
        if (this == &other)
        {
            return *this;
        }
        if (!impl_)
        {
            impl_ = std::make_unique<Impl>();
        }
        if (other.impl_)
        {
            *impl_ = *other.impl_;
        }
        else
        {
            *impl_ = Impl{};
        }
        return *this;
    }

    /// @brief 移动构造
    /// @param[in] other 源对象
    JsonValue::JsonValue(JsonValue&& other) noexcept = default;

    /// @brief 移动赋值
    /// @param[in] other 源对象
    /// @return 自身引用
    JsonValue& JsonValue::operator=(JsonValue&& other) noexcept = default;

    /// @brief 当前类型
    JsonType JsonValue::type() const noexcept
    {
        return impl_ ? impl_->type : JsonType::Null;
    }

    /// @brief 是否为 null
    bool JsonValue::isNull() const noexcept
    {
        return type() == JsonType::Null;
    }

    /// @brief 是否为布尔值
    bool JsonValue::isBool() const noexcept
    {
        return type() == JsonType::Bool;
    }

    /// @brief 是否为数字
    bool JsonValue::isNumber() const noexcept
    {
        return type() == JsonType::Number;
    }

    /// @brief 是否为字符串
    bool JsonValue::isString() const noexcept
    {
        return type() == JsonType::String;
    }

    /// @brief 是否为数组
    bool JsonValue::isArray() const noexcept
    {
        return type() == JsonType::Array;
    }

    /// @brief 是否为对象
    bool JsonValue::isObject() const noexcept
    {
        return type() == JsonType::Object;
    }

    /// @brief 读取布尔值；类型不匹配返回 false
    bool JsonValue::asBool() const noexcept
    {
        return impl_ ? impl_->boolValue : false;
    }

    /// @brief 读取数字；类型不匹配返回 0
    double JsonValue::asNumber() const noexcept
    {
        return impl_ ? impl_->numberValue : 0.0;
    }

    /// @brief 读取字符串；类型不匹配返回空串
    const std::string& JsonValue::asString() const
    {
        static const std::string empty;
        return impl_ ? impl_->stringValue : empty;
    }

    /// @brief 读取数组（const）；类型不匹配返回空数组
    const JsonValue::Array& JsonValue::asArray() const
    {
        static const Array empty;
        return impl_ ? impl_->arrayValue : empty;
    }

    /// @brief 读取对象（const）；类型不匹配返回空对象
    const JsonValue::Object& JsonValue::asObject() const
    {
        static const Object empty;
        return impl_ ? impl_->objectValue : empty;
    }

    /// @brief 可变访问数组；类型不匹配会转换为 Array
    JsonValue::Array& JsonValue::asArray()
    {
        if (!impl_)
        {
            impl_ = std::make_unique<Impl>();
        }
        impl_->type = JsonType::Array;
        return impl_->arrayValue;
    }

    /// @brief 可变访问对象；类型不匹配会转换为 Object
    JsonValue::Object& JsonValue::asObject()
    {
        if (!impl_)
        {
            impl_ = std::make_unique<Impl>();
        }
        impl_->type = JsonType::Object;
        return impl_->objectValue;
    }

    /// @brief 可变访问字符串；类型不匹配会转换为 String
    std::string& JsonValue::asString()
    {
        if (!impl_)
        {
            impl_ = std::make_unique<Impl>();
        }
        impl_->type = JsonType::String;
        return impl_->stringValue;
    }

    /// @brief 重置为 null
    void JsonValue::setNull()
    {
        impl_ = std::make_unique<Impl>();
    }

    /// @brief 设置为布尔值
    /// @param[in] value 布尔值
    void JsonValue::setBool(bool value)
    {
        impl_ = std::make_unique<Impl>();
        impl_->type = JsonType::Bool;
        impl_->boolValue = value;
    }

    /// @brief 设置为数字
    /// @param[in] value 数字
    void JsonValue::setNumber(double value)
    {
        impl_ = std::make_unique<Impl>();
        impl_->type = JsonType::Number;
        impl_->numberValue = value;
    }

    /// @brief 设置为字符串
    /// @param[in] value 字符串（移动）
    void JsonValue::setString(std::string value)
    {
        impl_ = std::make_unique<Impl>();
        impl_->type = JsonType::String;
        impl_->stringValue = std::move(value);
    }

    /// @brief 设置为数组
    /// @param[in] value 数组（移动）
    void JsonValue::setArray(Array value)
    {
        impl_ = std::make_unique<Impl>();
        impl_->type = JsonType::Array;
        impl_->arrayValue = std::move(value);
    }

    /// @brief 设置为对象
    /// @param[in] value 对象（移动）
    void JsonValue::setObject(Object value)
    {
        impl_ = std::make_unique<Impl>();
        impl_->type = JsonType::Object;
        impl_->objectValue = std::move(value);
    }

    /// @brief 对象中是否存在指定键
    /// @param[in] key 键名
    /// @return 是对象且存在该键返回 true
    bool JsonValue::contains(const std::string& key) const
    {
        return find(key) != nullptr;
    }

    /// @brief 查找对象成员（const）
    /// @param[in] key 键名
    /// @return 找到返回成员指针；非对象或不存在返回 nullptr
    const JsonValue* JsonValue::find(const std::string& key) const
    {
        if (!impl_ || impl_->type != JsonType::Object)
        {
            return nullptr;
        }
        const auto it = impl_->objectValue.find(key);
        return it == impl_->objectValue.end() ? nullptr : &it->second;
    }

    /// @brief 查找对象成员
    /// @param[in] key 键名
    /// @return 找到返回成员指针；非对象或不存在返回 nullptr
    JsonValue* JsonValue::find(const std::string& key)
    {
        if (!impl_ || impl_->type != JsonType::Object)
        {
            return nullptr;
        }
        const auto it = impl_->objectValue.find(key);
        return it == impl_->objectValue.end() ? nullptr : &it->second;
    }

    namespace
    {
        /// @brief 递归下降 JSON 解析器
        class Parser
        {
        public:
            /// @brief 构造解析器
            /// @param[in] text JSON 文本
            explicit Parser(const std::string& text) : text_(text)
            {
            }

            /// @brief 解析整个文本
            /// @param[out] value 解析结果
            /// @return 成功返回 true；失败返回 false（error() 可取原因）
            bool parse(JsonValue& value)
            {
                skipWhitespace();
                if (!parseValue(value))
                {
                    return false;
                }
                skipWhitespace();
                if (pos_ != text_.size())
                {
                    return fail("JSON 末尾存在多余字符");
                }
                return true;
            }

            /// @brief 最近一次错误
            /// @return 错误信息（含位置）
            const std::string& error() const
            {
                return error_;
            }

        private:
            static constexpr int kMaxDepth = 256;

            const std::string& text_;
            std::size_t pos_ = 0;
            int depth_ = 0;
            std::string error_;

            /// @brief 记录首个错误
            /// @param[in] message 错误描述
            /// @return 始终返回 false，便于 return fail(...)
            bool fail(const std::string& message)
            {
                if (error_.empty())
                {
                    error_ = message + "（位置 " + std::to_string(pos_) + "）";
                }
                return false;
            }

            /// @brief 跳过空白字符
            void skipWhitespace()
            {
                while (pos_ < text_.size())
                {
                    const char c = text_[pos_];
                    if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                    {
                        ++pos_;
                    }
                    else
                    {
                        break;
                    }
                }
            }

            /// @brief 查看当前字符
            /// @return 当前字符；到末尾返回 '\0'
            char peek() const
            {
                return pos_ < text_.size() ? text_[pos_] : '\0';
            }

            /// @brief 匹配并消费一个字符
            /// @param[in] expected 期望字符
            /// @return 匹配成功返回 true
            bool consume(char expected)
            {
                if (peek() != expected)
                {
                    return false;
                }
                ++pos_;
                return true;
            }

            /// @brief 解析一个 JSON 值
            /// @param[out] value 解析结果
            /// @return 成功返回 true
            bool parseValue(JsonValue& value)
            {
                skipWhitespace();
                if (pos_ >= text_.size())
                {
                    return fail("JSON 意外结束");
                }

                const char c = text_[pos_];
                if (c == '{')
                {
                    return parseObject(value);
                }
                if (c == '[')
                {
                    return parseArray(value);
                }
                if (c == '"')
                {
                    std::string text;
                    if (!parseString(text))
                    {
                        return false;
                    }
                    value = JsonValue(std::move(text));
                    return true;
                }
                if (c == 't')
                {
                    return parseLiteral("true", JsonValue(true), value);
                }
                if (c == 'f')
                {
                    return parseLiteral("false", JsonValue(false), value);
                }
                if (c == 'n')
                {
                    return parseLiteral("null", JsonValue(nullptr), value);
                }
                if (c == '-' || (c >= '0' && c <= '9'))
                {
                    return parseNumber(value);
                }
                return fail("JSON 值非法");
            }

            /// @brief 解析 true / false / null
            /// @param[in]  literal      字面量文本
            /// @param[in]  literalValue 对应 JsonValue
            /// @param[out] value        解析结果
            /// @return 成功返回 true
            bool parseLiteral(const char* literal, JsonValue literalValue, JsonValue& value)
            {
                const std::size_t length = std::strlen(literal);
                if (text_.compare(pos_, length, literal) != 0)
                {
                    return fail("JSON 字面量非法");
                }
                pos_ += length;
                value = std::move(literalValue);
                return true;
            }

            /// @brief 解析 JSON 对象
            /// @param[out] value 解析结果
            /// @return 成功返回 true
            bool parseObject(JsonValue& value)
            {
                if (depth_ >= kMaxDepth)
                {
                    return fail("JSON 嵌套过深");
                }
                ++depth_;
                ++pos_; // '{'

                JsonValue::Object object;
                skipWhitespace();
                if (consume('}'))
                {
                    --depth_;
                    value = JsonValue(std::move(object));
                    return true;
                }

                while (true)
                {
                    skipWhitespace();
                    if (peek() != '"')
                    {
                        return fail("JSON 对象的键必须是字符串");
                    }
                    std::string key;
                    if (!parseString(key))
                    {
                        return false;
                    }
                    skipWhitespace();
                    if (!consume(':'))
                    {
                        return fail("JSON 对象缺少 ':'");
                    }
                    JsonValue member;
                    if (!parseValue(member))
                    {
                        return false;
                    }
                    object[std::move(key)] = std::move(member);
                    skipWhitespace();
                    if (consume('}'))
                    {
                        break;
                    }
                    if (!consume(','))
                    {
                        return fail("JSON 对象缺少 ',' 或 '}'");
                    }
                }

                --depth_;
                value = JsonValue(std::move(object));
                return true;
            }

            /// @brief 解析 JSON 数组
            /// @param[out] value 解析结果
            /// @return 成功返回 true
            bool parseArray(JsonValue& value)
            {
                if (depth_ >= kMaxDepth)
                {
                    return fail("JSON 嵌套过深");
                }
                ++depth_;
                ++pos_; // '['

                JsonValue::Array array;
                skipWhitespace();
                if (consume(']'))
                {
                    --depth_;
                    value = JsonValue(std::move(array));
                    return true;
                }

                while (true)
                {
                    JsonValue element;
                    if (!parseValue(element))
                    {
                        return false;
                    }
                    array.push_back(std::move(element));
                    skipWhitespace();
                    if (consume(']'))
                    {
                        break;
                    }
                    if (!consume(','))
                    {
                        return fail("JSON 数组缺少 ',' 或 ']'");
                    }
                }

                --depth_;
                value = JsonValue(std::move(array));
                return true;
            }

            /// @brief 十六进制字符转数字
            /// @param[in] c 字符
            /// @return 0~15；非法返回 -1
            static int hexValue(char c)
            {
                if (c >= '0' && c <= '9')
                {
                    return c - '0';
                }
                if (c >= 'a' && c <= 'f')
                {
                    return c - 'a' + 10;
                }
                if (c >= 'A' && c <= 'F')
                {
                    return c - 'A' + 10;
                }
                return -1;
            }

            /// @brief 解析 \u 后四位十六进制
            /// @param[out] value 码点
            /// @return 成功返回 true
            bool parseHex4(unsigned& value)
            {
                if (pos_ + 4 > text_.size())
                {
                    return fail("JSON Unicode 转义不完整");
                }
                unsigned result = 0;
                for (std::size_t i = 0; i < 4; ++i)
                {
                    const int digit = hexValue(text_[pos_ + i]);
                    if (digit < 0)
                    {
                        return fail("JSON Unicode 转义非法");
                    }
                    result = (result << 4) | static_cast<unsigned>(digit);
                }
                pos_ += 4;
                value = result;
                return true;
            }

            /// @brief 将 Unicode 码点编码为 UTF-8
            /// @param[out] out      输出字符串
            /// @param[in]  codepoint Unicode 码点
            static void appendUtf8(std::string& out, unsigned codepoint)
            {
                if (codepoint <= 0x7F)
                {
                    out.push_back(static_cast<char>(codepoint));
                }
                else if (codepoint <= 0x7FF)
                {
                    out.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
                    out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
                }
                else if (codepoint <= 0xFFFF)
                {
                    out.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
                    out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
                }
                else
                {
                    out.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
                    out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
                }
            }

            /// @brief 解析 JSON 字符串（含转义与 \uXXXX）
            /// @param[out] out 解析结果
            /// @return 成功返回 true
            bool parseString(std::string& out)
            {
                out.clear();
                if (!consume('"'))
                {
                    return fail("JSON 字符串缺少 '\"'");
                }

                while (pos_ < text_.size())
                {
                    const unsigned char ch = static_cast<unsigned char>(text_[pos_++]);
                    if (ch == '"')
                    {
                        return true;
                    }
                    if (ch == '\\')
                    {
                        if (pos_ >= text_.size())
                        {
                            return fail("JSON 转义不完整");
                        }
                        const char escape = text_[pos_++];
                        switch (escape)
                        {
                        case '"':
                            out.push_back('"');
                            break;
                        case '\\':
                            out.push_back('\\');
                            break;
                        case '/':
                            out.push_back('/');
                            break;
                        case 'b':
                            out.push_back('\b');
                            break;
                        case 'f':
                            out.push_back('\f');
                            break;
                        case 'n':
                            out.push_back('\n');
                            break;
                        case 'r':
                            out.push_back('\r');
                            break;
                        case 't':
                            out.push_back('\t');
                            break;
                        case 'u':
                        {
                            unsigned codepoint = 0;
                            if (!parseHex4(codepoint))
                            {
                                return false;
                            }
                            if (codepoint >= 0xD800 && codepoint <= 0xDBFF)
                            {
                                if (pos_ + 1 >= text_.size() || text_[pos_] != '\\' || text_[pos_ + 1] != 'u')
                                {
                                    return fail("JSON Unicode 代理对不完整");
                                }
                                pos_ += 2;
                                unsigned low = 0;
                                if (!parseHex4(low))
                                {
                                    return false;
                                }
                                if (low < 0xDC00 || low > 0xDFFF)
                                {
                                    return fail("JSON Unicode 低代理非法");
                                }
                                codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);
                            }
                            else if (codepoint >= 0xDC00 && codepoint <= 0xDFFF)
                            {
                                return fail("JSON Unicode 低代理孤立");
                            }
                            appendUtf8(out, codepoint);
                            break;
                        }
                        default:
                            return fail("JSON 非法转义");
                        }
                    }
                    else if (ch < 0x20)
                    {
                        return fail("JSON 字符串包含未转义控制字符");
                    }
                    else
                    {
                        out.push_back(static_cast<char>(ch));
                    }
                }
                return fail("JSON 字符串未闭合");
            }

            /// @brief 解析 JSON 数字
            /// @param[out] value 解析结果
            /// @return 成功返回 true
            bool parseNumber(JsonValue& value)
            {
                const std::size_t start = pos_;
                if (peek() == '-')
                {
                    ++pos_;
                }
                if (peek() == '0')
                {
                    ++pos_;
                }
                else if (peek() >= '1' && peek() <= '9')
                {
                    while (peek() >= '0' && peek() <= '9')
                    {
                        ++pos_;
                    }
                }
                else
                {
                    return fail("JSON 数字格式非法");
                }

                if (peek() == '.')
                {
                    ++pos_;
                    if (!(peek() >= '0' && peek() <= '9'))
                    {
                        return fail("JSON 小数部分非法");
                    }
                    while (peek() >= '0' && peek() <= '9')
                    {
                        ++pos_;
                    }
                }

                if (peek() == 'e' || peek() == 'E')
                {
                    ++pos_;
                    if (peek() == '+' || peek() == '-')
                    {
                        ++pos_;
                    }
                    if (!(peek() >= '0' && peek() <= '9'))
                    {
                        return fail("JSON 指数部分非法");
                    }
                    while (peek() >= '0' && peek() <= '9')
                    {
                        ++pos_;
                    }
                }

                const std::string numberText = text_.substr(start, pos_ - start);
                errno = 0;
                char* end = nullptr;
                const double number = std::strtod(numberText.c_str(), &end);
                if (errno == ERANGE || end == nullptr || *end != '\0' || !std::isfinite(number))
                {
                    return fail("JSON 数字超出范围");
                }
                value = JsonValue(number);
                return true;
            }
        };

        /// @brief 缩进
        /// @brief 追加缩进（2 空格 / 层）
        /// @param[out] out   输出字符串
        /// @param[in]  depth 嵌套深度
        void appendIndent(std::string& out, int depth)
        {
            out.append(static_cast<std::size_t>(depth) * 2, ' ');
        }

        /// @brief 转义 JSON 字符串
        /// @brief 追加 JSON 转义字符串
        /// @param[out] out  输出字符串
        /// @param[in]  text 原始字符串
        void appendEscaped(std::string& out, const std::string& text)
        {
            out.push_back('"');
            for (const unsigned char ch : text)
            {
                switch (ch)
                {
                case '"':
                    out += "\\\"";
                    break;
                case '\\':
                    out += "\\\\";
                    break;
                case '\b':
                    out += "\\b";
                    break;
                case '\f':
                    out += "\\f";
                    break;
                case '\n':
                    out += "\\n";
                    break;
                case '\r':
                    out += "\\r";
                    break;
                case '\t':
                    out += "\\t";
                    break;
                default:
                    if (ch < 0x20)
                    {
                        char buffer[7];
                        std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned>(ch));
                        out += buffer;
                    }
                    else
                    {
                        out.push_back(static_cast<char>(ch));
                    }
                    break;
                }
            }
            out.push_back('"');
        }

        /// @brief 数字转 JSON 文本
        /// @param[in] value 数字
        /// @return JSON 数字文本；非有限数返回 "null"
        std::string numberToString(double value)
        {
            if (!std::isfinite(value))
            {
                return "null";
            }
            if (value == 0.0)
            {
                return "0";
            }
            if (std::fabs(value) <= 9007199254740992.0 && std::floor(value) == value)
            {
                return std::to_string(static_cast<long long>(value));
            }
            char buffer[64];
            const std::to_chars_result result = std::to_chars(buffer, buffer + sizeof(buffer), value);
            if (result.ec == std::errc())
            {
                return std::string(buffer, result.ptr);
            }
            return "null";
        }

        /// @brief 递归序列化
        /// @param[out] out    输出字符串
        /// @param[in]  value  待序列化的值
        /// @param[in]  pretty 是否格式化缩进
        /// @param[in]  depth  嵌套深度
        void serializeValue(std::string& out, const JsonValue& value, bool pretty, int depth)
        {
            switch (value.type())
            {
            case JsonType::Null:
                out += "null";
                break;
            case JsonType::Bool:
                out += value.asBool() ? "true" : "false";
                break;
            case JsonType::Number:
                out += numberToString(value.asNumber());
                break;
            case JsonType::String:
                appendEscaped(out, value.asString());
                break;
            case JsonType::Array:
            {
                const JsonValue::Array& array = value.asArray();
                if (array.empty())
                {
                    out += "[]";
                    break;
                }
                if (!pretty)
                {
                    out.push_back('[');
                    for (std::size_t i = 0; i < array.size(); ++i)
                    {
                        if (i > 0)
                        {
                            out.push_back(',');
                        }
                        serializeValue(out, array[i], pretty, depth);
                    }
                    out.push_back(']');
                    break;
                }
                out.push_back('[');
                out.push_back('\n');
                for (std::size_t i = 0; i < array.size(); ++i)
                {
                    appendIndent(out, depth + 1);
                    serializeValue(out, array[i], pretty, depth + 1);
                    if (i + 1 < array.size())
                    {
                        out.push_back(',');
                    }
                    out.push_back('\n');
                }
                appendIndent(out, depth);
                out.push_back(']');
                break;
            }
            case JsonType::Object:
            {
                const JsonValue::Object& object = value.asObject();
                if (object.empty())
                {
                    out += "{}";
                    break;
                }
                if (!pretty)
                {
                    out.push_back('{');
                    bool first = true;
                    for (const auto& item : object)
                    {
                        if (!first)
                        {
                            out.push_back(',');
                        }
                        first = false;
                        appendEscaped(out, item.first);
                        out.push_back(':');
                        serializeValue(out, item.second, pretty, depth);
                    }
                    out.push_back('}');
                    break;
                }
                out.push_back('{');
                out.push_back('\n');
                bool first = true;
                for (const auto& item : object)
                {
                    if (!first)
                    {
                        out += ",\n";
                    }
                    first = false;
                    appendIndent(out, depth + 1);
                    appendEscaped(out, item.first);
                    out += ": ";
                    serializeValue(out, item.second, pretty, depth + 1);
                }
                out.push_back('\n');
                appendIndent(out, depth);
                out.push_back('}');
                break;
            }
            }
        }
    } // namespace

    /// @brief 解析 JSON 文本
    /// @param[in]  text  JSON 文本
    /// @param[out] value 解析结果
    /// @param[out] error 可选错误信息
    /// @return 成功 Success；语法错误 ParseFail
    ReturnCode parse(const std::string& text, JsonValue& value, std::string* error)
    {
        Parser parser(text);
        JsonValue parsed;
        if (!parser.parse(parsed))
        {
            if (error != nullptr)
            {
                *error = parser.error();
            }
            return ReturnCode::ParseFail;
        }
        value = std::move(parsed);
        if (error != nullptr)
        {
            error->clear();
        }
        return ReturnCode::Success;
    }

    /// @brief 读取并解析 JSON 文件
    /// @param[in]  path  文件路径
    /// @param[out] value 解析结果
    /// @param[out] error 可选错误信息
    /// @return 成功 Success；读取错误按 ReturnCode 细分；语法错误 ParseFail
    ReturnCode parseFile(const std::string& path, JsonValue& value, std::string* error)
    {
        std::string content;
        const ReturnCode readResult = Utils::File::Input::readFile(path, content);
        if (readResult != ReturnCode::Success)
        {
            if (error != nullptr)
            {
                *error = "读取文件失败: " + path + "（ReturnCode=" +
                         std::to_string(static_cast<int>(readResult)) + "）";
            }
            return readResult;
        }
        return parse(content, value, error);
    }

    /// @brief 序列化为 JSON 文本
    /// @param[in] value  待序列化的值
    /// @param[in] pretty 是否格式化缩进
    /// @return JSON 文本
    std::string stringify(const JsonValue& value, bool pretty)
    {
        std::string out;
        serializeValue(out, value, pretty, 0);
        return out;
    }

    /// @brief 将 JSON 写入文件
    /// @param[in] path   文件路径
    /// @param[in] value  待写入的值
    /// @param[in] pretty 是否格式化缩进
    /// @return 成功 Success；路径/IO 错误按 ReturnCode 细分
    ReturnCode writeFile(const std::string& path, const JsonValue& value, bool pretty)
    {
        return Utils::File::Out::outFileWirte(path, stringify(value, pretty));
    }
} // namespace Utils::File::Json
