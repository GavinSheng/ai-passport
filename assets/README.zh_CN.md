<p align="right">
  <strong>简体中文</strong> · <a href="README.md">English</a>
</p>

# 资源目录（Assets）

## 唐诗数据

`data/tangshi_300.json` 是公开数据集
`chinese-poetry/chinese-poetry` 中《唐诗三百首》的前 300 条。原始数据为繁体，
使用 `opencc-python-reimplemented 0.1.7` 的 `t2s` 配置转换为简体中文；固件表由
该文件生成，并离线存储在设备中。

本目录集中存放可复用的资源（字库、图片、音乐等），按资源类型分子目录管理。每个资源放在其类型对应的子目录，并记录放置路径、命名方式、集成方式与来源/许可。二进制资源（字体、图片、音频）不属于纯 markdown 文档，请勿与文档混放。涉及版权/授权的资源需注明来源与许可。

## 字库（fonts）

可复用的字库文件与生成的字库源码放在 `fonts/`。

`fonts/tangshi_font_16.c` 是面向 LVGL 9.5.0 的 16 px、4 bpp 简体中文子集，使用
`lv_font_conv 1.5.3` 从 Noto Sans CJK SC Regular 生成。字符清单记录在
`fonts/tangshi_font_symbols.txt`；源字体由 Noto Fonts 项目按 SIL Open Font
License 发布。重新生成时应使用记录的字符清单，不要嵌入完整 CJK 字库。

源字体缺少 U+21484（𡒄），重新生成子集时请保留手绘的 16 像素字形及映射。

- 命名要能反映字族、字重、字级与格式。
- 记录来源、许可、字符范围、转换命令与目标放置路径。
- 添加字库前评估 Flash 与内部 RAM 影响；ESP32-C3 无 PSRAM。
- 不提交许可不允许分发的字库。

## 图片（images）

四张 `images/tangshi-*.png` 是用桌面 LVGL 模拟器运行 `main/main.c` 首页和阅读页得到的 240 × 320 截图。使用项目字体，模拟播放状态，不读取实际电量。用于项目 README 和社区介绍。许可见[项目许可证](../LICENSE)及上文的字体说明。

可复用的源图与生成的显示资产放在 `images/`。

| 文件 | 尺寸与格式 | 用途与来源 |
| --- | --- | --- |
| [`images/home.jpg`](images/home.jpg) | 3840 × 2160，JPEG | 嵌入中英文项目 README 的产品主图，突出 AI Passport 产品形象与开放、人人可创作的理念。 |
| [`images/readme-hardware-specs.png`](images/readme-hardware-specs.png) | 2172 × 724，PNG RGBA | 保留为可选技术参考图，不再用于首页主视觉。于 2026-09-17 使用内置图像生成工具为本仓库生成；已根据文档中的硬件能力契约核对图中的六项标签与参数。 |
| [`images/logo-wordmark.png`](images/logo-wordmark.png) | 1648 × 336，PNG RGBA | 从仓库原始 `images/logo.png` 中精确裁切并去除背景的黑色字标；用于中英文项目 README 的浅色主题。 |
| [`images/logo-wordmark-dark.png`](images/logo-wordmark-dark.png) | 1648 × 336，PNG RGBA | 提取字标的白色版本；README 使用 `<picture>` 在 GitHub 深色主题下显示。 |

- 使用描述性命名，并记录尺寸、像素格式、转换步骤与目标路径。
- 优先采用适合 240 × 320 RGB565 显示的格式，并纳入 Flash 与内部 RAM 考量。
- 许可允许时保留可编辑源文件，并记录来源与许可。
- 图片中不得包含设备二维码秘密、凭证或个人数据。

## 音乐与音效（music）

可复用的音乐与音效源码放在 `music/`。

- 记录来源、许可、采样率、位深、声道、转换命令与目标路径。
- 与当前 BSP 音频路径匹配时优先采用 16 kHz、16 位单声道 PCM。
- 嵌入音频前评估 Flash 与内部 RAM 成本；长录音应流式或分块。
- 无再分发许可不提交媒体文件。

### 离线朗读

在 macOS 上本地使用时，安装 libopus，在配置固件前从仓库根目录运行
`python3 tools/pack_poems.py`。可用 `--lib PATH` 指定主机上的 libopus 动态库。
脚本使用系统婷婷语音，语速为 150。生成的 `assets/music/poems.bin` 不纳入 Git。
未确认语音使用权前，请勿分发合成音频或包含它的固件。使用自有录音时，可用
`--wav-dir PATH` 提供按固件顺序排列的 `000.wav` 至 `299.wav`
（16 kHz、16 位、单声道 PCM）。诗词表或顺序变更后需重新生成音频包。

默认每个 40 毫秒的 Opus 帧占 40 字节（8 kbit/s）。构建时将音频包嵌入
factory 应用，缺少音频包时保留纯文字阅读。首次构建语音版时会下载固定版本的
Xiph Opus 1.5.2 源码，已有 `build/opus-1.5.2.tar.gz` 缓存时可直接使用。
参见 [Opus 许可证](opus-license.txt)。在阅读页单击确定键播放、暂停或继续，
双击确定键从头朗读，换诗或长按确定键停止。
