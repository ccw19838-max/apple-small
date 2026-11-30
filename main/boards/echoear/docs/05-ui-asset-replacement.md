# EchoEar UI 资源替换说明

本文档说明 EchoEar 当前这套 UI 的资源生效方式、这次已完成的 UI 更新内容，以及你后续如何自己替换 UI 动画。

## 1. 当前 EchoEar UI 的真实资源链路

当前工程启用的是：

- `CONFIG_BOARD_TYPE_ECHOEAR=y`
- `CONFIG_USE_EMOTE_MESSAGE_STYLE=y`

这意味着 EchoEar 不是走 `image_player + .aaf` 这条链路，而是走：

- `main/display/emote_display.cc`
- `main/boards/echoear/assets/360_360/emote.json`
- `main/boards/echoear/assets/emoji_large/*.eaf`

也就是说，EchoEar 当前表情 UI 的核心资源格式是 `.eaf`，不是 `.aaf`。

补充一点很重要：

- 首页主眼部动画 `eye_anim` 用的是 `.eaf`
- 首页左上状态图标 `status_icon` 用的是 `.bin`

所以如果你要替换“主页主动画”，改的是 `.eaf`；
如果你要替换麦克风、电量、Wi-Fi 这些小图标，改的才是 `.bin`。

另外，EchoEar 在开启 `CONFIG_FLASH_EXPRESSION_ASSETS=y` 时，会优先把下面这个目录打包进 `assets` 分区：

- `main/boards/echoear/assets`

所以如果你想让自己替换的 UI 真正随编译结果一起刷进设备，改这份目录就对了。

## 2. 这次 UI 更新了什么

本次根据你提供的 GIF：

- 源文件：`scripts/94e8d2df020b42599b2127b63396d34b.gif`
- 源尺寸：`282x320`
- 帧数：`16`

我做了以下调整：

- 新增离线转换脚本：`scripts/convert_echoear_gif_to_eaf.py`
- 将你的 GIF 适配为 EchoEar 眼部动画所需的 `125x160` 尺寸
- 生成并覆盖新的：
  - `main/boards/echoear/assets/emoji_large/Happy.eaf`
- 调整：
  - `main/boards/echoear/assets/360_360/emote.json`

为了避免资源分区体积暴涨，我采用了下面这套策略：

- 把大多数“眼部情绪动画”统一映射到新的 `Happy.eaf`
- 保留 `insert.eaf` 不变
  - 这是全屏插入类动画，尺寸是 `360x360`
- 保留 `listen.eaf` 不变
  - 这是顶部 listening 状态动画，尺寸是 `100x46`
- 状态图标 `.bin` 没有改
  - 它们和眼部动画不是同一套资源格式

这样做的好处是：

- 你的新 GIF 会在绝大多数情绪状态下显示出来
- 不需要把同一张 GIF 复制成十几个大文件
- 更不容易超出 EchoEar 的 `assets` 分区容量

## 3. EchoEar 常见 UI 资源尺寸

和 `image_player` 示例里的 `emotion 284x126 / icon 64x64` 不同，EchoEar 当前工程常见尺寸如下：

- 眼部表情动画：`125x160`
  - 例如 `Happy.eaf` / `Sad.eaf` / `angry.eaf`
- listening 动画：`100x46`
  - 例如 `listen.eaf`
- 插入/弹窗类动画：`360x360`
  - 例如 `insert.eaf`
- 状态图标：单独的 `.bin`
  - 不是 `.gif -> .eaf` 这条链路

如果你后续换的是“眼部表情 UI”，优先按 `125x160` 来准备素材。

## 4. 以后你如何自己替换 UI

### 方案 A：最稳，替换主表情文件

如果你只有 1 张 GIF，推荐继续用现在这套方式：

1. 准备 GIF 文件
   - 建议内容适合缩放到 `125x160`
   - 建议背景尽量干净，最好黑底或深色底

2. 运行离线转换脚本

```powershell
python scripts/convert_echoear_gif_to_eaf.py `
  --input scripts/你的动画.gif `
  --output main/boards/echoear/assets/emoji_large/Happy.eaf `
  --width 125 `
  --height 160 `
  --block-height 32 `
  --resize-mode contain `
  --background 0,0,0
