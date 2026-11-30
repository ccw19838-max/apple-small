/*
 * Minimal System Settings Page for EchoEar
 *
 * Compatibility note:
 * The file and function names keep the old SD manager naming so the rest of the
 * project can continue to call the same APIs without wider refactors.
 *
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 * SPDX-License-Identifier: CC0-1.0
 */

#include "alarm_sd_manager.h"
#include "alarm_manager.h"
#include "../ui_bridge.h"
#include "application.h"
#include "audio_codec.h"
#include "board.h"
#include "wifi_board.h"

#include <dirent.h>
#include <esp_log.h>

#include <cstring>

static const char *TAG = "SystemManager";

#define SD_CARD_MOUNT_POINT "/sdcard"
#define PANEL_WIDTH         144
#define PANEL_HEIGHT        232
#define SLIDER_WIDTH        44
#define SLIDER_HEIGHT       132

extern const lv_font_t font_puhui_20_4;

#define U8(str) reinterpret_cast<const char *>(u8"" str)

typedef enum {
    CONTROL_VOLUME,
} control_type_t;

typedef struct {
    control_type_t type;
} control_context_t;

typedef struct {
    lv_obj_t *container;
    lv_obj_t *volume_slider;
    lv_obj_t *volume_value_label;
    lv_obj_t *wifi_button;
    bool syncing_controls;
} system_manager_ui_t;

static system_manager_ui_t s_system_ui = {};

static const control_context_t kVolumeControl = { CONTROL_VOLUME };

static int clamp_percent(int value)
{
    if (value < 0) {
        return 0;
    }
    if (value > 100) {
        return 100;
    }
    return value;
}

static bool check_sd_card_mounted(void)
{
    DIR *dir = opendir(SD_CARD_MOUNT_POINT);
    if (dir != nullptr) {
        closedir(dir);
        return true;
    }
    return false;
}

static void set_slider_value_label(lv_obj_t *label, int value)
{
    if (label != nullptr) {
        lv_label_set_text_fmt(label, "%d%%", clamp_percent(value));
    }
}

static void apply_control_value(control_type_t type, int value, bool save_setting)
{
    Board &board = Board::GetInstance();
    int percent = clamp_percent(value);

    if (type == CONTROL_VOLUME) {
        AudioCodec *codec = board.GetAudioCodec();
        if (codec != nullptr && save_setting) {
            codec->SetOutputVolume(percent);
        }
        return;
    }

    (void)save_setting;
}

static void update_control_visuals(void)
{
    if (s_system_ui.volume_slider == nullptr) {
        return;
    }

    Board &board = Board::GetInstance();
    AudioCodec *codec = board.GetAudioCodec();
    int volume = codec != nullptr ? clamp_percent(codec->output_volume()) : 0;

    s_system_ui.syncing_controls = true;
    lv_slider_set_value(s_system_ui.volume_slider, volume, LV_ANIM_OFF);
    s_system_ui.syncing_controls = false;

    set_slider_value_label(s_system_ui.volume_value_label, volume);
}

static void control_slider_event_cb(lv_event_t *e)
{
    const control_context_t *ctx = static_cast<const control_context_t *>(lv_event_get_user_data(e));
    if (ctx == nullptr || s_system_ui.syncing_controls) {
        return;
    }

    lv_event_code_t code = lv_event_get_code(e);
    if (code != LV_EVENT_VALUE_CHANGED && code != LV_EVENT_RELEASED && code != LV_EVENT_PRESS_LOST) {
        return;
    }

    lv_obj_t *slider = static_cast<lv_obj_t *>(lv_event_get_target(e));
    int value = clamp_percent(lv_slider_get_value(slider));

    if (ctx->type == CONTROL_VOLUME) {
        set_slider_value_label(s_system_ui.volume_value_label, value);
        if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
            Application::GetInstance().Schedule([value]() {
                apply_control_value(CONTROL_VOLUME, value, true);
            });
        }
        return;
    }
}

