/*
1. VL53L0X (level pakan)
- Baris 64-72: LEVEL_TABLE[] (tabel pemetaan jarak mm ke %).
- Baris 74-76: LEVEL_STABLE_READS (3 bacaan sama), LEVEL_INVALID_READS (5 gagal), LEVEL_SAMPLES (median 5 sampel).
- Baris 420-442: medianLevel() dan levelFromMm() (ambil median lalu cocokkan ke LEVEL_TABLE).
2. TDS
- Baris 268: analogSetPinAttenuation(PIN_TDS, ADC_11db); (atenuasi ADC).
- Baris 513-532: ambil 15 sampel analogReadMilliVolts(PIN_TDS) lalu ambil median.
- Baris 534-545: konversi ke volt, kompensasi suhu 0.02 * (tempC - 25.0), rumus polinomial ke ppm, lalu batasi 0..5000.
3. Servo (kalibrasi mekanik)
- Baris 105-109: SERVO_MIN_US (544), SERVO_MAX_US (2400), SERVO_HOME_DEG (0), SERVO_FEED_DEG (65), SERVO_HOLD_MS (800).
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_VL53L0X.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP32Servo.h>
#include <esp_arduino_version.h>
#include <math.h>
#include <ctype.h>
#include <time.h>

#include "config.h"

// ---------------- PIN MAP ----------------
const uint8_t PIN_SDA     = 21;
const uint8_t PIN_SCL     = 22;
const uint8_t PIN_DS18B20 = 4;
const uint8_t PIN_TDS     = 34;   // input-only, ADC1
const uint8_t PIN_SERVO   = 18;
const uint8_t PIN_BUZZER  = 25;
const uint8_t PIN_BUTTON  = 27;

// ---------------- OLED ----------------
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

bool oledReady = false;
uint8_t oledAddress = 0x3C;

// ---------------- VL53L0X ----------------
Adafruit_VL53L0X vl53l0x;

bool tofReady = false;
uint8_t lastRangeStatus = 255;
unsigned long lastTofReadMs = 0;
const unsigned long TOF_READ_MS = 200;

// ---------------- LEVEL PAKAN ----------------
// Tabel jarak -> level. Dibaca dari jarak terbesar.
// {batas bawah mm, level %}. 85 mm ke atas = 0% (kosong 87-91 mm).
struct LevelStep {
  uint16_t distanceMm;
  uint8_t levelPct;
};


const LevelStep LEVEL_TABLE[] = {
  { 85,   0 },
  { 78,  10 },
  { 68,  25 },
  { 55,  50 },
  { 45,  75 },
  { 40,  85 },
  {  0, 100 },
};

const uint8_t LEVEL_STABLE_READS  = 3;   // tampilan baru berubah setelah 3 bacaan sama
const uint8_t LEVEL_INVALID_READS = 5;   // sensor dianggap error setelah 5 bacaan gagal
const uint8_t LEVEL_SAMPLES       = 5;   // median 5 sampel

uint16_t levelSamples[LEVEL_SAMPLES];
uint8_t levelSampleCount = 0;
uint8_t levelSampleIndex = 0;
uint8_t levelInvalidCount = 0;
uint8_t levelCandidate = 255;
uint8_t levelCandidateCount = 0;
uint8_t levelPct = 0;
bool levelValid = false;
uint8_t lastAlertedLevel = 255;

// ---------------- DS18B20 ----------------
OneWire oneWire(PIN_DS18B20);
DallasTemperature ds18b20(&oneWire);

bool dsReady = false;
float lastTempC = NAN;
unsigned long lastTempRequestMs = 0;
const unsigned long TEMP_CONVERSION_MS = 750;

// ---------------- TDS ----------------
float lastTdsPpm = NAN;
uint32_t lastTdsMv = 0;
unsigned long lastTdsReadMs = 0;

// ---------------- SERVO ----------------
Servo servo;
int servoChannel = -1;
const int SERVO_MIN_US   = 544;
const int SERVO_MAX_US   = 2400;
const int SERVO_HOME_DEG = 0;
const int SERVO_FEED_DEG = 65;
const int SERVO_HOLD_MS  = 800;

// ---------------- BUZZER ----------------
const uint8_t  BUZZER_LEDC_CHANNEL = 15;
const uint16_t BUZZER_FREQ         = 2000;

// ---------------- BUTTON ----------------
const unsigned long DEBOUNCE_MS   = 50;
const unsigned long LONG_PRESS_MS = 800;

bool lastButtonReading = HIGH;
bool buttonStable = HIGH;
unsigned long lastButtonChangeMs = 0;
unsigned long buttonPressStartMs = 0;
bool longPressHandled = false;

// ---------------- JADWAL ----------------
const uint8_t MAX_DAILY_SLOTS   = 6;
const uint8_t MAX_FEED_PER_DAY  = 10;
const unsigned long FEED_COOLDOWN_MS    = 60000;
const unsigned long BOOT_GRACE_MS       = 120000;
const unsigned long SCHEDULE_RETRY_MS   = 1800000;  // 30 menit bila feed terjadwal gagal
const unsigned long CONFIRM_WINDOW_MS   = 60000;
const unsigned long BOT_POLL_MS         = 2500;
const unsigned long WIFI_RETRY_MS       = 15000;

uint8_t intervalHours = 0;
uint8_t dailyHour[MAX_DAILY_SLOTS];
uint8_t dailyMinute[MAX_DAILY_SLOTS];
uint8_t dailyCount = 0;
uint32_t lastFeedEpoch = 0;
char feedDay[11] = "";
uint8_t feedCount = 0;
unsigned long lastFeedMs = 0;
bool feedEver = false;
int lastScheduleMinute = -1;
unsigned long lastScheduleTryMs = 0;
unsigned long bootMs = 0;

// ---------------- TELEGRAM ----------------
WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

unsigned long lastBotPollMs = 0;
bool telegramStateLoaded = false;
long savedUpdateId = 0;
unsigned long confirmUntilMs = 0;
unsigned long lastTelegramDiagMs = 0;

// ---------------- WIFI / NTP ----------------
unsigned long lastWifiAttemptMs = 0;
bool ntpStarted = false;
bool ntpLogged = false;

// ---------------- PREFERENCES ----------------
Preferences prefs;

// ---------------- DISPLAY ----------------
unsigned long lastDisplayMs = 0;

// ============================================================
// FORWARD DECLARATIONS
// ============================================================
void initOLED();
void updateDisplay();
void initTOF();
bool readTofMeasurement(uint16_t &distanceMm, uint8_t &rangeStatus);
void updateLevel();
uint16_t medianLevel();
uint8_t levelFromMm(uint16_t mm);
String levelText();
void updateDS18B20();
void updateTDS();
void updateButton();
void buzzerInit();
void buzzerDeinit();
void buzzerToneOn();
void buzzerToneOff();
void beep(uint8_t count, uint16_t durationMs);
bool attachServo();

bool timeSynced();
String timeText(time_t t, const char *fmt);
String todayString();
void refreshFeedDay();

void loadState();
void saveSchedule();
void saveDaily();
String dailyToString();
void parseDailyString(const String &s);
bool parseHHMM(const String &s, uint8_t &h, uint8_t &m);
String hhmm(uint8_t h, uint8_t m);
void sortDaily();

enum FeedStatus {
  FEED_OK,
  FEED_COOLDOWN,
  FEED_LIMIT,
  FEED_NO_FOOD,
  FEED_SERVO_FAIL,
};

FeedStatus feedNow(bool scheduled, String &message);
void runScheduledFeed(const char *source);
void checkScheduler();
void checkLevelAlert();

void updateWiFi();
void processTelegram();
void handleTelegramMessage(const telegramMessage &msg);
void notifyOwner(const String &text);
String statusText();
String scheduleSummary();
String nextFeedText();
String jadwalText();

void printStatus();

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  bootMs = millis();

  Serial.println();
  Serial.println("==========================================");
  Serial.println("  PAKAN IKAN OTOMATIS + TELEGRAM");
  Serial.println("  ESP32 + OLED + DS18B20 + TDS + VL53L0X");
  Serial.println("==========================================");

  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  loadState();
  if (String(WIFI_SSID) == "ISI_SSID" || String(BOT_TOKEN) == "ISI_TOKEN") {
    Serial.println("PERINGATAN: config.h masih berisi placeholder.");
  }

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);

  initOLED();
  initTOF();

  ds18b20.begin();
  ds18b20.setResolution(12);
  ds18b20.setWaitForConversion(false);
  dsReady = ds18b20.getDeviceCount() > 0;
  if (dsReady) {
    ds18b20.requestTemperatures();
    lastTempRequestMs = millis();
  }
  Serial.printf("DS18B20: %d device.\n", ds18b20.getDeviceCount());

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_TDS, ADC_11db);

  buzzerInit();

  secured_client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("pakan-ikan");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lastWifiAttemptMs = millis();
  Serial.printf("WiFi: menghubungkan ke %s\n", WIFI_SSID);

  Serial.println("Servo: belum di-attach (aman saat boot).");
  printStatus();

  beep(2, 120);
  updateDisplay();
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  updateWiFi();
  updateButton();
  updateDS18B20();
  updateLevel();

  if (millis() - lastTdsReadMs >= 2000) {
    updateTDS();
    lastTdsReadMs = millis();
  }

  if (millis() - lastDisplayMs >= 500) {
    updateDisplay();
    lastDisplayMs = millis();
  }

  processTelegram();
  checkScheduler();
  checkLevelAlert();

  delay(5);
}

// ============================================================
// OLED
// ============================================================
void initOLED() {
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    oledAddress = 0x3C;
    oledReady = true;
  } else if (display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
    oledAddress = 0x3D;
    oledReady = true;
  } else {
    oledReady = false;
    Serial.println("OLED TIDAK terdeteksi di 0x3C/0x3D.");
    return;
  }

  Serial.printf("OLED: OK di 0x%02X.\n", oledAddress);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("PAKAN IKAN");
  display.println("Menyiapkan...");
  display.display();
  delay(600);
}

void updateDisplay() {
  if (!oledReady) return;

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  display.println("PAKAN IKAN");

  display.print("Suhu : ");
  if (isnan(lastTempC)) {
    display.println("--");
  } else {
    display.print(lastTempC, 1);
    display.println(" C");
  }

  display.print("TDS  : ");
  if (isnan(lastTdsPpm)) {
    display.println("--");
  } else {
    display.print(lastTdsPpm, 0);
    display.println(" ppm");
  }

  display.print("Pakan: ");
  if (levelValid) {
    display.print(levelPct);
    display.println("%");
  } else {
    display.println("--");
  }

  char bar[13];
  uint8_t filled = levelValid ? (levelPct + 5) / 10 : 0;
  bar[0] = '[';
  for (uint8_t i = 0; i < 10; i++) bar[1 + i] = (i < filled) ? '#' : '-';
  bar[11] = ']';
  bar[12] = '\0';
  display.println(bar);

  display.print("WiFi : ");
  if (WiFi.status() == WL_CONNECTED) {
    display.println("OK");
  } else {
    display.println("-");
  }

  display.display();
}

// ============================================================
// VL53L0X + LEVEL
// ============================================================
void initTOF() {
  if (!vl53l0x.begin()) {
    tofReady = false;
    Serial.println("VL53L0X TIDAK terdeteksi. Cek 3.3V, GND, SDA/SCL, XSHUT.");
    return;
  }
  tofReady = true;
  Serial.println("VL53L0X: OK di 0x29.");
}

bool readTofMeasurement(uint16_t &distanceMm, uint8_t &rangeStatus) {
  if (!tofReady) return false;

  VL53L0X_RangingMeasurementData_t measure;
  if (vl53l0x.rangingTest(&measure, false) != VL53L0X_ERROR_NONE) {
    rangeStatus = 255;
    return false;
  }

  rangeStatus = measure.RangeStatus;
  if (rangeStatus != 0) return false;

  distanceMm = measure.RangeMilliMeter;
  return true;
}

uint16_t medianLevel() {
  uint16_t tmp[LEVEL_SAMPLES];
  uint8_t n = levelSampleCount;
  memcpy(tmp, levelSamples, sizeof(uint16_t) * n);

  for (uint8_t i = 1; i < n; i++) {
    uint16_t key = tmp[i];
    int8_t j = i - 1;
    while (j >= 0 && tmp[j] > key) {
      tmp[j + 1] = tmp[j];
      j--;
    }
    tmp[j + 1] = key;
  }
  return tmp[n / 2];
}

uint8_t levelFromMm(uint16_t mm) {
  for (uint8_t i = 0; i < sizeof(LEVEL_TABLE) / sizeof(LEVEL_TABLE[0]); i++) {
    if (mm >= LEVEL_TABLE[i].distanceMm) return LEVEL_TABLE[i].levelPct;
  }
  return 100;
}

void updateLevel() {
  if (!tofReady) {
    levelValid = false;
    return;
  }
  if (millis() - lastTofReadMs < TOF_READ_MS) return;
  lastTofReadMs = millis();

  uint16_t distance = 0;
  uint8_t status = 255;
  bool ok = readTofMeasurement(distance, status);
  lastRangeStatus = status;

  if (!ok) {
    if (levelInvalidCount < 255) levelInvalidCount++;
    if (levelInvalidCount >= LEVEL_INVALID_READS) {
      levelValid = false;
      levelSampleCount = 0;
      levelSampleIndex = 0;
      levelCandidate = 255;
      levelCandidateCount = 0;
    }
    return;
  }

  levelInvalidCount = 0;
  levelSamples[levelSampleIndex] = distance;
  levelSampleIndex = (levelSampleIndex + 1) % LEVEL_SAMPLES;
  if (levelSampleCount < LEVEL_SAMPLES) levelSampleCount++;

  uint8_t candidate = levelFromMm(medianLevel());
  if (candidate == levelCandidate) {
    if (levelCandidateCount < 255) levelCandidateCount++;
  } else {
    levelCandidate = candidate;
    levelCandidateCount = 1;
  }

  if (levelCandidateCount >= LEVEL_STABLE_READS) {
    levelPct = levelCandidate;
    levelValid = true;
  }
}

String levelText() {
  return levelValid ? String(levelPct) + "%" : "--";
}

// ============================================================
// DS18B20
// ============================================================
void updateDS18B20() {
  if (!dsReady) return;
  if (millis() - lastTempRequestMs < TEMP_CONVERSION_MS) return;

  float t = ds18b20.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C || t < -50.0 || t > 100.0) {
    lastTempC = NAN;
  } else {
    lastTempC = t;
  }

  ds18b20.requestTemperatures();
  lastTempRequestMs = millis();
}

// ============================================================
// TDS
// ============================================================
void updateTDS() {
  const int N = 15;
  uint32_t samples[N];

  for (int i = 0; i < N; i++) {
    samples[i] = analogReadMilliVolts(PIN_TDS);
    delay(2);
  }

  for (int i = 1; i < N; i++) {
    uint32_t key = samples[i];
    int j = i - 1;
    while (j >= 0 && samples[j] > key) {
      samples[j + 1] = samples[j];
      j--;
    }
    samples[j + 1] = key;
  }

  lastTdsMv = samples[N / 2];

  float voltage = lastTdsMv / 1000.0;
  float tempC = isnan(lastTempC) ? 25.0 : lastTempC;
  float compensationCoefficient = 1.0 + 0.02 * (tempC - 25.0);
  float compensationVoltage = voltage / compensationCoefficient;

  float tds = (133.42 * pow(compensationVoltage, 3)
             - 255.86 * pow(compensationVoltage, 2)
             + 857.39 * compensationVoltage) * 0.5;

  if (tds < 0) tds = 0;
  if (tds > 5000) tds = 5000;
  lastTdsPpm = tds;
}

// ============================================================
// BUTTON
// ============================================================
void updateButton() {
  bool reading = digitalRead(PIN_BUTTON);

  if (reading != lastButtonReading) {
    lastButtonChangeMs = millis();
    lastButtonReading = reading;
  }

  if (millis() - lastButtonChangeMs > DEBOUNCE_MS) {
    if (reading != buttonStable) {
      buttonStable = reading;

      if (buttonStable == LOW) {
        buttonPressStartMs = millis();
        longPressHandled = false;
      } else if (!longPressHandled) {
        Serial.println("Tombol: short press (tidak memicu feed).");
      }
    }
  }

  if (buttonStable == LOW && !longPressHandled &&
      (millis() - buttonPressStartMs >= LONG_PRESS_MS)) {
    longPressHandled = true;
    Serial.println("Tombol: LONG PRESS -> feed.");
    String msg;
    FeedStatus st = feedNow(false, msg);
    Serial.printf("Tombol: %s\n", msg.c_str());
    if (st != FEED_OK) beep(1, 150);
  }
}

// ============================================================
// BUZZER
// ============================================================
void buzzerInit() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcAttach(PIN_BUZZER, BUZZER_FREQ, 10);
#else
  ledcSetup(BUZZER_LEDC_CHANNEL, BUZZER_FREQ, 10);
  ledcAttachPin(PIN_BUZZER, BUZZER_LEDC_CHANNEL);
#endif
}

void buzzerDeinit() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcDetach(PIN_BUZZER);
#else
  ledcDetachPin(PIN_BUZZER);
#endif
}

void buzzerToneOn() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcWriteTone(PIN_BUZZER, BUZZER_FREQ);
#else
  ledcWriteTone(BUZZER_LEDC_CHANNEL, BUZZER_FREQ);
#endif
}

void buzzerToneOff() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcWrite(PIN_BUZZER, 0);
#else
  ledcWrite(BUZZER_LEDC_CHANNEL, 0);
#endif
}

void beep(uint8_t count, uint16_t durationMs) {
  buzzerInit();
  for (uint8_t i = 0; i < count; i++) {
    buzzerToneOn();
    delay(durationMs);
    buzzerToneOff();
    if (i + 1 < count) delay(100);
  }
  // Lepas LEDC agar timer bebas untuk servo.
  buzzerDeinit();
}

// ============================================================
// SERVO
// ============================================================
bool attachServo() {
  servo.setPeriodHertz(50);
  servoChannel = servo.attach(PIN_SERVO, SERVO_MIN_US, SERVO_MAX_US);
  return servo.attached();
}

// ============================================================
// WAKTU
// ============================================================
bool timeSynced() {
  return time(nullptr) > 1700000000;
}

String timeText(time_t t, const char *fmt) {
  if (t == 0) return "--";
  struct tm tmLocal;
  localtime_r(&t, &tmLocal);
  char buf[24];
  strftime(buf, sizeof(buf), fmt, &tmLocal);
  return String(buf);
}

String todayString() {
  if (!timeSynced()) return "";
  return timeText(time(nullptr), "%Y-%m-%d");
}

void refreshFeedDay() {
  if (!timeSynced()) return;
  String today = todayString();
  if (today != String(feedDay)) {
    today.toCharArray(feedDay, sizeof(feedDay));
    feedCount = 0;
    prefs.putString("feedDay", feedDay);
    prefs.putUChar("feedCount", feedCount);
  }
}

// ============================================================
// STATE / NVS
// ============================================================
bool parseHHMM(const String &s, uint8_t &h, uint8_t &m) {
  if (s.length() != 5 || s[2] != ':') return false;
  if (!isdigit(s[0]) || !isdigit(s[1]) || !isdigit(s[3]) || !isdigit(s[4])) return false;
  h = (s[0] - '0') * 10 + (s[1] - '0');
  m = (s[3] - '0') * 10 + (s[4] - '0');
  return h < 24 && m < 60;
}

String hhmm(uint8_t h, uint8_t m) {
  char buf[6];
  snprintf(buf, sizeof(buf), "%02u:%02u", h, m);
  return String(buf);
}

String dailyToString() {
  String s;
  for (uint8_t i = 0; i < dailyCount; i++) {
    if (i) s += ",";
    s += hhmm(dailyHour[i], dailyMinute[i]);
  }
  return s;
}

void parseDailyString(const String &s) {
  dailyCount = 0;
  int start = 0;
  while (start < (int)s.length() && dailyCount < MAX_DAILY_SLOTS) {
    int comma = s.indexOf(',', start);
    String part = (comma < 0) ? s.substring(start) : s.substring(start, comma);
    uint8_t h, m;
    if (parseHHMM(part, h, m)) {
      dailyHour[dailyCount] = h;
      dailyMinute[dailyCount] = m;
      dailyCount++;
    }
    if (comma < 0) break;
    start = comma + 1;
  }
}

void sortDaily() {
  for (uint8_t i = 1; i < dailyCount; i++) {
    uint8_t h = dailyHour[i];
    uint8_t m = dailyMinute[i];
    int16_t j = i - 1;
    while (j >= 0 && (dailyHour[j] * 60 + dailyMinute[j]) > (h * 60 + m)) {
      dailyHour[j + 1] = dailyHour[j];
      dailyMinute[j + 1] = dailyMinute[j];
      j--;
    }
    dailyHour[j + 1] = h;
    dailyMinute[j + 1] = m;
  }
}

void saveSchedule() {
  prefs.putUChar("interval", intervalHours);
  prefs.putUInt("lastFeed", lastFeedEpoch);
  prefs.putUChar("feedCount", feedCount);
  prefs.putString("feedDay", feedDay);
  prefs.putString("daily", dailyToString());
}

void saveDaily() {
  prefs.putString("daily", dailyToString());
}

void loadState() {
  prefs.begin("pakan", false);
  intervalHours = prefs.getUChar("interval", 0);
  lastFeedEpoch = prefs.getUInt("lastFeed", 0);
  feedCount = prefs.getUChar("feedCount", 0);
  String day = prefs.getString("feedDay", "");
  strlcpy(feedDay, day.c_str(), sizeof(feedDay));
  savedUpdateId = prefs.getLong("updId", 0);
  parseDailyString(prefs.getString("daily", ""));
  sortDaily();
  if (intervalHours > 0) dailyCount = 0;  // mode eksklusif
}

// ============================================================
// FEED
// ============================================================
FeedStatus feedNow(bool scheduled, String &message) {
  refreshFeedDay();

  if (feedEver && millis() - lastFeedMs < FEED_COOLDOWN_MS) {
    unsigned long sisa = (FEED_COOLDOWN_MS - (millis() - lastFeedMs)) / 1000;
    message = "Tunggu " + String(sisa + 1) + " detik sebelum feed lagi.";
    return FEED_COOLDOWN;
  }

  if (feedCount >= MAX_FEED_PER_DAY) {
    message = "Batas " + String(MAX_FEED_PER_DAY) + " feed/hari sudah tercapai.";
    return FEED_LIMIT;
  }

  if (scheduled && (!levelValid || levelPct == 0)) {
    message = levelValid
                ? "Pakan habis (0%), feed terjadwal dibatalkan."
                : "Level pakan tidak terbaca, feed terjadwal dibatalkan.";
    return FEED_NO_FOOD;
  }

  Serial.printf("Feed %s: buzzer + servo...\n", scheduled ? "jadwal" : "manual");
  beep(3, 300);
  delay(900);  // total peringatan +/- 2 detik

  if (!attachServo()) {
    message = "Servo gagal di-attach.";
    return FEED_SERVO_FAIL;
  }

  servo.write(SERVO_HOME_DEG);
  delay(400);
  servo.write(SERVO_FEED_DEG);
  delay(SERVO_HOLD_MS);
  servo.write(SERVO_HOME_DEG);
  delay(500);
  servo.detach();
  servoChannel = -1;

  feedEver = true;
  lastFeedMs = millis();
  feedCount++;

  if (timeSynced()) {
    lastFeedEpoch = (uint32_t)time(nullptr);
    refreshFeedDay();  // pastikan tanggal benar sebelum simpan
    feedCount = min(feedCount, MAX_FEED_PER_DAY);
    prefs.putUInt("lastFeed", lastFeedEpoch);
  }
  prefs.putUChar("feedCount", feedCount);
  prefs.putString("feedDay", feedDay);

  message = "Pakan diberikan.";
  Serial.println("Feed selesai.");
  return FEED_OK;
}

void runScheduledFeed(const char *source) {
  if (millis() - lastScheduleTryMs < SCHEDULE_RETRY_MS) return;
  lastScheduleTryMs = millis();

  String msg;
  FeedStatus st = feedNow(true, msg);
  Serial.printf("Jadwal (%s): %s\n", source, msg.c_str());

  if (st == FEED_OK) {
    notifyOwner("Pakan terjadwal (" + String(source) + ") diberikan.\nLevel: " + levelText());
  } else {
    notifyOwner("Feed terjadwal (" + String(source) + ") gagal: " + msg);
  }
}

void checkScheduler() {
  if (!timeSynced()) return;
  if (millis() - bootMs < BOOT_GRACE_MS) return;

  time_t now = time(nullptr);
  struct tm tmNow;
  localtime_r(&now, &tmNow);
  int minuteOfDay = tmNow.tm_hour * 60 + tmNow.tm_min;

  if (minuteOfDay == lastScheduleMinute) return;
  lastScheduleMinute = minuteOfDay;

  refreshFeedDay();

  if (intervalHours > 0) {
    if (lastFeedEpoch == 0) {
      lastFeedEpoch = (uint32_t)now;
      prefs.putUInt("lastFeed", lastFeedEpoch);
      Serial.println("Jadwal: hitungan interval dimulai sekarang.");
      return;
    }
    if ((uint32_t)now - lastFeedEpoch >= (uint32_t)intervalHours * 3600UL) {
      runScheduledFeed("interval");
    }
    return;
  }

  for (uint8_t i = 0; i < dailyCount; i++) {
    if (dailyHour[i] * 60 + dailyMinute[i] == minuteOfDay) {
      runScheduledFeed("harian");
      return;
    }
  }
}

void checkLevelAlert() {
  if (!levelValid) return;
  if (levelPct > 10) {
    lastAlertedLevel = 255;
    return;
  }
  if (lastAlertedLevel == levelPct) return;
  lastAlertedLevel = levelPct;

  if (levelPct == 0) {
    notifyOwner("Pakan habis. Isi ulang cone.");
  } else {
    notifyOwner("Level pakan " + String(levelPct) + "%. Segera isi ulang.");
  }
}

// ============================================================
// WIFI + NTP
// ============================================================
void updateWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted) {
      configTzTime("WIB-7", "pool.ntp.org", "time.google.com");
      ntpStarted = true;
      Serial.print("WiFi: OK, IP ");
      Serial.println(WiFi.localIP());
    }
    if (!ntpLogged && timeSynced()) {
      ntpLogged = true;
      Serial.printf("NTP: OK %s\n", timeText(time(nullptr), "%d/%m/%Y %H:%M:%S").c_str());
    }
    return;
  }

  if (WiFi.status() == WL_IDLE_STATUS) return;
  if (millis() - lastWifiAttemptMs < WIFI_RETRY_MS) return;

  lastWifiAttemptMs = millis();
  Serial.println("WiFi: mencoba ulang...");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

// ============================================================
// TELEGRAM
// ============================================================
void notifyOwner(const String &text) {
  if (WiFi.status() != WL_CONNECTED) return;
  if (String(ALLOWED_CHAT_ID) == "ISI_CHAT_ID") return;
  bot.sendMessage(ALLOWED_CHAT_ID, text, "");
}

String scheduleSummary() {
  if (intervalHours > 0) return "tiap " + String(intervalHours) + " jam";
  if (dailyCount > 0) {
    String s = "harian";
    for (uint8_t i = 0; i < dailyCount; i++) {
      s += (i == 0) ? " " : ", ";
      s += hhmm(dailyHour[i], dailyMinute[i]);
    }
    return s;
  }
  return "belum diatur";
}

String nextFeedText() {
  if (!timeSynced()) return "waktu belum sinkron";
  time_t now = time(nullptr);

  if (intervalHours > 0) {
    if (lastFeedEpoch == 0) return "setelah feed pertama";
    time_t next = (time_t)lastFeedEpoch + (time_t)intervalHours * 3600;
    if (next <= now) return "sekarang (menunggu jeda boot)";
    return timeText(next, "%d/%m %H:%M");
  }

  if (dailyCount == 0) return "-";

  struct tm tmNow;
  localtime_r(&now, &tmNow);
  int nowMin = tmNow.tm_hour * 60 + tmNow.tm_min;
  int best = -1;
  for (uint8_t i = 0; i < dailyCount; i++) {
    int slot = dailyHour[i] * 60 + dailyMinute[i];
    if (slot > nowMin && (best < 0 || slot < best)) best = slot;
  }

  struct tm tmNext = tmNow;
  tmNext.tm_sec = 0;
  tmNext.tm_isdst = -1;
  if (best < 0) {
    best = dailyHour[0] * 60 + dailyMinute[0];
    tmNext.tm_mday += 1;
  }
  tmNext.tm_hour = best / 60;
  tmNext.tm_min = best % 60;

  return timeText(mktime(&tmNext), "%d/%m %H:%M");
}

String statusText() {
  String s = "Status Pakan Ikan\n";
  s += "Suhu air : ";
  s += isnan(lastTempC) ? "--" : String(lastTempC, 1) + " C";
  s += "\nTDS      : ";
  s += isnan(lastTdsPpm) ? "--" : String(lastTdsPpm, 0) + " ppm";
  s += " (estimasi)\n";
  s += "Level    : " + levelText() + "\n";
  s += "WiFi     : ";
  if (WiFi.status() == WL_CONNECTED) {
    s += "OK (" + String(WiFi.RSSI()) + " dBm)";
  } else {
    s += "terputus";
  }
  s += "\nMakan terakhir: ";
  s += (lastFeedEpoch > 0) ? timeText((time_t)lastFeedEpoch, "%d/%m %H:%M") : "--";
  s += "\nHari ini : " + String(feedCount) + "/" + String(MAX_FEED_PER_DAY);
  s += "\nJadwal   : " + scheduleSummary();
  s += "\nBerikutnya: " + nextFeedText();
  return s;
}

String jadwalText() {
  String s = "Jadwal pakan\n";
  if (intervalHours > 0) {
    s += "Mode: tiap " + String(intervalHours) + " jam\n";
    s += "Berikutnya: " + nextFeedText();
  } else if (dailyCount > 0) {
    s += "Mode: harian\n";
    for (uint8_t i = 0; i < dailyCount; i++) {
      s += "  " + hhmm(dailyHour[i], dailyMinute[i]) + "\n";
    }
    s += "Berikutnya: " + nextFeedText();
  } else {
    s += "Belum ada jadwal.\n";
    s += "Pakai /interval 6 atau /harian 07:00";
  }
  return s;
}

void processTelegram() {
  if (String(BOT_TOKEN) == "ISI_TOKEN") return;
  if (WiFi.status() != WL_CONNECTED) return;
  if (millis() - lastBotPollMs < BOT_POLL_MS) return;
  lastBotPollMs = millis();

  if (!telegramStateLoaded) {
    if (!bot.getMe()) {
      // Diagnostik: penyebab paling sering waktu NTP belum sinkron atau token salah.
      if (millis() - lastTelegramDiagMs > 15000) {
        lastTelegramDiagMs = millis();
        Serial.printf("Telegram: getMe gagal (waktu %s, WiFi %d, RSSI %d, heap %lu)\n",
                      timeSynced() ? "OK" : "belum sinkron",
                      WiFi.status(), WiFi.RSSI(),
                      (unsigned long)ESP.getFreeHeap());
        String raw = bot.sendGetToTelegram(bot.buildCommand("getMe"));
        Serial.printf("Telegram: respons '%s'\n", raw.c_str());
        secured_client.stop();
      }
      return;  // coba lagi nanti
    }
    Serial.printf("Telegram: terhubung sebagai @%s\n", bot.userName.c_str());
    telegramStateLoaded = true;

    if (prefs.isKey("updId")) {
      bot.last_message_received = savedUpdateId;
      Serial.printf("Telegram: lanjut dari update %ld\n", savedUpdateId);
    } else {
      // offset -1: ambil update terakhir, semua yang lebih lama dibuang.
      bot.getUpdates(-1);
      savedUpdateId = bot.last_message_received;
      prefs.putLong("updId", savedUpdateId);
      Serial.println("Telegram: pesan lama dibuang.");
    }
    return;
  }

  int n = bot.getUpdates(bot.last_message_received + 1);
  if (n <= 0) return;

  for (int i = 0; i < n; i++) {
    handleTelegramMessage(bot.messages[i]);
  }

  if (bot.last_message_received != savedUpdateId) {
    savedUpdateId = bot.last_message_received;
    prefs.putLong("updId", savedUpdateId);
  }
}

void handleTelegramMessage(const telegramMessage &msg) {
  String text = msg.text;
  text.trim();
  if (text.length() == 0) return;

  String chat = msg.chat_id;
  if (chat != ALLOWED_CHAT_ID) {
    bot.sendMessage(chat, "Chat ini tidak diizinkan.", "");
    return;
  }

  String cmd = text;
  String arg;
  int sp = text.indexOf(' ');
  if (sp > 0) {
    cmd = text.substring(0, sp);
    arg = text.substring(sp + 1);
    arg.trim();
  }
  int at = cmd.indexOf('@');
  if (at > 0) cmd = cmd.substring(0, at);
  cmd.toLowerCase();

  Serial.printf("Telegram: %s %s\n", cmd.c_str(), arg.c_str());

  if (cmd == "/start" || cmd == "/help") {
    String s = "Bot pakan ikan aktif.\n\n";
    s += "/status - suhu, TDS, level, jadwal\n";
    s += "/level - level pakan\n";
    s += "/feed - minta konfirmasi feed\n";
    s += "/feed confirm - jalankan feed\n";
    s += "/jadwal - lihat jadwal\n";
    s += "/interval 6 - feed tiap 6 jam\n";
    s += "/interval off - matikan interval\n";
    s += "/harian 07:00 - tambah jam harian (maks 6)\n";
    s += "/hapus 07:00 - hapus satu jam\n";
    s += "/hapus all - hapus semua jam harian";
    bot.sendMessage(chat, s, "");
    return;
  }

  if (cmd == "/status") {
    bot.sendMessage(chat, statusText(), "");
    return;
  }

  if (cmd == "/level") {
    String s = "Level pakan: " + levelText();
    if (!levelValid) s += " (sensor tidak terbaca)";
    bot.sendMessage(chat, s, "");
    return;
  }

  if (cmd == "/feed") {
    if (arg == "confirm") {
      if (confirmUntilMs == 0 || millis() > confirmUntilMs) {
        confirmUntilMs = 0;
        bot.sendMessage(chat, "Tidak ada permintaan feed yang aktif. Kirim /feed dulu.", "");
        return;
      }
      confirmUntilMs = 0;
      String result;
      FeedStatus st = feedNow(false, result);
      bot.sendMessage(chat, result, "");
      if (st != FEED_OK) beep(1, 150);
      return;
    }

    confirmUntilMs = millis() + CONFIRM_WINDOW_MS;
    String s = "Kirim /feed confirm dalam 60 detik untuk memberi pakan sekarang.\n";
    s += "Level: " + levelText();
    if (levelValid && levelPct == 0) s += "\nPeringatan: level 0%, pakan mungkin habis.";
    bot.sendMessage(chat, s, "");
    return;
  }

  if (cmd == "/jadwal") {
    bot.sendMessage(chat, jadwalText(), "");
    return;
  }

  if (cmd == "/interval") {
    if (arg.length() == 0) {
      String s = "Interval sekarang: ";
      s += (intervalHours > 0) ? "tiap " + String(intervalHours) + " jam" : "mati";
      bot.sendMessage(chat, s, "");
      return;
    }

    String a = arg;
    a.toLowerCase();
    if (a == "off" || a == "0") {
      intervalHours = 0;
      saveSchedule();
      bot.sendMessage(chat, "Interval dimatikan.", "");
      return;
    }

    int h = arg.toInt();
    if (h < 1 || h > 24) {
      bot.sendMessage(chat, "Format: /interval 6 (1-24 jam) atau /interval off", "");
      return;
    }

    intervalHours = h;
    dailyCount = 0;  // mode eksklusif
    saveSchedule();
    bot.sendMessage(chat, "Feed tiap " + String(h) + " jam. Jadwal harian dihapus.", "");
    return;
  }

  if (cmd == "/harian") {
    if (arg.length() == 0) {
      bot.sendMessage(chat, jadwalText(), "");
      return;
    }

    uint8_t h, m;
    if (!parseHHMM(arg, h, m)) {
      bot.sendMessage(chat, "Format: /harian 07:00", "");
      return;
    }
    for (uint8_t i = 0; i < dailyCount; i++) {
      if (dailyHour[i] == h && dailyMinute[i] == m) {
        bot.sendMessage(chat, "Jam " + hhmm(h, m) + " sudah ada.", "");
        return;
      }
    }
    if (dailyCount >= MAX_DAILY_SLOTS) {
      bot.sendMessage(chat, "Maksimal 6 jam harian. Hapus dulu dengan /hapus.", "");
      return;
    }

    intervalHours = 0;  // mode eksklusif
    dailyHour[dailyCount] = h;
    dailyMinute[dailyCount] = m;
    dailyCount++;
    sortDaily();
    saveSchedule();
    bot.sendMessage(chat, "Jadwal harian: " + dailyToString(), "");
    return;
  }

  if (cmd == "/hapus") {
    if (arg.length() == 0) {
      bot.sendMessage(chat, "Format: /hapus 07:00 atau /hapus all", "");
      return;
    }

    if (arg == "all") {
      dailyCount = 0;
      saveDaily();
      bot.sendMessage(chat, "Semua jadwal harian dihapus.", "");
      return;
    }

    uint8_t h, m;
    if (!parseHHMM(arg, h, m)) {
      bot.sendMessage(chat, "Format: /hapus 07:00 atau /hapus all", "");
      return;
    }

    bool found = false;
    for (uint8_t i = 0; i < dailyCount; i++) {
      if (dailyHour[i] == h && dailyMinute[i] == m) {
        for (uint8_t j = i; j + 1 < dailyCount; j++) {
          dailyHour[j] = dailyHour[j + 1];
          dailyMinute[j] = dailyMinute[j + 1];
        }
        dailyCount--;
        found = true;
        break;
      }
    }

    saveDaily();
    bot.sendMessage(chat, found ? "Jam " + hhmm(h, m) + " dihapus."
                               : "Jam " + hhmm(h, m) + " tidak ditemukan.", "");
    return;
  }

  bot.sendMessage(chat, "Perintah tidak dikenal. Kirim /help.", "");
}

// ============================================================
// SERIAL
// ============================================================
String tempText() {
  return isnan(lastTempC) ? "--" : String(lastTempC, 1);
}

String tdsText() {
  return isnan(lastTdsPpm) ? "--" : String(lastTdsPpm, 0);
}

void printStatus() {
  Serial.println("---------- STATUS ----------");
  Serial.printf("Suhu    : %s C\n", tempText().c_str());
  Serial.printf("TDS     : %s ppm (%lu mV)\n", tdsText().c_str(), (unsigned long)lastTdsMv);
  if (levelValid) {
    Serial.printf("Pakan   : %u%%\n", levelPct);
  } else {
    Serial.println("Pakan   : -- (sensor tidak terbaca)");
  }
  Serial.printf("WiFi    : %s\n", WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "terputus");
  Serial.printf("Waktu   : %s\n", timeSynced() ? timeText(time(nullptr), "%d/%m/%Y %H:%M:%S").c_str() : "belum sinkron");
  Serial.printf("Jadwal  : %s, berikutnya %s\n", scheduleSummary().c_str(), nextFeedText().c_str());
  Serial.printf("Feed    : %u/%u hari ini, terakhir %s\n",
                feedCount, MAX_FEED_PER_DAY,
                (lastFeedEpoch > 0) ? timeText((time_t)lastFeedEpoch, "%d/%m %H:%M").c_str() : "--");
  Serial.printf("Uptime  : %lu detik\n", millis() / 1000);
  Serial.println("----------------------------");
}
