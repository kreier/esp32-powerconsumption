/*
 * ESP32 Power Consumption Benchmark — LilyGO T-Display S2 (T8-S2)
 *
 * Target Hardware:
 *   - MCU:        ESP32-S2 (with 8 MB PSRAM, native USB)
 *   - Display:    ST7789 135x240 IPS TFT (BL=33, CS=34, MOSI=35, SCLK=36, DC=37, RST=38, MISO=4)
 *   - TF Card:    MicroSD slot (CS=10, MOSI=11, SCK=12, MISO=13)
 *   - Power/Bat:  GPIO14 HIGH enables peripheral/divider rail; GPIO9 reads LiPo via 100k/100k divider
 *   - Button:     GPIO0 (BOOT), active LOW
 *
 * Controls (Single-Button Standard, ADR-0002):
 *   - Short press (300 ms debounce): Cycle through menu items
 *   - Long press (>= 800 ms):        Activate selected 30-second power mode
 */

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <WiFi.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

// =============================================================================
// Pin Definitions (LilyGO T-Display S2 / T8-S2)
// =============================================================================

static constexpr int PIN_PWR_EN   = 14;  // Must be HIGH for battery ADC & peripheral power
static constexpr int PIN_BAT_ADC  = 9;   // LiPo via 100k/100k voltage divider (2x)
static constexpr int PIN_BTN_BOOT = 0;   // BOOT button (active LOW)

// ST7789 Display
static constexpr int PIN_TFT_BL   = 33;
static constexpr int PIN_TFT_CS   = 34;
static constexpr int PIN_TFT_MOSI = 35;
static constexpr int PIN_TFT_SCLK = 36;
static constexpr int PIN_TFT_DC   = 37;
static constexpr int PIN_TFT_RST  = 38;
static constexpr int PIN_TFT_MISO = 4;

// TF / MicroSD Card
static constexpr int PIN_SD_CS    = 10;
static constexpr int PIN_SD_MOSI  = 11;
static constexpr int PIN_SD_SCK   = 12;
static constexpr int PIN_SD_MISO  = 13;

// =============================================================================
// Timing & UI Constants
// =============================================================================

static constexpr uint32_t DEBOUNCE_MS       = 300;   // Anti-bounce for short press
static constexpr uint32_t LONG_PRESS_MS     = 800;   // Hold duration to activate mode
static constexpr uint32_t TEST_DURATION_MS  = 30000; // 30 seconds per power mode
static constexpr uint64_t TEST_DURATION_US  = 30ULL * 1000000ULL;

static constexpr uint16_t COLOR_BG          = ST77XX_BLACK;
static constexpr uint16_t COLOR_FG          = ST77XX_WHITE;
static constexpr uint16_t COLOR_ACCENT      = ST77XX_CYAN;
static constexpr uint16_t COLOR_ACTIVE      = ST77XX_GREEN;
static constexpr uint16_t COLOR_WARN        = ST77XX_YELLOW;
static constexpr uint16_t COLOR_MUTED       = 0x7BEF; // Mid gray

// =============================================================================
// SPI & Display Instances
// =============================================================================

