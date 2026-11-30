/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include "alarm_reminder.h"
#include "alarm_reminder_end.h"
#include "alarm_manager.h"
#include "alarm_api.h"
#include "application.h"
#include "assets/lang_config.h"
#include <esp_log.h>
#include <esp_lv_adapter.h>
#include <string.h>
#include <string>

#define TAG "reminder"

#define REMINDER_UPDATE_PERIOD_MS  1000
#define DEFAULT_REMINDER_TEXT      "Time's up!"

// ============================================================================
// Type Definitions
// ============================================================================

typedef struct {
    lv_obj_t *container;
    lv_timer_t *update_timer;
    reminder_item_t reminders[MAX_REMINDERS];
    int32_t next_id;
    int active_count;
} alarm_reminder_manager_t;

// ============================================================================
// Static Variables
// ============================================================================

static alarm_reminder_manager_t s_reminder_mgr = {0};

// ============================================================================
// Forward Declarations
// ============================================================================

static void reminder_timer_cb(lv_timer_t *timer);
static void trigger_reminder(reminder_item_t *item);
static int find_reminder_index(int32_t id);
static void sort_reminders_by_time(void);
static void mark_reminder_triggered(reminder_item_t *item);
static bool show_pending_reminder(reminder_item_t *item);
static bool process_pending_due_reminders(void);

// ============================================================================
// Internal Functions
// ============================================================================

static int find_reminder_index(int32_t id)
{
    for (int i = 0; i < MAX_REMINDERS; i++) {
        if (s_reminder_mgr.reminders[i].state != REMINDER_STATE_INACTIVE &&
            s_reminder_mgr.reminders[i].id == id) {
            return i;
        }
    }
    return -1;
}

static void sort_reminders_by_time(void)
{
    // Simple bubble sort by remaining_seconds (ascending)
    for (int i = 0; i < MAX_REMINDERS - 1; i++) {
        for (int j = 0; j < MAX_REMINDERS - i - 1; j++) {
            bool swap = false;
            if (s_reminder_mgr.reminders[j].state == REMINDER_STATE_INACTIVE) {
                swap = (s_reminder_mgr.reminders[j + 1].state != REMINDER_STATE_INACTIVE);
            } else if (s_reminder_mgr.reminders[j + 1].state != REMINDER_STATE_INACTIVE) {
                swap = (s_reminder_mgr.reminders[j].remaining_seconds >
                        s_reminder_mgr.reminders[j + 1].remaining_seconds);
            }
            if (swap) {
                reminder_item_t temp = s_reminder_mgr.reminders[j];
                s_reminder_mgr.reminders[j] = s_reminder_mgr.reminders[j + 1];
                s_reminder_mgr.reminders[j + 1] = temp;
            }
        }
    }
}

static void mark_reminder_triggered(reminder_item_t *item)
{
    if (item == NULL) {
        return;
    }

    if (item->state == REMINDER_STATE_RUNNING ||
        item->state == REMINDER_STATE_PAUSED) {
        item->state = REMINDER_STATE_TRIGGERED;
        if (s_reminder_mgr.active_count > 0) {
            s_reminder_mgr.active_count--;
        }
    }
}

static bool show_pending_reminder(reminder_item_t *item)
{
    if (item == NULL) {
        return false;
    }

    alarm_reminder_end_set_reminder(item);
    main_ui_switch_page(PAGE_REMINDER_END);
    return true;
}

static bool process_pending_due_reminders(void)
{
    reminder_item_t current_displayed;
    if (alarm_reminder_end_get_current(&current_displayed)) {
        return false;
    }

    sort_reminders_by_time();

    for (int i = 0; i < MAX_REMINDERS; i++) {
        if (s_reminder_mgr.reminders[i].state == REMINDER_STATE_TRIGGERED) {
            ESP_LOGI(TAG, "Showing queued reminder: id=%ld", (long)s_reminder_mgr.reminders[i].id);
            return show_pending_reminder(&s_reminder_mgr.reminders[i]);
        }
    }

    for (int i = 0; i < MAX_REMINDERS; i++) {
        if (s_reminder_mgr.reminders[i].state == REMINDER_STATE_RUNNING &&
            s_reminder_mgr.reminders[i].remaining_seconds <= 0) {
            trigger_reminder(&s_reminder_mgr.reminders[i]);
            return true;
        }
    }

    return false;
}

static void trigger_reminder(reminder_item_t *item)
{
    ESP_LOGI(TAG, "Reminder triggered: %s", item->text);

    // Check if a reminder is already being displayed
    // If so, skip this reminder to avoid LVGL timer conflict
    reminder_item_t current_displayed;
    bool has_displayed = alarm_reminder_end_get_current(&current_displayed);

    mark_reminder_triggered(item);

    if (has_displayed) {
        ESP_LOGW(TAG, "Another reminder is already displayed (id=%ld), queueing reminder (id=%ld)",
                 (long)current_displayed.id, (long)item->id);
        return;
    }

    show_pending_reminder(item);
}

