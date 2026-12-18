# Calibration Guide

This guide explains the calibration points in the firmware, the values currently used, and how to adjust them for your build.

## 1. Food Level (VL53L0X)

The food level is not computed from a formula. It is read from a lookup table that maps distance in millimetres to a percentage.

### Current table

From [`firmware/pakan_ikan/pakan_ikan.ino`](../firmware/pakan_ikan/pakan_ikan.ino):

```cpp
const LevelStep LEVEL_TABLE[] = {
  { 85,   0 },
  { 78,  10 },
  { 68,  25 },
  { 55,  50 },
  { 45,  75 },
  { 40,  85 },
  {  0, 100 },
};
```

The table is read from the largest distance down. A distance of 85 mm or more gives 0%. A distance below 40 mm gives 100%.

| Distance (mm) | Level |
| ---: | ---: |
| ≥ 85 | 0% |
| 78–84 | 10% |
| 68–77 | 25% |
| 55–67 | 50% |
| 45–54 | 75% |
| 40–44 | 85% |
| < 40 | 100% |

### How to calibrate

1. Empty the food container and let the food surface settle. Record the distance with the bring-up sketch (`v`) or the Serial Monitor.
2. Fill the container to the normal maximum level. Record the distance.
3. Fill at two or three intermediate levels and record each distance.
4. Edit `LEVEL_TABLE[]` so each entry matches your container. Keep entries ordered from the largest distance to the smallest.
5. Upload again and compare `/level` or the OLED with the actual amount of food.

Notes:

- The sensor must point at the food surface. Keep the sensor at least about 40 mm from the full surface when possible; readings that are too close are less reliable.
- Uneven food, dust, and reflections from the container walls can cause noise. The firmware takes a median of 5 samples and only changes the displayed level after 3 consecutive stable readings.
- The level becomes invalid (`--`) after 5 failed readings. An invalid level is not treated as 0%.
- Scheduled feeding is blocked when the level is 0% or invalid. Manual feeding is still allowed.

### Timing constants

| Constant | Value | Meaning |
| --- | ---: | --- |
| `TOF_READ_MS` | 200 ms | Delay between distance measurements |
| `LEVEL_SAMPLES` | 5 | Number of samples in the median |
| `LEVEL_STABLE_READS` | 3 | Stable readings before the level changes |
| `LEVEL_INVALID_READS` | 5 | Failed readings before the level is invalid |

## 2. Water Temperature (DS18B20)

- The firmware uses 12-bit resolution and requests a new conversion every 750 ms.
- A reading is used only when it is between -50 °C and 100 °C and is not `DEVICE_DISCONNECTED_C`.
- Invalid readings display `--`.
- The sensor needs a **4.7 kΩ pull-up between DATA and 3.3 V**. Do not put the resistor in series with DATA.

To verify the sensor, press `d` in the bring-up sketch. A reading of `-127 °C` means the sensor is not responding.

## 3. TDS Meter V1.0

The TDS reading is an **estimate** based on an analog voltage. It is not a turbidity measurement.

### Firmware behavior

- ADC resolution: 12-bit, attenuation `ADC_11db`.
- Each update takes 15 analog samples and uses the median millivolt value.
- Temperature compensation uses the latest DS18B20 reading (or 25 °C when temperature is unavailable):

```cpp
float compensationCoefficient = 1.0 + 0.02 * (tempC - 25.0);
float compensationVoltage = voltage / compensationCoefficient;

float tds = (133.42 * pow(compensationVoltage, 3)
           - 255.86 * pow(compensationVoltage, 2)
           + 857.39 * compensationVoltage) * 0.5;
```

- The result is clamped to 0–5000 ppm.
- Updates run every 2 seconds.

### Calibration notes

- Use a TDS calibration solution compatible with your module for accurate readings.
- Keep `AOUT` at or below 3.3 V. The firmware assumes a 3.3 V-safe analog output.
- The probe must be in the water; keep the electronics board dry.
- A high TDS value means more dissolved solids, not that the water is cloudy.

## 4. Servo Angles (SG90)

Constants in the main firmware:

| Constant | Value | Meaning |
| --- | ---: | --- |
| `SERVO_MIN_US` | 544 µs | Minimum pulse width |
| `SERVO_MAX_US` | 2400 µs | Maximum pulse width |
| `SERVO_HOME_DEG` | 0° | Rail return position |
| `SERVO_FEED_DEG` | 65° | Rail feed position |
| `SERVO_HOLD_MS` | 800 ms | Hold time at the feed position |

The servo is attached only during a feed and detached afterward. Before moving the rail, make sure it does not hit the funnel walls at either position.

### Adjusting the stroke

1. Remove the rail or disconnect the servo horn so the mechanism can move freely.
2. Use the bring-up sketch command `s` (0° → 90° → 0°) for a safe test.
3. Set `SERVO_FEED_DEG` in the main firmware to the angle that moves the rail far enough to release food, without hitting the end stops.
4. Test with the actual food type and measure the amount dispensed. Repeat the test several times.
5. Do not use the bring-up command `x` (0° → 180° → 0°) while the mechanism is attached; it is for free-servo testing only.

The amount of food per feed depends on the rail geometry, hole size, food size, and servo stroke. It cannot be calculated from the angle alone.

## 5. Time, Timezone, and Schedules

- Timezone: **WIB (UTC+7)**, configured with `configTzTime("WIB-7", "pool.ntp.org", "time.google.com")`.
- NTP must sync before schedules run. A valid clock is checked with `time(nullptr) > 1700000000`.
- After boot there is a 120-second grace period (`BOOT_GRACE_MS`) before the scheduler is active.
- Interval mode and daily mode are mutually exclusive.
- Interval mode: the first feed sets the interval reference if no feed time is stored. A missed interval runs once when allowed.
- Daily mode: up to 6 slots (`MAX_DAILY_SLOTS`). Missed slots are skipped.
- Schedule attempts are rate-limited by `SCHEDULE_RETRY_MS` (30 minutes). In interval mode a failed feed can retry after 30 minutes; in daily mode a missed minute is skipped.

## 6. Limits and Cooldowns

| Constant | Value | Meaning |
| --- | ---: | --- |
| `FEED_COOLDOWN_MS` | 60 s | Minimum time between feeds |
| `MAX_FEED_PER_DAY` | 10 | Daily feed limit, manual and scheduled combined |
| `CONFIRM_WINDOW_MS` | 60 s | Window to confirm `/feed` |
| `BOT_POLL_MS` | 2.5 s | Telegram polling interval |
| `DEBOUNCE_MS` | 50 ms | Button debounce |
| `LONG_PRESS_MS` | 800 ms | Long press for manual feed |
| `WIFI_RETRY_MS` | 15 s | Wi-Fi reconnect retry |
