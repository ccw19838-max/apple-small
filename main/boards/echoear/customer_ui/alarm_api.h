#ifndef MAIN_UI_API_H
#define MAIN_UI_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file alarm_api.h.h
 * @brief Public API for main UI operations
 *
 * This file provides the public interface for external modules to interact
 * with the main UI system, including pomodoro timer control.
 */

/**
 * @brief Initialize main UI
 *
 * Creates and registers all UI containers (pomodoro, sleep, time up).
 * This function should be called after the display is initialized.
 */
void alarm_create_ui(void);

/**
 * @brief Show schedule list page
 *
 * Switches to the schedule list page that displays all active reminders.
 * The minutes parameter is no longer used (kept for API compatibility).
 *
 * @param minutes Ignored (page is now a schedule list, not a timer)
 */
void alarm_start_pomodoro(int32_t minutes);

/**
 * @brief Resume pomodoro timer (deprecated)
 *
 * This function is deprecated. The page is now a schedule list.
 *
 * @return Always returns false
 */
bool alarm_resume_pomodoro(void);

/**
 * @brief Pause pomodoro timer (deprecated)
 *
 * This function is deprecated. The page is now a schedule list.
 *
 * @return Always returns false
 */
bool alarm_pause_pomodoro(void);

/**
 * @brief Show sleep timer page with specified end time
 *
 * Configures the sleep timer with current time as start time and specified end time,
 * and switches to the sleep page.
 *
 * @param end_hour End hour (0-23)
 * @param end_min  End minute (0-59)
 */
void alarm_start_sleep(int32_t end_hour, int32_t end_min);

/**
 * @brief Show the system manager page
 *
 * Opens the 360x360 round-screen system control page that replaces the old
 * sleep page entry.
 */
void alarm_start_sd_manager(void);

/**
 * @brief Set sleep end time only
 *
 * Sets only the end time for the sleep timer, precise to minutes.
 * The start time is automatically set to current time. Does not switch page.
 *
 * @param end_hour End hour (0-23)
 * @param end_min  End minute (0-59)
 */
void alarm_set_sleep_end_time(int32_t end_hour, int32_t end_min);

/**
 * @brief Get sleep end time
 *
 * Gets the stored end time for the sleep timer.
 *
 * @param end_hour Pointer to store end hour (0-23), can be NULL
 * @param end_min  Pointer to store end minute (0-59), can be NULL
 * @return true if successful, false otherwise
 */
bool alarm_get_sleep_end_time(int32_t *end_hour, int32_t *end_min);

// ============================================================================
// Reminder API
// ============================================================================

/**
 * @brief Set an event reminder
 *
 * Creates a new reminder that will trigger after the specified delay.
 *
 * @param delay_minutes Delay time in minutes (1-1440)
 * @param text Reminder text content (can be NULL for default text)
 * @return Reminder ID on success, -1 on failure
 */
int32_t alarm_set_reminder(int32_t delay_minutes, const char *text);

/**
 * @brief Set an event reminder with seconds precision
 *
 * @param delay_seconds Delay time in seconds
 * @param text Reminder text content (can be NULL for default text)
 * @return Reminder ID on success, -1 on failure
 */
int32_t alarm_set_reminder_seconds(int32_t delay_seconds, const char *text);

/**
 * @brief Cancel a specific reminder
 *
 * @param id Reminder ID to cancel
 * @return true on success, false if not found
 */
bool alarm_cancel_reminder(int32_t id);

/**
 * @brief Cancel all reminders
 */
void alarm_cancel_all_reminders(void);

/**
 * @brief Get the next reminder's remaining time in minutes
 *
 * @return Remaining minutes for the next reminder, -1 if no active reminders
 */
int32_t alarm_get_next_reminder_minutes(void);

#ifdef __cplusplus
}
#endif

#endif // MAIN_UI_API_H
