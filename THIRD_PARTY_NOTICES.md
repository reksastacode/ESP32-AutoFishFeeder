# Third-Party Notices

This project uses or derives from the following third-party work.

## FishFeeder — 3D-printed dispenser design

- **Source:** <https://github.com/itohio/FishFeeder>
- **Author:** [itohio](https://github.com/itohio)
- **License:** MIT
- **Copyright:** Copyright (c) 2022 itohio
- **Used for:** the 3D-printed dispenser mechanism. The upstream `parts/` directory contains the STL and FreeCAD files (`aqua-feeder-v2-adapter.stl`, `aqua-feeder-v2-base.stl`, `aqua-feeder-v2-container.stl`, `aqua-feeder-v2-gear.stl`, `aqua-feeder-v2-rail.stl`, and `aqua-feeder-v2.FCStd`).

The STL/FreeCAD files are **not mirrored** in this repository. Download them from the upstream repository and follow its license. This repository contains the ESP32 firmware, wiring documentation, and the integration of the dispenser with this build.

The upstream project is an automatic fish feeder built around the M5StickC and TinyGo. This project uses an ESP32 Dev Module and an Arduino firmware, so the electronics and enclosure integration differ from upstream.

### MIT License — itohio/FishFeeder

```text
MIT License

Copyright (c) 2022 itohio

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Arduino libraries

The firmware depends on third-party Arduino libraries that are installed separately and are not bundled in this repository:

| Library | Purpose |
|---|---|
| [Adafruit SSD1306](https://github.com/adafruit/Adafruit_SSD1306) | OLED display driver |
| [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library) | Graphics primitives |
| [Adafruit_VL53L0X](https://github.com/adafruit/Adafruit_VL53L0X) | Time-of-flight distance sensor |
| [OneWire](https://github.com/PaulStoffregen/OneWire) | 1-Wire bus |
| [DallasTemperature](https://github.com/milesburton/Arduino-Temperature-Control-Library) | DS18B20 temperature sensor |
| [ESP32Servo](https://github.com/madhephaestus/ESP32Servo) | Servo control for ESP32 |
| [UniversalTelegramBot](https://github.com/witnessmenow/Universal-Arduino-Telegram-Bot) | Telegram Bot API |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | JSON serialization |

Refer to each library's repository for its license and version requirements.

## Tools

- The visual wiring diagram in [`docs/images/wiring-diagram.png`](docs/images/wiring-diagram.png) was created with [CirKit Designer](https://www.cirkitdesigner.com/).
- The original design document in [`docs/DESIGN.md`](docs/DESIGN.md) is part of this project.
