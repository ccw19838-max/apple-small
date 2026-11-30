# 日程页面完全自定义指南

## 页面布局示意图

```
┌────────────────────────────────────┐
│          圆形屏幕 360x360           │
│                                    │
│     ┌──────────────────────┐       │
│     │                      │ × ────│─ 关闭按钮 (50x50)
│     │      日程 (N项)      │       │─ 标题 (居中，距顶40px)
│     │                      │       │
│     │  ┌────────────────┐  │       │
│     │  │ 提醒文本1       │  │       │
│     │  │ 5m30s          │  │       │─ 提醒项1 (250x45)
│     │  └────────────────┘  │       │
│     │                      │       │
│     │  ┌────────────────┐  │       │
│     │  │ 提醒文本2       │  │       │
│     │  │ 1h20m          │  │       │─ 提醒项2
│     │  └────────────────┘  │       │
│     │         ...          │       │
│     │    (可滚动区域)       │       │─ 列表容器 (260x240)
│     │                      │       │
│     └──────────────────────┘       │
│                                    │
└────────────────────────────────────┘
```

---

## 第一部分：关键参数修改

### 文件位置
```
main/boards/echoear/customer_ui/alarm_pomodoro.cc
```

### 第16-21行：页面参数定义

```cpp
// ========== 第16-21行：关键参数 ==========
#define USABLE_WIDTH       260    // 可用内容宽度（避免圆形屏幕角落）
#define MAX_DISPLAY_ITEMS  5      // 最多显示多少个提醒项
#define ITEM_HEIGHT        45     // 每个提醒项的高度
#define TOP_MARGIN         40     // 标题距离屏幕顶部的距离
#define SIDE_MARGIN        50     // 两侧边距（未使用，可忽略）
```

**修改示例：**
```cpp
// 如果想让标题更靠上：
#define TOP_MARGIN         30     // 从40改为30

// 如果想让提醒项更大：
#define ITEM_HEIGHT        55     // 从45改为55

// 如果想显示更多项（但每项会更小）：
#define MAX_DISPLAY_ITEMS  6      // 从5改为6
#define ITEM_HEIGHT        40     // 减小高度
```

---

## 第二部分：关闭按钮修改

### 第132-147行：关闭按钮

```cpp
// ========== 第132-147行：关闭按钮 ==========

// 第133行：创建按钮
s_schedule_ui.close_btn = lv_btn_create(s_schedule_ui.container);

// 第134行：按钮大小 (宽度, 高度)
lv_obj_set_size(s_schedule_ui.close_btn, 50, 50);
//                                            ↑   ↑
//                                         宽度  高度

// 第135行：按钮位置
lv_obj_align(s_schedule_ui.close_btn, LV_ALIGN_TOP_RIGHT, -15, 15);
//                                          ↑              ↑    ↑
//                                      对齐方式        X偏移  Y偏移

// 第136行：按钮背景颜色 (R, G, B)
lv_obj_set_style_bg_color(s_schedule_ui.close_btn, lv_color_make(0x60, 0x60, 0x60), 0);
//                                                                 ↑    ↑    ↑
//                                                                 R    G    B

// 第138行：圆角半径（设为宽高一半=圆形按钮）
lv_obj_set_style_radius(s_schedule_ui.close_btn, 25, 0);
//                                                 ↑
//                                              圆角半径

// 第143-147行：按钮内的 X 图标
lv_obj_t *close_label = lv_label_create(s_schedule_ui.close_btn);
lv_label_set_text(close_label, LV_SYMBOL_CLOSE);  // 图标内容
lv_obj_set_style_text_font(close_label, &lv_font_montserrat_20, 0);  // 字体大小
lv_obj_set_style_text_color(close_label, lv_color_white(), 0);  // 图标颜色
```

**修改示例：**

