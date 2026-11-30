# EchoEar OTA 固件升级说明

本文档介绍 EchoEar 的 OTA (Over-The-Air) 固件升级功能。

## 目录

- [概述](#概述)
- [分区表配置](#分区表配置)
- [OTA 工作流程](#ota-工作流程)
- [服务器 API 规范](#服务器-api-规范)
- [MCP 工具接口](#mcp-工具接口)
- [配置选项](#配置选项)
- [故障排除](#故障排除)

---

## 概述

EchoEar 支持通过 OTA 进行固件升级，无需连接电脑即可更新设备固件。OTA 功能包括：

- **自动版本检查**: 设备启动时自动检查服务器是否有新版本
- **手动升级**: 通过 MCP 工具从指定 URL 升级
- **回滚保护**: 如果新固件启动失败，自动回滚到旧版本
- **资源更新**: 支持表情资源等动态内容的 OTA 更新

### 相关文件

| 文件 | 说明 |
|------|------|
| `main/ota.h` | OTA 类头文件 |
| `main/ota.cc` | OTA 实现 |
| `main/application.cc` | OTA 调用逻辑 |
| `main/mcp_server.cc` | MCP 工具注册 |
| `partitions/v1/16m_echoear.csv` | EchoEar 分区表 |

---

## 分区表配置

EchoEar 使用 16MB Flash，分区表位于 `partitions/v1/16m_echoear.csv`：

```
# Name,   Type, SubType, Offset,  Size, Flags
nvs,      data, nvs,     0x9000,    0x4000,     # 非易失性存储 (16KB)
otadata,  data, ota,     0xd000,    0x2000,     # OTA 状态数据 (8KB)
phy_init, data, phy,     0xf000,    0x1000,     # PHY 初始化数据 (4KB)
model,    data, spiffs,  0x10000,   0xF0000,    # 唤醒词模型 (960KB)
ota_0,    app,  ota_0,   0x100000,  5M,         # 应用分区 A (5MB)
ota_1,    app,  ota_1,   0x700000,  5M,         # 应用分区 B (5MB)
assets_A, data, spiffs,  ,          4000K,      # 资源分区 (4MB)
```

### 分区说明

| 分区 | 大小 | 说明 |
|------|------|------|
| `nvs` | 16KB | 存储 WiFi 配置、用户设置等 |
| `otadata` | 8KB | OTA 状态（当前启动分区、验证状态） |
| `phy_init` | 4KB | RF 校准数据 |
| `model` | 960KB | 唤醒词模型数据 |
| `ota_0` | 5MB | 固件分区 A |
| `ota_1` | 5MB | 固件分区 B |
| `assets_A` | 4MB | 表情/主题资源 |

### A/B 分区机制

OTA 使用 A/B 分区实现无缝升级：

1. 当前运行在 `ota_0` → 新固件写入 `ota_1`
2. 重启后从 `ota_1` 启动
3. 如果新固件运行正常，标记为有效
4. 如果新固件启动失败，自动回滚到 `ota_0`

---

## OTA 工作流程

### 启动时自动检查流程

```
设备启动
    ↓
连接 WiFi
    ↓
调用 Ota::CheckVersion()
    ↓
┌─────────────────────────────────────┐
│ POST/GET {OTA_URL}                  │
│ Headers:                            │
│   Device-Id: MAC地址                │
│   Client-Id: UUID                   │
│   User-Agent: 设备信息              │
│   Accept-Language: 语言代码         │
│ Body: 系统信息 JSON                  │
└─────────────────────────────────────┘
    ↓
解析响应
    ├── firmware → 有新版本? → 开始升级
    ├── mqtt → 保存 MQTT 配置
    ├── websocket → 保存 WebSocket 配置
    ├── server_time → 同步系统时间
    └── activation → 设备激活
    ↓
继续正常启动
```

### 版本比较逻辑

版本号格式: `major.minor.patch` (如 `1.2.3`)

```cpp
// 比较逻辑 (ota.cc:392-405)
bool IsNewVersionAvailable(currentVersion, newVersion) {
    // 逐段比较
    // 1.2.3 > 1.2.2
    // 1.3.0 > 1.2.9
    // 2.0.0 > 1.9.9
}
```

### 升级流程

```
Ota::StartUpgrade()
    ↓
HTTP GET 下载固件
    ↓
逐块写入 OTA 分区
    ↓ (每秒回调进度)
显示进度: "50% 128KB/s"
    ↓
验证固件完整性
    ↓
设置新启动分区
    ↓
重启设备
    ↓
新固件启动
    ↓
Ota::MarkCurrentVersionValid()
```

---

## 服务器 API 规范

### 请求

**URL**: 配置项 `CONFIG_OTA_URL` (默认: `https://api.tenclass.net/xiaozhi/ota/`)

可通过 NVS 设置自定义 URL:
```cpp
Settings settings("wifi");
settings.SetString("ota_url", "https://your-server.com/ota/");
```

**请求头**:
```
Activation-Version: 1 或 2 (有序列号为2)
Device-Id: AA:BB:CC:DD:EE:FF
Client-Id: uuid-string
User-Agent: EchoEar/1.0.0 (ESP32-S3; idf:v5.4)
Accept-Language: zh-CN
Content-Type: application/json
Serial-Number: xxxxxx (可选，有序列号时)
```

**请求体** (POST):
```json
{
    "device": {
        "mac": "AA:BB:CC:DD:EE:FF",
        "chip": "ESP32-S3",
        "flash_size": 16777216,
        "psram_size": 8388608
    },
    "firmware": {
        "version": "1.0.0",
        "compile_time": "2026-03-16T10:00:00"
    },
    "board": {
        "type": "echoear"
    }
}
```

### 响应

```json
{
    "firmware": {
        "version": "1.1.0",
        "url": "https://example.com/firmware/echoear-1.1.0.bin",
        "force": 0
    },
    "mqtt": {
        "host": "mqtt.example.com",
        "port": 8883,
        "client_id": "device-xxx",
        "username": "user",
        "password": "pass"
    },
    "websocket": {
        "url": "wss://ws.example.com/ws"
    },
    "server_time": {
        "timestamp": 1710585600000,
        "timezone_offset": 480
    },
    "activation": {
        "message": "请访问 xxx 激活设备",
        "code": "ABCD1234",
        "challenge": "random-string",
        "timeout_ms": 30000
    }
}
```

### 响应字段说明

| 字段 | 类型 | 说明 |
|------|------|------|
| `firmware.version` | string | 最新固件版本号 |
| `firmware.url` | string | 固件下载地址 |
| `firmware.force` | int | 是否强制升级 (1=强制) |
| `mqtt` | object | MQTT 服务器配置 |
| `websocket` | object | WebSocket 服务器配置 |
| `server_time.timestamp` | number | 服务器时间戳 (毫秒) |
| `server_time.timezone_offset` | number | 时区偏移 (分钟) |
| `activation.message` | string | 激活提示信息 |
| `activation.code` | string | 激活码 (显示给用户) |
| `activation.challenge` | string | 激活挑战码 (用于 HMAC 验证) |

---

## MCP 工具接口

### self.upgrade_firmware

从指定 URL 升级固件。

**参数**:
```json
{
    "tool": "self.upgrade_firmware",
    "arguments": {
        "url": "https://example.com/firmware.bin"
    }
}
```

**返回**: `true` (升级开始后设备将重启)

**示例对话**:
```
用户: "帮我升级固件，地址是 https://myserver.com/echoear-v2.bin"
AI: 好的，我将开始升级固件...
    [调用 self.upgrade_firmware]
    固件正在下载中，设备将自动重启...
```

### 升级进度显示

升级过程中屏幕显示:
```
OTA升级

正在升级...
50% 128KB/s
```

---

## 配置选项

### menuconfig 配置

```
Xiaozhi Assistant →
    ├── Default OTA URL    # 默认 OTA 服务器地址
    └── Board Type → EchoEar
```

### NVS 配置

通过代码设置自定义 OTA URL:

```cpp
#include "settings.h"

void set_custom_ota_url() {
    Settings settings("wifi", true);
    settings.SetString("ota_url", "https://your-server.com/ota/");
}
```

---

## 故障排除

### 常见问题

| 问题 | 原因 | 解决方案 |
|------|------|----------|
| 版本检查失败 | 网络问题或服务器不可达 | 检查网络连接，查看日志 |
| 下载失败 | URL 无效或服务器错误 | 验证固件 URL 可访问 |
| 升级后无法启动 | 固件不兼容或损坏 | 自动回滚，检查固件版本 |
| 验证失败 | 固件校验和不匹配 | 重新生成固件 |

### 日志分析

启用详细日志:
```bash
idf.py menuconfig
# Component config → Log output → Default log verbosity → Debug
```

关键日志:
```
I (12345) Ota: Current version: 1.0.0
I (12346) Ota: New version available: 1.1.0
I (12347) Ota: Upgrading firmware from https://...
I (45678) Ota: Progress: 50% (262144/524288), Speed: 128KB/s
I (67890) Ota: Firmware upgrade successful
I (67891) Ota: Marking firmware as valid
```

### 回滚机制

如果新固件启动失败，系统会自动回滚:

```cpp
// ota.cc:244-262
void Ota::MarkCurrentVersionValid() {
    auto partition = esp_ota_get_running_partition();
    esp_ota_img_states_t state;
    esp_ota_get_state_partition(partition, &state);

    if (state == ESP_OTA_IMG_PENDING_VERIFY) {
        ESP_LOGI(TAG, "Marking firmware as valid");
        esp_ota_mark_app_valid_cancel_rollback();
    }
}
```

### 手动恢复

如果 OTA 失败导致设备无法启动:

1. **USB 烧录**: 通过 USB 连接烧录新固件
   ```bash
   idf.py flash
   ```

2. **Factory 分区**: 如果存在 factory 分区，可以回退

---

## 自定义 OTA 服务器

### 搭建简单 OTA 服务器

```python
# simple_ota_server.py
from flask import Flask, request, jsonify

app = Flask(__name__)

@app.route('/ota/', methods=['POST'])
def check_version():
    device_info = request.json

    # 返回最新版本信息
    return jsonify({
        "firmware": {
            "version": "1.0.1",
            "url": "https://your-server.com/firmware/echoear-1.0.1.bin",
            "force": 0
        },
        "server_time": {
            "timestamp": int(time.time() * 1000),
            "timezone_offset": 480
        }
    })

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=443, ssl_context='adhoc')
```

### 生成固件文件

```bash
# 编译固件
idf.py build

# 固件文件位置
# build/PROJECT_NAME.bin
```

---

## 安全注意事项

1. **HTTPS**: 建议使用 HTTPS 防止中间人攻击
2. **签名验证**: 生产环境应启用固件签名验证
3. **访问控制**: OTA 服务器应实现设备认证
4. **版本控制**: 避免降级攻击，验证版本号

### 启用安全启动 (可选)

```bash
idf.py menuconfig
# Security features → Enable Secure Boot
# Security features → Enable Flash Encryption
```

---

## 相关链接

- [ESP-IDF OTA 文档](https://docs.espressif.com/projects/esp-idf/zh_CN/latest/esp32/api-reference/system/ota.html)
- [分区表说明](partitions/v2/README.md)
- [项目概述](00-overview.md)
