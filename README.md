# esp32-ModTracker-fabgl2

[![Target](https://img.shields.io/badge/Target-ESP32%20%2F%20TTGO%20VGA32-success)](https://github.com/LilyGO/TTGO-VGA32)
[![Framework](https://img.shields.io/badge/ESP--IDF-v6.1.1%20%2B%20FabGL2-orange)](https://github.com/fdivitto/FabGL2)
[![Format](https://img.shields.io/badge/Format-Amiga%20ProTracker%20.MOD%20(4--8CH)-blue)](#features)

An Amiga ProTracker-inspired `.MOD` music tracker and player for the **LilyGO TTGO VGA32** (`ESP32-PICO`, 4 MB Flash + PSRAM), built on **ESP-IDF v6.1.1** and **[FabGL2](https://github.com/fdivitto/FabGL2)**, designed to fit cleanly inside **[esp32-MultiBoot-fabgl2](https://github.com/Cx64/esp32-MultiBoot-fabgl2)**.

<p align="center">
  <img src="images/ModTracker.png" alt="esp32-ModTracker-fabgl2 running on LilyGO TTGO VGA32" width="640"><br>
  <em>Real hardware VGA capture from LilyGO TTGO VGA32: ProTracker 2.3D UI, live flicker-free oscilloscopes, VU meters, and 17-row pattern editor</em>
</p>

### Hardware Video Demo (with Audio)

https://github.com/user-attachments/assets/8fce8e9d-b479-4ffb-a287-3571f6c81da0

## Features (v0.2.0)

- **Audio Mixing Engine (`ModEngine`):**
  - **32000 Hz** sample rate with **16x oversampled** DAC output and 2nd-order noise shaping (`512 kHz` DAC clock, exact APB divider).
  - PAL Paula clock (`3546895 Hz`) fixed-point resampling with toggleable **4-point Catmull-Rom cubic interpolation** (`CUBIC` default, switchable to `LIN` via deck button or Service Menu) and clickless loop wrapping.
  - Per-block **volume ramping** (`Cxx`, `Axy`, `ECx`, Mute) + **DC blocker** + authentic **2-pole Butterworth 3.275 kHz Amiga A500 LED low-pass filter** (`LED:ON`).
  - Supports **4-channel** (`M.K.`, `M!K!`, `4CHN`, `FLT4`), **6-channel** (`6CHN`), **8-channel** (`8CHN`, `FLT8`), and legacy **15-sample** SoundTracker `.MOD` modules.
  - Classic ProTracker CIA speed/BPM timing + effects: `0` Arpeggio, `1/2` Porta Up/Down, `3` Tone Porta, `4` Vibrato, `5/6` Porta/Vibrato + Vol Slide, `7` Tremolo, `9` Sample Offset, `A` Volume Slide, `B` Position Jump, `C` Set Volume, `D` Pattern Break, `E0` Amiga LED Filter, `E1/E2` Fine Porta, `E6` Pattern Loop, `E9` Retrigger, `EA/EB` Fine Vol, `EC` Note Cut, `ED` Note Delay, `EE` Pattern Delay, `F` Speed/BPM.
  - Single-arena PSRAM allocator (`2.5 MB`, with `MEMW` safe stores for ESP32 Rev 1.0 stability).
- **Restyled VGA Interface (`640×480 @ 60 Hz`, 16 colors) & Built-in Skins:**
  - Framed 3-section top control deck (`Sequencer/Transport`, `Sample/Disk`, `Audio/Skin`) + top title banner.
  - **6 built-in skins** persisted in **NVS** (`PROTRACKER 2`, `FASTTRACKER II`, `OCTAMED`, `DARK STUDIO`, `CRT GREEN`, `C64 SID`), each with distinct button geometries (`Amiga3D`, `FT2Steel`, `OctaMedWB`, `ModernLed`, `Terminal`, `C64Keycap`), pixel-art header logos, waveform modes (`Line` / `Filled` / `Dots`), and VU bar styles (`Continuous` / `Segments`). Switch anytime with **`F11`** or the **`SKIN`** button (`LED` and `CUBIC`/`LIN` settings are also saved in NVS).
  - **`F12` Service Menu** (`Cycle Skin`, `Resampling`, `LED Filter`, `New Empty 4-CH Song`, `Reload Demo`, `System & Memory Info`, and **`Reset Board`** to cleanly reboot back into `esp32-MultiBoot-fabgl2`).
  - **Flicker-free** offscreen native-bitmap per-channel **oscilloscopes** + peak-hold **VU meters** (`holdDrawingWhilePainting` atomic batching; click any scope to mute/unmute).
  - 17-row scrollable `FONT_8x14` **pattern view** with color-coded notes, samples, effects, and live jamming / note entry.
- **Built-in Demo & MicroSD `.MOD` Support:**
  - Synthesizes a 4-channel demo song (`AMIGA DREAMWAVE '92`) into PSRAM at startup so playback works without an SD card.
  - Browse `/sdcard/mods/` (or anywhere on MicroSD) to load and save standard `.MOD` files.

## Controls (PS/2 Keyboard & Mouse)

| Input | Action |
| :--- | :--- |
| **`Z S X D C V G B H N J M`** | Lower octave piano notes (`C..B`) |
| **`Q 2 W 3 E R 5 T 6 Y 7 U I`** | Upper octave piano notes (`C..C+1`) |
| **`Enter`** / **`Shift+Enter`** | Play Song / Play Pattern |
| **`Space`** | Toggle `EDIT` mode (or Stop if playing) |
| **`Esc`** | Stop playback |
| **`Up` / `Down` / `PgUp` / `PgDn`** | Move pattern cursor vertically |
| **`Left` / `Right` / `Tab`** | Switch track (`CH1..CH8`) |
| **`Del` / `Backspace`** | Clear note at cursor (`EDIT` mode) |
| **`F1` / `F2`** | Octave down / up (`OCT 1..3`) |
| **`F3` / `F4`** | Previous / next sample (`01..1F`) |
| **`F5`..`F8`** | Mute / unmute visible channels 1..4 |
| **`F9`** | Toggle Amiga A500 LED low-pass filter (saved in NVS) |
| **`F10`** | Open MicroSD `.MOD` file browser |
| **`F11`** | Cycle through 5 built-in UI skins (saved in NVS) |
| **`F12`** | Open Service Menu (`Reset Board`, System Info, New Song, Settings) |

## Building & Running

```bash
source /opt/esp-idf/export.sh
idf.py set-target esp32
idf.py build

# Verify MultiBoot compatibility (< 1920 KB, ESP32, 4 MB DIO)
python3 ../esp32-MultiBoot-fabgl2/analyze_fw.py build

# Flash directly to MultiBoot ota_0 (0xd0000) or standalone
python -m esptool --chip esp32 -p /dev/ttyACM0 -b 460800 write-flash 0xd0000 build/esp32-ModTracker-fabgl2.bin
```
