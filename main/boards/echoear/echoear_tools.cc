#include "echoear_tools.h"
#include "EchoEar.h"
#include "echo_base_control.h"
#include "audio_analysis.h"
#include "mcp_server.h"
#include "board.h"
#include "assets/lang_config.h"
#include <esp_log.h>
#include "customer_ui/alarm_api.h"
#include "customer_ui/alarm_reminder.h"
#include <cJSON.h>

#define TAG "EchoEarTools"

void EchoEarTools::Initialize(EspS3Cat* board)
{
    auto &mcp_server = McpServer::GetInstance();

    // Echo base action control
    mcp_server.AddTool("self.echo_base.set_action", "Echo base action control. Available actions:\n"
                       "shark_head: 摇头动作\n"
                       "shark_head_decay: 缓慢摇头动作\n"
                       "look_around: 环顾四周动作\n"
                       "beat_swing: 节拍摇摆动作\n"
                       "cat_nuzzle: 蹭头撒娇动作\n"
                       "calibrate: 校准底座\n",
    PropertyList({
        Property("action", kPropertyTypeString),
    }), [board](const PropertyList & properties) -> ReturnValue {
        const std::string &action = properties["action"].value<std::string>();
        int action_value = -1;

        ESP_LOGI(TAG, "&&& Do Action: %s", action.c_str());
        if (action == "shark_head") {
            action_value = ECHO_BASE_CMD_SET_ACTION_SHARK_HEAD;
        } else if (action == "shark_head_decay") {
            action_value = ECHO_BASE_CMD_SET_ACTION_SHARK_HEAD_DECAY;
        } else if (action == "look_around")
        {
            action_value = ECHO_BASE_CMD_SET_ACTION_LOOK_AROUND;
        } else if (action == "beat_swing")
        {
            action_value = ECHO_BASE_CMD_SET_ACTION_BEAT_SWING;
        } else if (action == "cat_nuzzle")
        {
            action_value = ECHO_BASE_CMD_SET_ACTION_CAT_NUZZLE;
        } else if (action == "calibrate")
        {
            echo_base_control_set_calibrate();
            BaseControl* base_control = board->GetBaseControl();
            if (base_control != nullptr) {
                bool completed = base_control->WaitForCalibrationComplete(30000);
                if (!completed) {
                    ESP_LOGW(TAG, "Calibration wait timeout");
                    return false;
                }
            }
        } else
        {
            return false;
        }

        if (action_value != -1)
        {
            esp_err_t ret = echo_base_control_set_action(action_value);
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Failed to set action: %d", ret);
                return false;
            }
        }
        return true;
    });

    // Audio analysis mode control
    mcp_server.AddTool("self.echo_base.set_audio_mode", "Set audio analysis mode. Available modes:\n"
                       "beat_detection: 鼓点检测模式，跟着音乐跳舞\n"
                       "doa_follow: DOA 声音方向跟随模式\n"
                       "disabled: 禁用音频分析",
    PropertyList({
        Property("mode", kPropertyTypeString),
    }), [board](const PropertyList & properties) -> ReturnValue {
        const std::string &mode = properties["mode"].value<std::string>();
        AudioAnalysisMode analysis_mode = AudioAnalysisMode::DISABLED;

        if (mode == "beat_detection") {
            analysis_mode = AudioAnalysisMode::BEAT_DETECTION;
        } else if (mode == "doa_follow") {
            analysis_mode = AudioAnalysisMode::DOA_FOLLOW;
        } else if (mode == "disabled")
        {
            analysis_mode = AudioAnalysisMode::DISABLED;
        } else
        {
            ESP_LOGE(TAG, "Unknown audio analysis mode: %s", mode.c_str());
            return false;
        }

        board->SetAudioAnalysisMode(analysis_mode);
        ESP_LOGI(TAG, "Audio analysis mode set to: %s", mode.c_str());
        return true;
    });

    // Pomodoro timer removed - user requested to delete it

    // Sleep timer control
    mcp_server.AddTool("self.sleep.start", "设置睡眠闹钟，从当前时间到指定结束时间（24小时制）。开始时间自动为当前时间。参数：end_hour-结束时间的小时（0-23，默认8），end_min-结束时间的分钟（0-59，默认0）",
    PropertyList({
        Property("end_hour", kPropertyTypeInteger, 8, 0, 23),
        Property("end_min", kPropertyTypeInteger, 0, 0, 59),
    }), [](const PropertyList& properties) -> ReturnValue {
        int end_hour = properties["end_hour"].value<int>();
        int end_min = properties["end_min"].value<int>();

        // Validate parameters
        if (end_hour < 0 || end_hour >= 24) {
            ESP_LOGE(TAG, "Invalid end_hour: %d (must be 0-23)", end_hour);
            return false;
        }
        if (end_min < 0 || end_min >= 60) {
            ESP_LOGE(TAG, "Invalid end_min: %d (must be 0-59)", end_min);
            return false;
        }

        ESP_LOGI(TAG, "Setting sleep timer: current time -> %02d:%02d", end_hour, end_min);
        alarm_start_sleep(end_hour, end_min);
        return true;
    });

    // ============================================================================
    // Reminder (Event Reminder) Tools
    // ============================================================================

    // Set event reminder
    mcp_server.AddTool("self.reminder.set",
        "设置事件提醒。例如：5分钟后提醒我喝水。参数：\n"
        "- delay_minutes: 延迟时间（分钟，1-1440，默认5）\n"
        "- text: 提醒内容文本（可选，如\"喝水\"）",
    PropertyList({
        Property("delay_minutes", kPropertyTypeInteger, 5, 1, 1440),
        Property("text", kPropertyTypeString),
    }), [](const PropertyList& properties) -> ReturnValue {
        int delay_minutes = properties["delay_minutes"].value<int>();

        // Store string in a local variable to avoid dangling pointer
        std::string text_str;
        const char* text = nullptr;
        // Check if text property has a value
        if (properties.find("text") != properties.end()) {
            text_str = properties["text"].value<std::string>();
            text = text_str.c_str();
        }

        ESP_LOGI(TAG, "Setting reminder: %d minutes, text: %s",
                 delay_minutes, text ? text : "NULL");

        int32_t id = alarm_set_reminder(delay_minutes, text);
        if (id >= 0) {
            ESP_LOGI(TAG, "Reminder created with ID: %ld", (long)id);
            return true;
        } else {
            ESP_LOGE(TAG, "Failed to create reminder");
            return false;
        }
    });

    // Cancel reminder
    mcp_server.AddTool("self.reminder.cancel",
        "取消事件提醒。参数：id-提醒ID（可选，不提供则取消所有提醒）",
    PropertyList({
        Property("id", kPropertyTypeInteger),
    }), [](const PropertyList& properties) -> ReturnValue {
        if (properties.find("id") != properties.end()) {
            int id = properties["id"].value<int>();
            ESP_LOGI(TAG, "Cancelling reminder with ID: %d", id);
            return alarm_cancel_reminder(id);
        } else {
            ESP_LOGI(TAG, "Cancelling all reminders");
            alarm_cancel_all_reminders();
            return true;
        }
    });

    // List reminders
    mcp_server.AddTool("self.reminder.list",
        "查询当前所有事件提醒列表",
    PropertyList(), [](const PropertyList& properties) -> ReturnValue {
        reminder_item_t list[MAX_REMINDERS];
        int count = alarm_reminder_get_list(list, MAX_REMINDERS);

        cJSON* result = cJSON_CreateArray();
        for (int i = 0; i < count; i++) {
            cJSON* item = cJSON_CreateObject();
            cJSON_AddNumberToObject(item, "id", list[i].id);
            cJSON_AddStringToObject(item, "text", list[i].text);
            cJSON_AddNumberToObject(item, "remaining_seconds", list[i].remaining_seconds);
            cJSON_AddNumberToObject(item, "remaining_minutes", list[i].remaining_seconds / 60);
            cJSON_AddItemToArray(result, item);
        }

        ESP_LOGI(TAG, "Listing %d reminders", count);
        return result;
    });
}
