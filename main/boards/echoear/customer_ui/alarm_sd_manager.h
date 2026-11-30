/*
 * System Manager Page for EchoEar
 *
 * Compatibility note:
 * The file and function names keep the old SD manager naming so the rest of the
 * project can continue to call the same APIs without wider refactors.
 *
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 * SPDX-License-Identifier: CC0-1.0
 */

#pragma once

#include "lvgl.h"
#include <stdbool.h>

#ifndef PAGE_SD_MANAGER
#define PAGE_SD_MANAGER        "SD_MANAGER"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Create the system manager UI with parent container
 *
 * Displays system controls and live status for the round 360x360 screen.
 *
 * @param parent  Parent object to create the UI in
 * @return Created container object
 */
lv_obj_t *alarm_sd_manager_create_with_parent(lv_obj_t *parent);

/**
 * @brief Refresh the live system status
 *
 * Re-reads volume, brightness, memory, network and storage state.
 */
void alarm_sd_manager_refresh(void);

/**
 * @brief Check if SD card is mounted
 *
 * @return true if SD card is available, false otherwise
 */
bool alarm_sd_manager_is_mounted(void);

/**
 * @brief Get current page identifier kept for compatibility
 *
 * @return Current page identifier string
 */
const char *alarm_sd_manager_get_current_path(void);

/**
 * @brief Deprecated compatibility stub
 *
 * @param dir_name  Unused
 */
void alarm_sd_manager_navigate_to(const char *dir_name);

/**
 * @brief Deprecated compatibility stub
 */
void alarm_sd_manager_navigate_back(void);

/**
 * @brief Deprecated compatibility stub
 *
 * @return Always returns 0
 */
int alarm_sd_manager_get_file_count(void);

#ifdef __cplusplus
}
#endif
