/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#ifndef ALARM_REMINDER_END_H
#define ALARM_REMINDER_END_H

#include "lvgl.h"
#include "alarm_reminder.h"

// Page name definition
#ifndef PAGE_REMINDER_END
#define PAGE_REMINDER_END    "REMINDER_END"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Create reminder end notification UI with parent container
 *
 * @param parent Parent object to create the UI in
 * @return Created container object
 */
lv_obj_t *alarm_reminder_end_create_with_parent(lv_obj_t *parent);

/**
 * @brief Set the reminder content to display
 *
 * @param item Pointer to the reminder item to display
 */
void alarm_reminder_end_set_reminder(const reminder_item_t *item);

/**
 * @brief Get the current displayed reminder
 *
 * @param item Pointer to store the reminder data
 * @return true if a reminder is displayed, false otherwise
 */
bool alarm_reminder_end_get_current(reminder_item_t *item);

#ifdef __cplusplus
}
#endif

#endif // ALARM_REMINDER_END_H
