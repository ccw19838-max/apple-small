# ESP32 SD 卡音乐播放功能说明

## 目录
1. [当前状态](#1-当前状态)
2. [SD 卡硬件配置](#2-sd-卡硬件配置)
3. [音频格式要求](#3-音频格式要求)
4. [SD 卡目录结构](#4-sd-卡目录结构)
5. [播放音乐的方法](#5-播放音乐的方法)
6. [可开发的新功能](#6-可开发的新功能)
7. [MCP 工具说明](#7-mcp-工具说明)
8. [故障排除](#8-故障排除)

---

## 1. 当前状态

### 已启用功能
- SD 卡初始化（SPI 模式）
- 提醒触发后自动播放 SD 卡音乐

### 关键文件
| 文件 | 作用 |
|------|------|
| `main/boards/echoear/EchoEar.cc` | SD 卡初始化 |
| `main/boards/echoear/config.h` | GPIO 引脚配置 |
| `main/audio/audio_service.cc` | 音频播放实现 |
| `main/boards/echoear/customer_ui/alarm_reminder_end.cc` | 提醒结束页面 |

---

## 2. SD 卡硬件配置

### GPIO 引脚定义
```cpp
// 在 config.h 中定义
#define SD_MISO    GPIO_NUM_17   // SPI MISO
#define SD_SCK     GPIO_NUM_16   // SPI 时钟
#define SD_MOSI    GPIO_NUM_38   // SPI MOSI
#define SD_CS      GPIO_NUM_8    // 片选信号
```

### SPI 配置
- **SPI 主机**: SPI3_HOST（避免与 LCD 的 SPI2_HOST 冲突）
- **模式**: SPI 模式（非 SDMMC 原生模式）
- **挂载点**: `/sdcard`
- **文件系统**: FAT32

### 初始化流程
```
EchoEar 构造函数
    ↓
InitializeSdCard()
    ↓
spi_bus_initialize()  → 初始化 SPI 总线
    ↓
esp_vfs_fat_sdspi_mount()  → 挂载 SD 卡到 /sdcard
    ↓
sd_card_mounted_ = true
```

---

## 3. 音频格式要求

### 支持的格式
| 格式 | 状态 | 说明 |
|------|------|------|
| **OGG/Opus** | ✅ 支持 | 唯一支持的格式 |
| MP3 | ❌ 不支持 | 需要额外解码器 |
| WAV | ❌ 不支持 | 需要额外解码器 |
| AAC | ❌ 不支持 | 需要额外解码器 |

### OGG/Opus 文件要求
- **最大文件大小**: 1MB (1024 * 1024 字节)
- **采样率**: 可配置（默认 16kHz，从 OpusHead 自动提取）
- **帧时长**: 60ms
- **容器格式**: OGG

### 如何制作 OGG/Opus 文件

#### 方法1: 使用 FFmpeg 转换
```bash
# 将任意音频转换为 OGG/Opus 格式
ffmpeg -i input.mp3 -c:a libopus -b:a 64k -ar 16000 output.ogg

# 参数说明:
# -c:a libopus   使用 Opus 编码器
# -b:a 64k       比特率 64kbps
# -ar 16000      采样率 16kHz
```

#### 方法2: 在线转换
- 使用在线转换工具将音频转为 OGG 格式
- 确保使用 Opus 编码器

#### 方法3: 使用 Audacity
1. 打开音频文件
2. 导出为 OGG 格式
3. 选择 Opus 编码

---

## 4. SD 卡目录结构

### 必需目录结构
```
sdcard/
├── music/
│   ├── reminder.ogg        # 提醒音乐（当前使用）
│   ├── alarm.ogg           # 闹钟音乐（可扩展）
│   └── notification.ogg    # 通知音乐（可扩展）
│
├── sounds/
│   ├── startup.ogg         # 开机音效（可扩展）
│   └── shutdown.ogg        # 关机音效（可扩展）
│
└── recordings/             # 录音文件（可扩展）
    └── ...
```

### SD 卡格式化要求
- **文件系统**: FAT32
- **簇大小**: 默认（通常 4KB）
- **容量**: 支持 SDHC (最大 32GB)

### Windows 格式化步骤
1. 插入 SD 卡到电脑
2. 右键点击 SD 卡 → 格式化
3. 文件系统选择 "FAT32"
4. 点击 "开始"

---

## 5. 播放音乐的方法

### 方法1: 通过代码调用

#### 在 Application 中播放
```cpp
#include "application.h"

// 播放 SD 卡文件
bool success = Application::GetInstance().PlayLocalFile("/sdcard/music/reminder.ogg");
```

#### 在 LVGL 定时器回调中播放（安全方式）
```cpp
// 使用 Application::Schedule 避免死锁
Application::GetInstance().Schedule([]() {
    Application::GetInstance().PlayLocalFile("/sdcard/music/my_song.ogg");
});
```

### 方法2: 通过 MCP 工具（需开发）

目前没有现成的 MCP 工具播放 SD 卡音乐，但可以开发：

```cpp
// 建议的新 MCP 工具: self.sd.play_music
// 参数: file_path (string)
// 示例调用:
// self.sd.play_music("/sdcard/music/song1.ogg")
```

### 方法3: 通过语音命令（需开发）

可以添加语音命令支持：
```
"播放音乐"  → 播放 /sdcard/music/default.ogg
"播放提醒音乐" → 播放 /sdcard/music/reminder.ogg
```

---

## 6. 可开发的新功能

### 6.1 SD 卡音乐播放 MCP 工具

**功能**: 通过 MCP 控制播放 SD 卡音乐

**建议工具**:
| 工具名称 | 参数 | 说明 |
|---------|------|------|
| `self.sd.play` | `file_path` | 播放指定文件 |
| `self.sd.stop` | 无 | 停止播放 |
| `self.sd.list` | `directory` | 列出目录文件 |
| `self.sd.status` | 无 | 获取 SD 卡状态 |

**实现示例** (添加到 echoear_tools.cc):
```cpp
// 播放 SD 卡音乐
REGISTER_MCP_TOOL(self.sd.play, "Play music from SD card",
    STRING_ARG(file_path, "File path on SD card, e.g. /sdcard/music/song.ogg"),
    JSON_OBJECT({
        {"success", response.success},
        {"message", response.message}
    })
)
{
    std::string path = args["file_path"];
    bool success = Application::GetInstance().PlayLocalFile(path.c_str());
    return {"success": success, "message": success ? "Playing" : "Failed"};
}
```

### 6.2 音乐播放器页面

**功能**: 显示音乐播放界面

**UI 元素**:
- 当前播放歌曲名称
- 播放/暂停按钮
- 上一首/下一首按钮
- 进度条
- 音量控制

### 6.3 闹钟音乐选择

**功能**: 允许用户选择不同闹钟/提醒音乐

**实现**:
1. 扫描 `/sdcard/music/` 目录
2. 显示可用音乐列表
3. 用户选择后保存设置
4. 提醒触发时播放选定的音乐

### 6.4 录音保存到 SD 卡

**功能**: 将录音保存到 SD 卡

**实现**:
```cpp
// 保存录音数据到 SD 卡
void SaveRecording(const std::vector<int16_t>& audio_data, const char* filename)
{
    FILE* f = fopen(filename, "wb");
    if (f) {
        fwrite(audio_data.data(), sizeof(int16_t), audio_data.size(), f);
        fclose(f);
    }
}
```

### 6.5 开机音效

**功能**: 从 SD 卡播放开机音效

**实现位置**: `EchoEar.cc` 构造函数末尾
```cpp
// 在 SD 卡初始化后播放开机音效
if (sd_card_mounted_) {
    Application::GetInstance().Schedule([]() {
        Application::GetInstance().PlayLocalFile("/sdcard/sounds/startup.ogg");
    });
}
```

### 6.6 语音命令控制

**功能**: 通过语音控制音乐播放

**实现位置**: `alarm_reminder.cc` 或新建 `music_controller.cc`

```cpp
// 处理语音命令
void HandleVoiceCommand(const std::string& command)
{
    if (command.find("播放音乐") != std::string::npos) {
        Application::GetInstance().PlayLocalFile("/sdcard/music/default.ogg");
    }
    else if (command.find("停止音乐") != std::string::npos) {
        // 停止播放
    }
}
```

---

## 7. MCP 工具说明

### 现有 MCP 工具

#### 通用工具
| 工具 | 说明 |
|------|------|
| `self.get_device_status` | 获取设备状态 |
| `self.audio_speaker.set_volume` | 设置音量 (0-100) |
| `self.screen.set_brightness` | 设置屏幕亮度 |
| `self.screen.set_theme` | 设置主题 |
| `self.camera.take_photo` | 拍照 |

#### EchoEar 专用工具
| 工具 | 说明 |
|------|------|
| `self.echo_base.set_action` | 控制机器人动作 |
| `self.echo_base.set_audio_mode` | 设置音频分析模式 |
| `self.sleep.start` | 开始睡眠计时 |
| `self.reminder.set` | 设置提醒 |
| `self.reminder.cancel` | 取消提醒 |
| `self.reminder.list` | 列出所有提醒 |

### 通过 MCP 设置提醒示例
```json
{
    "tool": "self.reminder.set",
    "arguments": {
        "delay_minutes": 5,
        "text": "喝水"
    }
}
```

---

## 8. 故障排除

### SD 卡无法挂载

**症状**: 日志显示 "Failed to mount filesystem"

**检查项**:
1. SD 卡是否格式化为 FAT32
2. SD 卡是否正确插入
3. GPIO 引脚是否正确连接
4. SD 卡是否损坏

**日志关键词**:
```
ESP_LOGI(TAG, "SD card mounted successfully at /sdcard");  // 成功
ESP_LOGE(TAG, "Failed to mount filesystem");               // 失败
```

### 音乐无法播放

**症状**: 日志显示 "Failed to play local file"

**检查项**:
1. 文件是否存在
2. 文件格式是否为 OGG/Opus
3. 文件大小是否超过 1MB
4. 文件路径是否正确

**代码检查位置**:
```cpp
// audio_service.cc 中的 PlayLocalFile 函数
bool AudioService::PlayLocalFile(const char* file_path)
{
    // 检查文件是否存在
    struct stat st;
    if (stat(file_path, &st) != 0) {
        ESP_LOGE(TAG, "File not found: %s", file_path);
        return false;
    }

    // 检查文件大小
    if (st.st_size > 1024 * 1024) {
        ESP_LOGE(TAG, "File too large: %ld bytes (max 1MB)", (long)st.st_size);
        return false;
    }

    // 读取并播放...
}
```

### 音频播放卡顿

**可能原因**:
1. 文件太大，内存不足
2. SD 卡读取速度慢
3. CPU 负载过高

**解决方案**:
1. 使用较小的音频文件
2. 使用更快的 SD 卡
3. 降低采样率

---

## 快速测试清单

### 测试 SD 卡挂载
```
1. 插入 FAT32 格式的 SD 卡
2. 烧录固件
3. 查看串口日志
4. 确认看到 "SD card mounted successfully"
```

### 测试提醒音乐播放
```
1. 在 SD 卡创建 /music/reminder.ogg
2. 设置一个提醒
3. 等待提醒触发
4. 确认音乐播放
```

### 测试手动播放（可选开发）
```
1. 添加 MCP 工具 self.sd.play
2. 通过 MCP 客户端调用
3. 确认音乐播放
```

---

## 附录: 相关代码位置

| 功能 | 文件 | 行号 |
|------|------|------|
| SD 卡初始化 | `EchoEar.cc` | 424-482 |
| SD 卡调用 | `EchoEar.cc` | 342 |
| GPIO 配置 | `config.h` | 17-22 |
| 播放本地文件 | `audio_service.cc` | 656-696 |
| 播放音频数据 | `audio_service.cc` | 598-655 |
| 提醒触发播放 | `alarm_reminder_end.cc` | 168-175 |
| SD 卡音乐路径 | `alarm_reminder_end.cc` | 23 |

---

如有问题，请查看串口日志中的以下标签：
- `EchoEar` - SD 卡初始化
- `audio_service` - 音频播放
- `reminder_end` - 提醒结束处理
