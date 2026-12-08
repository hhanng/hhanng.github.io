#include <SPI.h>
#include <WiFi.h>
#include <time.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// =====================================================================
//  FILL IN YOUR WIFI BELOW. 2.4 GHz networks only - ESP32 cannot see
//  5 GHz. Keep the quotes, just type between them.
// =====================================================================
//  You can list more than one network. It tries them in order and uses
//  whichever is reachable, so you can keep home WiFi AND a phone hotspot.
struct WifiNetwork { const char* ssid; const char* password; };

WifiNetwork WIFI_NETWORKS[] = {
  { "", "" },     // 1. home WiFi   <-- your network name and password
  { "", "" },     // 2. phone hotspot  <-- your network name and password
};
const int WIFI_COUNT = sizeof(WIFI_NETWORKS) / sizeof(WIFI_NETWORKS[0]);
// =====================================================================

// Chime: 2 short beeps at the top of every hour.
// Quiet hours - no chiming between these (set both to -1 to always chime).
const int QUIET_START_HOUR = -1;  // -1 = chime around the clock
const int QUIET_END_HOUR   = -1;

// Dallas time, switches to daylight saving automatically
const char* TZ_RULE = "CST6CDT,M3.2.0,M11.1.0/2";

const char* FISH_NAME  = "BUBBLES";
const char* SHOCK_TEXT = "SPLASH!";
const char* COLD_TEXT  = "BRR!";
const char* WARM_TEXT  = "TOASTY";

// 1.3" OLED (SH1106 - 7-pin SPI)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_DC   21
#define OLED_RST  22
#define OLED_CS   5

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &SPI, OLED_DC, OLED_RST, OLED_CS);

// Pins
const int TILT_PIN        = 4;    // tilt sensor (optional)
const int TEMP_DATA_PIN   = 14;   // DS18B20 S
const int TEMP_POWER_PIN  = 27;   // DS18B20 VCC - GPIO driven HIGH
const int TEMP_GND_PIN    = 25;   // DS18B20 GND - GPIO driven LOW
const int BUZZER_PIN      = 33;   // buzzer S  (buzzer VCC -> 5V, GND -> real GND)

// Temperature thresholds, degrees F
const float COLD_BELOW = 68.0;
const float WARM_ABOVE = 84.0;

OneWire oneWire(TEMP_DATA_PIN);
DallasTemperature sensors(&oneWire);