SPIClass tftSPI(FSPI);
SPIClass sdSPI(HSPI);
Adafruit_ST7789 tft(&tftSPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

// =============================================================================
// Power Modes Menu
// =============================================================================

enum PowerMode {
  MODE_WIFI_ON = 0,
  MODE_WIFI_SCAN,
  MODE_LIGHT_SLEEP,
  MODE_DEEP_SLEEP,
  MODE_DISPLAY_OFF,
  MODE_DISPLAY_ON,
  MODE_LOW_FREQ,
  MODE_LOW_FREQ_DISP_OFF,
  MODE_COUNT
};

struct MenuItem {
  PowerMode mode;
  const char* label;
  const char* detail;
};

static const MenuItem MENU_ITEMS[MODE_COUNT] = {
  { MODE_WIFI_ON,           "Wi-Fi On (30s)",     "STA idle, radio active" },
  { MODE_WIFI_SCAN,         "Wi-Fi Scan (30s)",   "Active 2.4GHz scanning" },
  { MODE_LIGHT_SLEEP,       "Light Sleep (30s)",  "Timer wake, BL off" },
  { MODE_DEEP_SLEEP,        "Deep Sleep (30s)",   "Timer wake, reboots" },
  { MODE_DISPLAY_OFF,       "Display Off (30s)",  "Backlight & panel off" },
  { MODE_DISPLAY_ON,        "Display On (30s)",   "Full bright test screen" },
  { MODE_LOW_FREQ,          "Low Freq 80MHz",     "CPU 80MHz, Wi-Fi off" },
  { MODE_LOW_FREQ_DISP_OFF, "80MHz + Disp Off",   "CPU 80MHz, display off" }
};

static int selectedIndex = 0;
static bool sdCardPresent = false;
static uint32_t defaultCpuMhz = 240;

// Button state
static bool btnWasLow = false;
static uint32_t btnPressStartMs = 0;
static uint32_t btnLastActionMs = 0;
static bool btnLongHandled = false;

// =============================================================================
// Hardware Helpers
// =============================================================================

float readBatteryVoltage() {
  uint32_t sumMv = 0;
  const int samples = 8;
  for (int i = 0; i < samples; i++) {
    sumMv += analogReadMilliVolts(PIN_BAT_ADC);
    delay(2);
  }
  // 100k / 100k voltage divider -> multiply by 2.0
  return (static_cast<float>(sumMv) / samples) * 2.0f / 1000.0f;
}

void setBacklight(bool on) {
  digitalWrite(PIN_TFT_BL, on ? HIGH : LOW);
}

void checkSdCard() {
  sdSPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  sdCardPresent = SD.begin(PIN_SD_CS, sdSPI);
  if (sdCardPresent) {
    SD.end();
  }
}

// =============================================================================
// UI Rendering (240x135 landscape, rotation 1 or 3)
// =============================================================================

void drawHeader(const char* subtitle) {
  tft.fillScreen(COLOR_BG);
  tft.setTextWrap(false);

  // Top bar
  tft.fillRect(0, 0, 240, 22, 0x10A2);
  tft.setTextSize(1);
  tft.setTextColor(COLOR_ACCENT);
  tft.setCursor(6, 7);
  tft.print("T-Display S2 Power");

  // Battery & TF status on top right
  float vbat = readBatteryVoltage();
  tft.setTextColor(vbat > 3.4f ? COLOR_ACTIVE : COLOR_WARN);
  tft.setCursor(150, 7);
  tft.printf("%.2fV %s", vbat, sdCardPresent ? "TF" : "--");

  if (subtitle != nullptr) {
    tft.setTextColor(COLOR_MUTED);
    tft.setCursor(6, 26);
    tft.print(subtitle);
  }
}

void drawMenu() {
  drawHeader("Short:Next  Long:Run 30s");

  const int startY = 36;
  const int rowH = 12;
  for (int i = 0; i < MODE_COUNT; i++) {
    int y = startY + i * rowH;
    bool selected = (i == selectedIndex);
    if (selected) {
      tft.fillRect(4, y - 1, 232, rowH, 0x0210);
      tft.setTextColor(COLOR_ACTIVE);
      tft.setCursor(8, y + 2);
      tft.print("> ");
    } else {
      tft.setTextColor(COLOR_FG);
      tft.setCursor(8, y + 2);
      tft.print("  ");
    }
    tft.print(MENU_ITEMS[i].label);
  }
}

void drawRunningScreen(const MenuItem& item, uint32_t remainingSec, const char* extraLine) {
  drawHeader("RUNNING (Hold BOOT to stop)");
  tft.setTextSize(2);
  tft.setTextColor(COLOR_ACCENT);
  tft.setCursor(8, 44);
  tft.print(item.label);

  tft.setTextSize(1);
  tft.setTextColor(COLOR_FG);
  tft.setCursor(8, 70);
  tft.print(item.detail);

  if (extraLine != nullptr) {
    tft.setTextColor(COLOR_WARN);
    tft.setCursor(8, 86);
    tft.print(extraLine);
  }

  tft.setTextSize(2);
  tft.setTextColor(COLOR_ACTIVE);
  tft.setCursor(8, 108);
  tft.printf("Time left: %2lus", static_cast<unsigned long>(remainingSec));
}

bool waitWithAbort(uint32_t durationMs, const MenuItem& item, const char* extraLine = nullptr) {
  uint32_t startMs = millis();
  uint32_t lastShownSec = 999;
  uint32_t lowSinceMs = 0;

  while (millis() - startMs < durationMs) {
    uint32_t elapsed = millis() - startMs;
    uint32_t remainingSec = (durationMs - elapsed + 999) / 1000;
    if (remainingSec != lastShownSec) {
      lastShownSec = remainingSec;
      drawRunningScreen(item, remainingSec, extraLine);
    }

    // Allow long press (>= 800 ms) to abort active test early
    if (digitalRead(PIN_BTN_BOOT) == LOW) {
      if (lowSinceMs == 0) {
        lowSinceMs = millis();
      } else if (millis() - lowSinceMs >= LONG_PRESS_MS) {
        return false; // Aborted
      }
    } else {
      lowSinceMs = 0;
    }
    delay(50);
  }
  return true;
}

// =============================================================================
// Mode Execution
// =============================================================================

void runSelectedMode() {
  const MenuItem& item = MENU_ITEMS[selectedIndex];
  Serial.printf("[MODE] Starting: %s\n", item.label);

  switch (item.mode) {
    case MODE_WIFI_ON: {
      WiFi.mode(WIFI_STA);
      WiFi.disconnect(true);
      WiFi.setSleep(false);
      waitWithAbort(TEST_DURATION_MS, item, "Wi-Fi STA idle, modem-sleep off");
      WiFi.mode(WIFI_OFF);
      break;
    }

    case MODE_WIFI_SCAN: {
      WiFi.mode(WIFI_STA);
      WiFi.disconnect(true);
      uint32_t startMs = millis();
      int lastFound = 0;
      char buf[48];
      while (millis() - startMs < TEST_DURATION_MS) {
        uint32_t rem = (TEST_DURATION_MS - (millis() - startMs) + 999) / 1000;
        snprintf(buf, sizeof(buf), "Last scan: %d APs found", lastFound);
        drawRunningScreen(item, rem, buf);
        lastFound = WiFi.scanNetworks(false, true);
        WiFi.scanDelete();
        if (digitalRead(PIN_BTN_BOOT) == LOW) {
          delay(LONG_PRESS_MS);
          if (digitalRead(PIN_BTN_BOOT) == LOW) break;
        }
      }
      WiFi.mode(WIFI_OFF);
      break;
    }

    case MODE_LIGHT_SLEEP: {
      drawRunningScreen(item, 30, "Entering light sleep in 1s...");
      delay(1000);
      setBacklight(false);
      tft.enableDisplay(false);
      WiFi.mode(WIFI_OFF);
      esp_sleep_enable_timer_wakeup(TEST_DURATION_US);
      esp_light_sleep_start();
      tft.enableDisplay(true);
      setBacklight(true);
      drawHeader("Light Sleep Complete");
      tft.setCursor(8, 56);
      tft.setTextColor(COLOR_ACTIVE);
      tft.print("Woke from 30s light sleep");
      delay(2000);
      break;
    }

    case MODE_DEEP_SLEEP: {
      drawRunningScreen(item, 30, "Entering deep sleep (reboots)...");
      delay(1500);
      setBacklight(false);
      tft.enableDisplay(false);
      digitalWrite(PIN_PWR_EN, LOW);
      WiFi.mode(WIFI_OFF);
      esp_sleep_enable_timer_wakeup(TEST_DURATION_US);
      esp_deep_sleep_start();
      break;
    }

    case MODE_DISPLAY_OFF: {
      drawRunningScreen(item, 30, "Turning display OFF in 1s...");
      delay(1000);
      setBacklight(false);
      tft.enableDisplay(false);
      WiFi.mode(WIFI_OFF);
      uint32_t startMs = millis();
      while (millis() - startMs < TEST_DURATION_MS) {
        if (digitalRead(PIN_BTN_BOOT) == LOW) {
          delay(LONG_PRESS_MS);
          if (digitalRead(PIN_BTN_BOOT) == LOW) break;
        }
        delay(50);
      }
      tft.enableDisplay(true);
      setBacklight(true);
      break;
    }

    case MODE_DISPLAY_ON: {
      WiFi.mode(WIFI_OFF);
      tft.fillScreen(COLOR_FG);
      tft.setTextColor(COLOR_BG);
      tft.setTextSize(2);
      tft.setCursor(16, 48);
      tft.print("DISPLAY ON 30s");
      tft.setTextSize(1);
      tft.setCursor(16, 76);
      tft.print("Full white backlight load");
      uint32_t startMs = millis();
      while (millis() - startMs < TEST_DURATION_MS) {
        if (digitalRead(PIN_BTN_BOOT) == LOW) {
          delay(LONG_PRESS_MS);
          if (digitalRead(PIN_BTN_BOOT) == LOW) break;
        }
        delay(50);
      }
      break;
    }

    case MODE_LOW_FREQ: {
      WiFi.mode(WIFI_OFF);
      setCpuFrequencyMhz(80);
      char buf[48];
      snprintf(buf, sizeof(buf), "CPU: %lu MHz", static_cast<unsigned long>(getCpuFrequencyMhz()));
      waitWithAbort(TEST_DURATION_MS, item, buf);
      setCpuFrequencyMhz(defaultCpuMhz);
      break;
    }

    case MODE_LOW_FREQ_DISP_OFF: {
      drawRunningScreen(item, 30, "80MHz + Display OFF in 1s...");
      delay(1000);
      setBacklight(false);
      tft.enableDisplay(false);
      WiFi.mode(WIFI_OFF);
      setCpuFrequencyMhz(80);
      uint32_t startMs = millis();
      while (millis() - startMs < TEST_DURATION_MS) {
        if (digitalRead(PIN_BTN_BOOT) == LOW) {
          delay(LONG_PRESS_MS);
          if (digitalRead(PIN_BTN_BOOT) == LOW) break;
        }
        delay(50);
      }
      setCpuFrequencyMhz(defaultCpuMhz);
      tft.enableDisplay(true);
      setBacklight(true);
      break;
    }

    default:
      break;
  }

  Serial.printf("[MODE] Finished: %s\n", item.label);
  drawMenu();
}

// =============================================================================
// Arduino Setup & Loop
// =============================================================================

void setup() {
  Serial.begin(115200);
  delay(200);

  defaultCpuMhz = getCpuFrequencyMhz();

  // Enable peripheral and battery voltage divider rail
  pinMode(PIN_PWR_EN, OUTPUT);
  digitalWrite(PIN_PWR_EN, HIGH);

  pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
  pinMode(PIN_TFT_BL, OUTPUT);
  setBacklight(true);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BAT_ADC, ADC_11db);

  WiFi.mode(WIFI_OFF);

  // Initialize ST7789 display
  tftSPI.begin(PIN_TFT_SCLK, PIN_TFT_MISO, PIN_TFT_MOSI, PIN_TFT_CS);
  tft.init(135, 240);
  tft.setRotation(1);

  checkSdCard();

  esp_sleep_wakeup_cause_t wakeCause = esp_sleep_get_wakeup_cause();
  if (wakeCause == ESP_SLEEP_WAKEUP_TIMER) {
    drawHeader("Deep Sleep Wakeup");
    tft.setTextSize(1);
    tft.setTextColor(COLOR_ACTIVE);
    tft.setCursor(8, 56);
    tft.print("Woke from 30s deep sleep timer!");
    Serial.println("[BOOT] Woke from 30s deep sleep timer");
    delay(2000);
  }

  drawMenu();
  Serial.printf("[BOOT] T-Display S2 ready. Vbat=%.2fV, TF=%s\n",
                readBatteryVoltage(), sdCardPresent ? "OK" : "None");
}

void loop() {
  uint32_t now = millis();
  bool isLow = (digitalRead(PIN_BTN_BOOT) == LOW);

  if (isLow && !btnWasLow) {
    // Rising edge of press (active LOW)
    if (now - btnLastActionMs >= DEBOUNCE_MS) {
      btnWasLow = true;
      btnPressStartMs = now;
      btnLongHandled = false;
    }
  } else if (isLow && btnWasLow) {
    // Held down: check for long press
    if (!btnLongHandled && (now - btnPressStartMs >= LONG_PRESS_MS)) {
      btnLongHandled = true;
      btnLastActionMs = now;
      runSelectedMode();
      btnWasLow = (digitalRead(PIN_BTN_BOOT) == LOW);
    }
  } else if (!isLow && btnWasLow) {
    // Released
    btnWasLow = false;
    if (!btnLongHandled && (now - btnLastActionMs >= DEBOUNCE_MS)) {
      btnLastActionMs = now;
      selectedIndex = (selectedIndex + 1) % MODE_COUNT;
      drawMenu();
    }
  }

  delay(15);
}
