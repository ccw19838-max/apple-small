/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include "lvgl.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>
#include "alarm_manager.h"
#include "alarm_reminder.h"

static const char *TAG = "schedule";

// Circular screen - visible area is smaller than full resolution
#define USABLE_WIDTH       260    // Width of visible content area
#define MAX_DISPLAY_ITEMS  5      // Reduced for circular screen
#define ITEM_HEIGHT        45
#define TOP_MARGIN         40     // Top margin for circular screen
#define SIDE_MARGIN        50     // Side margin for circular screen

typedef struct {
    lv_obj_t *container;
    lv_obj_t *title_label;
    lv_obj_t *close_btn;
    lv_obj_t *list_container;       // Scrollable container for items
    lv_obj_t *item_containers[MAX_DISPLAY_ITEMS];
    lv_obj_t *item_labels[MAX_DISPLAY_ITEMS];
    lv_obj_t *time_labels[MAX_DISPLAY_ITEMS];
    int item_count;
    lv_timer_t *update_timer;
} schedule_ui_t;

static schedule_ui_t s_schedule_ui = {0};

static void format_remaining_time(int32_t seconds, char *buf, size_t buf_size)
{
    if (seconds < 0) {
        seconds = 0;
    }

    int hours = seconds / 3600;
    int minutes = (seconds % 3600) / 60;
    int secs = seconds % 60;

    if (hours > 0) {
        snprintf(buf, buf_size, "%dh%dm", hours, minutes);
    } else if (minutes > 0) {
        snprintf(buf, buf_size, "%dm%ds", minutes, secs);
    } else {
        snprintf(buf, buf_size, "%ds", secs);
    }
}

static void close_btn_event_handler(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Close button clicked");
        main_ui_switch_page(UI_BRIDGE_PAGE_HOME);
    }
}

static void update_display(void)
{
    if (!s_schedule_ui.list_container) {
        return;
    }

    reminder_item_t items[MAX_REMINDERS];
    int count = alarm_reminder_get_list(items, MAX_REMINDERS);

    s_schedule_ui.item_count = count;

    // Update title
    if (s_schedule_ui.title_label) {
        if (count > 0) {
            char title[64];
            snprintf(title, sizeof(title), "日程 (%d)", count);
            lv_label_set_text(s_schedule_ui.title_label, title);
        } else {
            lv_label_set_text(s_schedule_ui.title_label, "日程 (空)");
        }
    }

    // Update or hide item labels
    for (int i = 0; i < MAX_DISPLAY_ITEMS; i++) {
        if (i < count) {
            // Show and update this item
            if (s_schedule_ui.item_labels[i]) {
                lv_label_set_text(s_schedule_ui.item_labels[i], items[i].text);
                lv_obj_remove_flag(s_schedule_ui.item_containers[i], LV_OBJ_FLAG_HIDDEN);
            }
            if (s_schedule_ui.time_labels[i]) {
                char time_buf[32];
                format_remaining_time(items[i].remaining_seconds, time_buf, sizeof(time_buf));
                lv_label_set_text(s_schedule_ui.time_labels[i], time_buf);
            }
        } else {
            // Hide this item
            if (s_schedule_ui.item_containers[i]) {
                lv_obj_add_flag(s_schedule_ui.item_containers[i], LV_OBJ_FLAG_HIDDEN);
            }
        }
    }
}

static void update_timer_cb(lv_timer_t *timer)
{
    // Only update when page is visible
    const char *current_page = ui_bridge_get_current_page();
    if (current_page != NULL && strcmp(current_page, PAGE_POMODORO) == 0) {
        update_display();
    }
}

