# EchoEar UI 开发指南

本文档介绍 EchoEar 的 UI 系统架构和自定义开发方法。

## 目录

- [UI风格选择](#ui风格选择)
- [架构概述](#架构概述)
- [自定义开发方式](#自定义开发方式)
- [UI Bridge API 参考](#ui-bridge-api-参考)
- [常用 LVGL 控件示例](#常用-lvgl-控件示例)
- [完整示例](#完整示例天气页面)
- [调试技巧](#调试技巧)

---

## UI风格选择

EchoEar 支持多种不同的 UI 显示风格，通过 menuconfig 配置选择：

- `Xiaozhi Assistant` → `Select display style` → 选择显示风格

### 可选风格

#### 表情资源模式 (Expression assets mode) - 默认

- **配置选项**: `CONFIG_FLASH_EXPRESSION_ASSETS=y`
- **特点**: 从 `esp_emote_assets` 生成资源文件
- **功能**: 使用自定义资源文件，资源文件位置为 `boards/echoear/assets` 目录
- **适用**: 带底座固件的默认模式
- **类**: `emote::EmoteDisplay`

#### 表情动画风格 (Emote animation style) - 推荐

- **配置选项**: `USE_EMOTE_MESSAGE_STYLE`
- **特点**: 使用自定义的 `EmoteDisplay` 表情显示系统
- **功能**: 支持丰富的表情动画、眼睛动画、状态图标显示
- **适用**: 智能助手场景，提供更生动的人机交互体验
- **类**: `emote::EmoteDisplay`

**⚠️ 重要**: 如果你使用 EchoEar 当前这套表情资源链路，需要额外开启表达资源打包：
1. `Xiaozhi Assistant` → `Flash Assets` → 选择 `Flash Expression Assets (esp_emote_assets)`
2. 表情资源默认来自工程内的 `main/boards/echoear/assets/`
3. 确认 `CONFIG_MMAP_FILE_NAME_LENGTH=32`
4. 重新编译后会自动打包生成新的 `assets.bin`

`Flash Custom Assets` 是另一条“手动指定外部 assets.bin 文件”的链路，不是本文主页表情动画默认替换方式。

#### 默认消息风格 (Enable default message style)

- **配置选项**: `USE_DEFAULT_MESSAGE_STYLE` (默认)
- **特点**: 使用标准的消息显示界面
- **功能**: 传统的文本和图标显示界面
- **适用**: 标准的对话场景
- **类**: `SpiLcdDisplay`

#### 微信消息风格 (Enable WeChat Message Style)

- **配置选项**: `USE_WECHAT_MESSAGE_STYLE`
- **特点**: 仿微信聊天界面风格
- **功能**: 类似微信的消息气泡显示
- **适用**: 喜欢微信风格的用户
- **类**: `SpiLcdDisplay`

> **说明**: EchoEar 使用16MB Flash，需要使用专门的分区表配置来合理分配存储空间给应用程序、OTA更新、资源文件等。

---

## 架构概述

EchoEar 的 UI 系统基于 LVGL 图形库，采用分层架构：

```
┌─────────────────────────────────────────────────────┐
│                 Application Layer                    │
│            (MCP Tools, Voice Commands)               │
├─────────────────────────────────────────────────────┤
│                  UI Bridge Layer                     │
│        (页面管理、手势处理、页面切换)                    │
├─────────────────────────────────────────────────────┤
│                  Display Layer                       │
│     EmoteDisplay / SpiLcdDisplay / LcdDisplay        │
├─────────────────────────────────────────────────────┤
│                  LVGL Layer                          │
│              (控件、主题、动画)                         │
├─────────────────────────────────────────────────────┤
│                  Hardware Layer                      │
│           (QSPI LCD, Touch Sensor)                   │
└─────────────────────────────────────────────────────┘
```

### 类继承关系

```
Display (基类)
├── NoDisplay (空显示)
├── LvglDisplay (LVGL基础显示)
│   └── LcdDisplay (LCD显示基类)
│       ├── SpiLcdDisplay (SPI LCD显示)
│       ├── RgbLcdDisplay (RGB LCD显示)
│       └── MipiLcdDisplay (MIPI LCD显示)
└── emote::EmoteDisplay (表情动画显示)
```

### 关键类文件位置

| 类名 | 头文件 | 实现文件 |
|------|--------|----------|
| `Display` | `main/display/display.h` | `main/display/display.cc` |
| `LvglDisplay` | `main/display/lvgl_display/lvgl_display.h` | `main/display/lvgl_display/lvgl_display.cc` |
| `LcdDisplay` / `SpiLcdDisplay` | `main/display/lcd_display.h` | `main/display/lcd_display.cc` |
| `EmoteDisplay` | `main/display/emote_display.h` | `main/display/emote_display.cc` |

---

## 自定义开发方式

### 方式一：添加自定义页面 (推荐)

最简单的自定义方式是在现有 UI 框架中添加新页面。

#### 1. 创建页面文件

在 `customer_ui/` 目录下创建新文件：

**`alarm_my_page.h`**
```cpp
#pragma once
#include "lvgl.h"

// 页面容器指针
extern lv_obj_t *my_page_container;

// 初始化页面
void my_page_init(void);

// 显示页面
void my_page_show(void);

// 隐藏页面
void my_page_hide(void);
```

**`alarm_my_page.cc`**
```cpp
#include "alarm_my_page.h"
#include "alarm_manager.h"
#include "ui_bridge.h"
#include <esp_log.h>

static const char *TAG = "MyPage";
lv_obj_t *my_page_container = nullptr;

// 标签控件
static lv_obj_t *title_label = nullptr;
static lv_obj_t *value_label = nullptr;

// 点击事件回调
static void on_click(lv_event_t *e) {
    ESP_LOGI(TAG, "Page clicked!");
    // 添加你的逻辑
}

void my_page_init(void) {
    // 创建页面容器
    my_page_container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(my_page_container, 360, 360);
    lv_obj_center(my_page_container);
    lv_obj_set_style_bg_color(my_page_container, lv_color_black(), 0);
    lv_obj_set_style_border_width(my_page_container, 0, 0);
    lv_obj_add_flag(my_page_container, LV_OBJ_FLAG_HIDDEN);

    // 创建标题标签
    title_label = lv_label_create(my_page_container);
    lv_label_set_text(title_label, "我的页面");
    lv_obj_set_style_text_color(title_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(title_label, &font_puhui_20, 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 30);

    // 创建数值标签
    value_label = lv_label_create(my_page_container);
    lv_label_set_text(value_label, "Hello EchoEar!");
    lv_obj_set_style_text_color(value_label, lv_color_make(0x00, 0xFF, 0x00), 0);
    lv_obj_center(value_label);

    // 添加点击事件
    lv_obj_add_event_cb(my_page_container, on_click, LV_EVENT_CLICKED, NULL);

    // 注册到 ui_bridge (支持手势切换)
    ui_bridge_register_page_with_cycle("MY_PAGE", &my_page_container, true);

    ESP_LOGI(TAG, "My page initialized");
}

void my_page_show(void) {
    if (my_page_container) {
        lv_obj_clear_flag(my_page_container, LV_OBJ_FLAG_HIDDEN);
    }
}

void my_page_hide(void) {
    if (my_page_container) {
        lv_obj_add_flag(my_page_container, LV_OBJ_FLAG_HIDDEN);
    }
}
```

#### 2. 注册页面

在 `alarm_manager.h` 中添加声明，并在初始化函数中调用：

```cpp
// 在 alarm_manager.cc 的 main_ui_init() 中添加
#include "alarm_my_page.h"

void main_ui_init(void) {
    // ... 现有初始化代码 ...

    // 初始化自定义页面
    my_page_init();
}
```

#### 3. 页面切换

```cpp
// 切换到自定义页面
ui_bridge_switch_page("MY_PAGE");

// 或使用封装函数
main_ui_switch_page(MY_PAGE);  // 需要在 alarm_manager.h 中添加枚举
```

---

### 方式二：创建新的 Display 类

如果需要完全自定义 UI 风格，可以创建新的 Display 类。

#### 1. 创建类文件

**`my_display.h`**
```cpp
#pragma once
#include "display.h"
#include "lvgl.h"

class MyDisplay : public Display {
public:
    MyDisplay(lv_disp_draw_buf_t *draw_buf,
              esp_lcd_panel_io_handle_t panel_io,
              esp_lcd_panel_handle_t panel,
              int width, int height);

    ~MyDisplay();

    // 实现 Display 基类接口
    void SetEmotion(const char *emotion) override;
    void SetChatMessage(const char *role, const char *content) override;
    void SetStatus(const char *status) override;
    void ShowNotification(const char *notification, int duration_ms) override;

private:
    lv_obj_t *root_container_;
    lv_obj_t *emotion_label_;
    lv_obj_t *chat_label_;

    void SetupUI();
};
```

#### 2. 在 Kconfig.projbuild 中添加选项

```
config USE_MY_MESSAGE_STYLE
    bool "My Custom Message Style"
    depends on BOARD_TYPE_ECHOEAR
    help
        使用自定义的消息显示界面风格
```

#### 3. 在 EchoEar.cc 中选择 Display

```cpp
#if CONFIG_USE_MY_MESSAGE_STYLE
    display_ = new MyDisplay(panel_io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT);
#elif CONFIG_USE_EMOTE_MESSAGE_STYLE
    display_ = new emote::EmoteDisplay(panel, panel_io, DISPLAY_WIDTH, DISPLAY_HEIGHT);
#else
    display_ = new SpiLcdDisplay(panel_io, panel, ...);
#endif
```

---

### 方式三：自定义表情资源

使用 `EmoteDisplay` 风格时，可以通过修改资源文件来自定义外观。

#### 1. 资源目录结构

```
assets/
├── 360_360/
│   ├── config.json      # 基础配置
│   ├── emote.json       # 表情映射
│   └── layout.json      # UI 布局
├── emoji_large/         # 表情动画资源
│   ├── Happy.eaf        # EAF 格式动画
│   └── ...
└── font/
    └── font_puhui_common_20_4.bin
```

#### 2. 修改表情配置 (emote.json)

```json
[
    {"emote": "happy",     "src": "Happy.eaf",    "loop": true,  "fps": 20},
    {"emote": "sad",       "src": "Sad.eaf",      "loop": true,  "fps": 20},
    {"emote": "neutral",   "src": "neutral.eaf",  "loop": false, "fps": 20},
    {"emote": "custom",    "src": "custom.eaf",   "loop": true,  "fps": 15}
]
```

#### 3. 修改布局配置 (layout.json)

```json
[
    {
        "type": "anim",
        "name": "eye_anim",
        "align": "GFX_ALIGN_LEFT_MID",
        "x": 10,
        "y": 10
    },
    {
        "type": "label",
        "name": "toast_label",
        "align": "GFX_ALIGN_TOP_MID",
        "x": 0,
        "y": 40,
        "width": 200,
        "height": 40
    }
]
```

在 EchoEar 当前实现中：
- 首页主动画 `eye_anim` 加载的是 `.eaf`
- 首页左上状态图标 `status_icon` 加载的是 `.bin`

所以你要替换“主页眼部主动画”时，改的是 `emoji_large/*.eaf` 和 `emote.json`；
只有替换麦克风、电量、Wi-Fi 这类状态图标时，才需要处理 `.bin`。

#### 4. 制作 EAF 动画文件

EAF (Embedded Animation Format) 是嵌入式动画格式：

1. 准备 GIF 或 PNG 序列帧图片
2. 如果你要替换 EchoEar 首页眼部动画，优先使用工程内新增的脚本：
   ```bash
   python scripts/convert_echoear_gif_to_eaf.py --input your.gif --output Happy.eaf --width 125 --height 160
   ```
3. 如果你用的是其它资源生成链路，也可以继续使用 `esp_emote_assets` 提供的工具

---

## UI Bridge API 参考

### 页面管理

```cpp
// 初始化 UI Bridge
void ui_bridge_init(Display *display);

// 注册页面 (参与手势切换循环)
bool ui_bridge_register_page_with_cycle(const char *page_id,
                                         lv_obj_t **container,
                                         bool in_cycle);

// 注册页面 (不参与手势切换)
bool ui_bridge_register_page(const char *page_id, lv_obj_t **container);

// 切换页面
void ui_bridge_switch_page(const char *page_id);

// 获取当前页面
const char *ui_bridge_get_current_page(void);
```

### 手势处理

```cpp
// 手势类型
typedef enum {
    UI_BRIDGE_GESTURE_NONE = 0,
    UI_BRIDGE_GESTURE_SWIPE_LEFT,
    UI_BRIDGE_GESTURE_SWIPE_RIGHT,
    UI_BRIDGE_GESTURE_SWIPE_UP,
    UI_BRIDGE_GESTURE_SWIPE_DOWN,
    UI_BRIDGE_GESTURE_SHORT_PRESS,
    UI_BRIDGE_GESTURE_LONG_PRESS,
} ui_bridge_gesture_type_t;

// 设置页面切换回调
void ui_bridge_set_page_switch_callback(ui_bridge_page_switch_cb_t cb,
                                         void *user_data);
```

### 手势检测常量

```c
#define UI_BRIDGE_GESTURE_LONG_PRESS_TIME_MS  500   // 长按时长
#define UI_BRIDGE_GESTURE_SWIPE_THRESHOLD     80    // 滑动阈值
#define UI_BRIDGE_EDGE_THRESHOLD              30    // 边缘检测阈值
#define UI_BRIDGE_CENTER_RANGE                50    // 中心区域范围
```

---

## 常用 LVGL 控件示例

### 标签

```cpp
lv_obj_t *label = lv_label_create(parent);
lv_label_set_text(label, "文本内容");
lv_obj_set_style_text_color(label, lv_color_white(), 0);
lv_obj_set_style_text_font(label, &font_puhui_20, 0);
lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);
```

### 按钮

```cpp
lv_obj_t *btn = lv_btn_create(parent);
lv_obj_set_size(btn, 120, 50);
lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -30);
lv_obj_add_event_cb(btn, on_button_click, LV_EVENT_CLICKED, NULL);

lv_obj_t *btn_label = lv_label_create(btn);
lv_label_set_text(btn_label, "按钮");
lv_obj_center(btn_label);
```

### 图片

```cpp
// 声明图片 (在 .c 文件中用 LVGL 工具生成)
LV_IMG_DECLARE(my_image);

lv_obj_t *img = lv_img_create(parent);
lv_img_set_src(img, &my_image);
lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);
```

### 弧形进度条 (适合圆形屏幕)

```cpp
lv_obj_t *arc = lv_arc_create(parent);
lv_obj_set_size(arc, 300, 300);
lv_arc_set_range(arc, 0, 100);
lv_arc_set_value(arc, 75);
lv_arc_set_bg_angles(arc, 0, 360);
lv_obj_set_style_arc_color(arc, lv_color_make(0x00, 0xAA, 0xFF), LV_PART_INDICATOR);
lv_obj_set_style_arc_width(arc, 10, LV_PART_INDICATOR);
lv_obj_center(arc);
```

### 滚动列表

```cpp
lv_obj_t *list = lv_list_create(parent);
lv_obj_set_size(list, 300, 280);
lv_obj_center(list);

for (int i = 0; i < 10; i++) {
    lv_obj_t *btn = lv_list_add_btn(list, LV_SYMBOL_FILE, "项目");
    lv_obj_add_event_cb(btn, on_list_item_click, LV_EVENT_CLICKED, (void*)(intptr_t)i);
}
```

---

## 完整示例：天气页面

```cpp
// alarm_weather.h
#pragma once
#include "lvgl.h"

extern lv_obj_t *weather_page;

void weather_page_init(void);
void weather_page_update(const char *temp, const char *condition);

// alarm_weather.cc
#include "alarm_weather.h"
#include "alarm_manager.h"
#include "ui_bridge.h"
#include "images/sunny.c"  // 自定义天气图标

static const char *TAG = "WeatherPage";
lv_obj_t *weather_page = nullptr;

static lv_obj_t *temp_label;
static lv_obj_t *condition_label;
static lv_obj_t *icon_img;

void weather_page_init(void) {
    weather_page = lv_obj_create(lv_scr_act());
    lv_obj_set_size(weather_page, 360, 360);
    lv_obj_center(weather_page);
    lv_obj_set_style_bg_color(weather_page, lv_color_black(), 0);
    lv_obj_set_style_border_width(weather_page, 0, 0);
    lv_obj_add_flag(weather_page, LV_OBJ_FLAG_HIDDEN);

    // 天气图标
    LV_IMG_DECLARE(img_sunny);
    icon_img = lv_img_create(weather_page);
    lv_img_set_src(icon_img, &img_sunny);
    lv_obj_align(icon_img, LV_ALIGN_TOP_MID, 0, 40);

    // 温度标签
    temp_label = lv_label_create(weather_page);
    lv_label_set_text(temp_label, "25°C");
    lv_obj_set_style_text_color(temp_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(temp_label, &font_puhui_20, 0);
    lv_obj_align(temp_label, LV_ALIGN_CENTER, 0, 30);

    // 天气状况标签
    condition_label = lv_label_create(weather_page);
    lv_label_set_text(condition_label, "晴天");
    lv_obj_set_style_text_color(condition_label, lv_color_make(0xAA, 0xAA, 0xAA), 0);
    lv_obj_align(condition_label, LV_ALIGN_CENTER, 0, 70);

    // 注册页面
    ui_bridge_register_page_with_cycle("WEATHER", &weather_page, true);

    ESP_LOGI(TAG, "Weather page initialized");
}

void weather_page_update(const char *temp, const char *condition) {
    if (temp_label) lv_label_set_text(temp_label, temp);
    if (condition_label) lv_label_set_text(condition_label, condition);
}
```

---

## 调试技巧

### 查看页面状态

```cpp
ESP_LOGI(TAG, "Current page: %s", ui_bridge_get_current_page());
```

### 性能监控

```cpp
// 在 lv_conf.h 中启用
#define LV_USE_PERF_MONITOR 1
```

### 内存检查

```cpp
ESP_LOGI(TAG, "Free heap: %lu", esp_get_free_heap_size());
```

---

## 相关文件参考

| 文件 | 说明 |
|------|------|
| `ui_bridge.h/.cc` | UI 桥接层，页面管理 |
| `alarm_manager.h` | UI 管理器头文件 |
| `customer_ui/alarm_pomodoro.cc` | 番茄钟页面示例 |
| `customer_ui/alarm_sleep_24h.cc` | 24小时时钟示例 |
| `display/emote_display.cc` | 表情显示类 |
| `display/lcd_display.cc` | LCD 显示类 |
| `assets/360_360/*.json` | 资源配置文件 |
