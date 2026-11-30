# EchoEar 功能说明

本文档介绍 EchoEar 的各项功能及其使用方法。

## 目录

- [语音唤醒功能](#1-语音唤醒功能)
- [记事提醒功能](#2-记事提醒功能)
- [SD卡资源读取功能](#3-sd卡资源读取功能)
- [在线资源下发功能](#4-在线资源下发功能)
- [SD卡管理页面](#5-sd卡管理页面开发中)

---

## 1. 语音唤醒功能

支持以下 3 种唤醒方式：

1. **移动底座脖子位置磁吸开关** - 物理唤醒
2. **语音唤醒** - 说 "你好喵伴"
3. **单击待机界面屏幕** - 触摸唤醒

### 头部触摸 1.2 秒 - 已禁用

> **状态**: 此功能已禁用，代码已完全注释。

<details>
<summary>📋 点击查看已注释的代码（如需恢复功能）</summary>

**原始摸头唤醒功能**:
```cpp
case BUTTON_LONG_PRESS_START: {
    ESP_LOGI(TAG, "Long press started");
    Display* display = Board::GetInstance().GetDisplay();
    if (display == nullptr) {
        return;
    }
    std::string wake_word = "我在摸你猫头";
    Application::GetInstance().WakeWordInvoke(wake_word);
    break;
}
```

**提醒触发功能**:
```cpp
case BUTTON_LONG_PRESS_START: {
    ESP_LOGI(TAG, "Long press started - triggering reminder check");

    // 触发提醒检查逻辑
    // 1. 检查是否有到期的提醒并触发
    // 2. 如果有活跃提醒，显示日程列表页面
    Application::GetInstance().Schedule([]() {
        // 先检查并触发到期的提醒
        alarm_reminder_check_and_trigger();

        // 获取活跃提醒数量
        int active_count = alarm_reminder_get_active_count();
        ESP_LOGI(TAG, "Active reminders: %d", active_count);

        if (active_count > 0) {
            // 有提醒时，切换到日程列表页面显示所有提醒
            alarm_start_pomodoro(0);
        }
        // 如果没有提醒，不做任何操作（保持在当前页面）
    });
    break;
}
```

**恢复方法**: 修改 `touch_sensor.cc` 文件，取消 `BUTTON_LONG_PRESS_START` case 的注释。

</details>

---

## 2. 记事提醒功能

设置定时提醒，支持文本内容。

### 规格参数

| 参数 | 值 |
|------|-----|
| **最大提醒数量** | 5个同时存在 |
| **最小提醒间隔** | 60秒（防止冲突） |
| **最大延迟时间** | 24小时（1440分钟） |
| **提醒文本长度** | 最大64字符 |
| **自动关闭时间** | 30秒（自动返回首页并触发AI提醒） |

### 提醒触发 Wake Word

当提醒时间到期时，系统会自动唤醒 AI 并发送以下指令：

```
请检查记事本 提醒我现在的事件 最大音量提醒我 不要说多余的话
```

> **代码位置**: `customer_ui/alarm_reminder_end.cc` 第164行

### 操作方式

- **语音控制**: "X分钟后提醒我..."（例如："5分钟后提醒我喝水"）
- **主页底部**: 显示即将到来的提醒（最多2个，带滚动效果）

### MCP 接口

| 工具名称 | 参数 | 说明 |
|---------|------|------|
| `self.reminder.set` | `delay_minutes`, `text` | 设置提醒 |
| `self.reminder.cancel` | `id` (可选) | 取消提醒（不提供id则取消全部） |
| `self.reminder.list` | 无 | 查询当前所有提醒 |

### 示例调用

```json
{
    "tool": "self.reminder.set",
    "arguments": {
        "delay_minutes": 5,
        "text": "喝水"
    }
}
```

### 已知问题 (待修复)

| 问题 | 状态 |
|------|------|
| 多个提醒同时到期可能导致进程阻塞 | ✅ 已修复 - 方案: 最小间隔60秒 + 30秒自动关闭 |
| 提醒触发时与对话功能的优先级冲突 | ⏳ 待修复 |
| SD卡音乐播放偶发失败 | ⏳ 待修复 |
| 提醒页面需要关闭麦克风或屏蔽聊天功能 | ⏳ 待修复 |

### 相关文件

| 文件 | 说明 |
|------|------|
| `customer_ui/alarm_reminder.cc/.h` | 提醒核心逻辑 |
| `customer_ui/alarm_reminder_end.cc/.h` | 提醒触发页面 |
| `customer_ui/alarm_api.h` | 公共API接口 |
| `echoear_tools.cc` | MCP工具注册 |

---

## 3. SD卡资源读取功能

支持从SD卡读取和播放音频资源。

### SD卡配置

| 参数 | 值 |
|------|-----|
| **文件系统** | FAT32 |
| **挂载点** | `/sdcard` |
| **SPI模式** | SPI3_HOST（避免与LCD冲突） |
| **最大文件大小** | 1MB |

### GPIO 引脚定义

```cpp
#define SD_MISO    GPIO_NUM_17   // SPI MISO
#define SD_SCK     GPIO_NUM_16   // SPI 时钟
#define SD_MOSI    GPIO_NUM_38   // SPI MOSI
#define SD_CS      GPIO_NUM_8    // 片选信号
```

### 支持的音频格式

| 格式 | 状态 | 说明 |
|------|------|------|
| **OGG/Opus** | ✅ 支持 | 唯一支持的格式 |
| MP3 | ❌ 不支持 | 需要额外解码器 |
| WAV | ❌ 不支持 | 需要额外解码器 |

### SD卡目录结构

```
/sdcard/
├── music/              # 音乐文件
│   └── reminder.ogg    # 提醒音乐（当前使用）
├── sounds/             # 音效文件（可扩展）
└── recordings/         # 录音文件（可扩展）
```

### 播放方法

```cpp
// 在 Application 中播放
Application::GetInstance().PlayLocalFile("/sdcard/music/reminder.ogg");

// 在 LVGL 定时器回调中安全播放
Application::GetInstance().Schedule([]() {
    Application::GetInstance().PlayLocalFile("/sdcard/music/my_song.ogg");
});
```

### 制作 OGG/Opus 文件

```bash
# 使用 FFmpeg 转换
ffmpeg -i input.mp3 -c:a libopus -b:a 64k -ar 16000 output.ogg
```

### 相关文件

| 文件 | 说明 |
|------|------|
| `EchoEar.cc` (行 423-481) | SD卡初始化 |
| `config.h` (行 17-22) | GPIO引脚配置 |
| `audio_service.cc` (行 656-696) | 本地文件播放 |

> 详细说明请参考 `docs/sd-card-music-guide.md`

---

## 4. 在线资源下发功能

从服务器下载资源到设备。

### 当前支持

- 固件 OTA 升级
- 表情资源下载

### 计划支持

- 音频资源订阅下载
- 配置文件同步

### MCP 接口

| 工具名称 | 参数 | 说明 |
|---------|------|------|
| `self.assets.set_download_url` | `url` | 设置资源下载地址 |

### 使用方式

1. 通过 MCP 工具设置下载地址
2. 设备自动检查并下载资源
3. 下载完成后自动应用

### 相关文件

| 文件 | 说明 |
|------|------|
| `assets.cc/.h` | 资源下载和验证 |
| `ota.cc/.h` | OTA升级逻辑 |
| `application.cc` (行 72-130) | 资源版本检查 |

---

## 5. SD卡管理页面

圆形屏幕适配的SD卡文件管理界面，用于浏览和管理SD卡上的文件。

### 功能列表

- [x] 浏览SD卡文件/文件夹列表
- [x] 点击进入子文件夹
- [x] 返回上级目录
- [x] 显示文件信息（名称、大小、类型）
- [x] 点击音乐文件播放（OGG格式）
- [x] 刷新文件列表
- [x] 显示当前路径和SD卡状态

### UI布局

```
┌─────────────────────────────┐
│      SD Card Manager        │  ← 标题
│       /sdcard/music          │  ← 当前路径
│  ┌────────┬──────────────┐  ← 操作按钮
│  │  <返回  │    <刷新>    │
│  └────────┴──────────────┘
│                             │
│     ┌───────────────────┐   │  ← 文件列表（可滚动）
│     │ 📁 music/          │   │
│     │ 🎵 song1.ogg       │   │
│     │ 🎵 song2.ogg       │   │
│     │ 📁 sounds/         │   │
│     └───────────────────┘   │
│                             │
│        加载中... / SD卡未插入  │  ← 状态提示
└─────────────────────────────┘
```

### 页面导航

| 手势 | 功能 |
|------|------|
| 右滑/上滑 | 从主页进入SD卡管理页面 |
| 点击文件夹 | 进入子目录 |
| 点击返回按钮 | 返回上级目录 |
| 点击刷新按钮 | 刷新当前目录 |

### API 接口

| 函数 | 说明 |
|------|------|
| `alarm_start_sd_manager()` | 显示SD卡管理页面 |
| `alarm_sd_manager_refresh()` | 刷新文件列表 |
| `alarm_sd_manager_navigate_to(dir_name)` | 进入指定子目录 |
| `alarm_sd_manager_navigate_back()` | 返回上级目录 |
| `alarm_sd_manager_is_mounted()` | 检查SD卡是否挂载 |

### 相关文件

| 文件 | 说明 |
|------|------|
| `customer_ui/alarm_sd_manager.h` | SD卡管理页面头文件 |
| `customer_ui/alarm_sd_manager.cc` | SD卡管理页面实现 |
| `customer_ui/alarm_manager.cc` | 页面注册和管理 |
| `EchoEar.cc` | SD卡初始化 |

### 变更历史

| 日期 | 变更 |
|------|------|
| 2026-03-16 | 创建SD卡管理页面， 替换原24小时时钟页面 (`alarm_sleep_24h.cc`) |

> **注意**: 原24小时时钟页面代码已保留在 `alarm_sleep_24h.cc` 中（被 `#if 0` 包裹），如需恢复可将 `#if 0` 改为 `#if 1` 并在 `alarm_manager.cc` 中恢复相关引用

---

<!-- 以下为旧功能说明，保留供参考 -->

<!--
## DOA 声音方向跟随模式

- **默认状态**: 上电默认使能该功能
- **功能**: 头部可跟随声音方向转动
- **语音控制**: 说 "doa_follow" 或 "DOA 声音方向跟随模式" 来启用
-->

<!--
## 鼓点检测模式

- **功能**: 头部可跟随音乐鼓点节拍摇动
- **切换方式**: 通过语音切换
- **语音控制**: 说 "beat_detection" 或 "鼓点检测模式，跟着音乐跳舞"
-->

<!--
## 番茄钟模式

- **启动方式**:
  - 待机表情首页**左滑**或**下滑**自动启动
  - 默认时间: 5 分钟
  - 可手动调节时间

- **操作说明**:
  - **单击**番茄钟中间位置：暂停/恢复运行
  - 时间结束后，自动跳转到结束界面
  - 结束界面可选择：
    - 继续 5 分钟
    - 滑动结束回到待机首页

- **语音控制**:
  - "帮我开始（1-60分钟）番茄闹钟" - 设置指定时长的番茄钟
  - "暂停番茄钟" - 暂停运行中的番茄钟
  - "启动番茄钟" - 恢复暂停的番茄钟
-->

<!--
## 24 小时时钟模式

- **启动方式**: 待机表情首页**右滑**或**上滑**进入
- **时间设置**:
  - 起始时间：自动设置为当前时间
  - 结束时间：可手动调节
- **显示模式切换**: **单击**时钟中间界面，可在以下两种模式间切换：
  - `xx:xx - xx:xx` (时间范围显示)
  - `xx hr` (时长显示)
- **语音控制**: "帮我开启一个几点几分的闹钟" (例如："帮我开启一个8点30分的闹钟")
-->

<!--
## 底座校准

- **手动校准**:
  - **长按**底座 BOOT 按键，触发磁吸按钮校准功能
  - UI 会依次提示：
    - "步骤1：将磁吸按钮反方向移动"
    - "步骤2：取下磁吸按钮"

- **语音校准**: 说 "校准底座"
-->