```

3. 如果你想让更多情绪都显示这张动画，修改：

- `main/boards/echoear/assets/360_360/emote.json`

把对应情绪的 `src` 指向 `Happy.eaf`。

例如：

```json
{"emote": "sad", "src": "Happy.eaf", "loop": true, "fps": 20}
```

### 方案 B：每种情绪各自一张 GIF

如果你有多张 GIF，想让不同情绪显示不同动画，那么做法是：

1. 每张 GIF 分别执行一次转换脚本
2. 输出到对应的 `.eaf` 文件名
3. 保持 `emote.json` 的 `src` 指向对应文件

例如：

- 开心：输出到 `Happy.eaf`
- 悲伤：输出到 `Sad.eaf`
- 生气：输出到 `angry.eaf`

示例：

```powershell
python scripts/convert_echoear_gif_to_eaf.py `
  --input assets_src/happy.gif `
  --output main/boards/echoear/assets/emoji_large/Happy.eaf `
  --width 125 `
  --height 160

python scripts/convert_echoear_gif_to_eaf.py `
  --input assets_src/sad.gif `
  --output main/boards/echoear/assets/emoji_large/Sad.eaf `
  --width 125 `
  --height 160
```

## 5. `emote.json` 怎么控制播放行为

`main/boards/echoear/assets/360_360/emote.json` 里每一项通常长这样：

```json
{"emote": "happy", "src": "Happy.eaf", "loop": true, "fps": 20}
```

字段含义：

- `emote`
  - 运行时情绪名
- `src`
  - 实际加载的 `.eaf` 文件
- `loop`
  - 是否循环播放
- `fps`
  - 播放帧率

如果你发现动画“播太快/太慢”，优先改 `fps`。

## 6. 如何让修改后的资源真正刷进设备

这一步非常关键。

本次修改已经把当前工作区的 `sdkconfig` 切换为：

- `CONFIG_USE_EMOTE_MESSAGE_STYLE=y`
- `CONFIG_FLASH_EXPRESSION_ASSETS=y`

也就是说，你现在直接基于当前工程重新编译时，会优先打包 `main/boards/echoear/assets`。

如果你后面重新生成了 `sdkconfig`，或者切换了别的开发板配置，记得再次确认这个开关仍然打开。  
如果这个开关没打开，就算你改了 `main/boards/echoear/assets`，编译时也不会自动把新资源刷到 `assets` 分区。

另外，EchoEar 这里还有一个很容易忽略、但非常关键的配置：

- `CONFIG_MMAP_FILE_NAME_LENGTH=32`

原因是当前固件在 [main/assets.cc](d:/code/esp-echo-ear-xiaozhi-main/3.27/esp-echo-ear-xiaozhi-main/main/assets.cc) 里按 `32` 字节文件名宽度解析资源表。  
如果你把资源包按 `16` 字节文件名打包，而固件仍按 `32` 字节去读，就会出现资源表错位，典型现象就是：

- Wi-Fi 已连接并拿到 IP
- 紧接着在 `Assets::Apply()` 阶段崩溃
- 串口出现 `Cache error` / `MMU entry fault`
- 设备无限重启，进不了主页

所以以后你自己替换 UI 时，除了确认 `CONFIG_FLASH_EXPRESSION_ASSETS=y`，还要确认：

- `CONFIG_MMAP_FILE_NAME_LENGTH=32`

推荐两种做法：

### 做法 1：用 EchoEar 推荐构建命令

```powershell
python scripts/release.py echoear
```

EchoEar 的 `main/boards/echoear/config.json` 已经追加了：

- `CONFIG_USE_EMOTE_MESSAGE_STYLE=y`
- `CONFIG_FLASH_EXPRESSION_ASSETS=y`

### 做法 2：手动在 menuconfig 打开

```powershell
idf.py menuconfig
```

打开：

- `Xiaozhi Assistant` -> `Flash Assets` -> 选择 `Flash Expression Assets (esp_emote_assets)`

然后重新执行：

```powershell
idf.py build
idf.py flash
```

## 7. 你以后替换 UI 时的建议

- 如果只有 1 张 GIF，优先只替换一个主文件，再通过 `emote.json` 复用
- 如果 GIF 比例和 `125x160` 不一致，优先用 `contain`
  - 这样内容不容易被裁掉
- 如果你希望铺满整个眼部区域，可以试 `cover`
  - 但可能会裁掉边缘
- 如果后面要改 listening 动画，请输出成 `100x46`
- 如果后面要改全屏插入动画，请输出成 `360x360`
- 图标资源 `.bin` 不是这个脚本处理的对象，别和 `.eaf` 混用

## 8. 本次修改涉及的关键文件

- 转换脚本：
  - `scripts/convert_echoear_gif_to_eaf.py`
- 资源映射：
  - `main/boards/echoear/assets/360_360/emote.json`
- 眼部动画资源：
  - `main/boards/echoear/assets/emoji_large/Happy.eaf`
- 源 GIF：
  - `scripts/94e8d2df020b42599b2127b63396d34b.gif`
