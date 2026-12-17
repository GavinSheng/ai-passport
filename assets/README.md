<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# Assets

## Tang poetry data

`data/tangshi_300.json` is the first 300 entries from the public-domain-oriented
`chinese-poetry/chinese-poetry` Tang 300 dataset. The source data was
converted from Traditional Chinese to Simplified Chinese with
`opencc-python-reimplemented 0.1.7` using the `t2s` profile. The firmware table
is generated from this file and is kept offline on the device.

This directory stores reusable fonts, images, music, and sound effects, organized by asset type.

Keep each asset in the matching subdirectory and document its destination, naming, integration method, and source/license. Do not mix binary assets with Markdown documentation.

## Fonts

Store reusable font files and generated font sources in `fonts/`.

`fonts/tangshi_font_16.c` is an LVGL 9.5.0, 16 px, 4 bpp subset generated with
`lv_font_conv 1.5.3` from Noto Sans CJK SC Regular. The inventory is recorded in
`fonts/tangshi_font_symbols.txt`; the source font is distributed under the SIL
Open Font License by the Noto Fonts project. Regenerate with the documented
inventory rather than embedding the full CJK font.

The source font lacks U+21484 (𡒄). Preserve the hand-drawn 16 px glyph and its mapping when regenerating the subset.

- Use descriptive names that include the family, weight, size, and format when relevant.
- Document the source, license, character range, conversion command, and expected destination.
- Check Flash and internal-RAM impact before adding a font; the ESP32-C3 has no PSRAM.
- Do not commit fonts whose license does not permit redistribution.

## Images

The four `images/tangshi-*.png` files are 240 × 320 desktop LVGL screenshots of the home and reading pages in `main/main.c`. They use the project font, simulated playback states and no live battery reading. They illustrate the README and community listing. See the [project license](../LICENSE) and the font notice above.

Store reusable source images and generated display assets in `images/`.

| File | Dimensions and format | Use and source |
| --- | --- | --- |
| [`images/home.jpg`](images/home.jpg) | 3840 × 2160, JPEG | Product hero image embedded in both project README files to foreground AI Passport and its open, maker-oriented identity. |
| [`images/readme-hardware-specs.png`](images/readme-hardware-specs.png) | 2172 × 724, PNG RGBA | Optional technical infographic retained as a reference asset; it is no longer used as the homepage hero. Generated for this repository with the built-in image generation tool on 2026-09-17; the six labels and values were checked against the documented hardware contract. |
| [`images/logo-wordmark.png`](images/logo-wordmark.png) | 1648 × 336, PNG RGBA | Transparent black wordmark extracted from the repository's original `images/logo.png`; embedded in both project README files for light backgrounds. |
| [`images/logo-wordmark-dark.png`](images/logo-wordmark-dark.png) | 1648 × 336, PNG RGBA | White version of the extracted wordmark, used by the README `<picture>` element when GitHub is in dark mode. |

- Use descriptive names and document dimensions, pixel format, conversion steps, and destination.
- Prefer formats suitable for the 240 × 320 RGB565 display and account for Flash and internal RAM.
- Preserve editable sources where licensing permits, and record the source and license.
- Never commit device QR secrets, credentials, or personal data in images.

## Music and sound effects

Store reusable music and sound-effect sources in `music/`.

- Document the source, license, sample rate, bit depth, channels, conversion command, and destination.
- Prefer 16 kHz, 16-bit mono PCM when it matches the current BSP audio path.
- Check Flash and internal-RAM cost before embedding audio; stream or chunk long recordings.
- Do not commit media without redistribution permission.

### Offline narration

For local use on macOS, install libopus and run `python3 tools/pack_poems.py`
from the repository root before configuring the firmware. Use `--lib PATH`
to select a host libopus shared library. The script uses the system Tingting
voice at rate 150. The generated `assets/music/poems.bin` stays out of Git.
Do not distribute synthesized audio or firmware containing it without checking
voice rights. To use your own recordings, supply `--wav-dir PATH` with
`000.wav` through `299.wav` in firmware order (16 kHz, 16-bit mono PCM).
Regenerate the pack whenever the poem table or its ordering changes.

The default is 40 bytes per 40 ms Opus frame (8 kbit/s). The build embeds the
pack in the factory application. Without it the build retains text-only reading.
The first audio build fetches the pinned Xiph Opus 1.5.2 source archive unless
`build/opus-1.5.2.tar.gz` is already cached. See [Opus license](opus-license.txt).
In the reading view, click OK to play, pause or resume, double-click OK to
restart, and change poems or hold OK to stop.
