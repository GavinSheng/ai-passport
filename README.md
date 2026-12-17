**English** · [简体中文](README.zh_CN.md)

# 300 Tang Poems for FoloToy AI Passport

**Offline Mandarin narration is available for all 300 poems.** Open a poem and press **OK** to hear the title, poet and full text. Follow along in Simplified Chinese, pause to recite a line, or double-click to hear the poem again. No Wi-Fi, phone or account is needed on the device.

Menus default to Simplified Chinese. The overseas build uses English menus and controls. Narration requires firmware built with a [voice pack](#build-with-narration). A fresh checkout builds a text-only reader until you add one.

| Home | Ready to listen | Playing | Paused |
| :---: | :---: | :---: | :---: |
| ![Home](assets/images/tangshi-home.png) | ![Ready to listen](assets/images/tangshi-listen.png) | ![Playing](assets/images/tangshi-reading.png) | ![Paused](assets/images/tangshi-paused.png) |

Screenshots from the desktop LVGL simulator using the firmware pages and font. Playback states are simulated.

## Try your first poem

1. On the home screen, use **Up / Down** to select **Library** and press **OK**. Browse by title and poet. For example, look for no. **121**, *Spring Dawn* by Meng Haoran.
2. Press **OK** to open the full text. Press it again to start narration. Pause after the first line and try saying the next one from memory.
3. Hold **OK** to return home. **Random Poem** opens a selection directly. **Recite** gives you a title to recite from memory before revealing the text.

## Three-button controls

| Screen | Action | Result |
| --- | --- | --- |
| Home or library | Up / Down, then OK | Choose a mode or open a poem |
| Reading | Click OK | Play, pause or resume |
| Reading | Double-click OK | Replay from the title |
| Reading | Click Up / Down | Scroll the poem while listening |
| Reading | Double-click Up / Down | Stop playback and switch to the previous or next poem |
| Challenge | Click OK | Reveal or hide the full text |
| Challenge | Up / Down | Change the prompt when hidden or scroll when revealed |
| Any page below home | Hold OK | Stop playback and return home |

The challenge is self-checked. It does not record or score your voice.

## Build with narration

Use an ESP32-C3 AI Passport with 8 MB flash and [ESP-IDF 5.5.3](docs/development/engineering/environment-setup.md). Activate ESP-IDF and run the following commands from the repository root.

1. Install the **libopus** shared library on your computer. Prepare 300 recordings in [poem order](assets/data/tangshi_300.json), named `000.wav` through `299.wav`. Each file should contain the title, author and full poem in 16 kHz, 16-bit mono PCM. The on-screen number starts at 1, so poem 121 uses `120.wav`.
2. Generate the local voice pack and run validation.

   ```bash
   python3 tools/pack_poems.py --wav-dir /path/to/recordings
   ./tools/validate.sh
   ```

3. Check that the packer reports 300 poems and the build passes. The merged image is `build/FoloToy-AI-Passport-full.bin`. Writing it at `0x0` can reset stored settings. See the [flashing guide](docs/development/engineering/firmware-layout.md) before installing.

For English menus and prompts, run `TANGSHI_UI=en ./tools/validate.sh` in a separate clean checkout with the same voice pack. The default interface is Chinese. Both builds keep the original Chinese poems and Mandarin narration.

**Missing the play prompt?** Check that `assets/music/poems.bin` exists before building. Git excludes this file. Regenerate it if the poem order changes. The first audio build downloads the pinned Opus source unless it is already cached.

For personal use on macOS, the [packing tool](tools/pack_poems.py) can synthesize speech when run without `--wav-dir`. The [macOS Sequoia license, section 2F](https://www.apple.com/legal/sla/docs/macOSSequoia.pdf) restricts public sharing of system voices. For community builds, use recordings cleared for redistribution.

## Project resources

[Poems, fonts and audio](assets/README.md) · [Application code](main/main.c) · [Build and tests](docs/development/engineering/build-and-test.md) · [AI Passport platform guide](docs/README.md) · [License](LICENSE)