static void reminder_timer_cb(lv_timer_t *timer)
{
    alarm_reminder_manager_t *mgr = &s_reminder_mgr;

    for (int i = 0; i < MAX_REMINDERS; i++) {
        if (mgr->reminders[i].state == REMINDER_STATE_RUNNING) {
            mgr->reminders[i].remaining_seconds--;

            if (mgr->reminders[i].remaining_seconds <= 0) {
                trigger_reminder(&mgr->reminders[i]);
            }
        }
    }

    // Re-sort after updates
    sort_reminders_by_time();
    process_pending_due_reminders();

    // Update home display
    alarm_reminder_update_home_display();
}

// ============================================================================
// Public API Implementation
// ============================================================================

int32_t alarm_reminder_set(int32_t delay_minutes, const char *text)
{
    return alarm_reminder_set_seconds(delay_minutes * 60, text);
}

int32_t alarm_reminder_set_seconds(int32_t delay_seconds, const char *text)
{
    if (delay_seconds <= 0) {
        ESP_LOGW(TAG, "Invalid delay: %d seconds", delay_seconds);
        return -1;
    }

    if (s_reminder_mgr.active_count >= MAX_REMINDERS) {
        ESP_LOGW(TAG, "Maximum reminders reached (%d)", MAX_REMINDERS);
        return -1;
    }

    // Find an inactive slot
    int slot = -1;
    for (int i = 0; i < MAX_REMINDERS; i++) {
        if (s_reminder_mgr.reminders[i].state == REMINDER_STATE_INACTIVE) {
            slot = i;
            break;
        }
    }

    if (slot < 0) {
        ESP_LOGE(TAG, "No available slot for new reminder");
        return -1;
    }

    // Initialize the reminder
    reminder_item_t *item = &s_reminder_mgr.reminders[slot];
    item->id = ++s_reminder_mgr.next_id;
    item->remaining_seconds = delay_seconds;
    item->total_seconds = delay_seconds;
    item->state = REMINDER_STATE_RUNNING;

    // Set text
    if (text && strlen(text) > 0) {
        strncpy(item->text, text, REMINDER_MAX_TEXT - 1);
        item->text[REMINDER_MAX_TEXT - 1] = '\0';
    } else {
        strncpy(item->text, DEFAULT_REMINDER_TEXT, REMINDER_MAX_TEXT - 1);
    }

    s_reminder_mgr.active_count++;

    ESP_LOGI(TAG, "Reminder set: id=%ld, delay=%ds, text=\"%s\"",
             (long)item->id, delay_seconds, item->text);

    // Sort reminders by remaining time
    sort_reminders_by_time();

    // Start timer if not running
    if (s_reminder_mgr.update_timer) {
        esp_lv_adapter_lock(-1);
        bool is_paused = lv_timer_get_paused(s_reminder_mgr.update_timer);
        if (is_paused) {
            lv_timer_resume(s_reminder_mgr.update_timer);
        }
        esp_lv_adapter_unlock();
    }

    // Update home display
    alarm_reminder_update_home_display();

    return item->id;
}

bool alarm_reminder_cancel(int32_t id)
{
    int index = find_reminder_index(id);
    if (index < 0) {
        ESP_LOGW(TAG, "Reminder not found: id=%ld", (long)id);
        return false;
    }

    reminder_state_t previous_state = s_reminder_mgr.reminders[index].state;
    s_reminder_mgr.reminders[index].state = REMINDER_STATE_INACTIVE;
    if (previous_state == REMINDER_STATE_RUNNING ||
        previous_state == REMINDER_STATE_PAUSED) {
        s_reminder_mgr.active_count--;
    }
    if (s_reminder_mgr.active_count < 0) {
        s_reminder_mgr.active_count = 0;
    }

    ESP_LOGI(TAG, "Reminder cancelled: id=%ld", (long)id);

    // Update home display
    alarm_reminder_update_home_display();

    return true;
}

void alarm_reminder_cancel_all(void)
{
    for (int i = 0; i < MAX_REMINDERS; i++) {
        s_reminder_mgr.reminders[i].state = REMINDER_STATE_INACTIVE;
    }
    s_reminder_mgr.active_count = 0;

    ESP_LOGI(TAG, "All reminders cancelled");

    // Update home display
    alarm_reminder_update_home_display();
}