```cpp
// 示例1：把关闭按钮改到左上角，更大一些
lv_obj_set_size(s_schedule_ui.close_btn, 60, 60);  // 改大
lv_obj_align(s_schedule_ui.close_btn, LV_ALIGN_TOP_LEFT, 15, 15);  // 改到左上角
lv_obj_set_style_radius(s_schedule_ui.close_btn, 30, 0);  // 圆角半径改为30

// 示例2：把按钮改成红色
lv_obj_set_style_bg_color(s_schedule_ui.close_btn, lv_color_make(0xFF, 0x40, 0x40), 0);

// 示例3：使用不同的图标
lv_label_set_text(close_label, LV_SYMBOL_LEFT);  // 改成左箭头
// 可用图标：LV_SYMBOL_CLOSE, LV_SYMBOL_LEFT, LV_SYMBOL_RIGHT,
//          LV_SYMBOL_UP, LV_SYMBOL_DOWN, LV_SYMBOL_HOME, LV_SYMBOL_OK

// 示例4：使用文字代替图标
lv_label_set_text(close_label, "返回");
extern const lv_font_t font_puhui_20_4;
lv_obj_set_style_text_font(close_label, &font_puhui_20_4, 0);
```

---

## 第三部分：标题修改

### 第149-155行：标题标签

```cpp
// ========== 第149-155行：标题 ==========

// 第150行：创建标签
s_schedule_ui.title_label = lv_label_create(s_schedule_ui.container);

// 第151行：标题文字
lv_label_set_text(s_schedule_ui.title_label, "日程");

// 第152-153行：字体设置
extern const lv_font_t font_puhui_20_4;  // 中文字体
lv_obj_set_style_text_font(s_schedule_ui.title_label, &font_puhui_20_4, 0);

// 第154行：文字颜色
lv_obj_set_style_text_color(s_schedule_ui.title_label, lv_color_white(), 0);

// 第155行：位置（对齐方式，X偏移，Y偏移）
lv_obj_align(s_schedule_ui.title_label, LV_ALIGN_TOP_MID, 0, TOP_MARGIN);
//                                        ↑                ↑   ↑
//                                    顶部居中           X   Y(40)
```

**修改示例：**

```cpp
// 示例1：改变标题文字
lv_label_set_text(s_schedule_ui.title_label, "我的日程");

// 示例2：改变标题颜色（改成黄色）
lv_obj_set_style_text_color(s_schedule_ui.title_label, lv_color_make(0xFF, 0xE0, 0x00), 0);

// 示例3：改变标题位置（往下移20px）
lv_obj_align(s_schedule_ui.title_label, LV_ALIGN_TOP_MID, 0, 60);  // Y从40改为60

// 示例4：把标题放左边
lv_obj_align(s_schedule_ui.title_label, LV_ALIGN_TOP_LEFT, 50, 40);
```

---

## 第四部分：列表容器修改

### 第157-172行：列表容器（滚动区域）

```cpp
// ========== 第157-172行：列表容器 ==========

// 第158行：创建容器
s_schedule_ui.list_container = lv_obj_create(s_schedule_ui.container);

// 第159行：容器大小 (宽度, 高度)
lv_obj_set_size(s_schedule_ui.list_container, USABLE_WIDTH, SCREEN_HEIGHT - TOP_MARGIN - 80);
//                                             ↑              ↑
//                                          260px          360-40-80=240px

// 第160行：容器位置
lv_obj_align(s_schedule_ui.list_container, LV_ALIGN_TOP_MID, 0, TOP_MARGIN + 35);
//                                              ↑               ↑   ↑
//                                          顶部居中           X  Y(75)

// 第161-162行：透明背景，无边框
lv_obj_set_style_bg_opa(s_schedule_ui.list_container, LV_OPA_TRANSP, 0);
lv_obj_set_style_border_width(s_schedule_ui.list_container, 0, 0);

// 第163行：内边距
lv_obj_set_style_pad_all(s_schedule_ui.list_container, 5, 0);

// 第166行：启用滚动
lv_obj_add_flag(s_schedule_ui.list_container, LV_OBJ_FLAG_SCROLLABLE);

// 第167行：滚动条显示模式
lv_obj_set_scrollbar_mode(s_schedule_ui.list_container, LV_SCROLLBAR_MODE_AUTO);

// 第169-172行：滚动条样式
lv_obj_set_style_width(s_schedule_ui.list_container, 3, LV_PART_SCROLLBAR);  // 宽度3px
lv_obj_set_style_bg_opa(s_schedule_ui.list_container, LV_OPA_COVER, LV_PART_SCROLLBAR);
lv_obj_set_style_bg_color(s_schedule_ui.list_container, lv_color_make(0x60, 0x60, 0x60), LV_PART_SCROLLBAR);
```