// --- PIXEL ART BITMAPS (Goldfish 24x16) ---
const unsigned char FISH_R_1[] PROGMEM = {
  0x00, 0x3E, 0x00, 0x00, 0x7F, 0x00, 0x70, 0x3F, 0x00, 0x7C, 0xFF, 0xC0,
  0x3D, 0xFF, 0xF0, 0x1E, 0xFF, 0x18, 0x0F, 0x7E, 0x4C, 0x07, 0xFE, 0x0E,
  0x0F, 0xBF, 0x1E, 0x1F, 0x3F, 0xF8, 0x3E, 0xFF, 0xF8, 0x7C, 0x7F, 0xF0,
  0x38, 0x3F, 0xE0, 0x00, 0x1D, 0x80, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00
};
const unsigned char FISH_R_2[] PROGMEM = {
  0x00, 0x3E, 0x00, 0x00, 0x7F, 0x00, 0x38, 0x3F, 0x00, 0x7C, 0xFF, 0xC0,
  0x7D, 0xFF, 0xF0, 0x3E, 0xFF, 0x18, 0x1F, 0x7E, 0x4C, 0x0F, 0xFE, 0x0E,
  0x1F, 0xBF, 0x1E, 0x3F, 0x3F, 0xF8, 0x1E, 0xFF, 0xF8, 0x3C, 0x7F, 0xF0,
  0x18, 0x3F, 0xE0, 0x00, 0x1B, 0x80, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00
};
const unsigned char FISH_L_1[] PROGMEM = {
  0x00, 0x7C, 0x00, 0x00, 0xFE, 0x00, 0x00, 0xFC, 0x0E, 0x03, 0xFF, 0x3E,
  0x0F, 0xFF, 0xBC, 0x18, 0xFF, 0x78, 0x32, 0x7E, 0xF0, 0x70, 0x7F, 0xE0,
  0x78, 0xFD, 0xF0, 0x1F, 0xFC, 0xF8, 0x1F, 0xFF, 0x7C, 0x0F, 0xFE, 0x3E,
  0x07, 0xFC, 0x1C, 0x01, 0xB8, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00
};
const unsigned char FISH_L_2[] PROGMEM = {
  0x00, 0x7C, 0x00, 0x00, 0xFE, 0x00, 0x00, 0xFC, 0x1C, 0x03, 0xFF, 0x3E,
  0x0F, 0xFF, 0xBE, 0x18, 0xFF, 0x7C, 0x32, 0x7E, 0xF8, 0x70, 0x7F, 0xF0,
  0x78, 0xFD, 0xF8, 0x1F, 0xFC, 0xFC, 0x1F, 0xFF, 0x78, 0x0F, 0xFE, 0x3C,
  0x07, 0xFC, 0x18, 0x01, 0xD8, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00
};
const unsigned char FISH_R_SHOCK[] PROGMEM = {
  0x00, 0x3E, 0x00, 0x00, 0x7F, 0x00, 0x70, 0x3F, 0x00, 0x7C, 0xFF, 0xC0,
  0x3D, 0xFC, 0x18, 0x1E, 0xF9, 0xCC, 0x0F, 0x79, 0x4E, 0x07, 0xF9, 0xCE,
  0x0F, 0xB8, 0x1E, 0x1F, 0x3F, 0xF8, 0x3E, 0xFF, 0xD8, 0x7C, 0x7F, 0xF0,
  0x38, 0x3F, 0xE0, 0x00, 0x1D, 0x80, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00
};
const unsigned char FISH_L_SHOCK[] PROGMEM = {
  0x00, 0x7C, 0x00, 0x00, 0xFE, 0x00, 0x00, 0xFC, 0x0E, 0x03, 0xFF, 0x3E,
  0x18, 0x3F, 0xBC, 0x33, 0x9F, 0x78, 0x72, 0x9E, 0xF0, 0x73, 0x9F, 0xE0,
  0x78, 0x1D, 0xF0, 0x1F, 0xFC, 0xF8, 0x1B, 0xFF, 0x7C, 0x0F, 0xFE, 0x3E,
  0x07, 0xFC, 0x1C, 0x01, 0xB8, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00
};

// --- CORAL BITMAPS (16x14 and 16x10) ---
const unsigned char CORAL_BIG[] PROGMEM = {
  0x0C, 0x18, 0x1C, 0x38, 0x5D, 0x3A, 0xDD, 0xBB, 0xCF, 0x3B, 0x6F, 0x76,
  0x3F, 0xF6, 0x1F, 0xEC, 0x0F, 0xF8, 0x07, 0xF0, 0x07, 0xF0, 0x0F, 0xF8,
  0x1F, 0xFC, 0x7F, 0xFF
};
const unsigned char CORAL_SMALL[] PROGMEM = {
  0x26, 0x40, 0x66, 0x60, 0x6F, 0x60, 0x3F, 0xC0, 0x5F, 0xA0, 0xFF, 0xE0,
  0x7F, 0xC0, 0x3F, 0x80, 0x7F, 0xC0, 0xFF, 0xF0
};

struct Bubble {
  float x, y, speed, phase;
  int r;
  int origin; // 0 = fish mouth, 1 = left coral, 2 = right coral, 3 = seaweed
};

Bubble bubbles[6] = {
  {12, 45, 0.9, 0.0, 1, 1},
  {114, 38, 1.1, 1.7, 2, 2},
  {60, 30, 1.3, 3.1, 2, 0},
  {64, 20, 1.0, 4.5, 1, 0},
  {100, 50, 0.8, 2.2, 0, 3},
  {28, 42, 0.7, 0.9, 1, 3}
};

