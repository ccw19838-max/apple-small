/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include "alarm_reminder_end.h"
#include "alarm_manager.h"
#include "alarm_reminder.h"
#include "application.h"
#include "assets/lang_config.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "reminder_end";

static const int REMINDER_CARD_WIDTH = 290;
static const int REMINDER_CARD_HEIGHT = 182;
static const int REMINDER_BODY_WIDTH = 238;
static const int REMINDER_BODY_HEIGHT = 100;
static const int REMINDER_RING_REPEAT_MS = 2800;

typedef struct {
    lv_obj_t *container;
    lv_obj_t *title_label;
    lv_obj_t *countdown_label;
    lv_obj_t *card;
    lv_obj_t *body_container;
    lv_obj_t *reminder_text_label;
    lv_obj_t *hint_label;
    lv_obj_t *dismiss_btn;
    reminder_item_t current_reminder;
    bool is_displayed;
    lv_timer_t *countdown_timer;
} alarm_reminder_end_ui_t;

static alarm_reminder_end_ui_t s_reminder_end_ui = {0};

#if 0
static std::string utf8_safe_truncate(const char *text, size_t max_bytes)
{
    if (text == nullptr) {
        return "";
    }

    size_t length = strlen(text);
    if (length <= max_bytes) {
        return std::string(text);
    }

    size_t cut = max_bytes;
    while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80) {
        cut--;
    }

    std::string result(text, cut);
    while (!result.empty() &&
           std::isspace(static_cast<unsigned char>(result.back()))) {
        result.pop_back();
    }
    result += "...";
    return result;
}

static std::string build_ai_reminder_prompt(const char *text)
{
    if (text == nullptr || text[0] == '\0') {
        return "提醒时间到了，请简短提醒用户查看屏幕。";
    }

    bool truncated = strlen(text) > REMINDER_AI_TEXT_MAX_BYTES;
    std::string preview = utf8_safe_truncate(text, REMINDER_AI_TEXT_MAX_BYTES);
    if (truncated) {
        return "提醒时间到了，内容较长，请先简短提醒用户查看屏幕。摘要：" + preview;
    }
    return "提醒时间到了：" + preview + "。请用简短的话提醒用户。";
}

static void update_countdown_label(void)
{
    if (s_reminder_end_ui.countdown_label == nullptr) {
        return;
    }

    char buffer[48];
    snprintf(buffer, sizeof(buffer), "%ds 后自动返回", s_reminder_end_ui.auto_dismiss_left_sec);
    lv_label_set_text(s_reminder_end_ui.countdown_label, buffer);
}

static void stop_countdown_timer(void)
{
    if (s_reminder_end_ui.countdown_timer != nullptr) {
        lv_timer_delete(s_reminder_end_ui.countdown_timer);
        s_reminder_end_ui.countdown_timer = nullptr;
    }
}

static void clear_current_reminder(bool switch_to_home)
{
    stop_countdown_timer();
    memset(&s_reminder_end_ui.current_reminder, 0, sizeof(reminder_item_t));
    s_reminder_end_ui.is_displayed = false;
    s_reminder_end_ui.auto_dismiss_left_sec = AUTO_DISMISS_MS / 1000;

    if (switch_to_home) {
        main_ui_switch_page(UI_BRIDGE_PAGE_HOME);
    }
}

#endif

static void update_status_label(void)
{
    if (s_reminder_end_ui.countdown_label == nullptr) {
        return;
    }

    lv_label_set_text(s_reminder_end_ui.countdown_label, "Close reminder to resume device");
}

static void stop_ring_timer(void)
{
    if (s_reminder_end_ui.countdown_timer != nullptr) {
        lv_timer_delete(s_reminder_end_ui.countdown_timer);
        s_reminder_end_ui.countdown_timer = nullptr;
    }
}

