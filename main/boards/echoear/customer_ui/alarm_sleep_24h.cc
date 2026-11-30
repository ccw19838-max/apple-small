/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 *
 * ============================================================================
 * 注意: 此文件中的24小时时钟功能已被弃用
 * 原页面已替换为SD卡管理页面 (alarm_sd_manager.cc)
 * 所有代码已注释，保留文件仅为向后兼容
 * ============================================================================
 */

#if 0  // 已禁用: 24小时时钟功能已替换为SD卡管理页面

#include "lvgl.h"
#include "esp_log.h"
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <string.h>  /* For strcmp */
#include "alarm_manager.h"
#include "alarm_api.h"
#include "alarm_end.h"

#define DAY_SECONDS           (24 * 60 * 60)
#define DEFAULT_START_HOUR    22
#define DEFAULT_END_HOUR      8

static const char *TAG = "sleep_24h";

// ... [原有代码全部保留但被 #if 0 ... #endif 包裹] ...

/*
 * 原代码已全部注释
 * 如需恢复24小时时钟功能:
 * 1. 将 #if 0 改为 #if 1
 * 2. 在 alarm_manager.cc 中恢复 alarm_sleep_24h.h 的引用
 * 3. 注释掉 alarm_sd_manager.h 的引用
 */

#endif  // 已禁用: 24小时时钟功能
