# Troubleshooting

This guide covers the most common hardware, Wi-Fi, Telegram, and scheduler problems. Start with the bring-up sketch in [`firmware/test_bringup/`](../firmware/test_bringup/README.md) when a component is not responding.

## First Checks

1. Confirm the board is **ESP32 Dev Module** and the Serial Monitor is at **115200 baud**.
2. Confirm the sketch compiled for the same pin map used by your wiring.
3. Confirm all modules share a common ground with the ESP32.
4. Check that `firmware/pakan_ikan/config.h` exists and is filled in (for the main firmware).
5. Remove the servo or rail before testing if the mechanism is jammed.

## OLED Is Not Detected

- Check OLED VCC on **3.3 V** and GND on GND.
- Check SDA to **GPIO21** and SCL to **GPIO22**. Do not swap them.
- The firmware tries addresses `0x3C` and `0x3D`. Confirm which address appears in the I2C scan (`i` in the bring-up sketch).
- Make sure the module is an I2C OLED, not an SPI display.
- Keep the I2C wires short and away from the servo wires.
- If the scan finds the OLED but nothing appears, check the display orientation and contrast in the sketch.

## VL53L0X Not Detected or Distance Fails

- Power the VL53L0X from **3.3 V only**, never 5 V.
- Check GND, SDA (GPIO21), and SCL (GPIO22).
- If the module has an `XSHUT` pin, connect it to **3.3 V**, not GND.
- Confirm `0x29` appears in the I2C scan (`i`).
- Press `v` in the bring-up sketch. If the result is `out of range`, point the sensor at an object about 5–50 cm away.
- Keep I2C wires short and separate from servo wiring.
- If the level is always 0% or always 100%, the distance table needs calibration. See [`CALIBRATION.md`](CALIBRATION.md#1-food-level-vl53l0x).

## Level Reading Is Noisy or Wrong

- The food surface may be uneven. Smooth it or move the sensor so it points at a representative spot.
- The VL53L0X field of view is narrow; make sure it is aimed into the container, not at a wall.
- If the full container is too close to the sensor, the reading can be unreliable. Aim for at least about 40 mm from a full surface.
- Dust or powder on the sensor window can cause errors; clean it gently.
- Adjust `LEVEL_TABLE[]` for your container. The firmware uses a median of 5 samples and requires 3 stable readings before changing the display.
- Five failed readings mark the level invalid (`--`), which is not the same as 0%.

## DS18B20 Reads -127 °C or `--`

- Check VCC (3.3 V), GND, and DATA (**GPIO4**).
- A **4.7 kΩ pull-up between DATA and 3.3 V** is required. It must not be in series with DATA and must not go to GND.
- Two 10 kΩ resistors in parallel (5 kΩ) can work as a substitute pull-up if you have no 4.7 kΩ resistor.
- For a probe with a terminal block, verify the wire colors: red = VCC, black = GND, yellow/white = DATA.
- Try a shorter cable.
- Press `d` in the bring-up sketch to read the sensor on demand.

## TDS Is Always 0 or Maxed Out

- Check `AOUT` to **GPIO34**.
- Check TDS module VCC and GND. The default module supply is **3.3 V**.
- Keep `AOUT` at or below **3.3 V**. Never connect a 5 V output to the ESP32 ADC.
- Make sure the probe is in the water, not the module board.
- Move the TDS wire away from the servo and buzzer wiring to reduce noise.
- Press `t` in the bring-up sketch and confirm the millivolt value changes when the probe enters water.
- Without a calibration solution, expect only an estimate.

## Servo Does Not Move

1. Press `s` in the bring-up sketch and check the Serial Monitor. It should report that the servo is attached and the PWM frequency should be 50 Hz.
2. If `attached=TIDAK`, check the signal wire on **GPIO18**.
3. If PWM frequency is not 50 Hz, the LEDC timer is conflicting. Re-upload the latest sketch; the buzzer uses LEDC channel 15 and releases it after beeping.
4. Check the servo wire order: brown/black = GND, red = 5 V, orange/yellow = signal GPIO18.
5. Confirm the red wire goes to **5 V**, not 3.3 V.
6. Confirm the servo GND and ESP32 GND are connected.
7. Check the 1000 µF capacitor polarity. If it is reversed, disconnect power immediately.
8. Power the servo from a 5 V adapter, not directly from a weak computer USB port.
9. With power off, try turning the servo horn by hand. If it is stuck, the gear or mechanism is jammed.

## Servo Jitters or ESP32 Resets

- Check the servo and ESP32 share a common ground.
- Check the 1000 µF capacitor polarity and place it close to the servo connector.
- Use a thicker, shorter USB cable or a dedicated 5 V supply.
- Test with `s` (slow, safe movement) instead of `x` (180° travel).
- If resets continue, power the servo from a separate regulated 5 V supply with a common ground.
- Make sure the rail is not hitting the funnel or container walls at either end of travel.

## Buzzer Does Not Sound

- Check buzzer polarity. A passive buzzer is required for the 2 kHz tone.
- If the buzzer is magnetic, add a **220 Ω resistor in series**.
- Check the jumper to **GPIO25**.
- Test with `b` in the bring-up sketch. A working buzzer produces three beeps.
- A buzzer that is active instead of passive may behave differently; replace it with a passive buzzer for the intended warning sound.

## Button Always Reads Pressed

- A 4-pin tactile button has two pairs of internally connected legs. Use two **diagonal** legs.
- Connect one leg to **GPIO27** and the other to GND.
- The firmware uses `INPUT_PULLUP`, so no external pull-up is needed.
- The main firmware feeds on a long press of more than 800 ms; a short press only prints a message to Serial.

## Wi-Fi Does Not Connect

- ESP32 supports **2.4 GHz Wi-Fi only**. A 5 GHz-only SSID will not work.
- Check `WIFI_SSID` and `WIFI_PASS` in `config.h` for typos and case.
- The firmware retries every 15 seconds; open Serial Monitor and look for `WiFi: mencoba ulang...`.
- Check the router's DHCP pool and client isolation settings.
- Move the ESP32 closer to the access point during testing.
- If `config.h` still contains `ISI_SSID` or `ISI_TOKEN`, the boot log prints a placeholder warning.

## Telegram Does Not Respond

- Confirm `BOT_TOKEN` and `ALLOWED_CHAT_ID` are filled in `config.h`.
- Confirm the ESP32 is connected to Wi-Fi and NTP has synced. Telegram TLS needs a valid clock.
- Send `/start` to the bot, then `/status`.
- If another client (a browser or a second script) is polling `getUpdates`, Telegram returns `409 Conflict`. Power the ESP32 off while reading `getUpdates`.
- Confirm messages come from the allowed chat. Other chats receive `Chat ini tidak diizinkan.`
- The firmware prints `Telegram: getMe gagal (waktu ..., WiFi ..., RSSI ..., heap ...)` every few seconds when `getMe` fails. Read the reason in that log.
- If `getMe` succeeds but commands are ignored, check that the bot username/token matches the bot you are messaging.
- After a firmware update, saved Telegram update offset can skip old messages; new messages should still arrive.

## Scheduled Feeding Does Not Run

- **Time sync:** schedules require a valid NTP time. Check `/status` for the current time and next feed. Without NTP sync, only manual feeds work.
- **Boot grace:** after power-on, the scheduler waits 120 seconds (`BOOT_GRACE_MS`) before running.
- **Mode:** interval and daily modes are mutually exclusive. Setting `/interval 6` clears daily times; `/harian 07:00` clears interval mode.
- **Food level:** scheduled feeding is blocked when the level is 0% or invalid. Manual feeding still works.
- **Daily limit:** at most 10 feeds per day (manual + scheduled).
- **Missed intervals:** an interval feed runs once when due; missed daily slots are skipped.
- **Retry limit:** schedule attempts are rate-limited to one per 30 minutes. In interval mode a failed feed can retry after 30 minutes; in daily mode a missed minute is skipped.

## Feed Command Is Rejected

| Message | Cause | Fix |
| --- | --- | --- |
| `Tunggu ... detik sebelum feed lagi.` | 60-second cooldown | Wait for the cooldown |
| `Batas 10 feed/hari sudah tercapai.` | Daily limit reached | Wait for the next day |
| `Pakan habis (0%), feed terjadwal dibatalkan.` | Scheduled feed at 0% | Refill the container |
| `Level pakan tidak terbaca, feed terjadwal dibatalkan.` | Scheduled feed with invalid level | Check VL53L0X |
| `Tidak ada permintaan feed yang aktif...` | `/feed confirm` without a fresh `/feed` | Send `/feed` first, then confirm within 60 seconds |
| `Servo gagal di-attach.` | Servo attach failed | Check GPIO18, power, and sketch |

## Reset Saved State (NVS)

Schedules, feed counters, and the Telegram update offset are stored in NVS. To clear everything, erase the flash with `esptool`:

```bash
esptool.py --chip esp32 --port <PORT> erase_flash
```

Then upload the firmware again. This removes saved schedules and counters.

## Collecting a Useful Log

When opening an issue, include:

- Board and ESP32 core version.
- Serial Monitor output from boot through the failure.
- What you expected and what happened.
- Steps to reproduce.
- Which tests from the bring-up sketch pass or fail.

**Remove Wi-Fi passwords, Telegram bot tokens, chat IDs, and public IP addresses from logs before posting.**
