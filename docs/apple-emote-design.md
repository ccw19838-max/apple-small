# 小苹果表情动效设计说明

本次表情设计参考了两份规范文档。

- [表情设计规范](../assets/design/表情设计规范.pdf)
- [表情动效系统规范文档](../assets/design/表情动效系统规范文档.pdf)

## 输出目标

EchoEar 当前表情链路使用：

- 资源目录：`main/boards/echoear/assets/emoji_large`
- 映射文件：`main/boards/echoear/assets/360_360/emote.json`
- 表情格式：单眼 `125x160` `.eaf`
- 播放帧率：`20fps`
- 左右眼：由 `emote_display.cc` 的 `gfx_anim_set_auto_mirror(..., true)` 自动镜像

因此本次只绘制单个眼睛互动区域，并保持黑底，避免影响圆形屏顶部浮窗和叠加组件。

## 风格规则

- 尺寸节奏：元素尺寸、间距和位移尽量贴近 4px 倍数。
- 颜色语言：黑底，暖白眼白，苹果红眼睑，叶绿色高光。
- 几何情绪：积极情绪更圆润舒展；消极情绪更收缩、下垂或锐化。
- 动效节奏：高唤醒状态更短更快，生理状态更慢更轻，社交表达优先做稳定循环。
- 结构参考：按 Entrance / Loop / Return 的思路设计，但当前 EAF 播放接口以完整动画循环或一次播放为主。

## 已生成表情

| 情绪 | EAF | GIF 源文件 |
| --- | --- | --- |
| 开心 | `Happy.eaf` | `scripts/apple_emotes/happy.gif` |
| 平静 | `neutral.eaf` | `scripts/apple_emotes/neutral.gif` |
| 伤心 | `Sad.eaf` | `scripts/apple_emotes/sad.gif` |
| 哭泣 | `cry.eaf` | `scripts/apple_emotes/cry.gif` |
| 生气 | `angry.eaf` | `scripts/apple_emotes/angry.gif` |
| 疑惑 | `confused.eaf` | `scripts/apple_emotes/confused.gif` |
| 震惊 | `shocked.eaf` | `scripts/apple_emotes/shocked.gif` |
| 困倦 | `sleep.eaf` | `scripts/apple_emotes/sleep.gif` |
| 眨眼 | `winking.eaf` | `scripts/apple_emotes/winking.gif` |
| 美味 | `eat.eaf` | `scripts/apple_emotes/eat.gif` |
| 提问 | `question.eaf` | `scripts/apple_emotes/question.gif` |
| 疲惫 | `tried.eaf` | `scripts/apple_emotes/tried.gif` |

预览图：`docs/apple_emotes_preview.png`

## 重新生成

```powershell
python scripts/generate_apple_emotes.py
```

脚本会重新生成 GIF 源文件、预览图，并覆盖对应的 `.eaf` 表情资源。
