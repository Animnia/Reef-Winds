# Reef Winds 4

**A breath-controlled synth for Windows x64** · VST2 instrument · [Download](https://github.com/Animnia/Reef-Winds/releases/latest) · [中文接入指南](docs/setup.md#中文) · [Setup](docs/setup.md#english)

![Reef Winds editor with the factory Air Lead patch](docs/editor.png)

Play one note and swell into it. Watch BREATH move, then listen for the upper harmonics. Each of the ten performance patches has its own response. Pick **02 Glass Flute** to hear the sixth harmonic emerge, **09 Reed Solo** to shape the resonance with your jaw, or **10 Manual Bite** to play vibrato yourself.

Reef Winds 是为电吹管设计的单音乐器。吹一个长音，逐渐加大气息，听高次谐波怎样浮现。选择 INIT，从正弦波开始调制自己的音色。十个演奏预设默认关闭滑音和起音上滑。

**4.2** 直接在 FL Studio 中启用 **EWI-USB** 输入，插件和 FL 的输入端口都设为 **21**。点击顶部 **PRESETS** 或音色名，按曲目选音色，例如 **Copacabana → 10 Manual Bite**。

## Play

1. Extract **Reef Winds 4.dll** from the Windows release into a stable VST2 folder. Scan the folder in FL Studio using **Options → Manage plugins → Find installed plugins**.
2. Add **Reef Winds 4** as a generator. Enable **EWI-USB** in FL Studio and set its input port and the wrapper input port to **21**. This direct USB route carries notes and breath (CC2). Bite uses CC1 and the thumb plates use pitch bend.
3. Click **PRESETS** or the voice name and choose a song, then a voice. Drag to edit, hold Shift for finer adjustments, or double-click to reset one value. Use **SAVE AS** to keep a .reef preset before switching voices.

## Design a voice from a recording

Give your AI agent the [English preset design guide](docs/Reef-Winds-GPT.md) and a recording of the sound you want to play. The guide shows how to identify the lead, measure how its harmonics respond to breath, and test a new `.reef` preset with the Windows plugin. All Python examples are included in the Markdown file.

## Build and test

Use 64-bit Windows, PowerShell and a MinGW-w64 x86_64 g++ compiler with C++17 support. From the repository root run

    ./build.ps1 -Test

The build writes **build/Reef Winds 4.dll**. Omit **-Test** to build only the instrument. The gate test exercises all ten patches at 44.1, 48 and 96 kHz, including repeated attacks, overlapping keys, late releases and zero-breath retriggers. The editor test checks all six submenus, preset navigation and 36 control positions.

## Source map

| File in src | Purpose |
| --- | --- |
| Winds4.cpp | Plug-in entry point, MIDI input, synthesis and audio output |
| gate.h | Monophonic note priority and articulation |
| express.h | Harmonic movement and breath response |
| patches.h | Patch parameters, labels and timing |
| atlas.h, takes.h | Numeric timbre coefficients and short single-note modulation curves |
| editor.h, retro.h | Windows editor and panel drawing |

The code is licensed under [MIT](LICENSE). The third-party host and optional controller utility are available from their respective vendors. Song names identify preset references. No song recordings are bundled.
