# Pakan Ikan Otomatis — Firmware Utama

> Bagian dari [ESP32 Auto Fish Feeder](../../README.md) · [Dokumentasi hardware](../../hardware/README.md) · [Kalibrasi](../../docs/CALIBRATION.md) · [Troubleshooting](../../docs/TROUBLESHOOTING.md)

ESP32 Dev Module + OLED SSD1306 + DS18B20 + TDS Meter + VL53L0X + SG90 + tombol + buzzer.
Kontrol lokal lewat tombol, kontrol jarak jauh lewat Telegram.

## 1. Library

Terpasang di Arduino IDE:

| Library | Versi diuji |
|---|---|
| ESP32 core | 3.3.12 |
| Adafruit SSD1306 + GFX | - |
| Adafruit VL53L0X | 1.2.5 |
| OneWire + DallasTemperature | - |
| ESP32Servo | - |
| UniversalTelegramBot | 1.3.0 |
| ArduinoJson | 7.4.3 |

## 2. config.h

```powershell
# Windows PowerShell
Copy-Item firmware\pakan_ikan\config.example.h firmware\pakan_ikan\config.h
```

```bash
# Linux / macOS
cp firmware/pakan_ikan/config.example.h firmware/pakan_ikan/config.h
```

Isi empat nilai:

```cpp
#define WIFI_SSID       "nama_wifi"
#define WIFI_PASS       "password_wifi"
#define BOT_TOKEN       "123456:ABC..."
#define ALLOWED_CHAT_ID "123456789"
```

> **Keamanan:** `config.h` sudah di-ignore oleh git. Jangan pernah commit file ini. Kalau token bot bocor, revoke lewat `/revoke` di BotFather lalu ganti `BOT_TOKEN`. ESP32 hanya mendukung Wi-Fi 2,4 GHz.


## 3. Bot Telegram

1. BotFather → `/newbot` → simpan token.
2. `/setcommands`:

```text
start - Mulai dan daftarkan chat
status - Suhu, TDS, level pakan, jadwal
level - Level isi pakan
feed - Minta konfirmasi pemberian pakan
jadwal - Lihat jadwal dan pakan berikutnya
interval - Makan tiap N jam
harian - Makan pada jam tertentu
hapus - Hapus jam harian
help - Daftar perintah
```

3. Kirim `/start` ke bot.
4. Ambil `chat_id`: buka di browser **saat ESP32 mati** (hindari 409 Conflict):

```text
https://api.telegram.org/bot<TOKEN>/getUpdates
```

Ambil angka di `"chat":{"id":...}`. Masukkan ke `ALLOWED_CHAT_ID`.

## 4. Upload

Buka `firmware/pakan_ikan/pakan_ikan.ino`, pilih board **ESP32 Dev Module**, port COM, upload.
Serial Monitor 115200 hanya untuk melihat log — tidak ada perintah input.

Saat boot cek:

```text
OLED: OK di 0x3C
VL53L0X: OK di 0x29
DS18B20: 1 device
WiFi: OK, IP ...
```

## 5. Pemetaan level

Level dibaca dari tabel jarak di `pakan_ikan.ino`, bukan rumus persen:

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

Dibaca dari jarak terbesar: 87–91 mm (kosong) → **0%**, 38 mm → **100%**.
Median 5 sampel, tampilan berubah setelah 3 bacaan sama, error sensor setelah 5 bacaan gagal → `--`.

Untuk menggeser batas, ubah angka mm di tabel lalu upload ulang.

## 6. Perintah Telegram

| Perintah | Fungsi |
|---|---|
| `/status` | suhu, TDS, level, WiFi, feed terakhir, jadwal berikutnya |
| `/level` | level pakan saja |
| `/feed` | minta konfirmasi (berlaku 60 detik) |
| `/feed confirm` | jalankan feed sekarang |
| `/jadwal` | lihat jadwal |
| `/interval 6` | feed tiap 6 jam (1–24) |
| `/interval off` | matikan interval |
| `/harian 07:00` | tambah jam harian (maks 6) |
| `/hapus 07:00` | hapus satu jam |
| `/hapus all` | hapus semua jam harian |
| `/help` | daftar perintah |

Contoh urutan:

```text
/interval 6
/harian 07:00
/harian 18:00
/status
/jadwal
```

## 7. Aturan feed

- Tombol ditekan >800 ms → feed manual.
- `/feed` harus dikonfirmasi `/feed confirm` dalam 60 detik.
- Jeda antar feed minimal 60 detik.
- Maksimal 10 feed per hari (manual + jadwal).
- Feed terjadwal diblokir bila level `0%` atau sensor tidak terbaca.
- Feed manual tetap diizinkan saat level 0%.
- Level ≤10% → notifikasi Telegram sekali per perubahan level.
- Interval dan jadwal harian saling eksklusif; memakai salah satu menghapus yang lain.
- Setelah boot ada jeda 2 menit sebelum jadwal aktif. Interval yang terlewat dieksekusi sekali; jam harian yang terlewat dilewati.
- Zona waktu WIB (UTC+7) dari NTP. Tanpa sinkronisasi waktu, jadwal tidak jalan.

## 8. Penyimpanan

Jadwal, feed terakhir, jumlah feed harian, dan update id Telegram disimpan di NVS.
Tetap ada setelah listrik mati. Reset penuh: hapus NVS lewat `esptool erase_flash` bila perlu.

## 9. Uji cepat

| Uji | Harapan |
|---|---|
| Boot | OLED menampilkan level, bukan jarak |
| Isi cone penuh | 85–100% |
| Kosongkan cone | 0% |
| Halangi sensor | `--`, bukan 0% |
| `/status` | tidak ada satuan cm |
| `/feed` lalu `/feed confirm` | buzzer, servo 0→65→0 |
| Reboot | jadwal dan update id tetap |
| Chat lain | ditolak |

## 10. Catatan

- TDS hanya estimasi, bukan indikator kekeruhan atau kualitas air.
- Servo diberi peringatan buzzer ±2 detik sebelum bergerak.
- Servo hanya di-attach saat bergerak, lalu dilepas agar tidak bergetar.
- Jika level sering salah saat penuh, sensor terlalu dekat ke permukaan pakan (idealnya >40 mm).

## 11. Dokumentasi Terkait

- [Wiring breadboard](../../hardware/wiring/breadboard.md)
- [Wiring PCB lubang (arsip)](../../hardware/wiring/perfboard.md)
- [Panduan kalibrasi](../../docs/CALIBRATION.md)
- [Troubleshooting](../../docs/TROUBLESHOOTING.md)
- [Sketch test bring-up](../test_bringup/README.md)
- [Dokumen rancangan](../../docs/DESIGN.md)
