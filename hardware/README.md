# Hardware

This folder documents the physical build of **ESP32 Auto Fish Feeder**: bill of materials, pin map, wiring guides, and the 3D-printed dispenser.

## Bill of Materials

| Component | Quantity | Notes |
| --- | ---: | --- |
| ESP32 Dev Module | 1 | 30-pin or 38-pin board; tested with Arduino ESP32 core 3.3.12 |
| OLED SSD1306 0.96" | 1 | I2C, 128×64, address `0x3C` or `0x3D` |
| VL53L0X time-of-flight sensor | 1 | 3.3 V only, address `0x29` |
| DS18B20 waterproof probe | 1 | With 4.7 kΩ pull-up resistor |
| TDS Meter V1.0 | 1 | Analog output, 3.3 V default |
| SG90 micro servo | 1 | 5 V supply |
| Passive buzzer | 1 | 2 kHz tone |
| Tactile push button | 1 | 4-pin, two diagonal legs used |
| Electrolytic capacitor 1000 µF | 1 | Across servo 5 V and GND, near the servo |
| Resistor 4.7 kΩ | 1 | DS18B20 DATA pull-up to 3.3 V |
| Resistor 220 Ω (optional) | 1 | Series resistor for a magnetic buzzer |
| Breadboard and jumper wires | 1 set | For the breadboard build |
| Perfboard and headers (alternative) | — | For the archived soldered build |
| Regulated 5 V 3 A adapter | 1 | Recommended for the servo and ESP32 |
| 3D-printed dispenser parts | 1 set | From [itohio/FishFeeder](https://github.com/itohio/FishFeeder), see [`3d-print/README.md`](3d-print/README.md) |

## Pin Map

| Function | ESP32 pin | Connected to | Notes |
| --- | --- | --- | --- |
| I2C SDA | GPIO21 | OLED SDA, VL53L0X SDA | Shared I2C bus, 3.3 V |
| I2C SCL | GPIO22 | OLED SCL, VL53L0X SCL | Shared I2C bus, 3.3 V |
| DS18B20 DATA | GPIO4 | DS18B20 DATA | 4.7 kΩ pull-up to 3.3 V |
| TDS analog | GPIO34 | TDS AOUT | Input-only, ADC1 |
| Servo signal | GPIO18 | SG90 signal | Signal only; servo power from 5 V |
| Buzzer | GPIO25 | Passive buzzer + | − to GND |
| Button | GPIO27 | Button leg 1 | Leg 2 to GND, `INPUT_PULLUP` |

## Power and Safety

- Power the servo from **5 V**, never from the ESP32 3.3 V pin.
- Connect the servo supply ground and ESP32 ground together (common ground).
- Place the **1000 µF** capacitor across 5 V and GND as close as possible to the servo connector. The striped side is negative.
- Use a regulated 5 V supply with enough current. A weak USB port can cause servo jitter and ESP32 resets.
- Power the VL53L0X from **3.3 V only**. Connect `XSHUT` to 3.3 V if present, never to GND.
- Keep TDS `AOUT` at or below **3.3 V**. Do not connect a 5 V analog output to the ESP32.
- Only the DS18B20 probe and the TDS probe may enter water. Keep the ESP32, OLED, and sensor boards dry.
- Check every connection with power off before connecting the adapter.

## Wiring Guides

| Guide | Description |
| --- | --- |
| [`wiring/breadboard.md`](wiring/breadboard.md) | Current build: breadboard layout, rail plan, and bring-up order |
| [`wiring/perfboard.md`](wiring/perfboard.md) | Archived soldered perfboard version |
| [`wiring/breadboard-topology.svg`](wiring/breadboard-topology.svg) | Breadboard topology diagram (SVG) |
| [`wiring/breadboard-topology.png`](wiring/breadboard-topology.png) | Breadboard topology diagram (PNG) |
| [`wiring/perfboard-wiring.svg`](wiring/perfboard-wiring.svg) | Perfboard wiring diagram (SVG) |
| [`wiring/perfboard-wiring.png`](wiring/perfboard-wiring.png) | Perfboard wiring diagram (PNG) |
| [`../docs/images/wiring-diagram.png`](../docs/images/wiring-diagram.png) | Visual component wiring diagram |

## 3D-Printed Dispenser

The dispenser mechanism is based on the **[itohio/FishFeeder](https://github.com/itohio/FishFeeder)** project (MIT License, Copyright © 2022 itohio). The upstream STL and FreeCAD files are not mirrored in this repository.

- Parts list and credit: [`3d-print/README.md`](3d-print/README.md)
- License and notices: [`../THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md)

## Original Reference Documents

The `reference/` folder keeps the original project documents in `.docx` format:

- [`reference/komponen-utama.docx`](reference/komponen-utama.docx) — main components
- [`reference/tabel-koneksi-pin.docx`](reference/tabel-koneksi-pin.docx) — pin connection table

The Markdown guides above are the primary, up-to-date reference for this build.
