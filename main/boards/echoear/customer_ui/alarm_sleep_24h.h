/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 *
 * ============================================================================
 * 注意: 此文件中的24小时时钟功能已被弃用
 * 原 PAGE_SLEEP 页面已替换为 SD 卡管理页面 (alarm_sd_manager.h)
 * 此文件保留仅为向后兼容，相关代码已注释
 * ============================================================================
 */

#pragma once

#include "lvgl.h"

// 保留页面名称定义用于向后兼容
// PAGE_SLEEP 现在指向 SD 卡管理页面
#define PAGE_NOTEPAD    "NOTEPAD"
#define PAGE_SLEEP      "SD_MANAGER"  // 已替换: 原24小时时钟 -> SD卡管理器

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * 以下函数已弃用，保留声明仅为编译兼容
 * ============================================================================ */

/**
 * @brief [已弃用] 创建24小时时钟UI
 * @deprecated 此函数已被 alarm_sd_manager_create_with_parent 替代
 */
// lv_obj_t *alarm_sleep_24h_create_with_parent(lv_obj_t *parent);

/**
 * @brief [已弃用] 设置结束时间
 * @deprecated 不再支持
 */
// void alarm_sleep_24h_set_end_time(int32_t end_hour, int32_t end_min);

/**
 * @brief [已弃用] 获取结束时间
 * @deprecated 不再支持
 */
// bool alarm_sleep_24h_get_end_time(int32_t *end_hour, int32_t *end_min);

/**
 * @brief [已弃用] 触发中心按钮
 * @deprecated 不再支持
 */
// void alarm_sleep_24h_trigger_center_btn(void);

/**
 * @brief [已弃用] 贪睡功能
 * @deprecated 不再支持
 */
// void alarm_sleep_24h_snooze(int32_t minutes);

/**
 * @brief [已弃用] 更新UI内部状态
 * @deprecated 不再支持
 */
// void alarm_sleep_24h_update_ui_internal(int32_t end_hour, int32_t end_min);

#ifdef __cplusplus
}
#endif