**修改示例：**

```cpp
// 示例1：让列表区域更大
lv_obj_set_size(s_schedule_ui.list_container, 280, 260);  // 宽280，高260

// 示例2：给列表区域加背景色
lv_obj_set_style_bg_opa(s_schedule_ui.list_container, LV_OPA_COVER, 0);  // 不透明
lv_obj_set_style_bg_color(s_schedule_ui.list_container, lv_color_make(0x20, 0x20, 0x20), 0);  // 深灰背景

// 示例3：给列表区域加圆角边框
lv_obj_set_style_border_width(s_schedule_ui.list_container, 2, 0);  // 2px边框
lv_obj_set_style_border_color(s_schedule_ui.list_container, lv_color_make(0x80, 0x80, 0x80), 0);
lv_obj_set_style_radius(s_schedule_ui.list_container, 15, 0);  // 圆角15px

// 示例4：隐藏滚动条
lv_obj_set_scrollbar_mode(s_schedule_ui.list_container, LV_SCROLLBAR_MODE_OFF);
```

---

## 第五部分：提醒项修改

### 第174-201行：每个提醒项

```cpp
// ========== 第174-201行：提醒项（循环创建5个）==========
for (int i = 0; i < MAX_DISPLAY_ITEMS; i++) {

    // 第177行：创建提醒项容器
    s_schedule_ui.item_containers[i] = lv_obj_create(s_schedule_ui.list_container);

    // 第178行：提醒项大小
    lv_obj_set_size(s_schedule_ui.item_containers[i], USABLE_WIDTH - 10, ITEM_HEIGHT);
    //                                              ↑                    ↑
    //                                           宽度250              高度45

    // 第179-181行：透明背景，无边框，内边距3px
    lv_obj_set_style_bg_opa(s_schedule_ui.item_containers[i], LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_schedule_ui.item_containers[i], 0, 0);
    lv_obj_set_style_pad_all(s_schedule_ui.item_containers[i], 3, 0);

    // ========== 提醒文本标签 ==========
    // 第186行：创建文本标签
    s_schedule_ui.item_labels[i] = lv_label_create(s_schedule_ui.item_containers[i]);

    // 第187行：初始文字（空）
    lv_label_set_text(s_schedule_ui.item_labels[i], "");

    // 第188行：中文字体
    lv_obj_set_style_text_font(s_schedule_ui.item_labels[i], &font_puhui_20_4, 0);

    // 第189行：文字颜色（白色）
    lv_obj_set_style_text_color(s_schedule_ui.item_labels[i], lv_color_white(), 0);

    // 第190行：标签宽度
    lv_obj_set_width(s_schedule_ui.item_labels[i], USABLE_WIDTH - 20);  // 240px

    // 第191行：长文本处理方式
    lv_label_set_long_mode(s_schedule_ui.item_labels[i], LV_LABEL_LONG_DOT);  // 显示省略号

    // ========== 时间标签 ==========
    // 第194行：创建时间标签
    s_schedule_ui.time_labels[i] = lv_label_create(s_schedule_ui.item_containers[i]);

    // 第196行：英文字体
    lv_obj_set_style_text_font(s_schedule_ui.time_labels[i], &lv_font_montserrat_14, 0);

    // 第197行：时间颜色（浅蓝色）
    lv_obj_set_style_text_color(s_schedule_ui.time_labels[i], lv_color_make(0x80, 0xC0, 0xFF), 0);
}
```

