# EchoEar 喵伴

## 简介

<div align="center">
    <a href="https://oshwhub.com/esp-college/echoear"><b> 立创开源平台 </b></a>
</div>

EchoEar 喵伴是一款智能 AI 开发套件，搭载 ESP32-S3-WROOM-1 模组，1.85 寸 QSPI 圆形触摸屏，双麦阵列，支持离线语音唤醒与声源定位算法。硬件详情等可查看[立创开源项目](https://oshwhub.com/esp-college/echoear)。

## 文档目录

| 文档 | 说明 |
|------|------|
| [00-overview.md](docs/00-overview.md) | 项目概述、配置与编译 |
| [01-ui-development.md](docs/01-ui-development.md) | UI 开发指南、自定义界面 |
| [02-features.md](docs/02-features.md) | 功能说明（语音唤醒、提醒、SD卡等） |
| [03-development-plan.md](docs/03-development-plan.md) | 开发计划、待修复问题 |
| [04-ota.md](docs/04-ota.md) | OTA 固件升级说明 |

## 快速开始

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

### 配置与编译

```bash
# 配置编译目标
idf.py set-target esp32s3

# 打开配置菜单
idf.py menuconfig
# 配置: Xiaozhi Assistant → Board Type → EchoEar

# 编译
idf.py build

# 烧录
idf.py flash
```

## UI 风格选择

EchoEar 支持多种 UI 显示风格，通过 menuconfig 配置：

- `Xiaozhi Assistant` → `Select display style`

| 风格 | 配置选项 | 适用场景 |
|------|----------|----------|
| 表情资源模式 | `CONFIG_FLASH_EXPRESSION_ASSETS=y` | 带底座固件默认模式 |
| 表情动画风格 (推荐) | `USE_EMOTE_MESSAGE_STYLE` | 智能助手场景 |
| 默认消息风格 | `USE_DEFAULT_MESSAGE_STYLE` | 标准对话场景 |
| 微信消息风格 | `USE_WECHAT_MESSAGE_STYLE` | 喜欢微信风格的用户 |

> 详细配置说明请参考 [UI 开发指南](docs/01-ui-development.md)

## 项目结构

```
main/boards/echoear/
├── config.h                 # 硬件配置
├── EchoEar.cc/.h            # 主板初始化
├── ui_bridge.cc/.h          # UI桥接层
├── customer_ui/             # 自定义UI页面
│   ├── alarm_manager.h      # UI管理器
│   ├── alarm_reminder.*     # 提醒功能
│   └── images/              # 图片资源
├── assets/                  # 表情资源文件
└── docs/                    # 详细文档
    ├── 00-overview.md
    ├── 01-ui-development.md
    ├── 02-features.md
    └── 03-development-plan.md
```

## 主要功能

| 功能 | 说明 |
|------|------|
| 语音唤醒 | 物理开关/语音"你好喵伴"/触摸唤醒 |
| 记事提醒 | 语音设置提醒，最多5个，支持MCP接口 |
| SD卡资源 | 支持OGG/Opus音频播放 |
| 在线资源 | OTA升级、表情资源下载 |

> 详细功能说明请参考 [功能说明文档](docs/02-features.md)

## 相关链接

- [立创开源项目](https://oshwhub.com/esp-college/echoear)
- [SD卡音乐播放指南](../../../docs/sd-card-music-guide.md)
