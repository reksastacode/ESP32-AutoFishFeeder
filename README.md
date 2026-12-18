# ESP32 Auto Fish Feeder

**English** · [Bahasa Indonesia](README.id.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Platform: ESP32](https://img.shields.io/badge/Platform-ESP32-blue.svg)](https://www.espressif.com/en/products/socs/esp32)
[![Arduino](https://img.shields.io/badge/Arduino-IDE%20%7C%20CLI-00979D.svg)](https://www.arduino.cc/)
[![Telegram Bot](https://img.shields.io/badge/Telegram-Bot-26A5E4.svg)](https://core.telegram.org/bots)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](CONTRIBUTING.md)
[![Compile firmware](https://github.com/reksastacode/ESP32-AutoFishFeeder/actions/workflows/compile.yml/badge.svg)](https://github.com/reksastacode/ESP32-AutoFishFeeder/actions/workflows/compile.yml)

An ESP32-based automatic fish feeder with Telegram control, scheduled feeding, water-temperature monitoring, estimated TDS, and food-level sensing. The dispenser is 3D printed, and the whole build is documented from wiring to calibration.

<p align="center">
  <img src="docs/images/prototype.jpg" alt="ESP32 automatic fish feeder prototype" width="760">
</p>

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Screenshots](#screenshots)
- [Hardware](#hardware)
- [Wiring](#wiring)
- [How It Works](#how-it-works)
- [Repository Structure](#repository-structure)
- [Quick Start](#quick-start)
- [Configuration](#configuration)
- [Telegram Bot Setup](#telegram-bot-setup)
- [Telegram Commands](#telegram-commands)
- [Feeding Rules](#feeding-rules)
- [Testing](#testing)
- [Documentation](#documentation)
- [3D-Printed Parts and Credits](#3d-printed-parts-and-credits)
- [Roadmap](#roadmap)
- [Safety and Limitations](#safety-and-limitations)
- [Contributing](#contributing)
- [License](#license)
- [Acknowledgements](#acknowledgements)

## Overview

This project turns an ESP32 Dev Module into a connected fish feeder. A servo moves a slotted rail under a funnel, dropping a measured amount of food into the aquarium. The same controller reads water temperature, estimates TDS, and measures the remaining food level with a time-of-flight sensor.

You can feed the fish with a long button press, through a Telegram bot, or on a schedule. The OLED shows the current readings locally, and the Telegram bot reports them remotely. Schedules and counters are stored in NVS, so they survive a power loss.

The project is a working prototype, not a commercial product. It is meant to be built, modified, and improved.

## Features

- **Telegram control** — feed, check status, and manage schedules from anywhere.
- **Two schedule modes** — feed every N hours, or at up to six fixed times per day.
- **Food-level sensing** — VL53L0X time-of-flight sensor with a calibrated distance table.
- **Water monitoring** — DS18B20 temperature probe and TDS Meter V1.0 analog sensor.
- **Local display** — 128×64 SSD1306 OLED showing temperature, TDS, food level, and Wi-Fi status.
- **Manual control** — long-press the physical button to feed without a phone.
- **Safety interlocks** — 60-second cooldown, 10 feeds/day limit, confirmation for remote feeding, and scheduled feeds blocked when the food container is empty.
- **Audible warning** — passive buzzer beeps before the servo moves.
- **Persistent state** — schedules, last feed time, daily count, and Telegram update offset are stored in NVS.
- **Two firmware sketches** — a production firmware and a bring-up/test sketch for checking each component.

## Screenshots

| Prototype | Aquarium | Dispenser |
| --- | --- | --- |
| ![Prototype](docs/images/prototype.jpg) | ![Aquarium](docs/images/aquarium.jpg) | ![Dispenser](docs/images/mechanism.jpg) |

## Hardware

| Component | Quantity | Notes |
| --- | ---: | --- |
| ESP32 Dev Module | 1 | 30-pin or 38-pin board; Arduino ESP32 core 3.3.12 tested |
| OLED SSD1306 0.96" | 1 | I2C, address `0x3C` or `0x3D` |
| VL53L0X ToF sensor | 1 | **3.3 V only**; address `0x29` |
| DS18B20 waterproof probe | 1 | 4.7 kΩ pull-up between DATA and 3.3 V |
| TDS Meter V1.0 | 1 | Analog output; keep AOUT ≤ 3.3 V |
| SG90 servo | 1 | Powered from 5 V, not 3.3 V |
| Passive buzzer | 1 | 2 kHz tone; series resistor may be needed |
| Push button | 1 | `INPUT_PULLUP`, other leg to GND |
| Electrolytic capacitor 1000 µF | 1 | Across the servo 5 V/GND rail, near the servo |
| Resistor 4.7 kΩ | 1 | DS18B20 pull-up |
| Breadboard and jumpers | 1 set | Or a perfboard build |
| 5 V 3 A power adapter | 1 | Recommended for the servo and ESP32 |

See [`hardware/README.md`](hardware/README.md) for the full bill of materials, power notes, and the perfboard archive.

## Wiring

<p align="center">
  <img src="docs/images/wiring-diagram.png" alt="Wiring diagram for the ESP32 fish feeder" width="760">
</p>

| Function | ESP32 pin | Notes |
| --- | --- | --- |
| I2C SDA | GPIO21 | Shared by OLED and VL53L0X |
| I2C SCL | GPIO22 | Shared by OLED and VL53L0X |
| DS18B20 DATA | GPIO4 | 4.7 kΩ pull-up to 3.3 V |
| TDS AOUT | GPIO34 | Input-only pin, ADC1 |
| Servo signal | GPIO18 | Signal only; power from 5 V |
| Buzzer | GPIO25 | Passive buzzer |
| Button | GPIO27 | Other leg to GND, `INPUT_PULLUP` |

Detailed wiring guides:

- [Breadboard wiring](hardware/wiring/breadboard.md) — the current build.
- [Perfboard wiring](hardware/wiring/perfboard.md) — archived soldered version.
- [Breadboard topology SVG](hardware/wiring/breadboard-topology.svg) and [PNG](hardware/wiring/breadboard-topology.png).

> **Power warning:** the servo must use a stable 5 V supply with a common ground. Do not power it from the ESP32 3.3 V pin. Keep the 1000 µF capacitor close to the servo connector and observe polarity.

## How It Works

```mermaid
flowchart LR
    TG["Telegram Bot API"] <-->|Wi-Fi| ESP32["ESP32 Dev Module"]
    NTP["NTP time"] --> ESP32

    ESP32 --> OLED["OLED SSD1306"]
    ESP32 --> SERVO["Servo SG90"]
    ESP32 --> BUZZER["Passive buzzer"]
    BUTTON["Push button"] --> ESP32

    DS["DS18B20<br/>water temperature"] --> ESP32
    TDS["TDS Meter<br/>estimated TDS"] --> ESP32
    TOF["VL53L0X<br/>food level"] --> ESP32
```

A feeding cycle:

1. The request comes from the button, Telegram, or the scheduler.
2. The firmware checks the cooldown, daily limit, and food level (for scheduled feeds).
3. The buzzer beeps for about two seconds as a warning.
4. The servo moves the rail from the home position to the feed position, holds, then returns.
5. The feed count and last-feed time are saved to NVS.
6. For Telegram and scheduled feeds, Telegram receives a confirmation or an error message. Manual button feeds are logged to Serial.

The firmware polls Telegram every 2.5 seconds, refreshes the OLED every 500 ms, and checks the schedule once per minute. Time comes from NTP in WIB (UTC+7).

## Repository Structure

```text
.
├── .github/                 # CI, issue templates, PR template
├── docs/                    # Design, calibration, troubleshooting, images
│   ├── DESIGN.md
│   ├── CALIBRATION.md
│   ├── TROUBLESHOOTING.md
│   └── images/
├── firmware/
│   ├── pakan_ikan/          # Production firmware
│   └── test_bringup/        # Component bring-up sketch
├── hardware/
│   ├── 3d-print/            # Upstream 3D-print files and credit
│   ├── reference/           # Original project documents
│   └── wiring/              # Breadboard and perfboard guides
├── CHANGELOG.md
├── CONTRIBUTING.md
├── LICENSE
├── README.md
├── README.id.md
├── SECURITY.md
└── THIRD_PARTY_NOTICES.md
```

## Quick Start

### 1. Clone the repository

```bash
git clone https://github.com/reksastacode/ESP32-AutoFishFeeder.git
cd ESP32-AutoFishFeeder
```

### 2. Install the Arduino ESP32 core and libraries

Install **ESP32 by Espressif Systems** in the Arduino IDE, then install these libraries from the Library Manager:

| Library | Tested version |
| --- | --- |
| ESP32 core | 3.3.12 |
| Adafruit SSD1306 | latest |
| Adafruit GFX Library | latest |
| Adafruit_VL53L0X | 1.2.5 |
| OneWire | latest |
| DallasTemperature | latest |
| ESP32Servo | latest |
| UniversalTelegramBot | 1.3.0 |
| ArduinoJson | 7.4.3 |

### 3. Create `config.h`

```powershell
# Windows PowerShell
Copy-Item firmware\pakan_ikan\config.example.h firmware\pakan_ikan\config.h
```

```bash
# Linux / macOS
cp firmware/pakan_ikan/config.example.h firmware/pakan_ikan/config.h
```

Fill in your Wi-Fi credentials, Telegram bot token, and allowed chat ID. `config.h` is ignored by git and must never be committed.

### 4. Upload

1. Open `firmware/pakan_ikan/pakan_ikan.ino` in the Arduino IDE.
2. Select **ESP32 Dev Module** and the correct COM port.
3. Use upload speed 921600 (fall back to 115200 if upload fails).
4. Upload and open the Serial Monitor at **115200 baud**.

Expected boot log:

```text
==========================================
  PAKAN IKAN OTOMATIS + TELEGRAM
  ESP32 + OLED + DS18B20 + TDS + VL53L0X
==========================================
OLED: OK di 0x3C
VL53L0X: OK di 0x29
DS18B20: 1 device.
WiFi: OK, IP 192.168.x.x
```

### 5. Test the hardware first (recommended)

Upload [`firmware/test_bringup/test_bringup.ino`](firmware/test_bringup/test_bringup.ino) before the main firmware. It scans I2C, reads each sensor, tests the buzzer, and moves the servo on demand.

## Configuration

`firmware/pakan_ikan/config.example.h` contains four values:

| Macro | Description |
| --- | --- |
| `WIFI_SSID` | 2.4 GHz Wi-Fi network name |
| `WIFI_PASS` | Wi-Fi password |
| `BOT_TOKEN` | Telegram bot token from BotFather |
| `ALLOWED_CHAT_ID` | Telegram chat ID allowed to control the feeder |

The ESP32 only supports **2.4 GHz Wi-Fi**. Keep the bot token private. If a token is exposed, revoke it with `/revoke` in BotFather and generate a new one.

## Telegram Bot Setup

1. Open [@BotFather](https://t.me/BotFather) and send `/newbot`.
2. Save the bot token.
3. Optional: send `/setcommands` to register the command list from [`firmware/pakan_ikan/README.md`](firmware/pakan_ikan/README.md#3-bot-telegram).
4. Send `/start` to your new bot.
5. Get your chat ID. With the ESP32 **powered off**, open:

   ```text
   https://api.telegram.org/bot<TOKEN>/getUpdates
   ```

   Copy the number in `"chat":{"id":...}` and put it in `ALLOWED_CHAT_ID`.

6. Upload the firmware and send `/status` to the bot.

> If the ESP32 is running while you open `getUpdates` in a browser, Telegram may return `409 Conflict` because both clients are polling the same bot. Power the ESP32 off first.

## Telegram Commands

| Command | Action |
| --- | --- |
| `/start` or `/help` | Show the command list |
| `/status` | Temperature, TDS, food level, Wi-Fi, last feed, next feed |
| `/level` | Food level only |
| `/feed` | Request confirmation (valid for 60 seconds) |
| `/feed confirm` | Execute the feed |
| `/jadwal` | Show the schedule |
| `/interval 6` | Feed every 6 hours (1–24) |
| `/interval off` | Disable interval mode |
| `/harian 07:00` | Add a daily time (maximum 6) |
| `/hapus 07:00` | Remove one daily time |
| `/hapus all` | Remove all daily times |

Interval and daily modes are mutually exclusive. Setting one clears the other.

## Feeding Rules

- Long-press the button for more than 800 ms to feed manually.
- `/feed` must be confirmed with `/feed confirm` within 60 seconds.
- Minimum 60 seconds between feeds.
- Maximum 10 feeds per day (manual + scheduled).
- Scheduled feeds are blocked when the food level is `0%` or the level sensor is invalid.
- Manual feeds are still allowed at `0%`.
- Food level ≤ 10% triggers a Telegram notification once per level change.
- After boot there is a 2-minute grace period before the scheduler becomes active.
- A missed interval feed runs once; missed daily slots are skipped.
- Schedules require NTP time sync. Without it, only manual feeding works.
- The servo is attached only while moving, then detached to prevent jitter.

## Testing

Use the bring-up sketch to verify the hardware before running the main firmware:

| Test | Expected result |
| --- | --- |
| I2C scan (`i`) | OLED at `0x3C`/`0x3D`, VL53L0X at `0x29` |
| Temperature (`d`) | Reasonable water temperature, not `-127 °C` |
| Distance (`v`) | Stable distance in mm |
| TDS (`t`) | Millivolt reading changes when the probe is in water |
| Buzzer (`b`) | Three audible beeps |
| Servo (`s`) | Smooth 0° → 90° → 0° movement |
| Feed test (`f`) | Buzzer warning, then servo cycle |
| Button | Long press triggers a feed |
| Power test | Repeated servo moves do not reset the ESP32 |

Full test procedure: [`firmware/test_bringup/README.md`](firmware/test_bringup/README.md).

## Documentation

| Document | Contents |
| --- | --- |
| [`docs/DESIGN.md`](docs/DESIGN.md) | Original design rationale, architecture, and implementation notes |
| [`docs/CALIBRATION.md`](docs/CALIBRATION.md) | Food-level table, servo angles, TDS notes |
| [`docs/TROUBLESHOOTING.md`](docs/TROUBLESHOOTING.md) | Common hardware, Wi-Fi, Telegram, and sensor problems |
| [`hardware/README.md`](hardware/README.md) | Bill of materials, wiring index, power notes |
| [`firmware/pakan_ikan/README.md`](firmware/pakan_ikan/README.md) | Firmware build, configuration, commands, and behavior |
| [`firmware/test_bringup/README.md`](firmware/test_bringup/README.md) | Component test sketch and serial commands |
| [`hardware/3d-print/README.md`](hardware/3d-print/README.md) | 3D-print files, upstream credit, and print notes |

## 3D-Printed Parts and Credits

The 3D-printed dispenser mechanism is based on the **[itohio/FishFeeder](https://github.com/itohio/FishFeeder)** project by [itohio](https://github.com/itohio), licensed under the **MIT License** (Copyright © 2022 itohio).

The upstream `parts/` directory contains the printable STL files and the FreeCAD source:

- `aqua-feeder-v2-adapter.stl`
- `aqua-feeder-v2-base.stl`
- `aqua-feeder-v2-container.stl`
- `aqua-feeder-v2-gear.stl`
- `aqua-feeder-v2-rail.stl`
- `aqua-feeder-v2.FCStd`

The files are **not mirrored** in this repository. Download them from the upstream repository. This project contributes the ESP32 firmware, wiring documentation, and the integration of the dispenser with an ESP32 Dev Module build.

See [`hardware/3d-print/README.md`](hardware/3d-print/README.md) and [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for details and the full license text.

## Roadmap

- [x] Telegram control and status reporting
- [x] Interval and daily schedules
- [x] Food-level sensing with VL53L0X
- [x] Water temperature and estimated TDS
- [x] Persistent schedules and counters
- [ ] OTA firmware updates
- [ ] Feed history and CSV export
- [ ] Portion presets (small / normal / large)
- [ ] MQTT or Home Assistant integration
- [ ] Optional turbidity sensor
- [ ] Custom PCB and enclosure

## Safety and Limitations

- **TDS is an estimate, not a turbidity measurement.** The TDS Meter estimates dissolved solids from conductivity. It does not measure how cloudy the water is.
- **Food level needs calibration.** The distance table must be adjusted for your container and food type. Uneven food surfaces can cause noisy readings.
- **The servo needs a proper power supply.** Use a regulated 5 V supply with enough current, a common ground, and the 1000 µF capacitor. A weak USB port can cause resets or jitter.
- **Keep electronics dry.** Only the DS18B20 probe and the TDS probe should enter the water. Protect the ESP32, OLED, and sensor boards from splashes.
- **Do not rely on this device for critical care.** Check the feeder regularly and keep a manual feeding plan for vacations or emergencies.
- **Schedules require Wi-Fi and NTP.** Without time sync, scheduled feeding does not run.

## Contributing

Issues and pull requests are welcome. Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) before opening a PR, and never include real Wi-Fi credentials or Telegram tokens in an issue.

If this project helped you, consider giving it a star. It helps other builders find it.

## License

This project is released under the [MIT License](LICENSE).

The 3D-printed design from [itohio/FishFeeder](https://github.com/itohio/FishFeeder) is also MIT licensed. See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

## Acknowledgements

- [itohio/FishFeeder](https://github.com/itohio/FishFeeder) for the 3D-printed dispenser design.
- Adafruit for the SSD1306, GFX, and VL53L0X libraries.
- Paul Stoffregen for OneWire and Miles Burton for DallasTemperature.
- Kevin Harrington / madhephaestus for ESP32Servo.
- Brian Lough for UniversalTelegramBot and Benoit Blanchon for ArduinoJson.
- The Arduino and ESP32 communities for the documentation and examples that made this build possible.

---

**Author:** [ReksAsta](https://github.com/reksastacode) · **Status:** working prototype