float fishX = 36.0;
float fishY = 33.0;
int fishDir = 1;
int shakeTimer = 0;
unsigned long frameCount = 0;

// Temperature state
bool  haveSensor   = false;
bool  tempPending  = false;
float tempF        = NAN;
unsigned long lastTempRequest = 0;

// Chime state
int  lastChimeKey  = -1;
int  lastMoodBeep  = 0;   // 0 = normal, -1 = cold, 1 = warm

// ---------- Buzzer ----------
// Works for both active and passive buzzers: we toggle the pin ourselves
// instead of relying on tone(), which is missing on some ESP32 cores.
void beep(int freq, int ms) {
  if (freq <= 0 || ms <= 0) return;
  int halfPeriod = 500000 / freq;              // microseconds
  long cycles = ((long)ms * 1000L) / (halfPeriod * 2L);
  for (long i = 0; i < cycles; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(BUZZER_PIN, LOW);
    delayMicroseconds(halfPeriod);
  }
}

void chime(int times) {
  for (int i = 0; i < times; i++) {
    beep(1760, 110);
    if (i < times - 1) delay(130);
  }
}

void startupJingle() {
  beep(880, 70);  delay(40);
  beep(1175, 70); delay(40);
  beep(1568, 110);
}

void moodBeep(bool cold) {
  if (cold) { beep(600, 90); delay(60); beep(450, 160); }
  else      { beep(1200, 90); delay(60); beep(1600, 160); }
}

bool inQuietHours(int hour) {
  if (QUIET_START_HOUR < 0 || QUIET_END_HOUR < 0) return false;
  if (QUIET_START_HOUR <= QUIET_END_HOUR)
    return hour >= QUIET_START_HOUR && hour < QUIET_END_HOUR;
  return hour >= QUIET_START_HOUR || hour < QUIET_END_HOUR;   // wraps midnight
}

// ---------- Boot screen ----------
void bootMessage(const char* line1, const char* line2) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(2, 20);
  display.print(line1);
  if (line2) { display.setCursor(2, 34); display.print(line2); }
  display.display();
}

void setup() {
  Serial.begin(9600);

  // Power rails borrowed from GPIO pins (DS18B20 draws about 1.5 mA)
  pinMode(TEMP_POWER_PIN, OUTPUT);
  digitalWrite(TEMP_POWER_PIN, HIGH);
  pinMode(TEMP_GND_PIN, OUTPUT);
  digitalWrite(TEMP_GND_PIN, LOW);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(TILT_PIN, INPUT_PULLUP);

  if (!display.begin(0, true)) {
    Serial.println("Failed to initialize SH1106 SPI display");
    while (true);
  }
  display.clearDisplay();
  display.display();

  delay(300);                       // let the DS18B20 power up
  sensors.begin();
  sensors.setResolution(9);         // 9-bit: ~94 ms per reading
  sensors.setWaitForConversion(false);
  haveSensor = (sensors.getDeviceCount() > 0);
  Serial.printf("DS18B20 found: %s\n", haveSensor ? "yes" : "NO");

  startupJingle();

  // ---- WiFi, only to learn the time ----
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  bool connected = false;
  for (int i = 0; i < WIFI_COUNT && !connected; i++) {
    if (strlen(WIFI_NETWORKS[i].ssid) == 0) continue;
    bootMessage("Connecting WiFi...", WIFI_NETWORKS[i].ssid);
    WiFi.begin(WIFI_NETWORKS[i].ssid, WIFI_NETWORKS[i].password);
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) delay(200);
    connected = (WiFi.status() == WL_CONNECTED);
  }

  configTzTime(TZ_RULE, "pool.ntp.org", "time.nist.gov");

  if (connected) {
    Serial.printf("WiFi connected to %s\n", WiFi.SSID().c_str());
    bootMessage("Getting the time...", NULL);
    struct tm tmNow;
    getLocalTime(&tmNow, 8000);          // wait for the first NTP answer
  } else {
    Serial.println("No WiFi yet - will keep retrying in the background");
    bootMessage("No WiFi yet.", "Will keep trying.");
    delay(1200);
  }
}

