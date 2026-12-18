# ESP32 Auto Fish Feeder

[English](README.md) · **Bahasa Indonesia**

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Platform: ESP32](https://img.shields.io/badge/Platform-ESP32-blue.svg)](https://www.espressif.com/en/products/socs/esp32)
[![Arduino](https://img.shields.io/badge/Arduino-IDE%20%7C%20CLI-00979D.svg)](https://www.arduino.cc/)
[![Telegram Bot](https://img.shields.io/badge/Telegram-Bot-26A5E4.svg)](https://core.telegram.org/bots)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](CONTRIBUTING.md)
[![Compile firmware](https://github.com/reksastacode/ESP32-AutoFishFeeder/actions/workflows/compile.yml/badge.svg)](https://github.com/reksastacode/ESP32-AutoFishFeeder/actions/workflows/compile.yml)

Pakan ikan otomatis berbasis ESP32 dengan kendali Telegram, jadwal pemberian pakan, pemantauan suhu air, estimasi TDS, dan sensor level pakan. Mekanisme dispenser dicetak 3D, dan seluruh proses dari wiring sampai kalibrasi didokumentasikan.

<p align="center">
  <img src="docs/images/prototype.jpg" alt="Prototipe pakan ikan otomatis ESP32" width="760">
</p>

## Daftar Isi

- [Ringkasan](#ringkasan)
- [Fitur](#fitur)
- [Foto Proyek](#foto-proyek)
- [Hardware](#hardware)
- [Wiring](#wiring)
- [Cara Kerja](#cara-kerja)
- [Struktur Repository](#struktur-repository)
- [Mulai Cepat](#mulai-cepat)
- [Konfigurasi](#konfigurasi)
- [Menyiapkan Bot Telegram](#menyiapkan-bot-telegram)
- [Perintah Telegram](#perintah-telegram)
- [Aturan Pemberian Pakan](#aturan-pemberian-pakan)
- [Pengujian](#pengujian)
- [Dokumentasi](#dokumentasi)
- [File 3D Print dan Kredit](#file-3d-print-dan-kredit)
- [Roadmap](#roadmap)
- [Keamanan dan Keterbatasan](#keamanan-dan-keterbatasan)
- [Kontribusi](#kontribusi)
- [Lisensi](#lisensi)
- [Ucapan Terima Kasih](#ucapan-terima-kasih)

## Ringkasan

Proyek ini mengubah ESP32 Dev Module menjadi pemberi pakan ikan yang terhubung internet. Servo menggerakkan rail berlubang di bawah corong untuk menjatuhkan pakan ke akuarium. Kontroler yang sama membaca suhu air, memperkirakan TDS, dan mengukur sisa pakan dengan sensor time-of-flight.

Pakan bisa diberikan lewat tombol fisik, bot Telegram, atau jadwal otomatis. OLED menampilkan pembacaan sensor secara lokal, sedangkan bot Telegram melaporkannya dari jarak jauh. Jadwal dan penghitung disimpan di NVS, jadi tetap ada setelah listrik mati.

Proyek ini adalah prototipe yang berfungsi, bukan produk komersial. Silakan dibangun, dimodifikasi, dan dikembangkan.

## Fitur

- **Kendali Telegram** — beri pakan, cek status, dan atur jadwal dari mana saja.
- **Dua mode jadwal** — tiap N jam, atau pada maksimal enam jam tetap per hari.
- **Sensor level pakan** — VL53L0X dengan tabel jarak yang bisa dikalibrasi.
- **Pemantauan air** — probe DS18B20 dan sensor TDS Meter V1.0.
- **Display lokal** — OLED SSD1306 128×64 menampilkan suhu, TDS, level pakan, dan status Wi-Fi.
- **Kontrol manual** — tekan dan tahan tombol fisik untuk memberi pakan tanpa ponsel.
- **Pengaman** — jeda 60 detik, batas 10 feed/hari, konfirmasi feed jarak jauh, dan feed terjadwal diblokir saat pakan habis.
- **Peringatan suara** — buzzer berbunyi sebelum servo bergerak.
- **State persisten** — jadwal, waktu feed terakhir, jumlah feed harian, dan offset update Telegram disimpan di NVS.
- **Dua sketch firmware** — firmware utama dan sketch bring-up untuk mengetes tiap komponen.

## Foto Proyek

| Prototipe | Akuarium | Dispenser |
| --- | --- | --- |
| ![Prototipe](docs/images/prototype.jpg) | ![Akuarium](docs/images/aquarium.jpg) | ![Dispenser](docs/images/mechanism.jpg) |

## Hardware

| Komponen | Jumlah | Catatan |
| --- | ---: | --- |
| ESP32 Dev Module | 1 | Board 30-pin atau 38-pin; diuji dengan Arduino ESP32 core 3.3.12 |
| OLED SSD1306 0.96" | 1 | I2C, alamat `0x3C` atau `0x3D` |
| Sensor VL53L0X | 1 | **Hanya 3,3 V**; alamat `0x29` |
| Probe DS18B20 waterproof | 1 | Pull-up 4,7 kΩ antara DATA dan 3,3 V |
| TDS Meter V1.0 | 1 | Output analog; AOUT jangan melebihi 3,3 V |
| Servo SG90 | 1 | Daya dari 5 V, bukan 3,3 V |
| Buzzer pasif | 1 | Nada 2 kHz; kadang perlu resistor seri |
| Tombol push button | 1 | `INPUT_PULLUP`, kaki lain ke GND |
| Kapasitor elektrolit 1000 µF | 1 | Paralel di jalur 5 V/GND dekat servo |
| Resistor 4,7 kΩ | 1 | Pull-up DS18B20 |
| Breadboard dan jumper | 1 set | Atau versi PCB lubang |
| Adaptor 5 V 3 A | 1 | Disarankan untuk servo dan ESP32 |

Daftar lengkap, catatan daya, dan arsip PCB lubang ada di [`hardware/README.md`](hardware/README.md).

## Wiring

<p align="center">
  <img src="docs/images/wiring-diagram.png" alt="Diagram wiring pakan ikan ESP32" width="760">
</p>

| Fungsi | Pin ESP32 | Catatan |
| --- | --- | --- |
| I2C SDA | GPIO21 | Dipakai OLED dan VL53L0X |
| I2C SCL | GPIO22 | Dipakai OLED dan VL53L0X |
| DS18B20 DATA | GPIO4 | Pull-up 4,7 kΩ ke 3,3 V |
| TDS AOUT | GPIO34 | Pin input-only, ADC1 |
| Sinyal servo | GPIO18 | Hanya sinyal; daya dari 5 V |
| Buzzer | GPIO25 | Buzzer pasif |
| Tombol | GPIO27 | Kaki lain ke GND, `INPUT_PULLUP` |

Panduan wiring lengkap:

- [Wiring breadboard](hardware/wiring/breadboard.md) — build yang dipakai sekarang.
- [Wiring PCB lubang](hardware/wiring/perfboard.md) — arsip versi soldered.
- [Topologi breadboard SVG](hardware/wiring/breadboard-topology.svg) dan [PNG](hardware/wiring/breadboard-topology.png).

> **Peringatan daya:** servo harus memakai catu 5 V yang stabil dengan ground common. Jangan memberi daya servo dari pin 3,3 V ESP32. Letakkan kapasitor 1000 µF dekat konektor servo dan perhatikan polaritasnya.

## Cara Kerja

```mermaid
flowchart LR
    TG["Telegram Bot API"] <-->|Wi-Fi| ESP32["ESP32 Dev Module"]
    NTP["Waktu NTP"] --> ESP32

    ESP32 --> OLED["OLED SSD1306"]
    ESP32 --> SERVO["Servo SG90"]
    ESP32 --> BUZZER["Buzzer pasif"]
    BUTTON["Tombol"] --> ESP32

    DS["DS18B20<br/>suhu air"] --> ESP32
    TDS["TDS Meter<br/>estimasi TDS"] --> ESP32
    TOF["VL53L0X<br/>level pakan"] --> ESP32
```

Siklus pemberian pakan:

1. Permintaan datang dari tombol, Telegram, atau jadwal.
2. Firmware memeriksa jeda, batas harian, dan level pakan (untuk feed terjadwal).
3. Buzzer berbunyi sekitar dua detik sebagai peringatan.
4. Servo menggerakkan rail dari posisi home ke posisi feed, menahan sebentar, lalu kembali.
5. Jumlah feed dan waktu feed terakhir disimpan ke NVS.
6. Untuk feed lewat Telegram dan feed terjadwal, Telegram menerima pesan berhasil atau gagal. Feed manual lewat tombol dicatat di Serial.

Firmware mem-poll Telegram setiap 2,5 detik, memperbarui OLED setiap 500 ms, dan memeriksa jadwal sekali per menit. Waktu diambil dari NTP dengan zona WIB (UTC+7).

## Struktur Repository

```text
.
├── .github/                 # CI, template issue, template PR
├── docs/                    # Desain, kalibrasi, troubleshooting, gambar
│   ├── DESIGN.md
│   ├── CALIBRATION.md
│   ├── TROUBLESHOOTING.md
│   └── images/
├── firmware/
│   ├── pakan_ikan/          # Firmware utama
│   └── test_bringup/        # Sketch tes komponen
├── hardware/
│   ├── 3d-print/            # File 3D print upstream dan kredit
│   ├── reference/           # Dokumen proyek asli
│   └── wiring/              # Panduan breadboard dan PCB lubang
├── CHANGELOG.md
├── CONTRIBUTING.md
├── LICENSE
├── README.md
├── README.id.md
├── SECURITY.md
└── THIRD_PARTY_NOTICES.md
```

## Mulai Cepat

### 1. Clone repository

```bash
git clone https://github.com/reksastacode/ESP32-AutoFishFeeder.git
cd ESP32-AutoFishFeeder
```

### 2. Pasang Arduino ESP32 core dan library

Pasang **ESP32 by Espressif Systems** di Arduino IDE, lalu pasang library berikut dari Library Manager:

| Library | Versi diuji |
| --- | --- |
| ESP32 core | 3.3.12 |
| Adafruit SSD1306 | terbaru |
| Adafruit GFX Library | terbaru |
| Adafruit_VL53L0X | 1.2.5 |
| OneWire | terbaru |
| DallasTemperature | terbaru |
| ESP32Servo | terbaru |
| UniversalTelegramBot | 1.3.0 |
| ArduinoJson | 7.4.3 |

### 3. Buat `config.h`

```powershell
# Windows PowerShell
Copy-Item firmware\pakan_ikan\config.example.h firmware\pakan_ikan\config.h
```

```bash
# Linux / macOS
cp firmware/pakan_ikan/config.example.h firmware/pakan_ikan/config.h
```

Isi kredensial Wi-Fi, token bot Telegram, dan chat ID yang diizinkan. `config.h` diabaikan oleh git dan tidak boleh di-commit.

### 4. Upload

1. Buka `firmware/pakan_ikan/pakan_ikan.ino` di Arduino IDE.
2. Pilih **ESP32 Dev Module** dan port COM yang benar.
3. Gunakan upload speed 921600 (turunkan ke 115200 jika gagal).
4. Upload dan buka Serial Monitor pada **115200 baud**.

Contoh log boot:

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

### 5. Tes hardware dulu (disarankan)

Upload [`firmware/test_bringup/test_bringup.ino`](firmware/test_bringup/test_bringup.ino) sebelum firmware utama. Sketch ini memindai I2C, membaca tiap sensor, mengetes buzzer, dan menggerakkan servo sesuai perintah.

## Konfigurasi

`firmware/pakan_ikan/config.example.h` berisi empat nilai:

| Macro | Keterangan |
| --- | --- |
| `WIFI_SSID` | Nama jaringan Wi-Fi 2,4 GHz |
| `WIFI_PASS` | Password Wi-Fi |
| `BOT_TOKEN` | Token bot Telegram dari BotFather |
| `ALLOWED_CHAT_ID` | Chat ID Telegram yang boleh mengontrol alat |

ESP32 hanya mendukung **Wi-Fi 2,4 GHz**. Jaga token bot tetap rahasia. Jika token bocor, revoke lewat `/revoke` di BotFather dan buat token baru.

## Menyiapkan Bot Telegram

1. Buka [@BotFather](https://t.me/BotFather) dan kirim `/newbot`.
2. Simpan token bot.
3. Opsional: kirim `/setcommands` untuk mendaftarkan daftar perintah dari [`firmware/pakan_ikan/README.md`](firmware/pakan_ikan/README.md#3-bot-telegram).
4. Kirim `/start` ke bot baru.
5. Ambil chat ID. Saat ESP32 **mati**, buka:

   ```text
   https://api.telegram.org/bot<TOKEN>/getUpdates
   ```

   Salin angka di `"chat":{"id":...}` ke `ALLOWED_CHAT_ID`.

6. Upload firmware dan kirim `/status` ke bot.

> Jika ESP32 menyala saat `getUpdates` dibuka di browser, Telegram bisa mengembalikan `409 Conflict` karena dua klien mem-poll bot yang sama. Matikan ESP32 dulu.

## Perintah Telegram

| Perintah | Fungsi |
| --- | --- |
| `/start` atau `/help` | Tampilkan daftar perintah |
| `/status` | Suhu, TDS, level pakan, Wi-Fi, feed terakhir, feed berikutnya |
| `/level` | Level pakan saja |
| `/feed` | Minta konfirmasi (berlaku 60 detik) |
| `/feed confirm` | Jalankan feed |
| `/jadwal` | Lihat jadwal |
| `/interval 6` | Feed tiap 6 jam (1–24) |
| `/interval off` | Matikan mode interval |
| `/harian 07:00` | Tambah jam harian (maksimal 6) |
| `/hapus 07:00` | Hapus satu jam harian |
| `/hapus all` | Hapus semua jam harian |

Mode interval dan harian saling eksklusif. Memakai salah satu akan menghapus yang lain.

## Aturan Pemberian Pakan

- Tekan tombol lebih dari 800 ms untuk feed manual.
- `/feed` harus dikonfirmasi dengan `/feed confirm` dalam 60 detik.
- Jeda minimal 60 detik antar feed.
- Maksimal 10 feed per hari (manual + jadwal).
- Feed terjadwal diblokir bila level pakan `0%` atau sensor level tidak terbaca.
- Feed manual tetap diizinkan saat level `0%`.
- Level pakan ≤ 10% memicu notifikasi Telegram sekali per perubahan level.
- Setelah boot ada jeda 2 menit sebelum jadwal aktif.
- Interval yang terlewat dieksekusi sekali; jam harian yang terlewat dilewati.
- Jadwal membutuhkan sinkronisasi NTP. Tanpa itu, hanya feed manual yang berjalan.
- Servo hanya di-attach saat bergerak, lalu dilepas agar tidak bergetar.

## Pengujian

Gunakan sketch bring-up untuk memastikan hardware bekerja sebelum firmware utama:

| Tes | Hasil yang diharapkan |
| --- | --- |
| Scan I2C (`i`) | OLED di `0x3C`/`0x3D`, VL53L0X di `0x29` |
| Suhu (`d`) | Suhu air wajar, bukan `-127 °C` |
| Jarak (`v`) | Jarak stabil dalam mm |
| TDS (`t`) | Nilai milivolt berubah saat probe masuk air |
| Buzzer (`b`) | Tiga beep terdengar |
| Servo (`s`) | Gerakan halus 0° → 90° → 0° |
| Feed test (`f`) | Buzzer, lalu siklus servo |
| Tombol | Long press memicu feed |
| Tes daya | Servo bergerak berulang tanpa reset ESP32 |

Prosedur lengkap: [`firmware/test_bringup/README.md`](firmware/test_bringup/README.md).

## Dokumentasi

| Dokumen | Isi |
| --- | --- |
| [`docs/DESIGN.md`](docs/DESIGN.md) | Rancangan awal, arsitektur, dan catatan implementasi |
| [`docs/CALIBRATION.md`](docs/CALIBRATION.md) | Tabel level pakan, sudut servo, catatan TDS |
| [`docs/TROUBLESHOOTING.md`](docs/TROUBLESHOOTING.md) | Masalah hardware, Wi-Fi, Telegram, dan sensor |
| [`hardware/README.md`](hardware/README.md) | Bill of materials, indeks wiring, catatan daya |
| [`firmware/pakan_ikan/README.md`](firmware/pakan_ikan/README.md) | Build firmware, konfigurasi, perintah, dan perilaku |
| [`firmware/test_bringup/README.md`](firmware/test_bringup/README.md) | Sketch tes komponen dan perintah serial |
| [`hardware/3d-print/README.md`](hardware/3d-print/README.md) | File 3D print, kredit upstream, dan catatan cetak |

## File 3D Print dan Kredit

Mekanisme dispenser 3D print berdasarkan proyek **[itohio/FishFeeder](https://github.com/itohio/FishFeeder)** oleh [itohio](https://github.com/itohio), dengan **MIT License** (Copyright © 2022 itohio).

Folder `parts/` di repo upstream berisi file STL dan sumber FreeCAD:

- `aqua-feeder-v2-adapter.stl`
- `aqua-feeder-v2-base.stl`
- `aqua-feeder-v2-container.stl`
- `aqua-feeder-v2-gear.stl`
- `aqua-feeder-v2-rail.stl`
- `aqua-feeder-v2.FCStd`

File tersebut **tidak disalin** ke repo ini. Unduh dari repo upstream. Kontribusi repo ini adalah firmware ESP32, dokumentasi wiring, dan integrasi dispenser dengan build ESP32 Dev Module.

Lihat [`hardware/3d-print/README.md`](hardware/3d-print/README.md) dan [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) untuk detail dan teks lisensi lengkap.

## Roadmap

- [x] Kendali Telegram dan laporan status
- [x] Jadwal interval dan harian
- [x] Sensor level pakan dengan VL53L0X
- [x] Suhu air dan estimasi TDS
- [x] Jadwal dan penghitung persisten
- [ ] Update firmware OTA
- [ ] Riwayat feed dan ekspor CSV
- [ ] Preset porsi (kecil / normal / besar)
- [ ] Integrasi MQTT atau Home Assistant
- [ ] Sensor turbidity opsional
- [ ] PCB dan enclosure custom

## Keamanan dan Keterbatasan

- **TDS hanya estimasi, bukan pengukur kekeruhan.** TDS Meter memperkirakan zat terlarut dari konduktivitas. Sensor ini tidak mengukur tingkat kekeruhan air.
- **Level pakan perlu kalibrasi.** Tabel jarak harus disesuaikan dengan wadah dan jenis pakan. Permukaan pakan yang tidak rata bisa membuat pembacaan berisik.
- **Servo butuh catu daya yang memadai.** Gunakan catu 5 V teregulasi dengan arus cukup, ground common, dan kapasitor 1000 µF. Port USB yang lemah bisa menyebabkan reset atau jitter.
- **Jauhkan elektronik dari air.** Hanya probe DS18B20 dan probe TDS yang boleh masuk air. Lindungi ESP32, OLED, dan board sensor dari cipratan.
- **Jangan andalkan alat ini untuk perawatan kritis.** Cek feeder secara berkala dan siapkan rencana pakan manual untuk liburan atau darurat.
- **Jadwal membutuhkan Wi-Fi dan NTP.** Tanpa sinkronisasi waktu, feed terjadwal tidak berjalan.

## Kontribusi

Issue dan pull request diterima. Baca [`CONTRIBUTING.md`](CONTRIBUTING.md) sebelum membuka PR, dan jangan pernah menyertakan kredensial Wi-Fi asli atau token Telegram di issue.

Kalau proyek ini membantu, pertimbangkan memberi star. Star membantu builder lain menemukan proyek ini.

## Lisensi

Proyek ini dirilis dengan [MIT License](LICENSE).

Desain 3D print dari [itohio/FishFeeder](https://github.com/itohio/FishFeeder) juga berlisensi MIT. Lihat [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

## Ucapan Terima Kasih

- [itohio/FishFeeder](https://github.com/itohio/FishFeeder) untuk desain dispenser 3D print.
- Adafruit untuk library SSD1306, GFX, dan VL53L0X.
- Paul Stoffregen untuk OneWire dan Miles Burton untuk DallasTemperature.
- Kevin Harrington / madhephaestus untuk ESP32Servo.
- Brian Lough untuk UniversalTelegramBot dan Benoit Blanchon untuk ArduinoJson.
- Komunitas Arduino dan ESP32 untuk dokumentasi dan contoh yang membuat build ini mungkin.

---

**Penulis:** [ReksAsta](https://github.com/reksastacode) · **Status:** prototipe yang berfungsi
