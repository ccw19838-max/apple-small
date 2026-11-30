/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "lvgl.h"

#define PAGE_POMODORO   "POMODORO"   // Keep page name for compatibility

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Create schedule list UI with parent container
 *
 * Displays a scrollable list of reminder items
 *
 * @param parent  Parent object to create the UI in
 * @return Created container object
 */
lv_obj_t *alarm_pomodoro_create_with_parent(lv_obj_t *parent);

/**
 * @brief Refresh the schedule list display
 *
 * Updates the list to show current reminders
 */
void alarm_pomodoro_refresh_list(void);

/**
 * @brief Get the number of items currently displayed
 *
 * @return Number of reminder items shown
 */
int alarm_pomodoro_get_item_count(void);

/* Legacy functions - kept for API compatibility but may be no-ops */
void alarm_pomodoro_adjust_end_point(int32_t delta_minutes);
void alarm_pomodoro_toggle_start_pause(void);
void alarm_pomodoro_reset_to_zero(void);
bool alarm_pomodoro_is_paused(void);
void alarm_pomodoro_start(void);
void alarm_pomodoro_pause(void);

#ifdef __cplusplus
}
#endif