lv_obj_t *alarm_pomodoro_create_with_parent(lv_obj_t *parent)
{
    ESP_LOGI(TAG, "Creating schedule list UI for circular screen");

    memset(&s_schedule_ui, 0, sizeof(schedule_ui_t));

    // Main container - black background, centered content
    s_schedule_ui.container = lv_obj_create(parent);
    lv_obj_set_size(s_schedule_ui.container, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_bg_color(s_schedule_ui.container, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_schedule_ui.container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_schedule_ui.container, 0, 0);
    lv_obj_set_style_pad_all(s_schedule_ui.container, 0, 0);
    lv_obj_clear_flag(s_schedule_ui.container, LV_OBJ_FLAG_SCROLLABLE);

    // Close button (top right corner area)
    s_schedule_ui.close_btn = lv_btn_create(s_schedule_ui.container);
    lv_obj_set_size(s_schedule_ui.close_btn, 50, 50);
    lv_obj_align(s_schedule_ui.close_btn, LV_ALIGN_TOP_RIGHT, -15, 15);
    lv_obj_set_style_bg_color(s_schedule_ui.close_btn, lv_color_make(0x60, 0x60, 0x60), 0);
    lv_obj_set_style_bg_opa(s_schedule_ui.close_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_schedule_ui.close_btn, 25, 0);
    lv_obj_set_style_border_width(s_schedule_ui.close_btn, 0, 0);
    lv_obj_set_style_shadow_opa(s_schedule_ui.close_btn, LV_OPA_TRANSP, 0);
    lv_obj_add_event_cb(s_schedule_ui.close_btn, close_btn_event_handler, LV_EVENT_CLICKED, NULL);

    lv_obj_t *close_label = lv_label_create(s_schedule_ui.close_btn);
    lv_label_set_text(close_label, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_font(close_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(close_label, lv_color_white(), 0);
    lv_obj_center(close_label);

    // Title label at top center
    s_schedule_ui.title_label = lv_label_create(s_schedule_ui.container);
    lv_label_set_text(s_schedule_ui.title_label, "日程");
    extern const lv_font_t font_puhui_20_4;
    lv_obj_set_style_text_font(s_schedule_ui.title_label, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(s_schedule_ui.title_label, lv_color_white(), 0);
    lv_obj_align(s_schedule_ui.title_label, LV_ALIGN_TOP_MID, 0, TOP_MARGIN);

    // Scrollable list container - centered for circular screen
    s_schedule_ui.list_container = lv_obj_create(s_schedule_ui.container);
    lv_obj_set_size(s_schedule_ui.list_container, USABLE_WIDTH, SCREEN_HEIGHT - TOP_MARGIN - 80);
    lv_obj_align(s_schedule_ui.list_container, LV_ALIGN_TOP_MID, 0, TOP_MARGIN + 35);
    lv_obj_set_style_bg_opa(s_schedule_ui.list_container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_schedule_ui.list_container, 0, 0);
    lv_obj_set_style_pad_all(s_schedule_ui.list_container, 5, 0);
    lv_obj_set_flex_flow(s_schedule_ui.list_container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_schedule_ui.list_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_add_flag(s_schedule_ui.list_container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(s_schedule_ui.list_container, LV_SCROLLBAR_MODE_AUTO);
    // LVGL 9.x scrollbar styling
    lv_obj_set_style_width(s_schedule_ui.list_container, 3, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(s_schedule_ui.list_container, LV_OPA_COVER, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(s_schedule_ui.list_container, lv_color_make(0x60, 0x60, 0x60), LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(s_schedule_ui.list_container, 2, LV_PART_SCROLLBAR);

    // Create item rows
    for (int i = 0; i < MAX_DISPLAY_ITEMS; i++) {
        // Item container (row)
        s_schedule_ui.item_containers[i] = lv_obj_create(s_schedule_ui.list_container);
        lv_obj_set_size(s_schedule_ui.item_containers[i], USABLE_WIDTH - 10, ITEM_HEIGHT);
        lv_obj_set_style_bg_opa(s_schedule_ui.item_containers[i], LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(s_schedule_ui.item_containers[i], 0, 0);
        lv_obj_set_style_pad_all(s_schedule_ui.item_containers[i], 3, 0);
        lv_obj_set_flex_flow(s_schedule_ui.item_containers[i], LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(s_schedule_ui.item_containers[i], LV_FLEX_ALIGN_SPACE_AROUND, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

        // Reminder text label
        s_schedule_ui.item_labels[i] = lv_label_create(s_schedule_ui.item_containers[i]);
        lv_label_set_text(s_schedule_ui.item_labels[i], "");
        lv_obj_set_style_text_font(s_schedule_ui.item_labels[i], &font_puhui_20_4, 0);
        lv_obj_set_style_text_color(s_schedule_ui.item_labels[i], lv_color_white(), 0);
        lv_obj_set_width(s_schedule_ui.item_labels[i], USABLE_WIDTH - 20);
        lv_label_set_long_mode(s_schedule_ui.item_labels[i], LV_LABEL_LONG_DOT);

        // Time remaining label
        s_schedule_ui.time_labels[i] = lv_label_create(s_schedule_ui.item_containers[i]);
        lv_label_set_text(s_schedule_ui.time_labels[i], "");
        lv_obj_set_style_text_font(s_schedule_ui.time_labels[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(s_schedule_ui.time_labels[i], lv_color_make(0x80, 0xC0, 0xFF), 0);

        // Initially hidden
        lv_obj_add_flag(s_schedule_ui.item_containers[i], LV_OBJ_FLAG_HIDDEN);
    }

    // Create update timer (every second)
    s_schedule_ui.update_timer = lv_timer_create(update_timer_cb, 1000, NULL);

    // Hide container by default
    lv_obj_add_flag(s_schedule_ui.container, LV_OBJ_FLAG_HIDDEN);

    ESP_LOGI(TAG, "Schedule list UI created");
    return s_schedule_ui.container;
}

void alarm_pomodoro_refresh_list(void)
{
    update_display();
}

int alarm_pomodoro_get_item_count(void)
{
    return s_schedule_ui.item_count;
}

/* Legacy functions - kept for API compatibility */

void alarm_pomodoro_adjust_end_point(int32_t delta_minutes)
{
    ESP_LOGW(TAG, "alarm_pomodoro_adjust_end_point is deprecated - page is now schedule list");
    (void)delta_minutes;
}

void alarm_pomodoro_toggle_start_pause(void)
{
    ESP_LOGW(TAG, "alarm_pomodoro_toggle_start_pause is deprecated - page is now schedule list");
}

void alarm_pomodoro_reset_to_zero(void)
{
    ESP_LOGW(TAG, "alarm_pomodoro_reset_to_zero is deprecated - page is now schedule list");
}

bool alarm_pomodoro_is_paused(void)
{
    return true;
}

void alarm_pomodoro_start(void)
{
    ESP_LOGW(TAG, "alarm_pomodoro_start is deprecated - page is now schedule list");
}

void alarm_pomodoro_pause(void)
{
    ESP_LOGW(TAG, "alarm_pomodoro_pause is deprecated - page is now schedule list");
}