// Retried once a minute so the clock catches up whenever a network
// comes back - e.g. home WiFi switching on again in the morning.
void retryWifi() {
  static unsigned long lastTry = 0;
  static int nextIdx = 0;
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastTry < 60000) return;
  lastTry = millis();
  for (int n = 0; n < WIFI_COUNT; n++) {
    int i = (nextIdx + n) % WIFI_COUNT;
    if (strlen(WIFI_NETWORKS[i].ssid) == 0) continue;
    nextIdx = (i + 1) % WIFI_COUNT;
    WiFi.begin(WIFI_NETWORKS[i].ssid, WIFI_NETWORKS[i].password);
    return;
  }
}

void drawSeaweed(int baseX, int height, float t) {
  float sway = sin(t * 0.2) * 2.0;
  for (int i = 0; i < height; i++) {
    float ratio = (float)i / height;
    int sx = baseX + (int)(sin(ratio * 3.5 + t * 0.25) * (1.8 * ratio) + sway * ratio * 0.5);
    int sy = 61 - i;
    display.drawPixel(sx, sy, SH110X_WHITE);
    if (i % 4 == 2) {
      display.drawPixel(sx + ((i / 4) % 2 == 0 ? 1 : -1), sy, SH110X_WHITE);
    }
  }
}

void readTemperatureAsync() {
  if (!haveSensor) return;
  unsigned long now = millis();
  if (!tempPending && now - lastTempRequest > 2000) {
    sensors.requestTemperatures();
    tempPending = true;
    lastTempRequest = now;
  } else if (tempPending && now - lastTempRequest > 250) {
    float t = sensors.getTempFByIndex(0);
    if (t > -58.0 && t < 212.0) tempF = t;
    tempPending = false;
  }
}

