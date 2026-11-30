/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#ifndef ALARM_REMINDER_H
#define ALARM_REMINDER_H

#include "lvgl.h"
#include <stdint.h>
#include <stdbool.h>

// Page name definition
#ifndef PAGE_REMINDER
#define PAGE_REMINDER       "REMINDER"
#endif

#define MAX_REMINDERS       5           // Maximum number of simultaneous reminders
#define REMINDER_MAX_TEXT   64          // Maximum reminder text length
#define REMINDER_MAX_DELAY  (24 * 60)   // Maximum delay in minutes (24 hours)

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Reminder state enumeration
 */
typedef enum {
    REMINDER_STATE_INACTIVE = 0,    // Not active
    REMINDER_STATE_RUNNING,         // Running (counting down)
    REMINDER_STATE_PAUSED,          // Paused
    REMINDER_STATE_TRIGGERED,       // Triggered (time's up)
} reminder_state_t;

/**
 * @brief Reminder item data structure
 */
typedef struct {
    int32_t id;                             // Unique identifier
    char text[REMINDER_MAX_TEXT];           // Reminder text content
    int32_t remaining_seconds;              // Remaining time in seconds
    int32_t total_seconds;                  // Total time when set (for progress)
    reminder_state_t state;                 // Current state
} reminder_item_t;

/**
 * @brief Set a new reminder with delay in minutes
 *
 * @param delay_minutes Delay time in minutes (1-1440)
 * @param text Reminder text content (optional, use NULL for default)
 * @return Reminder ID on success, -1 on failure
 */
int32_t alarm_reminder_set(int32_t delay_minutes, const char *text);

/**
 * @brief Set a new reminder with delay in seconds
 *
 * @param delay_seconds Delay time in seconds
 * @param text Reminder text content (optional, use NULL for default)
 * @return Reminder ID on success, -1 on failure
 */
int32_t alarm_reminder_set_seconds(int32_t delay_seconds, const char *text);

/**
 * @brief Cancel a specific reminder by ID
 *
 * @param id Reminder ID to cancel
 * @return true on success, false if not found
 */
bool alarm_reminder_cancel(int32_t id);

/**
 * @brief Cancel all active reminders
 */
void alarm_reminder_cancel_all(void);

/**
 * @brief Pause a specific reminder
 *
 * @param id Reminder ID to pause
 * @return true on success, false if not found or not running
 */
bool alarm_reminder_pause(int32_t id);

/**
 * @brief Resume a paused reminder
 *
 * @param id Reminder ID to resume
 * @return true on success, false if not found or not paused
 */
bool alarm_reminder_resume(int32_t id);

/**
 * @brief Get list of all reminders sorted by remaining time
 *
 * @param list Array to store reminder items
 * @param max_count Maximum number of items to retrieve
 * @return Number of reminders retrieved
 */
int alarm_reminder_get_list(reminder_item_t *list, int max_count);

/**
 * @brief Get the next upcoming reminder (closest to trigger)
 *
 * @param item Pointer to store the reminder data
 * @return true if a reminder is found, false if no active reminders
 */
bool alarm_reminder_get_next_upcoming(reminder_item_t *item);

/**
 * @brief Get count of active reminders
 *
 * @return Number of active (running or paused) reminders
 */
int alarm_reminder_get_active_count(void);

/**
 * @brief Create reminder UI container
 *
 * @param parent Parent LVGL object
 * @return Created container object
 */
lv_obj_t *alarm_reminder_create_with_parent(lv_obj_t *parent);

/**
 * @brief Update home page reminder display
 *
 * Called by emote_display to update the reminder label on home page
 */
void alarm_reminder_update_home_display(void);

/**
 * @brief Check and trigger any due reminders
 *
 * Called periodically to check if any reminders should be triggered
 */
void alarm_reminder_check_and_trigger(void);

bool alarm_reminder_process_pending(void);

#ifdef __cplusplus
}
#endif

#endif // ALARM_REMINDER_H
