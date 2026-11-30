# EchoEar 喵伴 - 项目概述

## 简介

<div align="center">
    <a href="https://oshwhub.com/esp-college/echoear"><b> 立创开源平台 </b></a>
</div>

EchoEar 喵伴是一款智能 AI 开发套件，搭载 ESP32-S3-WROOM-1 模组，1.85 寸 QSPI 圆形触摸屏，双麦阵列，支持离线语音唤醒与声源定位算法。硬件详情等可查看[立创开源项目](https://oshwhub.com/esp-college/echoear)。

## 硬件规格

| 组件 | 规格 |
|------|------|
| **主控** | ESP32-S3-WROOM-1 |
| **屏幕** | 1.85 寸 QSPI 圆形触摸屏 (360x360) |
| **音频** | 双麦阵列，支持声源定位 |
| **存储** | 16MB Flash |
| **扩展** | SD卡槽、底座接口 |

## 文档目录

| 文档 | 说明 |
|------|------|
| [00-overview.md](00-overview.md) | 项目概述（本文档） |
| [01-ui-development.md](01-ui-development.md) | UI 开发指南 |
| [02-features.md](02-features.md) | 功能说明 |
| [03-development-plan.md](03-development-plan.md) | 开发计划 |
| [04-ota.md](04-ota.md) | OTA 固件升级说明 |

---

## 配置与编译

### 首次编译准备

**⚠️ 重要**: 首次编译前，需要在项目根目录运行以下命令生成默认配置文件：

```bash
python scripts/release.py echoear
```

### 版本选择

EchoEar 有两个硬件版本：
- **V1_0** (开源版本，默认)
- **V1_2**

如果使用的是 V1_2 版本，需要手动修改 `main/boards/echoear/config.h` 文件中的 `select_board` 配置。

### 配置编译目标为 ESP32S3

```bash
idf.py set-target esp32s3
```

### 打开 menuconfig 并配置

```bash
idf.py menuconfig
```

#### 基本配置

- `Xiaozhi Assistant` → `Board Type` → 选择 `EchoEar`

按 `S` 保存，按 `Q` 退出。

### 编译

```bash
idf.py build
```

### 烧录

将 EchoEar 连接至电脑，**注意打开电源**，并运行：

```bash
idf.py flash
```

---

## 项目结构

```
main/boards/echoear/
├── config.h                 # 硬件配置（GPIO引脚、屏幕参数等）
├── EchoEar.cc/.h            # 主板初始化代码
├── ui_bridge.cc/.h          # UI桥接层（页面管理、手势处理）
├── customer_ui/             # 自定义UI页面
│   ├── alarm_manager.h      # UI管理器
│   ├── alarm_api.h          # 公共API接口
│   ├── alarm_reminder.*     # 提醒功能
│   ├── alarm_pomodoro.*     # 番茄钟/日程页面
│   ├── alarm_sleep_24h.*    # 24小时时钟页面
│   └── images/              # 图片资源
├── assets/                  # 表情资源文件
│   ├── 360_360/             # 屏幕配置
│   │   ├── config.json
│   │   ├── emote.json
│   │   └── layout.json
│   ├── emoji_large/         # 表情动画
│   └── font/                # 字体文件
└── docs/                    # 文档目录
    ├── 00-overview.md
    ├── 01-ui-development.md
    ├── 02-features.md
    └── 03-development-plan.md
```

---

## 相关链接

- [立创开源项目](https://oshwhub.com/esp-college/echoear)
- [SD卡音乐播放指南](../../../../docs/sd-card-music-guide.md)
