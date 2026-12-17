[English](README.md) · **简体中文**

# 背诵唐诗 300 首 · FoloToy AI Passport

**支持离线语音朗读，覆盖全部 300 首唐诗。** 打开一首诗，按下**确定键**，就能听到普通话朗读的诗题、作者和全文。孩子可以对照简体中文诗文边听边读，随时暂停跟读，双击确定键从头再听。设备无需联网、连接手机或登录账号。

默认使用简体中文界面，海外版使用英文菜单和操作提示。朗读需要刷入[带语音包的固件](#构建朗读版固件)。刚克隆的仓库不含语音包，直接构建会得到纯文字版。

| 首页 | 准备听诗 | 正在朗读 | 暂停跟读 |
| :---: | :---: | :---: | :---: |
| ![首页](assets/images/tangshi-home.png) | ![准备听诗](assets/images/tangshi-listen.png) | ![正在朗读](assets/images/tangshi-reading.png) | ![暂停跟读](assets/images/tangshi-paused.png) |

以下截图由桌面 LVGL 模拟器运行固件页面和项目字体生成，播放状态为模拟显示。

## 第一次听诗

1. 在首页用**上键、下键**选中「读诗库」，按**确定键**进入。可以按诗题和作者浏览，先试试第 **121** 首，孟浩然的《春晓》。
2. 按一次**确定键**打开全文，再按一次开始朗读。听到「春眠不觉晓」时按下暂停，试着自己接出下一句。
3. 长按**确定键**回到首页。选「随机一首」可以直接打开一首诗。选「背诵挑战」则先看题目，试着背下来，再揭晓全文。

## 三键操作

| 页面 | 操作 | 效果 |
| --- | --- | --- |
| 首页或诗库 | 上下选择，再按确定 | 进入相应模式或打开诗词 |
| 阅读页 | 单击确定 | 播放、暂停或继续朗读 |
| 阅读页 | 双击确定 | 从诗题开始重读 |
| 阅读页 | 单击上键或下键 | 上下滚动诗文，朗读不中断 |
| 阅读页 | 双击上键或下键 | 停止朗读并切换到上一首或下一首 |
| 背诵挑战 | 单击确定 | 揭晓或隐藏全文 |
| 背诵挑战 | 上键或下键 | 隐藏全文时换题，揭晓后滚动诗文 |
| 首页以外的页面 | 长按确定 | 停止朗读并返回首页 |

背诵挑战由自己对照原文检查，设备不会录音或自动评分。

## 构建朗读版固件

适用设备为配备 8 MB Flash 的 ESP32-C3 AI Passport。请先配置并激活 [ESP-IDF 5.5.3](docs/development/engineering/environment-setup.zh_CN.md)，再在仓库根目录操作。

1. 在电脑上安装 **libopus** 动态库。按[诗词数据顺序](assets/data/tangshi_300.json)准备 300 个录音文件，命名为 `000.wav` 至 `299.wav`。每个文件依次朗读诗题、作者和全文，格式为 16 kHz、16 位、单声道 PCM。屏幕编号从 1 开始，所以第 121 首对应 `120.wav`。
2. 生成本地语音包并运行完整校验。

   ```bash
   python3 tools/pack_poems.py --wav-dir /path/to/recordings
   ./tools/validate.sh
   ```

3. 确认打包脚本报告 300 首且构建通过。合并固件位于 `build/FoloToy-AI-Passport-full.bin`。从 `0x0` 写入合并固件可能重置已有设置，安装前请先阅读[烧录说明](docs/development/engineering/firmware-layout.zh_CN.md)。

如需英文菜单和操作提示，请在独立的干净工作副本中放入同一份语音包，运行 `TANGSHI_UI=en ./tools/validate.sh`。默认界面为中文，两版均保留中文诗文和普通话朗读。

**阅读页没出现「确定听诗」？** 请检查构建前是否已有 `assets/music/poems.bin`。这个文件不纳入 Git，诗词顺序变化后需要重新生成。首次构建朗读版时，如果本地没有缓存，构建工具会下载指定版本的 Opus 源码。

在 macOS 上个人自用时，可以省略 `--wav-dir`，由[打包脚本](tools/pack_poems.py)调用系统语音合成。[macOS Sequoia 许可协议第 2F 条](https://www.apple.com/legal/sla/docs/macOSSequoia.pdf)限制公开分享系统语音。发布到社区时，请使用已获分发许可的录音。

## 项目资料

[诗词、字体与语音资源](assets/README.zh_CN.md) · [应用源码](main/main.c) · [构建与测试](docs/development/engineering/build-and-test.zh_CN.md) · [AI Passport 平台指南](docs/README.zh_CN.md) · [许可证](LICENSE)