bool alarm_reminder_pause(int32_t id)
{
    int index = find_reminder_index(id);
    if (index < 0) {
        return false;
    }

    if (s_reminder_mgr.reminders[index].state != REMINDER_STATE_RUNNING) {
        return false;
    }

    s_reminder_mgr.reminders[index].state = REMINDER_STATE_PAUSED;
    ESP_LOGI(TAG, "Reminder paused: id=%ld", (long)id);

    return true;
}

bool alarm_reminder_resume(int32_t id)
{
    int index = find_reminder_index(id);
    if (index < 0) {
        return false;
    }

    if (s_reminder_mgr.reminders[index].state != REMINDER_STATE_PAUSED) {
        return false;
    }

    s_reminder_mgr.reminders[index].state = REMINDER_STATE_RUNNING;
    ESP_LOGI(TAG, "Reminder resumed: id=%ld", (long)id);

    return true;
}

int alarm_reminder_get_list(reminder_item_t *list, int max_count)
{
    if (!list || max_count <= 0) {
        return 0;
    }

    // Sort first
    sort_reminders_by_time();

    int count = 0;
    for (int i = 0; i < MAX_REMINDERS && count < max_count; i++) {
        // 只返回 RUNNING 或 PAUSED 状态的提醒，排除 TRIGGERED 和 INACTIVE
        if (s_reminder_mgr.reminders[i].state == REMINDER_STATE_RUNNING ||
            s_reminder_mgr.reminders[i].state == REMINDER_STATE_PAUSED) {
            list[count] = s_reminder_mgr.reminders[i];
            count++;
        }
    }

    return count;
}

bool alarm_reminder_get_next_upcoming(reminder_item_t *item)
{
    if (!item) {
        return false;
    }

    // Sort to ensure we get the closest one
    sort_reminders_by_time();

    for (int i = 0; i < MAX_REMINDERS; i++) {
        if (s_reminder_mgr.reminders[i].state == REMINDER_STATE_RUNNING ||
            s_reminder_mgr.reminders[i].state == REMINDER_STATE_PAUSED) {
            *item = s_reminder_mgr.reminders[i];
            return true;
        }
    }

    return false;
}

int alarm_reminder_get_active_count(void)
{
    return s_reminder_mgr.active_count;
}

lv_obj_t *alarm_reminder_create_with_parent(lv_obj_t *parent)
{
    ESP_LOGI(TAG, "Creating reminder UI");

    // Initialize manager
    memset(&s_reminder_mgr, 0, sizeof(s_reminder_mgr));
    s_reminder_mgr.next_id = 0;

    // Create container (hidden by default, used for potential future UI)
    s_reminder_mgr.container = lv_obj_create(parent);
    lv_obj_set_size(s_reminder_mgr.container, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_bg_opa(s_reminder_mgr.container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_reminder_mgr.container, 0, 0);
    lv_obj_set_style_pad_all(s_reminder_mgr.container, 0, 0);
    lv_obj_clear_flag(s_reminder_mgr.container, LV_OBJ_FLAG_SCROLLABLE);

    // Create update timer (paused initially)
    s_reminder_mgr.update_timer = lv_timer_create(reminder_timer_cb, REMINDER_UPDATE_PERIOD_MS, NULL);
    if (s_reminder_mgr.update_timer) {
        lv_timer_pause(s_reminder_mgr.update_timer);
    }

    lv_obj_add_flag(s_reminder_mgr.container, LV_OBJ_FLAG_HIDDEN);

    return s_reminder_mgr.container;
}

void alarm_reminder_update_home_display(void)
{
    // This function is called to signal that the home display should update
    // The actual display update is handled by emote_display.cc
    // We just need to ensure the timer is running if there are active reminders

    if (s_reminder_mgr.active_count > 0 && s_reminder_mgr.update_timer) {
        esp_lv_adapter_lock(-1);
        bool is_paused = lv_timer_get_paused(s_reminder_mgr.update_timer);
        if (is_paused) {
            lv_timer_resume(s_reminder_mgr.update_timer);
            ESP_LOGD(TAG, "Timer resumed for %d active reminders", s_reminder_mgr.active_count);
        }
        esp_lv_adapter_unlock();
    } else if (s_reminder_mgr.active_count == 0 && s_reminder_mgr.update_timer) {
        esp_lv_adapter_lock(-1);
        bool is_paused = lv_timer_get_paused(s_reminder_mgr.update_timer);
        if (!is_paused) {
            lv_timer_pause(s_reminder_mgr.update_timer);
            ESP_LOGD(TAG, "Timer paused (no active reminders)");
        }
        esp_lv_adapter_unlock();
    }
}

void alarm_reminder_check_and_trigger(void)
{
    process_pending_due_reminders();
}

bool alarm_reminder_process_pending(void)
{
    return process_pending_due_reminders();
}