**修改示例：**

```cpp
// 示例1：给每个提醒项加背景色和圆角
lv_obj_set_style_bg_opa(s_schedule_ui.item_containers[i], LV_OPA_COVER, 0);
lv_obj_set_style_bg_color(s_schedule_ui.item_containers[i], lv_color_make(0x30, 0x30, 0x30), 0);
lv_obj_set_style_radius(s_schedule_ui.item_containers[i], 10, 0);  // 圆角10px

// 示例2：改变提醒项大小
lv_obj_set_size(s_schedule_ui.item_containers[i], 240, 60);  // 宽240，高60

// 示例3：改变提醒文本字体大小
extern const lv_font_t font_puhui_30_4;  // 更大的中文字体（如果有的话）
lv_obj_set_style_text_font(s_schedule_ui.item_labels[i], &font_puhui_30_4, 0);

// 示例4：改变时间颜色（改成绿色）
lv_obj_set_style_text_color(s_schedule_ui.time_labels[i], lv_color_make(0x00, 0xFF, 0x80), 0);

// 示例5：让长文本自动换行而不是显示省略号
lv_label_set_long_mode(s_schedule_ui.item_labels[i], LV_LABEL_LONG_WRAP);
```

---

## 第六部分：完整代码对照表

| 功能 | 行号 | 控件变量 | 关键属性 |
|------|------|----------|----------|
| 页面参数定义 | 16-21 | - | USABLE_WIDTH, TOP_MARGIN 等 |
| 主容器 | 123-130 | `s_schedule_ui.container` | 大小360x360，黑色背景 |
| 关闭按钮 | 132-147 | `s_schedule_ui.close_btn` | 大小50x50，位置右上角 |
| 关闭按钮图标 | 143-147 | `close_label` | X图标，白色 |
| 标题 | 149-155 | `s_schedule_ui.title_label` | 居中，距顶40px |
| 列表容器 | 157-172 | `s_schedule_ui.list_container` | 宽260，可滚动 |
| 提醒项容器 | 177-183 | `s_schedule_ui.item_containers[i]` | 宽250，高45 |
| 提醒文本 | 186-191 | `s_schedule_ui.item_labels[i]` | 中文字体，白色 |
| 时间文本 | 194-197 | `s_schedule_ui.time_labels[i]` | 英文字体，蓝色 |
| 更新定时器 | 203-204 | `s_schedule_ui.update_timer` | 每秒更新 |

---

## 第七部分：对齐方式详解

```cpp
// 可用的对齐方式 (lv_obj_align 的第一个参数)

LV_ALIGN_CENTER           // 居中
LV_ALIGN_TOP_MID          // 顶部居中
LV_ALIGN_BOTTOM_MID       // 底部居中
LV_ALIGN_LEFT_MID         // 左侧居中
LV_ALIGN_RIGHT_MID        // 右侧居中
LV_ALIGN_TOP_LEFT         // 左上角
LV_ALIGN_TOP_RIGHT        // 右上角
LV_ALIGN_BOTTOM_LEFT      // 左下角
LV_ALIGN_BOTTOM_RIGHT     // 右下角
LV_ALIGN_OUT_TOP_MID      // 上方外侧居中
LV_ALIGN_OUT_BOTTOM_MID   // 下方外侧居中
LV_ALIGN_OUT_LEFT_MID     // 左侧外侧居中
LV_ALIGN_OUT_RIGHT_MID    // 右侧外侧居中
```

---

## 第八部分：颜色参考