void loop() {
  display.clearDisplay();
  frameCount++;

  readTemperatureAsync();
  retryWifi();

  // ---- clock ----
  struct tm tmNow;
  bool haveTime = getLocalTime(&tmNow, 0);

  if (haveTime) {
    int key = tmNow.tm_hour * 100 + tmNow.tm_min;
    if (tmNow.tm_min == 0 && key != lastChimeKey) {
      lastChimeKey = key;
      if (!inQuietHours(tmNow.tm_hour)) chime(2);
    }
  }

  // ---- mood from real temperature ----
  bool isCold = (!isnan(tempF) && tempF < COLD_BELOW);
  bool isWarm = (!isnan(tempF) && tempF > WARM_ABOVE);
  int mood = isCold ? -1 : (isWarm ? 1 : 0);
  if (mood != lastMoodBeep) {
    if (mood != 0 && (!haveTime || !inQuietHours(tmNow.tm_hour))) moodBeep(isCold);
    lastMoodBeep = mood;
  }

  if (digitalRead(TILT_PIN) == LOW) shakeTimer = 25;
  bool startled = (shakeTimer > 0);
  if (shakeTimer > 0) shakeTimer--;

  float speed = startled ? 2.4 : (isCold ? 0.55 : (isWarm ? 1.8 : 1.2));
  fishX += fishDir * speed;
  if (fishX > 96) fishDir = -1;
  if (fishX < 32) fishDir = 1;

  int bobY = (int)(fishY + sin(frameCount * 0.28) * 3.0) + (startled ? random(-2, 3) : 0);

  // 1. Water surface waves
  float amp = startled ? 2.5 : 1.2;
  float phase = frameCount * (startled ? 0.6 : 0.25);
  for (int x = 0; x < SCREEN_WIDTH; x++) {
    int wy = 11 + (int)(sin(x * 0.22 + phase) * amp);
    display.drawPixel(x, wy, SH110X_WHITE);
  }

  // 2. Seabed & pebbles
  display.drawLine(0, 62, 127, 62, SH110X_WHITE);
  for (int x = 3; x < 126; x += 7) display.drawPixel(x, 63, SH110X_WHITE);
  int pebbles[5] = {24, 48, 62, 78, 94};
  for (int i = 0; i < 5; i++) {
    display.drawPixel(pebbles[i], 61, SH110X_WHITE);
    display.drawPixel(pebbles[i] + 1, 61, SH110X_WHITE);
  }

  // 3. Corals & swaying seaweed
  display.drawBitmap(4, 48, CORAL_BIG, 16, 14, SH110X_WHITE);
  display.drawBitmap(108, 52, CORAL_SMALL, 16, 10, SH110X_WHITE);
  drawSeaweed(26, 16, frameCount);
  drawSeaweed(31, 11, frameCount);
  drawSeaweed(98, 18, frameCount);
  drawSeaweed(103, 13, frameCount);

  // 4. Bubbles
  for (int i = 0; i < 6; i++) {
    bubbles[i].y -= bubbles[i].speed * (startled ? 2.0 : 1.0);
    if (bubbles[i].y < 13) {
      if (bubbles[i].origin == 0) {
        bubbles[i].x = fishX + fishDir * 13;
        bubbles[i].y = bobY - 1;
      } else if (bubbles[i].origin == 1) {
        bubbles[i].x = 12;  bubbles[i].y = 47;
      } else if (bubbles[i].origin == 2) {
        bubbles[i].x = 114; bubbles[i].y = 51;
      } else {
        bubbles[i].x = (i == 4) ? 99 : 28;
        bubbles[i].y = 48;
      }
    }
    int bx = (int)(bubbles[i].x + sin(bubbles[i].y * 0.3 + bubbles[i].phase) * 1.5);
    int by = (int)bubbles[i].y;
    if (bubbles[i].r == 0) display.drawPixel(bx, by, SH110X_WHITE);
    else                   display.drawCircle(bx, by, bubbles[i].r, SH110X_WHITE);
  }

  // 5. Goldfish sprite
  const unsigned char* sprite;
  if (startled) {
    sprite = (fishDir == 1) ? FISH_R_SHOCK : FISH_L_SHOCK;
  } else {
    bool wag = ((frameCount / 3) % 2 == 0);
    if (fishDir == 1) sprite = wag ? FISH_R_1 : FISH_R_2;
    else              sprite = wag ? FISH_L_1 : FISH_L_2;
  }
  display.drawBitmap((int)fishX - 12, bobY - 8, sprite, 24, 16, SH110X_WHITE);

  if (isCold) {
    display.drawLine((int)fishX - 13, bobY - 9, (int)fishX - 10, bobY - 11, SH110X_WHITE);
    display.drawLine((int)fishX + 10, bobY - 11, (int)fishX + 13, bobY - 9, SH110X_WHITE);
  }

  // 6. Top bar: clock on the left, temperature on the right, mood in between
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(2, 1);
  if (haveTime) {
    char clockBuf[6];
    snprintf(clockBuf, sizeof(clockBuf), "%02d:%02d", tmNow.tm_hour, tmNow.tm_min);
    display.print(clockBuf);
  } else {
    display.print("--:--");
  }

  display.setCursor(92, 1);
  if (!haveSensor) {
    display.print("NO TMP");
  } else if (isnan(tempF)) {
    display.print(" --.-");
  } else {
    char tempBuf[8];
    snprintf(tempBuf, sizeof(tempBuf), "%4.1fF", tempF);
    display.print(tempBuf);
  }

  const char* status = NULL;
  if (startled)      status = SHOCK_TEXT;
  else if (isCold)   status = COLD_TEXT;
  else if (isWarm)   status = WARM_TEXT;
  else if ((frameCount / 120) % 2 == 0) status = FISH_NAME;
  if (status) {
    int w = strlen(status) * 6;
    display.setCursor(64 - w / 2, 1);
    display.print(status);
  }

  display.display();
  delay(45);
}
