# AGENTS.md — XiaoZhi ESP32 AI Chatbot

## Project overview

ESP-IDF C++ firmware for XiaoZhi AI voice chatbot. Supports 70+ ESP32 boards (S3, C3, P4, C6, etc.). Uses MCP protocol for device/cloud control, OPUS audio codec, streaming ASR + LLM + TTS pipeline. Project version in `CMakeLists.txt` line 7 (`PROJECT_VER`).

## Build system

- **Framework**: ESP-IDF >= 5.4.0 (CI uses `espressif/idf:release-v5.5`)
- **Board selection**: Each board has a `main/boards/<board-type>/` directory with `config.json`, `config.h`, and a `*_board.cc` file
- **Board variant system**: `config.json` defines `"builds"` array; each build has a `"name"` and optional `"sdkconfig_append"` for extra Kconfig flags

### Build commands

```bash
# List all board variants
python scripts/release.py --list-boards

# Build a specific board variant
python scripts/release.py esp-box-3 --name esp-box-3

# Build all variants of a board
python scripts/release.py esp-box-3

# Build all boards
python scripts/release.py all
```

The `release.py` script handles `idf.py set-target`, sdkconfig appending, build, merge-bin, and zip packaging.

### PowerShell helpers (Windows)

```powershell
# Run idf.py with auto ESP-IDF env activation
.\scripts\idf-run.ps1 build
.\scripts\idf-run.ps1 set-target esp32s3
.\scripts\idf-run.ps1 menuconfig
```

`idf-env.ps1` auto-detects ESP-IDF from `C:\Espressif\tools\eim_idf.json`; fallback: `C:\Espressif\tools\Microsoft.v5.5.3.PowerShell_profile.ps1`.

## Architecture

### Entry point

- `main/main.cc` → `app_main()` → `Application::GetInstance().Start()`
- `Application` is a singleton in `main/application.cc` / `main/application.h`

### Board abstraction

- `main/boards/common/board.h` — base `Board` class
- `main/boards/common/wifi_board.cc` / `ml307_board.cc` — network transport base classes
- Each board dir (e.g. `main/boards/esp-box-3/esp_box3_board.cc`) inherits from the appropriate base

### Key subsystems

| Directory | Purpose |
|-----------|---------|
| `main/audio/` | Audio codec abstraction, service, processors, wake words |
| `main/display/` | OLED/LCD/LVGL display, emoji system |
| `main/protocols/` | WebSocket and MQTT+UDP protocol implementations |
| `main/led/` | LED control (single, strip, GPIO) |
| `main/mcp_server.cc` | Device-side MCP server |
| `main/ota.cc` | OTA firmware update |
| `main/settings.cc` | NVS settings management |
| `components/echo_base_control/` | Local component for M5Stack Echo Base |

### Partition tables

- `partitions/v2/` — current version (v2 adds `assets` partition)
- `partitions/v2/16m.csv` — default for 16MB flash
- v1 → v2 partition tables are **incompatible** (no OTA cross-upgrade)

### Language system

- `scripts/gen_lang.py` generates `main/assets/lang_config.h` from `main/assets/locales/<lang>/language.json`
- Audio files from `main/assets/locales/<lang>/*.ogg` are embedded at build time
- Missing locale files fall back to `en-US`

### Assets system

- `scripts/build_default_assets.py` builds `generated_assets.bin` (fonts, emojis, wake word models)
- Assets flashed to SPIFFS `assets` partition
- Custom assets can be URLs or local files (set via `CONFIG_CUSTOM_ASSETS_FILE`)

## Kconfig board selection

Board type is selected via `CONFIG_BOARD_TYPE_*` in Kconfig (`main/Kconfig.projbuild`). Each board maps to a `BOARD_TYPE` string in `main/CMakeLists.txt` (70+ mappings). The board directory name must match the `BOARD_TYPE` value.

To add a new board:
1. Create `main/boards/<board-type>/` with `config.h`, `config.json`, `<name>_board.cc`
2. Add `CONFIG_BOARD_TYPE_*` mapping in `main/CMakeLists.txt`
3. Add the Kconfig entry in `main/Kconfig.projbuild`

See `docs/custom-board.md` for detailed guide.

## Code style

- **Google C++ style** (per README)
- `.gitignore` excludes: `build/`, `managed_components/`, `sdkconfig`, `main/assets/lang_config.h`, `releases/`
- Generated files: `main/assets/lang_config.h`, `mmap_generate_*.h` — do not edit manually

## Dependencies

Managed via `main/idf_component.yml` (ESP-IDF Component Manager). Key dependencies:
- `lvgl/lvgl ~9.3.0` — UI framework
- `espressif/esp-sr ~2.2.0` — speech recognition (wake words)
- `78/xiaozhi-fonts ~1.5.5` — custom fonts
- `78/esp-opus-encoder ~2.4.1` — audio codec
- `78/esp-wifi-connect ~2.6.2` — WiFi provisioning

## CI

GitHub Actions (`.github/workflows/build.yml`):
- On push to `main`: builds all board variants
- On PR: builds only affected boards (or all if `main/` core files changed)
- Uses `python scripts/release.py <board> --name <variant>` per matrix entry
- Artifacts: `build/merged-binary.bin`

## Gotchas

- `CONFIG_BOARD_TYPE_*` in Kconfig must match `main/CMakeLists.txt` mapping exactly
- ESP32 (original) excludes several audio codecs and camera source files (see `main/CMakeLists.txt` line 701)
- LVGL 9.3 uses compressed fonts (`CONFIG_LV_FONT_FMT_TXT_LARGE=y`); many widgets disabled to save flash
- Partition table offset: `0x8000`
- The `sdkconfig.defaults` sets many memory-saving options for constrained chips (C3, etc.)
