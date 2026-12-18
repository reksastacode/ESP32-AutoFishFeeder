# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Planned

- OTA firmware updates.
- Feed history and CSV export.
- Portion presets.
- MQTT or Home Assistant integration.
- Optional turbidity sensor.
- Custom PCB and enclosure.

## [1.0.0] - 2026-12-18

### Added

- ESP32 firmware for automatic fish feeding with Telegram control.
- OLED status display for temperature, estimated TDS, food level, and Wi-Fi.
- VL53L0X food-level measurement with a calibrated distance table and median filtering.
- DS18B20 water-temperature measurement and TDS Meter V1.0 analog reading.
- Servo-driven dispenser with buzzer warning before movement.
- Manual button feed via long press.
- Telegram commands for status, feeding, interval schedules, and daily schedules.
- Persistent schedules, feed counters, and Telegram update offset in NVS.
- Safety limits: 60-second cooldown, 10 feeds/day, scheduled-feed block at 0% food, and 2-minute boot grace period.
- Bring-up sketch for I2C scan, sensors, buzzer, servo, button, and feed testing.
- Breadboard and perfboard wiring documentation with diagrams.
- Original project design document.
- 3D-print credit for [itohio/FishFeeder](https://github.com/itohio/FishFeeder) (MIT License).
- Project documentation: contribution guide, security policy, code of conduct, third-party notices, issue templates, and CI compile workflow.
