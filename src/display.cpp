#include "display.h"
#include "config.h"

#if HAS_OLED || HAS_LCD_I2C
#include <Wire.h>
#endif

#if HAS_OLED
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

static Adafruit_SSD1306 g_oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
static bool g_oledReady = false;
#endif

#if HAS_LCD_I2C
#include <LiquidCrystal_I2C.h>

static LiquidCrystal_I2C* g_lcd = nullptr;
static bool g_lcdReady = false;
static uint8_t g_lcdAddr = 0;

static bool probeI2C(uint8_t addr) {
  Wire.beginTransmission(addr);
  return (Wire.endTransmission() == 0);
}

static void printLcdLine(uint8_t row, const char* text) {
  if (!g_lcdReady || !g_lcd) return;
  char buf[LCD_I2C_COLS + 1];
  snprintf(buf, sizeof(buf), "%-16.16s", text);
  g_lcd->setCursor(0, row);
  g_lcd->print(buf);
}
#endif

static unsigned long g_lastRenderMs = 0;

namespace Display {

void begin() {
#if HAS_OLED || HAS_LCD_I2C
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
#endif

#if HAS_OLED
  if (g_oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
    g_oledReady = true;
    g_oled.clearDisplay();
    g_oled.setTextColor(SSD1306_WHITE);
    Serial.printf("[DISPLAY] OLED 128x64 ready @ 0x%02X\n", OLED_I2C_ADDR);
  } else {
    Serial.println(F("[DISPLAY] OLED tidak merespons."));
  }
#endif

#if HAS_LCD_I2C
  static const uint8_t CANDIDATES[] = {0x27, 0x3F};
  for (uint8_t addr : CANDIDATES) {
    if (probeI2C(addr)) {
      g_lcdAddr = addr;
      break;
    }
  }
  if (g_lcdAddr != 0) {
    g_lcd = new LiquidCrystal_I2C(g_lcdAddr, LCD_I2C_COLS, LCD_I2C_ROWS);
    g_lcd->init();
    g_lcd->backlight();
    g_lcdReady = true;
    Serial.printf("[DISPLAY] LCD 16x2 I2C ready @ 0x%02X\n", g_lcdAddr);
  } else {
    Serial.println(F("[DISPLAY] LCD 16x2 I2C tidak terdeteksi di 0x27/0x3F (cek kabel VCC 5V, GND, SDA=D2, SCL=D1)."));
  }
#endif

  showSplash("SMART TEMP", "SMKN 1 BOYOLANGU");
}

void showSplash(const char* line1, const char* line2) {
#if HAS_OLED
  if (g_oledReady) {
    g_oled.clearDisplay();
    g_oled.setTextSize(2);
    g_oled.setCursor(4, 12);
    g_oled.println(line1);
    g_oled.setTextSize(1);
    g_oled.setCursor(4, 40);
    g_oled.println(line2);
    g_oled.display();
  }
#endif

#if HAS_LCD_I2C
  if (g_lcdReady) {
    printLcdLine(0, line1);
    printLcdLine(1, line2);
  }
#endif

#if !HAS_OLED && !HAS_LCD_I2C
  (void)line1;
  (void)line2;
#endif
}

void render(const SystemState& state) {
  unsigned long now = millis();
  if (now - g_lastRenderMs < OLED_REFRESH_MS && g_lastRenderMs != 0) return;
  g_lastRenderMs = now;

#if HAS_OLED
  if (g_oledReady) {
    g_oled.clearDisplay();

    // Header bar (y = 0..10): Status koneksi & alert badge
    g_oled.setTextSize(1);
    g_oled.setCursor(0, 0);
    if (!state.wifiConfigured) {
      g_oled.print(F("LOCAL"));
    } else if (state.wifiConnected && state.mqttConnected) {
      g_oled.print(F("WIFI+MQTT"));
    } else if (state.wifiConnected) {
      g_oled.print(F("WIFI OK"));
    } else {
      g_oled.print(F("NO WIFI"));
    }

    const char* st = alertLevelToStr(state.alertLevel);
    int16_t badgeW = strlen(st) * 6 + 6;
    int16_t badgeX = OLED_WIDTH - badgeW;
    if (state.alertLevel == AlertLevel::PANAS) {
      g_oled.fillRect(badgeX, 0, badgeW, 10, SSD1306_WHITE);
      g_oled.setTextColor(SSD1306_BLACK);
      g_oled.setCursor(badgeX + 3, 1);
      g_oled.print(st);
      g_oled.setTextColor(SSD1306_WHITE);
    } else {
      g_oled.setCursor(badgeX + 3, 1);
      g_oled.print(st);
    }
    g_oled.drawFastHLine(0, 11, OLED_WIDTH, SSD1306_WHITE);

    // Suhu besar di tengah kiri
    g_oled.setTextSize(2);
    g_oled.setCursor(0, 17);
    if (state.hasTemperature) {
      g_oled.printf("%.1fC", state.temperatureC);
    } else {
      g_oled.print(F("--.-C"));
    }

    // Kelembapan di kanan tengah
    g_oled.setTextSize(1);
    g_oled.setCursor(82, 17);
    g_oled.print(F("HUM"));
    g_oled.setCursor(82, 27);
    if (state.hasHumidity) {
      g_oled.printf("%.0f%%", state.humidityPct);
    } else {
      g_oled.print(F("N/A"));
    }

    g_oled.drawFastHLine(0, 39, OLED_WIDTH, SSD1306_WHITE);

    // Baris bawah 1: Mode & Kipas
    g_oled.setCursor(0, 43);
    g_oled.printf("MODE:%-6s FAN:%s",
                  state.modeAuto ? "AUTO" : "MANUAL",
                  state.relayOn ? "ON" : "OFF");

    // Baris bawah 2: Threshold & status DB/PIR
    g_oled.setCursor(0, 54);
    g_oled.printf("THR:%.1fC", state.thresholdC);
    g_oled.setCursor(74, 54);
#if HAS_PIR
    g_oled.printf("PIR:%s", state.pirDetected ? "ADA" : "NO");
#else
    g_oled.print(state.supaConfigured ? F("DB:ON") : F("DB:OFF"));
#endif

    g_oled.display();
  }
#endif

#if HAS_LCD_I2C
  if (g_lcdReady) {
    char line0[20];
    char line1[20];

    if (state.hasTemperature && state.hasHumidity) {
      snprintf(line0, sizeof(line0), "T:%4.1fC  H:%3.0f%%", state.temperatureC, state.humidityPct);
    } else if (state.hasTemperature) {
      snprintf(line0, sizeof(line0), "T:%4.1fC  H:N/A", state.temperatureC);
    } else {
      snprintf(line0, sizeof(line0), "T:--.-C  H:N/A");
    }

    // Bergantian halus setiap 3 detik di baris ke-2 agar semua info terbaca jelas
    bool showPageB = ((now / 3000UL) % 2UL == 1UL);
    if (!showPageB) {
      snprintf(line1, sizeof(line1), "FAN:%-3s  %-6s",
               state.relayOn ? "ON" : "OFF",
               alertLevelToStr(state.alertLevel));
    } else {
      snprintf(line1, sizeof(line1), "%-6s THR:%4.1fC",
               state.modeAuto ? "AUTO" : "MANUAL",
               state.thresholdC);
    }

    printLcdLine(0, line0);
    printLcdLine(1, line1);
  }
#endif
}

} // namespace Display
