# ESP-IDF 终端编译环境修复说明

本文档记录当前仓库在 Windows + PowerShell 下 `idf.py` 无法使用的原因、已经完成的修复，以及后续如何稳定编译和烧录。

## 1. 本机实际问题

这台机器上同时存在三套互相干扰的环境：

1. 终端默认 `python` 指向 Anaconda：
   - `C:\Users\20969\anaconda3\python.exe`
2. 旧的用户环境变量残留：
   - `IDF_TOOLS_PATH=C:\Users\20969\Desktop\esp-idf`
3. 真正可用的 ESP-IDF 安装其实来自 EIM：
   - ESP-IDF: `D:\esp\v5.5.3\esp-idf`
   - 工具链: `C:\Espressif\tools`
   - Python: `C:\Espressif\tools\python\v5.5.3\venv`

这会导致两个直接症状：

- 新开的普通 PowerShell 里，`idf.py` 根本不在 `PATH` 里
- 直接执行 `D:\esp\v5.5.3\esp-idf\export.ps1` 时，会被错误的 Python / 旧的 `IDF_TOOLS_PATH` 带偏，最终报 Python 环境或工具链找不到

## 2. 已确认的根因

本机 `idf.py` 不能直接用，不是单纯一个问题，而是下面几项叠加：

1. 普通终端没有激活 ESP-IDF 环境
2. `python` 被 Anaconda 抢占
3. 用户级 `IDF_TOOLS_PATH` 指向旧目录
4. `.espressif\python_env\idf5.5_py3.12_env` 这套默认虚拟环境并不完整
5. 这台机器真正可用的是 EIM 生成的 PowerShell 激活脚本：
   - `C:\Espressif\tools\Microsoft.v5.5.3.PowerShell_profile.ps1`

## 3. 这次做了什么修复

新增了两个仓库内脚本：

- `scripts/idf-env.ps1`
- `scripts/idf-run.ps1`

它们的作用分别是：

- `idf-env.ps1`
  - 自动读取 `C:\Espressif\tools\eim_idf.json`
  - 找到当前选中的 ESP-IDF 激活脚本
  - 激活正确的 PowerShell ESP-IDF 环境
- `idf-run.ps1`
  - 在任何普通 PowerShell 里一条命令执行 `idf.py`
  - 不依赖你当前终端是否已经手工 `export`

这套方案的优点是：

- 不再依赖 Anaconda 那个默认 `python`
- 不再依赖错误的旧 `IDF_TOOLS_PATH`
- 直接复用 EIM 已经验证可用的 ESP-IDF 安装

## 4. 推荐用法

### 方式 1：进入当前终端环境

在仓库根目录执行：

```powershell
. .\scripts\idf-env.ps1
```

注意前面有两个点，这表示“点源”，会把环境变量和 `idf.py` 别名注入当前终端。

进入后可直接执行：

```powershell
idf.py --version
idf.py build
idf.py -p COM25 flash
idf.py -p COM25 monitor
```

### 方式 2：单条命令直接跑

如果你不想先激活环境，可以直接执行：

```powershell
.\scripts\idf-run.ps1 build
.\scripts\idf-run.ps1 -p COM25 flash
.\scripts\idf-run.ps1 -p COM25 monitor
```

### 方式 3：完整构建并烧录

```powershell
.\scripts\idf-run.ps1 build
.\scripts\idf-run.ps1 -p COM25 flash
```

如果需要先清理：

```powershell
.\scripts\idf-run.ps1 fullclean
.\scripts\idf-run.ps1 build
```

## 5. VS Code 当前已知配置

当前工作区 `.vscode/settings.json` 里已经记录了：

- ESP-IDF 路径：`D:\esp\v5.5.3\esp-idf`
- 烧录端口：`COM25`
- 目标芯片：`esp32s3`

所以默认串口可以先按 `COM25` 使用。

## 6. 手工排查方法

如果你想自己确认当前终端是不是已经进入正确环境，可以检查：

```powershell
python -V
Get-Command idf.py
idf.py --version
```

正常情况下：

- `idf.py --version` 应该输出 `ESP-IDF v5.5.3`
- `Get-Command idf.py` 应该能看到它是一个 PowerShell Alias 或 Function

## 7. 仍然不建议直接依赖的方式

下面这些方式在这台机器上容易踩坑：

- 直接在普通终端里裸跑 `idf.py`
- 直接依赖 Anaconda 的 `python`
- 继续使用旧的 `IDF_TOOLS_PATH=C:\Users\20969\Desktop\esp-idf`

如果后面要做系统级彻底清理，建议手动删除这个旧的用户环境变量，但当前仓库内脚本已经可以绕过它，不影响继续开发。

## 8. 本次实际验证结果

已经基于这套修复后的环境完成了实际验证：

- `idf.py build` 已成功
- `idf.py -p COM25 flash` 已成功
- 已确认设备可在 `COM25` 上被识别为 `ESP32-S3`

本次构建的关键产物：

- 固件：`build/xiaozhi.bin`
- 表情资源包：`build/expression_assets.bin`
- 分区表：`build/partition_table/partition-table.bin`

## 9. 当前仍存在的一个项目级告警

环境问题已经解决，但当前工程还有一个容量告警：

- `ota_1` 分区大小不足，放不下当前 `xiaozhi.bin`

构建时的提示大意如下：

- 当前固件约 `0x3e7cf0`
- `ota_1` 分区大小约 `0x366000`
- 超出约 `0x81cf0`

这不会影响本次直接烧录到当前分区，但会影响后续双分区 OTA 更新。

如果后面你想继续处理 OTA 问题，需要从下面两个方向选一个：

1. 缩小固件体积
2. 调整分区表，给 `ota_1` 更大的空间