static void schedule_reminder_ring(void)
{
    Application::GetInstance().Schedule([]() {
        Application& app = Application::GetInstance();
        if (!app.IsReminderExclusiveModeActive()) {
            return;
        }
        app.PlaySound(Lang::Sounds::OGG_REMINDER_CHIME);
    });
}

static void reminder_ring_timer_cb(lv_timer_t *timer)
{
    if (!s_reminder_end_ui.is_displayed ||
        !Application::GetInstance().IsReminderExclusiveModeActive()) {
        lv_timer_pause(timer);
        return;
    }

    schedule_reminder_ring();
}

static void clear_current_reminder(bool switch_to_home)
{
    stop_ring_timer();
    memset(&s_reminder_end_ui.current_reminder, 0, sizeof(reminder_item_t));
    s_reminder_end_ui.is_displayed = false;

    if (alarm_reminder_process_pending()) {
        return;
    }

    if (switch_to_home) {
        main_ui_switch_page(UI_BRIDGE_PAGE_HOME);
    }

    Application::GetInstance().ExitReminderExclusiveMode();
}

static void dismiss_btn_event_handler(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Dismiss button clicked");

        if (s_reminder_end_ui.current_reminder.id > 0) {
            alarm_reminder_cancel(s_reminder_end_ui.current_reminder.id);
        }

        clear_current_reminder(true);
    }
}