```cpp
// 常用颜色 RGB 值

// 基础颜色
lv_color_black()              // 黑色 #000000
lv_color_white()              // 白色 #FFFFFF
lv_color_red()                // 红色 #FF0000
lv_color_green()              // 绿色 #00FF00
lv_color_blue()               // 蓝色 #0000FF

// 自定义颜色 (R, G, B) - 每个值 0x00 到 0xFF
lv_color_make(0x4C, 0xAF, 0x50)   // 绿色 #4CAF50 (Material Design)
lv_color_make(0x219, 0x6F, 0x3)    // 深绿 #2196F3
lv_color_make(0xFF, 0x57, 0x22)    // 深橙 #FF5722
lv_color_make(0x9C, 0x27, 0xB0)    // 紫色 #9C27B0
lv_color_make(0xFF, 0xEB, 0x3B)    // 黄色 #FFEB3B
lv_color_make(0x00, 0xBC, 0xD4)    // 青色 #00BCD4
lv_color_make(0x60, 0x7D, 0x8B)    // 蓝灰 #607D8B

// 当前页面使用的颜色
lv_color_make(0x60, 0x60, 0x60)    // 关闭按钮背景 - 深灰
lv_color_make(0x80, 0xC0, 0xFF)    // 时间标签 - 浅蓝
```

---

## 第九部分：字体参考

```cpp
// 可用字体

// 中文字体（支持中文和英文）
extern const lv_font_t font_puhui_20_4;  // 20px，推荐用于中文

// 英文字体（仅支持英文和数字）
extern const lv_font_t lv_font_montserrat_14;  // 14px
extern const lv_font_t lv_font_montserrat_16;  // 16px
extern const lv_font_t lv_font_montserrat_20;  // 20px
extern const lv_font_t lv_font_montserrat_24;  // 24px
extern const lv_font_t lv_font_montserrat_32;  // 32px
extern const lv_font_t lv_font_montserrat_40;  // 40px
extern const lv_font_t lv_font_montserrat_48;  // 48px

// 使用方法
lv_obj_set_style_text_font(label, &font_puhui_20_4, 0);     // 中文
lv_obj_set_style_text_font(label, &lv_font_montserrat_32, 0); // 英文大号
```

---

## 第十部分：常用修改场景

### 场景1：把整个页面改成深蓝色主题

```cpp
// 第126-127行：主容器背景
lv_obj_set_style_bg_color(s_schedule_ui.container, lv_color_make(0x0A, 0x1A, 0x2A), 0);

// 第136行：关闭按钮背景
lv_obj_set_style_bg_color(s_schedule_ui.close_btn, lv_color_make(0x1E, 0x3A, 0x5A), 0);

// 第154行：标题颜色
lv_obj_set_style_text_color(s_schedule_ui.title_label, lv_color_make(0x80, 0xC0, 0xFF), 0);

// 第197行：时间颜色
lv_obj_set_style_text_color(s_schedule_ui.time_labels[i], lv_color_make(0x00, 0xFF, 0x80), 0);
```

### 场景2：让提醒项像卡片一样显示

```cpp
// 在循环内（第175-201行），修改 item_containers 的样式：

lv_obj_set_style_bg_opa(s_schedule_ui.item_containers[i], LV_OPA_COVER, 0);
lv_obj_set_style_bg_color(s_schedule_ui.item_containers[i], lv_color_make(0x2A, 0x2A, 0x2A), 0);
lv_obj_set_style_radius(s_schedule_ui.item_containers[i], 12, 0);
lv_obj_set_style_border_width(s_schedule_ui.item_containers[i], 1, 0);
lv_obj_set_style_border_color(s_schedule_ui.item_containers[i], lv_color_make(0x50, 0x50, 0x50), 0);
lv_obj_set_style_pad_all(s_schedule_ui.item_containers[i], 8, 0);

// 同时增大高度和间距
lv_obj_set_size(s_schedule_ui.item_containers[i], USABLE_WIDTH - 10, 55);
```

### 场景3：添加一个新的按钮

