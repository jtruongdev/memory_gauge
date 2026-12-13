# Memory Gauge

A digital memory gauge for the Digimon Card Game, built on the Waveshare ESP32-S3-Knob-Touch-LCD-1.8. Use it in place of a physical memory gauge: turn the knob to move memory between the two players.

## How it works

- Memory runs from **10** on Player 1's side, through **0**, to **10** on Player 2's side.
- Each knob click moves memory by one. Counter-clockwise moves toward Player 1 and clockwise toward Player 2.
- The ring around the screen shows whose turn it is:
  - **Blue:** Player 1
  - **Red:** Player 2
  - **Half blue, half red:** memory is at 0
- The large white number in the centre is the current memory. There's no player label: the ring colour shows whose memory it is.
- While you turn the knob, a small white number beside the memory shows the total change so far: **+N** on the right when turning clockwise, **-N** on the left when turning counter-clockwise. It disappears 2 seconds after the knob stops.
- The battery icon at the bottom shows the charge level:
  - **3 bars:** high (above 60%)
  - **2 bars:** medium (26–60%)
  - **1 bar, in red:** low (25% or below)
- **Hold the screen for 1.5 seconds** to reset memory to 0 for a new game.

## Hardware

- [Waveshare ESP32-S3-Knob-Touch-LCD-1.8](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8)
- Optional: a 3.7 V Li-ion battery

The board has two chips sharing one USB-C port, and the plug's orientation decides which one you're connected to. This project runs on the **ESP32-S3**. When the ESP32-S3 is connected, it appears as a native USB serial device (`303A:1001`). If you see a CH340 port instead, you're on the other chip: unplug the cable, flip the plug 180°, and plug it back in.

## Building and flashing

You need [PlatformIO](https://platformio.org/), either the VS Code extension or the command-line tool.

```sh
pio run -t upload      # build and flash
pio device monitor     # serial output (115200 baud)
```

The first build downloads the ESP32 toolchain and libraries, which takes a few minutes.

## Configuration

| Setting | Location |
|---|---|
| Knob direction (`KNOB_DIRECTION`) | `src/main.cpp` |
| Reset hold time (`RESET_HOLD_MS`) | `src/main.cpp` |
| Memory range (`MEMORY_LIMIT`) | `src/gauge_ui.h` |
| Player colours | `src/gauge_ui.cpp` |
| Change indicator hide delay (`DELTA_HIDE_MS`) | `src/gauge_ui.cpp` |
| Battery level thresholds (`update_battery`) | `src/gauge_ui.cpp` |

## Project layout

```
src/
  main.cpp          setup and main loop
  gauge_ui.*        screen layout and memory state
  knob.*            rotary knob input
  touch.*           CST816 touch input
  battery.*         battery voltage to percentage
  board_pins.h      pin assignments
  lcd/              display driver
  fonts/            150px digits font
include/lv_conf.h   LVGL configuration
platformio.ini      build settings
```

## Credits

- **Display driver:** `src/lcd/esp_lcd_sh8601.*` is from Espressif (Apache-2.0). The panel init sequence is from Waveshare's demo code.
- **Digits font:** generated from [Montserrat](https://github.com/JulietaUla/Montserrat) Bold (SIL Open Font License 1.1).
- **Graphics library:** [LVGL](https://lvgl.io/) 8.4.

This is a fan-made tool. It is not affiliated with or endorsed by Bandai.