lv_obj_t *alarm_reminder_end_create_with_parent(lv_obj_t *parent)
{
    ESP_LOGI(TAG, "Creating reminder end UI");

    memset(&s_reminder_end_ui, 0, sizeof(alarm_reminder_end_ui_t));

    extern const lv_font_t font_puhui_20_4;

    s_reminder_end_ui.container = lv_obj_create(parent);
    lv_obj_set_size(s_reminder_end_ui.container, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_bg_color(s_reminder_end_ui.container, lv_color_make(0x07, 0x0B, 0x12), 0);
    lv_obj_set_style_bg_opa(s_reminder_end_ui.container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_reminder_end_ui.container, 0, 0);
    lv_obj_set_style_pad_all(s_reminder_end_ui.container, 0, 0);
    lv_obj_clear_flag(s_reminder_end_ui.container, LV_OBJ_FLAG_SCROLLABLE);

    s_reminder_end_ui.title_label = lv_label_create(s_reminder_end_ui.container);
    lv_label_set_text(s_reminder_end_ui.title_label, "提醒到了");
    lv_obj_set_style_text_font(s_reminder_end_ui.title_label, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(s_reminder_end_ui.title_label, lv_color_make(0xFF, 0xD1, 0x66), 0);
    lv_obj_align(s_reminder_end_ui.title_label, LV_ALIGN_TOP_MID, 0, 28);

    s_reminder_end_ui.card = lv_obj_create(s_reminder_end_ui.container);
    lv_obj_set_size(s_reminder_end_ui.card, REMINDER_CARD_WIDTH, REMINDER_CARD_HEIGHT);
    lv_obj_align(s_reminder_end_ui.card, LV_ALIGN_CENTER, 0, -6);
    lv_obj_set_style_radius(s_reminder_end_ui.card, 28, 0);
    lv_obj_set_style_bg_color(s_reminder_end_ui.card, lv_color_make(0x14, 0x1C, 0x27), 0);
    lv_obj_set_style_bg_opa(s_reminder_end_ui.card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_reminder_end_ui.card, 1, 0);
    lv_obj_set_style_border_color(s_reminder_end_ui.card, lv_color_make(0x2A, 0x3A, 0x4E), 0);
    lv_obj_set_style_pad_all(s_reminder_end_ui.card, 18, 0);
    lv_obj_clear_flag(s_reminder_end_ui.card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *content_title = lv_label_create(s_reminder_end_ui.card);
    lv_label_set_text(content_title, "提醒内容");
    lv_obj_set_style_text_font(content_title, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(content_title, lv_color_make(0x93, 0xA7, 0xBF), 0);
    lv_obj_align(content_title, LV_ALIGN_TOP_LEFT, 0, 0);

    s_reminder_end_ui.body_container = lv_obj_create(s_reminder_end_ui.card);
    lv_obj_set_size(s_reminder_end_ui.body_container, REMINDER_BODY_WIDTH, REMINDER_BODY_HEIGHT);
    lv_obj_align(s_reminder_end_ui.body_container, LV_ALIGN_TOP_MID, 0, 32);
    lv_obj_set_style_radius(s_reminder_end_ui.body_container, 18, 0);
    lv_obj_set_style_bg_color(s_reminder_end_ui.body_container, lv_color_make(0x0B, 0x11, 0x19), 0);
    lv_obj_set_style_bg_opa(s_reminder_end_ui.body_container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_reminder_end_ui.body_container, 0, 0);
    lv_obj_set_style_pad_all(s_reminder_end_ui.body_container, 12, 0);
    lv_obj_set_scrollbar_mode(s_reminder_end_ui.body_container, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(s_reminder_end_ui.body_container, LV_DIR_VER);

    s_reminder_end_ui.reminder_text_label = lv_label_create(s_reminder_end_ui.body_container);
    lv_label_set_text(s_reminder_end_ui.reminder_text_label, "");
    lv_obj_set_width(s_reminder_end_ui.reminder_text_label, REMINDER_BODY_WIDTH - 24);
    lv_label_set_long_mode(s_reminder_end_ui.reminder_text_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s_reminder_end_ui.reminder_text_label, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(s_reminder_end_ui.reminder_text_label, lv_color_white(), 0);
    lv_obj_set_style_text_line_space(s_reminder_end_ui.reminder_text_label, 6, 0);
    lv_obj_set_style_text_align(s_reminder_end_ui.reminder_text_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_reminder_end_ui.reminder_text_label, LV_ALIGN_TOP_MID, 0, 0);

    s_reminder_end_ui.hint_label = lv_label_create(s_reminder_end_ui.card);
    lv_label_set_text(s_reminder_end_ui.hint_label, "上滑查看完整内容");
    lv_obj_set_style_text_font(s_reminder_end_ui.hint_label, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(s_reminder_end_ui.hint_label, lv_color_make(0x72, 0x82, 0x94), 0);
    lv_obj_align(s_reminder_end_ui.hint_label, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_obj_add_flag(s_reminder_end_ui.hint_label, LV_OBJ_FLAG_HIDDEN);

    s_reminder_end_ui.countdown_label = lv_label_create(s_reminder_end_ui.container);
    lv_label_set_text(s_reminder_end_ui.countdown_label, "30s 后自动返回");
    lv_obj_set_style_text_font(s_reminder_end_ui.countdown_label, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(s_reminder_end_ui.countdown_label, lv_color_make(0x8C, 0x9A, 0xA9), 0);
    lv_obj_align(s_reminder_end_ui.countdown_label, LV_ALIGN_BOTTOM_MID, 0, -94);
    update_status_label();

    s_reminder_end_ui.dismiss_btn = lv_btn_create(s_reminder_end_ui.container);
    lv_obj_set_size(s_reminder_end_ui.dismiss_btn, 210, 58);
    lv_obj_align(s_reminder_end_ui.dismiss_btn, LV_ALIGN_BOTTOM_MID, 0, -28);
    lv_obj_set_style_radius(s_reminder_end_ui.dismiss_btn, 29, 0);
    lv_obj_set_style_bg_color(s_reminder_end_ui.dismiss_btn, lv_color_make(0x2E, 0xB2, 0x67), 0);
    lv_obj_set_style_bg_opa(s_reminder_end_ui.dismiss_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_reminder_end_ui.dismiss_btn, 0, LV_PART_MAIN);
    lv_obj_set_style_outline_width(s_reminder_end_ui.dismiss_btn, 0, 0);
    lv_obj_set_style_shadow_opa(s_reminder_end_ui.dismiss_btn, LV_OPA_TRANSP, 0);
    lv_obj_add_event_cb(s_reminder_end_ui.dismiss_btn, dismiss_btn_event_handler, LV_EVENT_CLICKED, NULL);

    lv_obj_t *dismiss_label = lv_label_create(s_reminder_end_ui.dismiss_btn);
    lv_label_set_text(dismiss_label, "我知道了");
    lv_obj_set_style_text_font(dismiss_label, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(dismiss_label, lv_color_white(), 0);
    lv_obj_center(dismiss_label);

    lv_obj_add_flag(s_reminder_end_ui.container, LV_OBJ_FLAG_HIDDEN);

    ESP_LOGI(TAG, "Reminder end UI created");
    return s_reminder_end_ui.container;
}

#if 0
void alarm_reminder_end_set_reminder(const reminder_item_t *item)
{
    if (item == NULL) {
        ESP_LOGW(TAG, "Set reminder with NULL item");
        return;
    }

    ESP_LOGI(TAG, "Setting reminder: id=%ld, text=%s", (long)item->id, item->text);

    memcpy(&s_reminder_end_ui.current_reminder, item, sizeof(reminder_item_t));
    s_reminder_end_ui.is_displayed = true;
    s_reminder_end_ui.auto_dismiss_left_sec = AUTO_DISMISS_MS / 1000;

    if (s_reminder_end_ui.reminder_text_label) {
        lv_label_set_text(s_reminder_end_ui.reminder_text_label, item->text);
        lv_obj_update_layout(s_reminder_end_ui.body_container);
        lv_obj_update_layout(s_reminder_end_ui.reminder_text_label);
        lv_obj_scroll_to_y(s_reminder_end_ui.body_container, 0, LV_ANIM_OFF);

        bool overflow = lv_obj_get_height(s_reminder_end_ui.reminder_text_label) >
                        lv_obj_get_content_height(s_reminder_end_ui.body_container);
        if (overflow) {
            lv_obj_clear_flag(s_reminder_end_ui.hint_label, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(s_reminder_end_ui.hint_label, LV_OBJ_FLAG_HIDDEN);
        }
    }

    update_countdown_label();
    stop_countdown_timer();
    s_reminder_end_ui.countdown_timer =
        lv_timer_create(auto_dismiss_countdown_timer_cb, 1000, NULL);

    static lv_timer_t *wakeword_timer = NULL;
    if (wakeword_timer != NULL) {
        lv_timer_delete(wakeword_timer);
        wakeword_timer = NULL;
    }
    wakeword_timer = lv_timer_create(delayed_wakeword_timer_cb, 1000, NULL);
    lv_timer_set_repeat_count(wakeword_timer, 1);

    static lv_timer_t *auto_dismiss_timer = NULL;
    if (auto_dismiss_timer != NULL) {
        lv_timer_delete(auto_dismiss_timer);
        auto_dismiss_timer = NULL;
    }
    auto_dismiss_timer = lv_timer_create(auto_dismiss_timer_cb, AUTO_DISMISS_MS, NULL);
    lv_timer_set_repeat_count(auto_dismiss_timer, 1);
    ESP_LOGI(TAG, "Auto-dismiss timer started (%d seconds)", AUTO_DISMISS_MS / 1000);
}

static void delayed_wakeword_timer_cb(lv_timer_t *timer)
{
    ESP_LOGI(TAG, "Delayed wake word timer fired");

    if (s_reminder_end_ui.current_reminder.id > 0 && s_reminder_end_ui.is_displayed) {
        std::string reminder_prompt =
            build_ai_reminder_prompt(s_reminder_end_ui.current_reminder.text);
        Application::GetInstance().Schedule([reminder_prompt]() {
            ESP_LOGI(TAG, "Invoking cloud AI from scheduled task");
            Application::GetInstance().WakeWordInvoke(reminder_prompt);
        });

        static lv_timer_t *sd_music_timer = NULL;
        if (sd_music_timer != NULL) {
            lv_timer_delete(sd_music_timer);
            sd_music_timer = NULL;
        }
        sd_music_timer = lv_timer_create(delayed_sd_music_timer_cb, SD_MUSIC_DELAY_MS, NULL);
        lv_timer_set_repeat_count(sd_music_timer, 1);
    }
}

static void delayed_sd_music_timer_cb(lv_timer_t *timer)
{
    ESP_LOGI(TAG, "Attempting to play SD card music: %s", SD_MUSIC_PATH);

    bool played = Application::GetInstance().PlayLocalFile(SD_MUSIC_PATH);
    if (played) {
        ESP_LOGI(TAG, "SD card music playback started");
    } else {
        ESP_LOGW(TAG, "SD card music playback skipped (SD card not available or file not found)");
    }
}

static void auto_dismiss_countdown_timer_cb(lv_timer_t *timer)
{
    if (!s_reminder_end_ui.is_displayed) {
        lv_timer_pause(timer);
        return;
    }

    if (s_reminder_end_ui.auto_dismiss_left_sec > 0) {
        s_reminder_end_ui.auto_dismiss_left_sec--;
    }
    update_countdown_label();

    if (s_reminder_end_ui.auto_dismiss_left_sec <= 0) {
        lv_timer_pause(timer);
    }
}

static void auto_dismiss_timer_cb(lv_timer_t *timer)
{
    ESP_LOGI(TAG, "Auto-dismiss timer fired, closing reminder page");

    if (s_reminder_end_ui.is_displayed && s_reminder_end_ui.current_reminder.id > 0) {
        std::string reminder_prompt =
            build_ai_reminder_prompt(s_reminder_end_ui.current_reminder.text);
        Application::GetInstance().Schedule([reminder_prompt]() {
            ESP_LOGI(TAG, "Auto-dismiss: invoking AI wake word");
            Application::GetInstance().WakeWordInvoke(reminder_prompt);
        });

        clear_current_reminder(true);
    }
}

#endif

void alarm_reminder_end_set_reminder(const reminder_item_t *item)
{
    if (item == NULL) {
        ESP_LOGW(TAG, "Set reminder with NULL item");
        return;
    }

    ESP_LOGI(TAG, "Setting reminder: id=%ld, text=%s", (long)item->id, item->text);

    memcpy(&s_reminder_end_ui.current_reminder, item, sizeof(reminder_item_t));
    s_reminder_end_ui.is_displayed = true;

    if (s_reminder_end_ui.reminder_text_label) {
        lv_label_set_text(s_reminder_end_ui.reminder_text_label, item->text);
        lv_obj_update_layout(s_reminder_end_ui.body_container);
        lv_obj_update_layout(s_reminder_end_ui.reminder_text_label);
        lv_obj_scroll_to_y(s_reminder_end_ui.body_container, 0, LV_ANIM_OFF);

        bool overflow = lv_obj_get_height(s_reminder_end_ui.reminder_text_label) >
                        lv_obj_get_content_height(s_reminder_end_ui.body_container);
        if (overflow) {
            lv_obj_clear_flag(s_reminder_end_ui.hint_label, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(s_reminder_end_ui.hint_label, LV_OBJ_FLAG_HIDDEN);
        }
    }

    update_status_label();
    stop_ring_timer();

    Application::GetInstance().EnterReminderExclusiveMode();
    schedule_reminder_ring();

    s_reminder_end_ui.countdown_timer =
        lv_timer_create(reminder_ring_timer_cb, REMINDER_RING_REPEAT_MS, NULL);
}

bool alarm_reminder_end_get_current(reminder_item_t *item)
{
    if (item == NULL || !s_reminder_end_ui.is_displayed) {
        return false;
    }

    memcpy(item, &s_reminder_end_ui.current_reminder, sizeof(reminder_item_t));
    return true;
}
