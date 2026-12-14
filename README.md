# Memory Gauge

A digital memory gauge for the Digimon Card Game, built on the Waveshare ESP32-S3-Knob-Touch-LCD-1.8. Use it in place of a physical memory gauge: turn the knob to move memory between the two players.

## How it works

- Memory runs from **10** on Player 1's side, through **0**, to **10** on Player 2's side.
- Each knob click moves memory by one. Counter-clockwise moves toward Player 1 and clockwise toward Player 2.
- The ring around the screen shows whose turn it is:
  - **Blue:** Player 1
  - **Red:** Player 2
  - **Half blue, half red:** memory is at 0
- The large white number in the centre is the current memory.
- Above the number, the gauge shows whose turn it is and that player's turn number, such as **PLAYER 2 / TURN 3**:
  - The turn passes when memory moves onto the other player's side.
  - The turn number counts each player's own turns, so both players have a turn 1, a turn 2 and so on.
  - At the start of a game, it shows **TURN 1** with no player, because the gauge doesn't know who's going first. The first time memory moves onto a player's side, the gauge treats the first player's turn as over: that player is shown with **TURN 1**.
  - One continuous turn of the knob counts as one action. If you overshoot onto the other player's side and turn back before the change indicator disappears, the turn isn't passed.
- While you turn the knob, a small white number beside the memory shows the total change so far: **+N** on the right when turning clockwise, **-N** on the left when turning counter-clockwise. It disappears 2 seconds after the knob stops.
- The battery icon at the bottom shows the charge level:
  - **3 bars:** high (above 60%)
  - **2 bars:** medium (26–60%)
  - **1 bar, in red:** low (25% or below)
  - **Green, with a lightning bolt:** charging
- The charging indicator is a best guess from the battery voltage, because the board's documentation doesn't show a charging signal the ESP32-S3 can read. It can take a few seconds to appear or disappear after you plug in or unplug. It may disappear when the battery is nearly full, and it stays on if the board has no battery connected.
- **Hold the screen for 1.5 seconds** to start a new game: memory goes back to 0 and the turn back to 1.

## Hardware

- [Waveshare ESP32-S3-Knob-Touch-LCD-1.8](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8)
- Optional: a 3.7 V Li-ion battery

The board has two chips sharing one USB-C port, and the plug's orientation decides which one you're connected to. This project runs on the **ESP32-S3**. When the ESP32-S3 is connected, it appears as a native USB serial device (`303A:1001`). If you see a CH340 port instead, you're on the other chip: unplug the cable, flip the plug 180°, and plug it back in.

## Building and flashing

You build the firmware on your computer and copy it to the board over USB-C. The first time takes about 10 minutes, most of it downloading tools. After that, a flash takes under a minute.

### 1. Install PlatformIO

The easiest way is the VS Code extension:

1. Install [Visual Studio Code](https://code.visualstudio.com/).
2. Open the Extensions view (`Ctrl+Shift+X`, or `Cmd+Shift+X` on macOS), search for **PlatformIO IDE**, and install it.
3. Wait for the extension to finish installing its tools, then restart VS Code when it asks you to.

If you'd rather use the command line, install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) instead and use the `pio` commands shown below.

### 2. Get the code

Clone the repository:

```sh
git clone https://github.com/jtruongdev/memory_gauge.git
```

Or, on GitHub, click **Code → Download ZIP** and unzip it.

In VS Code, choose **File → Open Folder** and open the `memory_gauge` folder (the one that contains `platformio.ini`). PlatformIO recognises the project and adds its icon (an ant head) to the left sidebar.

### 3. Connect the board

1. Plug the board into your computer with a USB-C cable. Use a cable that carries data: some cables only charge, and the board won't show up with one of those.
2. Check that you're connected to the ESP32-S3, not the board's second chip (see [Hardware](#hardware)). Run:

   ```sh
   pio device list
   ```

   In VS Code, you can run this in the PlatformIO terminal: click the PlatformIO icon, then **Quick Access → Miscellaneous → New Terminal**.

   You're on the right chip if a port with hardware ID `303A:1001` appears:
   - **Windows:** `COM` followed by a number, such as `COM5`. Device Manager lists it under **Ports** as **USB Serial Device**.
   - **macOS:** `/dev/cu.usbmodem…`
   - **Linux:** `/dev/ttyACM…`

   If you see a **CH340** device instead, unplug the cable, turn the USB-C plug 180°, and plug it back in.

### 4. Build and flash

**In VS Code:** click the PlatformIO icon in the left sidebar, then **Project Tasks → knob-s3 → General → Upload**. You can also click the right-arrow (**→**) button in the blue status bar at the bottom of the window.

**On the command line**, from the project folder:

```sh
pio run -t upload
```

PlatformIO picks the port automatically. If more than one device is connected, name the port, for example:

```sh
pio run -t upload --upload-port COM5
```

The first build downloads the ESP32 toolchain and libraries, so it takes several minutes. Later builds take under a minute. The upload is finished when you see:

```
Hash of data verified.
Hard resetting via RTS pin...
========== [SUCCESS] ==========
```

The board restarts on its own. You should see the half-blue, half-red ring with **0** in the centre.

### 5. Optional: view serial output

To see log messages from the board (useful when something isn't working), open the serial monitor at 115200 baud:

- **VS Code:** **Project Tasks → knob-s3 → General → Monitor**, or the plug icon in the status bar.
- **Command line:** `pio device monitor`

Close the monitor before you flash again: an open monitor keeps the port busy and the upload fails.

### Troubleshooting

| Problem | What to try |
|---|---|
| No port appears | Try a different USB-C cable (it might be charge-only) or a different USB port on your computer. |
| A CH340 port appears instead of `303A:1001` | You're connected to the board's other chip. Turn the USB-C plug 180° and plug it back in. |
| `Could not open port`, `Access is denied` or `port is busy` | Another program is using the port. Close any serial monitor (in VS Code, PlatformIO, the Arduino IDE or another terminal), then try again. |
| `Failed to connect to ESP32-S3` or the upload stalls at `Connecting...` | Put the board into download mode by hand: hold the **BOOT** button, plug in the USB cable, then release **BOOT**. Flash again, then unplug and replug the board to start the new firmware. The [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8) shows where the button is. |
| Windows: the upload hangs, or fails with `UnicodeEncodeError: 'charmap' codec` | The upload tool's progress output can't be displayed in your terminal's text encoding. Set `PYTHONUTF8=1` before running the upload: `$env:PYTHONUTF8 = "1"` in PowerShell, or `export PYTHONUTF8=1` in Git Bash. |
| Linux: `Permission denied` on `/dev/ttyACM0` | Add yourself to the `dialout` group (`sudo usermod -aG dialout $USER`), then log out and back in. |
| The build fails while downloading packages | Check your internet connection and run the upload again. PlatformIO picks up where it left off. |

## Configuration

| Setting | Location |
|---|---|
| Knob direction (`KNOB_DIRECTION`) | `src/main.cpp` |
| Reset hold time (`RESET_HOLD_MS`) | `src/main.cpp` |
| Memory range (`MEMORY_LIMIT`) | `src/gauge_ui.h` |
| Player colours | `src/gauge_ui.cpp` |
| Change indicator hide delay (`DELTA_HIDE_MS`) | `src/gauge_ui.cpp` |
| Battery level thresholds (`update_battery`) | `src/gauge_ui.cpp` |
| Charging detection thresholds | `src/battery.cpp` |

## Project layout

```
src/
  main.cpp          setup and main loop
  gauge_ui.*        screen layout and memory state
  knob.*            rotary knob input
  touch.*           CST816 touch input
  battery.*         battery voltage, percentage and charging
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