```cpp
// 在第148行（标题之后）添加：

// 创建新按钮
lv_obj_t *add_btn = lv_btn_create(s_schedule_ui.container);
lv_obj_set_size(add_btn, 40, 40);
lv_obj_align(add_btn, LV_ALIGN_TOP_LEFT, 15, 15);  // 左上角
lv_obj_set_style_bg_color(add_btn, lv_color_make(0x4C, 0xAF, 0x50), 0);  // 绿色
lv_obj_set_style_bg_opa(add_btn, LV_OPA_COVER, 0);
lv_obj_set_style_radius(add_btn, 20, 0);  // 圆形
lv_obj_set_style_border_width(add_btn, 0, 0);
lv_obj_set_style_shadow_opa(add_btn, LV_OPA_TRANSP, 0);

// 按钮上的 + 号
lv_obj_t *add_label = lv_label_create(add_btn);
lv_label_set_text(add_label, "+");
lv_obj_set_style_text_font(add_label, &lv_font_montserrat_24, 0);
lv_obj_set_style_text_color(add_label, lv_color_white(), 0);
lv_obj_center(add_label);

// 添加点击事件
lv_obj_add_event_cb(add_btn, add_btn_click_handler, LV_EVENT_CLICKED, NULL);

// 在文件顶部添加事件处理函数
static void add_btn_click_handler(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        ESP_LOGI(TAG, "Add button clicked");
        // 在这里添加功能...
    }
}
```

---

## 第十一部分：调试方法

### 查看日志

在代码中添加日志：
```cpp
ESP_LOGI(TAG, "当前项数量: %d", count);
ESP_LOGI(TAG, "提醒文本: %s", text);
ESP_LOGI(TAG, "剩余秒数: %d", remaining_seconds);
```

### 绘制边框辅助调试

给每个控件添加明显的边框，方便看到位置：
```cpp
lv_obj_set_style_border_width(obj, 2, 0);
lv_obj_set_style_border_color(obj, lv_color_make(0xFF, 0x00, 0x00), 0);  // 红色边框
```

### 修改背景色辅助调试

```cpp
lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);  // 确保不透明
lv_obj_set_style_bg_color(obj, lv_color_make(0xFF, 0x00, 0x00), 0);  // 红色背景
```

---

## 快速参考卡片

```
┌─────────────────────────────────────────────────────────────┐
│                     修改速查表                               │
├─────────────────────────────────────────────────────────────┤
│ 改关闭按钮大小:  第134行 lv_obj_set_size(..., 宽, 高)       │
│ 改关闭按钮位置:  第135行 lv_obj_align(..., X偏移, Y偏移)    │
│ 改关闭按钮颜色:  第136行 lv_color_make(R, G, B)             │
│                                                             │
│ 改标题文字:      第151行 lv_label_set_text(..., "文字")     │
│ 改标题位置:      第155行 lv_obj_align(..., X偏移, Y偏移)    │
│ 改标题颜色:      第154行 lv_obj_set_style_text_color(...)   │
│                                                             │
│ 改列表大小:      第159行 lv_obj_set_size(..., 宽, 高)       │
│ 改列表位置:      第160行 lv_obj_align(..., X偏移, Y偏移)    │
│                                                             │
│ 改提醒项大小:    第178行 lv_obj_set_size(..., 宽, 高)       │
│ 改提醒项背景:    第179行 lv_obj_set_style_bg_opa/color      │
│                                                             │
│ 改提醒文本颜色:  第189行 lv_obj_set_style_text_color        │
│ 改时间文本颜色:  第197行 lv_obj_set_style_text_color        │
└─────────────────────────────────────────────────────────────┘
```

---

如有任何问题，可以参考同目录下其他页面的实现：
- `alarm_time_up.cc` - 时间到页面
- `alarm_sleep_24h.cc` - 睡眠时钟页面
- `alarm_reminder_end.cc` - 提醒结束页面
