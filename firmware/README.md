# Firmware

Two Arduino sketches live in this folder:

| Sketch | Purpose | Guide |
| --- | --- | --- |
| [`pakan_ikan/pakan_ikan.ino`](pakan_ikan/pakan_ikan.ino) | Main firmware: sensors, OLED, Telegram bot, schedules, servo, buzzer, button | [`pakan_ikan/README.md`](pakan_ikan/README.md) |
| [`test_bringup/test_bringup.ino`](test_bringup/test_bringup.ino) | Component bring-up test: I2C scan, each sensor, buzzer, servo, button, feed test | [`test_bringup/README.md`](test_bringup/README.md) |

## Main Firmware

The production sketch controls the feeder. It reads the DS18B20, TDS meter, and VL53L0X; updates the OLED; polls Telegram; checks the schedule; and drives the servo and buzzer.

Before uploading, create `pakan_ikan/config.h` from `pakan_ikan/config.example.h` and fill in your Wi-Fi and Telegram credentials. The file is ignored by git.

## Libraries

| Library | Version tested |
| --- | --- |
| ESP32 core (Espressif Systems) | 3.3.12 |
| Adafruit SSD1306 | latest |
| Adafruit GFX Library | latest |
| Adafruit VL53L0X | 1.2.5 |
| OneWire | latest |
| DallasTemperature | latest |
| ESP32Servo | latest |
| UniversalTelegramBot | 1.3.0 |
| ArduinoJson | 7.4.3 |

## Board Settings

- Board: **ESP32 Dev Module**
- Upload speed: 921600 (fall back to 115200 if needed)
- Flash frequency: 80 MHz
- PSRAM: Disabled
- Partition scheme: Default
- Serial Monitor: **115200 baud**

## Compile With Arduino CLI

```bash
arduino-cli core install esp32:esp32 \
  --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json

arduino-cli lib install "Adafruit SSD1306" "Adafruit GFX Library" \
  "Adafruit VL53L0X" "OneWire" "DallasTemperature" "ESP32Servo" \
  "UniversalTelegramBot" "ArduinoJson"

cp pakan_ikan/config.example.h pakan_ikan/config.h
arduino-cli compile --fqbn esp32:esp32:esp32 pakan_ikan
arduino-cli compile --fqbn esp32:esp32:esp32 test_bringup
```

## Continuous Integration

The GitHub Actions workflow in [`.github/workflows/compile.yml`](../.github/workflows/compile.yml) installs the ESP32 core and libraries, copies `config.example.h` to `config.h`, and compiles both sketches on every push and pull request that touches `firmware/`.

## Related Documentation

- [Repository README](../README.md)
- [Hardware overview](../hardware/README.md)
- [Calibration guide](../docs/CALIBRATION.md)
- [Troubleshooting](../docs/TROUBLESHOOTING.md)
- [Design document](../docs/DESIGN.md)