static void style_slider(lv_obj_t *slider, lv_color_t accent_color)
{
    lv_obj_set_size(slider, SLIDER_WIDTH, SLIDER_HEIGHT);
    lv_slider_set_range(slider, 0, 100);
    lv_obj_set_style_radius(slider, 28, LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider, lv_color_make(0x19, 0x25, 0x31), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(slider, 28, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, accent_color, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, lv_color_white(), LV_PART_KNOB);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_pad_all(slider, 6, LV_PART_KNOB);
    lv_obj_set_style_shadow_width(slider, 0, LV_PART_KNOB);
}

static void create_slider_panel(lv_obj_t *parent, lv_coord_t x, const char *title, lv_color_t accent_color,
                                lv_obj_t **slider_out, lv_obj_t **value_label_out,
                                const control_context_t *ctx)
{
    lv_obj_t *panel = lv_obj_create(parent);
    lv_obj_set_size(panel, PANEL_WIDTH, PANEL_HEIGHT);
    lv_obj_align(panel, LV_ALIGN_TOP_LEFT, x, 92);
    lv_obj_set_style_radius(panel, 24, 0);
    lv_obj_set_style_border_width(panel, 1, 0);
    lv_obj_set_style_border_color(panel, lv_color_make(0x1C, 0x2A, 0x38), 0);
    lv_obj_set_style_bg_color(panel, lv_color_make(0x0D, 0x16, 0x20), 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(panel, 0, 0);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title_label = lv_label_create(panel);
    lv_label_set_text(title_label, title);
    lv_obj_set_style_text_font(title_label, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(title_label, lv_color_white(), 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 18);

    *value_label_out = lv_label_create(panel);
    lv_label_set_text(*value_label_out, "0%");
    lv_obj_set_style_text_font(*value_label_out, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(*value_label_out, accent_color, 0);
    lv_obj_align(*value_label_out, LV_ALIGN_LEFT_MID, 18, 0);

    *slider_out = lv_slider_create(panel);
    lv_slider_set_value(*slider_out, 0, LV_ANIM_OFF);
    style_slider(*slider_out, accent_color);
    lv_obj_align(*slider_out, LV_ALIGN_RIGHT_MID, -22, 18);
    lv_obj_add_event_cb(*slider_out, control_slider_event_cb, LV_EVENT_ALL,
                        const_cast<control_context_t *>(ctx));
}

static void wifi_config_button_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_LONG_PRESSED) {
        return;
    }

    Board &board = Board::GetInstance();
    WifiBoard *wifi_board = dynamic_cast<WifiBoard *>(&board);
    if (wifi_board == nullptr) {
        ESP_LOGW(TAG, "Current board does not support WiFi configuration button");
        return;
    }

    Application::GetInstance().Schedule([wifi_board]() {
        wifi_board->ResetWifiConfiguration();
    });
}

static void create_wifi_panel(lv_obj_t *parent, lv_coord_t x)
{
    lv_obj_t *panel = lv_obj_create(parent);
    lv_obj_set_size(panel, PANEL_WIDTH, PANEL_HEIGHT);
    lv_obj_align(panel, LV_ALIGN_TOP_LEFT, x, 92);
    lv_obj_set_style_radius(panel, 24, 0);
    lv_obj_set_style_border_width(panel, 1, 0);
    lv_obj_set_style_border_color(panel, lv_color_make(0x1C, 0x2A, 0x38), 0);
    lv_obj_set_style_bg_color(panel, lv_color_make(0x0D, 0x16, 0x20), 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(panel, 0, 0);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title_label = lv_label_create(panel);
    lv_label_set_text(title_label, U8("\u914d\u7f51"));
    lv_obj_set_style_text_font(title_label, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(title_label, lv_color_white(), 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 18);

    s_system_ui.wifi_button = lv_btn_create(panel);
    lv_obj_set_size(s_system_ui.wifi_button, 108, 124);
    lv_obj_align(s_system_ui.wifi_button, LV_ALIGN_CENTER, 0, 18);
    lv_obj_set_style_radius(s_system_ui.wifi_button, 24, 0);
    lv_obj_set_style_border_width(s_system_ui.wifi_button, 0, 0);
    lv_obj_set_style_bg_color(s_system_ui.wifi_button, lv_color_make(0x1F, 0x76, 0xFF), 0);
    lv_obj_set_style_bg_opa(s_system_ui.wifi_button, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(s_system_ui.wifi_button, 0, 0);
    lv_obj_add_event_cb(s_system_ui.wifi_button, wifi_config_button_event_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_event_cb(s_system_ui.wifi_button, wifi_config_button_event_cb, LV_EVENT_LONG_PRESSED, nullptr);

    lv_obj_t *icon_label = lv_label_create(s_system_ui.wifi_button);
    lv_label_set_text(icon_label, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_font(icon_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(icon_label, lv_color_white(), 0);
    lv_obj_align(icon_label, LV_ALIGN_TOP_MID, 0, 20);

    lv_obj_t *text_label = lv_label_create(s_system_ui.wifi_button);
    lv_label_set_text(text_label, U8("\u957f\u6309\u8fdb\u5165\u914d\u7f51"));
    lv_obj_set_width(text_label, 84);
    lv_label_set_long_mode(text_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(text_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(text_label, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(text_label, lv_color_white(), 0);
    lv_obj_align(text_label, LV_ALIGN_CENTER, 0, 16);
}

static void home_button_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        main_ui_switch_page(UI_BRIDGE_PAGE_HOME);
    }
}

lv_obj_t *alarm_sd_manager_create_with_parent(lv_obj_t *parent)
{
    if (s_system_ui.container != nullptr) {
        return s_system_ui.container;
    }

    ESP_LOGI(TAG, "Creating minimal system settings UI");
    memset(&s_system_ui, 0, sizeof(s_system_ui));

    s_system_ui.container = lv_obj_create(parent);
    lv_obj_set_size(s_system_ui.container, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_bg_color(s_system_ui.container, lv_color_make(0x04, 0x09, 0x10), 0);
    lv_obj_set_style_bg_opa(s_system_ui.container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_system_ui.container, 0, 0);
    lv_obj_set_style_pad_all(s_system_ui.container, 0, 0);
    lv_obj_clear_flag(s_system_ui.container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_system_ui.container, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *back_btn = lv_btn_create(s_system_ui.container);
    lv_obj_set_size(back_btn, 52, 40);
    lv_obj_align(back_btn, LV_ALIGN_TOP_LEFT, 16, 16);
    lv_obj_set_style_radius(back_btn, 20, 0);
    lv_obj_set_style_border_width(back_btn, 0, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_make(0x17, 0x23, 0x30), 0);
    lv_obj_set_style_shadow_width(back_btn, 0, 0);
    lv_obj_add_event_cb(back_btn, home_button_event_cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(back_label, lv_color_white(), 0);
    lv_obj_center(back_label);

    lv_obj_t *title = lv_label_create(s_system_ui.container);
    lv_label_set_text(title, U8("\u8bbe\u7f6e"));
    lv_obj_set_style_text_font(title, &font_puhui_20_4, 0);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 22);

    create_slider_panel(s_system_ui.container, 22, U8("\u97f3\u91cf"), lv_color_make(0x36, 0xC8, 0xFF),
                        &s_system_ui.volume_slider, &s_system_ui.volume_value_label, &kVolumeControl);
    create_wifi_panel(s_system_ui.container, 194);

    set_slider_value_label(s_system_ui.volume_value_label, 50);
    ESP_LOGI(TAG, "Minimal system settings UI created");
    return s_system_ui.container;
}

void alarm_sd_manager_refresh(void)
{
    if (s_system_ui.container == nullptr) {
        return;
    }
    update_control_visuals();
}

bool alarm_sd_manager_is_mounted(void)
{
    return check_sd_card_mounted();
}

const char *alarm_sd_manager_get_current_path(void)
{
    return PAGE_SD_MANAGER;
}

void alarm_sd_manager_navigate_to(const char *dir_name)
{
    (void)dir_name;
}

void alarm_sd_manager_navigate_back(void)
{
    main_ui_switch_page(UI_BRIDGE_PAGE_HOME);
}

int alarm_sd_manager_get_file_count(void)
{
    return 0;
}
