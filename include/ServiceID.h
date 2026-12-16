/// @file        ServiceID.h
/// @brief       服务ID总入口：编号枚举（Id）与服务配置（Config）
/// @author      jyoushitou
/// @date        2026-12-11
/// @copyright   Copyright (c) 2026

#pragma once

// 按职责拆成两组：
//   ServiceID/Id.h     —— 编号枚举、名称转换、当前服务编号
//   ServiceID/Config.h —— 服务配置结构、service.txt/JSON 读取
#include "ServiceID/Id.h"
#include "ServiceID/Config.h"
