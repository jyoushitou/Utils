/// @file        Load.cpp
/// @brief       服务配置文件读取实现
/// @author      jyoushitou
/// @date        2026-12-16
/// @copyright   Copyright (c) 2026

#include "Load.h"

#include <string>

#include "Apply.h"
#include "ConfigInternal.h"
#include "File/Input/Input.h"
#include "File/Json.h"
#include "File/Input/Stream.h"
#include "ServiceID/Config.h"
#include "StringUtils.h"

namespace Utils::ServiceID
{
        /// @brief 读取并解析 JSON 配置文件
        /// @param[in]  path   配置文件路径
        /// @param[out] config 解析结果（含失败原因）
        /// @return 解析成功返回 true；失败返回 false
        bool LoadJsonServiceFile(const std::string& path, ServiceConfig& config)
        {
            Utils::File::Json::JsonValue root;
            std::string error;
            const ReturnCode parseResult = Utils::File::Json::parseFile(path, root, &error);
            if (parseResult != ReturnCode::Success)
            {
                config.error = "JSON 解析失败: " + path;
                if (!error.empty())
                {
                    config.error += "（" + error + "）";
                }
                return false;
            }

            ServiceParseState state;
            if (!ApplyJsonServiceConfig(root, state))
            {
                config.error = state.error;
                return false;
            }
            return CommitServiceConfig(path, state, config);
        }

        /// @brief 读取并解析配置文件
        /// @param[in]  path   配置文件路径
        /// @param[out] config 解析结果（含失败原因）
        /// @return 解析成功返回 true；此时全局 serviceID 已被更新
        /// @note 支持格式：
        ///       - 文本：`id = 11`、`id: 11`、裸数字 `11`、裸名字 `User`、`name = User`、
        ///         UTF-8 BOM、CRLF、`#`/`;`/`//` 注释、行尾 ` # 注释`
        ///       - JSON 对象：`{"id": 11, "name": "User"}`（根节点必须是对象）
        bool LoadServiceFile(const std::string& path, ServiceConfig& config)
        {
            config = ServiceConfig{};
            config.filePath = path;

            Utils::File::Stream::LineCursor cursor;
            const ReturnCode openResult = cursor.open(path);
            if (openResult != ReturnCode::Success)
            {
                config.error =
                    "无法打开文件: " + path + "（ReturnCode=" + std::to_string(static_cast<int>(openResult)) + "）";
                return false;
            }

            ServiceParseState state;
            bool firstLine = true;
            bool sawContent = false;
            std::string line;
            ReturnCode readResult = cursor.nextLine(line);
            while (readResult == ReturnCode::Success)
            {
                if (firstLine)
                {
                    firstLine = false;
                    Utils::String::StripBom(line);
                }

                const std::string trimmed = Utils::String::TrimCopy(line);
                if (!sawContent)
                {
                    if (trimmed.empty() || Utils::File::Input::isCommentLine(trimmed))
                    {
                        if (!ParseConfigLine(line, state))
                        {
                            break;
                        }
                        readResult = cursor.nextLine(line);
                        continue;
                    }
                    if (trimmed[0] == '{' || trimmed[0] == '[')
                    {
                        cursor.close();
                        return LoadJsonServiceFile(path, config);
                    }
                    sawContent = true;
                }

                if (!ParseConfigLine(line, state))
                {
                    break;
                }
                readResult = cursor.nextLine(line);
            }

            if (readResult != ReturnCode::Success && readResult != ReturnCode::EndOfFile)
            {
                config.error =
                    "读取文件失败: " + path + "（ReturnCode=" + std::to_string(static_cast<int>(readResult)) + "）";
                return false;
            }

            return CommitServiceConfig(path, state, config);
        }
} // namespace Utils::ServiceID
