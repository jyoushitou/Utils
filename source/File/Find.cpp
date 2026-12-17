/// @file        File/Find.cpp
/// @brief       文件查找
/// @author      jyoushitou
/// @date        2026-12-14
/// @copyright   Copyright (c) 2026

#include <string>
#include <vector>

#include "File/Dir.h"
#include "File/Find.h"
#include "File/Query.h"

namespace Utils::File::Find
{
    /// @brief      按默认顺序查找文件
    /// @param[in]  fileName 文件名（不含目录）
    /// @return     找到的文件路径；都没找到返回空串
    std::string findFile(const std::string& fileName)
    {
        if (fileName.empty())
        {
            return {};
        }

        std::vector<std::string> candidates;
        candidates.emplace_back(fileName);

        const std::string exeDir = Dir::executableDir();
        if (!exeDir.empty())
        {
            candidates.push_back(exeDir + "/" + fileName);
            candidates.push_back(exeDir + "/config/" + fileName);
        }

        for (const std::string& candidate : candidates)
        {
            if (Query::isRegularFile(candidate) == ReturnCode::Success)
            {
                return candidate;
            }
        }
        return {};
    }
} // namespace Utils::File::Find
