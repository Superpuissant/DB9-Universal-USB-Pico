# 🕹️ DB9 Universal USB Adapter (Raspberry Pi Pico)

Ultra-low latency (1000 Hz) USB HID adapter powered by the **Raspberry Pi Pico (RP2040)**, allowing you to connect classic **DB9 (DE-9)** retro joysticks and gamepads to PC, Mac, Linux, Raspberry Pi (Recalbox / Batocera), and MiSTer FPGA.

## ✨ Features
* **Automatic Detection & Manual Override**: Automatically detects the connected controller (`[AUTO]`) or lets you cycle through modes manually (`[MAN]`) using a momentary push button.
* **Wide System Compatibility**:
  * Atari 2600 / 7800, Commodore 64 / Amiga (1-button & 2-button joysticks)
  * Amstrad CPC (2-button joysticks, with safe bi-directional handling on Pin 7)
  * Sega Master System
  * Sega Mega Drive / Genesis (3-button & 6-button gamepads)
* **Real-Time OLED Visualizer (128×64 I2C)**: Displays the active mode along with live graphical feedback for the D-pad and pressed buttons.
* **Dual HID Output**: Simultaneously outputs analog **X/Y axes** and a digital **D-Pad (Hat Switch)** for 100% compatibility across all emulators and modern games.

## 🛠️ Bill of Materials (BOM)
* 1× **Raspberry Pi Pico** (or compatible RP2040 clone)
* 1× **DB9 (DE-9) Male** solder-cup connector
* 1× **0.96" or 0.91" I2C OLED Display (128×64, SSD1306 driver)**
* 1× **Momentary push button** (for manual mode switching)

## 🔌 Wiring Diagram

| Component | Source Pin | Pico GPIO | Physical Pin | Function |
| :--- | :---: | :---: | :---: | :--- |
| **OLED I2C** | SDA | `GP0` | Pin 1 | I2C Data |
| **OLED I2C** | SCL | `GP1` | Pin 2 | I2C Clock |
| **OLED I2C** | GND | `GND` | Pin 3 | Display Ground |
| **OLED I2C** | VCC | `3V3 OUT` | Pin 36 | 3.3V Power |
| **DB9 Male** | Pin 1 | `GP2` | Pin 4 | Up / Button Z |
| **DB9 Male** | Pin 2 | `GP3` | Pin 5 | Down / Button Y |
| **DB9 Male** | Pin 3 | `GP5` | Pin 7 | Left / Button X |
| **DB9 Male** | Pin 4 | `GP4` | Pin 6 | Right / Mode Button |
| **DB9 Male** | Pin 5 | `3V3 OUT` | Pin 36 | 3.3V Power (Mega Drive) |
| **DB9 Male** | Pin 6 | `GP6` | Pin 9 | Button 1 / B / A |
| **DB9 Male** | Pin 7 | `GP8` | Pin 11 | MD Select / Amstrad Button 2 |
| **DB9 Male** | Pin 8 | `GND` | Pin 8 | Controller Ground |
| **DB9 Male** | Pin 9 | `GP7` | Pin 10 | Button 2 / C / Start |
| **Mode Button** | Leg 1 | `GP14` | Pin 19 | Mode Switch |
| **Mode Button** | Leg 2 | `GND` | Pin 18 | Button Ground |

### DB9 Male Pinout (Rear View / Solder Side)
```text
  _________________________
  \  5    4    3    2    1  /   <-- Wider edge on top
   \   9    8    7    6    /
    \_____________________/
```

## 🚀 Quick Install (Pre-compiled Firmware)
1. Download the latest `.uf2` file from the **Releases** section on the right.
2. Hold down the **BOOTSEL** button on your Raspberry Pi Pico while plugging it into your computer via USB.
3. Drag and drop the `.uf2` file onto the `RPI-RP2` mass storage drive. The Pico will reboot immediately and be ready to use.

## 💻 Building from Source (Arduino IDE)
1. Open **File > Preferences** in Arduino IDE and add the following URL to *Additional boards manager URLs*:
   ```text
   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`
   ```
2. Open **Tools > Board > Boards Manager**, search for `rp2040`, and install **Raspberry Pi Pico/RP2040** by *Earle F. Philhower, III*.
3. Open **Sketch > Include Library > Manage Libraries**, and install **Adafruit SSD1306** and **Adafruit GFX Library**.
4. Select **Tools > Board > Raspberry Pi RP2040 Boards > Raspberry Pi Pico** and upload `DB9_Universal_OLED_Pico.ino`.

## 🙏 Credits & Acknowledgments
* Multiplexed Sega Genesis/Mega Drive auto-detection logic inspired by MickGyver's [DaemonBite-Retro-Controllers-USB](https://github.com) project.
