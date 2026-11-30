#include <string.h>

#include <esp_log.h>
#include <esp_lv_adapter.h>

#include "application.h"
#include "alarm_manager.h"
#include "alarm_api.h"
#include "alarm_reminder.h"
#include "alarm_reminder_end.h"
#include "alarm_pomodoro.h"
#include "alarm_sd_manager.h"

#define TAG "alarm_manager"

/* UI container objects (main_ui specific) */
static lv_obj_t *container_pomodoro = NULL;
static lv_obj_t *container_sd_manager = NULL;
static lv_obj_t *container_time_up = NULL;
static lv_obj_t *container_reminder = NULL;
static lv_obj_t *container_reminder_end = NULL;

void main_ui_switch_page(const char *page_name)
{
    ESP_LOGD(TAG, "Switching to page: %s", page_name);
    if (page_name != NULL && strcmp(page_name, PAGE_SD_MANAGER) == 0) {
        Application::GetInstance().StopListening();
        alarm_sd_manager_refresh();
    }
    ui_bridge_switch_page(page_name);
}

static bool main_ui_page_switch_callback(const char *target_page, void *user_data)
{
    (void)user_data;
    const char *current_page = ui_bridge_get_current_page();
    ESP_LOGI(TAG, "Page switch: %s -> %s", current_page ? current_page : "NULL", target_page ? target_page : "NULL");

    if (target_page != NULL && strcmp(target_page, PAGE_POMODORO) == 0 &&
            (current_page == NULL || strcmp(current_page, PAGE_POMODORO) != 0)) {
        alarm_pomodoro_refresh_list();
        return false;
    }

    if (target_page != NULL && strcmp(target_page, PAGE_SD_MANAGER) == 0 &&
            (current_page == NULL || strcmp(current_page, PAGE_SD_MANAGER) != 0)) {
        Application::GetInstance().StopListening();
        alarm_sd_manager_refresh();
        return false;
    }

    return false;
}

void alarm_create_ui()
{
    lv_obj_t *scr = lv_scr_act();

    ESP_LOGI(TAG, "Creating pomodoro page");
    container_pomodoro = alarm_pomodoro_create_with_parent(scr);
    ui_bridge_register_page_with_cycle(PAGE_POMODORO, &container_pomodoro, true);

    ESP_LOGI(TAG, "Creating system manager page");
    container_sd_manager = alarm_sd_manager_create_with_parent(scr);
    ui_bridge_register_page_with_cycle(PAGE_SD_MANAGER, &container_sd_manager, true);

    ESP_LOGI(TAG, "Creating time up page");
    container_time_up = alarm_time_up_create_with_parent(scr);
    ui_bridge_register_page_with_cycle(PAGE_TIME_UP, &container_time_up, false);

    ESP_LOGI(TAG, "Creating reminder page");
    container_reminder = alarm_reminder_create_with_parent(scr);
    ui_bridge_register_page_with_cycle(PAGE_REMINDER, &container_reminder, false);

    ESP_LOGI(TAG, "Creating reminder end page");
    container_reminder_end = alarm_reminder_end_create_with_parent(scr);
    ui_bridge_register_page_with_cycle(PAGE_REMINDER_END, &container_reminder_end, false);

    ui_bridge_set_page_switch_callback(main_ui_page_switch_callback, NULL);
    ESP_LOGI(TAG, "All customer UI pages created");
}

void alarm_start_pomodoro(int32_t minutes)
{
    (void)minutes;

    ESP_LOGI(TAG, "Show schedule list page");
    alarm_pomodoro_refresh_list();
    main_ui_switch_page(PAGE_POMODORO);
}

bool alarm_resume_pomodoro(void)
{
    ESP_LOGI(TAG, "alarm_resume_pomodoro is deprecated - page is now schedule list");
    return false;
}

bool alarm_pause_pomodoro(void)
{
    ESP_LOGI(TAG, "alarm_pause_pomodoro is deprecated - page is now schedule list");
    return false;
}

void alarm_start_sd_manager(void)
{
    ESP_LOGI(TAG, "Show system manager page");
    alarm_sd_manager_refresh();
    main_ui_switch_page(PAGE_SD_MANAGER);
}

void alarm_start_sleep(int32_t end_hour, int32_t end_min)
{
    ESP_LOGW(TAG, "alarm_start_sleep is deprecated - redirecting to SD manager");
    (void)end_hour;
    (void)end_min;
    alarm_start_sd_manager();
}

void alarm_set_sleep_end_time(int32_t end_hour, int32_t end_min)
{
    ESP_LOGW(TAG, "alarm_set_sleep_end_time is deprecated - no longer supported");
    (void)end_hour;
    (void)end_min;
}

bool alarm_get_sleep_end_time(int32_t *end_hour, int32_t *end_min)
{
    ESP_LOGW(TAG, "alarm_get_sleep_end_time is deprecated - returning false");
    (void)end_hour;
    (void)end_min;
    return false;
}

int32_t alarm_set_reminder(int32_t delay_minutes, const char *text)
{
    ESP_LOGI(TAG, "Setting reminder: %ld minutes, text: %s",
             (long)delay_minutes, text ? text : "NULL");
    return alarm_reminder_set(delay_minutes, text);
}

int32_t alarm_set_reminder_seconds(int32_t delay_seconds, const char *text)
{
    ESP_LOGI(TAG, "Setting reminder: %ld seconds, text: %s",
             (long)delay_seconds, text ? text : "NULL");
    return alarm_reminder_set_seconds(delay_seconds, text);
}

bool alarm_cancel_reminder(int32_t id)
{
    ESP_LOGI(TAG, "Cancelling reminder: %ld", (long)id);
    return alarm_reminder_cancel(id);
}

void alarm_cancel_all_reminders(void)
{
    ESP_LOGI(TAG, "Cancelling all reminders");
    alarm_reminder_cancel_all();
}

int32_t alarm_get_next_reminder_minutes(void)
{
    reminder_item_t item;
    if (alarm_reminder_get_next_upcoming(&item)) {
        return item.remaining_seconds / 60;
    }
    return -1;
}
