#include <Arduino.h>
#include <Wire.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

struct PinEntry {
  const char* label;
  uint8_t gpio;
};

static const PinEntry ALL_PINS[] = {
  {"D0", D0},
  {"D1", D1},
  {"D2", D2},
  {"D3", D3},
  {"D4", D4},
  {"D5", D5},
  {"D6", D6},
  {"D7", D7},
  {"D8", D8},
};
static const size_t PIN_COUNT = sizeof(ALL_PINS) / sizeof(ALL_PINS[0]);

static bool g_i2cFound = false;
static uint8_t g_oledAddr = 0;

static const char* identifyI2C(uint8_t addr) {
  switch (addr) {
    case 0x3C:
    case 0x3D:
      return "OLED Display (SSD1306/SH1106)";
    case 0x27:
    case 0x3F:
      return "LCD I2C Backpack (PCF8574)";
    case 0x68:
      return "MPU-6050 IMU atau DS3231/DS1307 RTC";
    case 0x69:
      return "MPU-6050 IMU (AD0=HIGH)";
    case 0x76:
    case 0x77:
      return "BMP180 / BMP280 / BME280 Pressure+Temp";
    case 0x23:
    case 0x5C:
      return "BH1750 Light Sensor";
    case 0x40:
      return "SHT20 / HTU21D / INA219";
    case 0x44:
    case 0x45:
      return "SHT30 / SHT31 Temp+Hum";
    default:
      return "Unknown I2C Device";
  }
}

static void scanI2C() {
  Serial.println(F("\n[1/5] Scanning I2C Bus (SDA=D2/GPIO4, SCL=D1/GPIO5)..."));
  g_i2cFound = false;
  g_oledAddr = 0;

  Wire.begin(D2, D1);
  Wire.setClock(100000);
  delay(50);

  uint8_t count = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    uint8_t err = Wire.endTransmission();
    if (err == 0) {
      count++;
      g_i2cFound = true;
      Serial.printf("  -> FOUND I2C 0x%02X : %s\n", addr, identifyI2C(addr));
      if (addr == 0x3C || addr == 0x3D) {
        g_oledAddr = addr;
      }
    }
    yield();
  }

  if (count == 0) {
    Serial.println(F("  -> Tidak ada perangkat I2C terdeteksi di D1/D2."));
  } else if (g_oledAddr != 0) {
    Adafruit_SSD1306 oled(128, 64, &Wire, -1);
    if (oled.begin(SSD1306_SWITCHCAPVCC, g_oledAddr)) {
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(0, 0);
      oled.println(F("SMART TEMP MONITOR"));
      oled.println(F("------------------"));
      oled.println(F("Hardware Scanner"));
      oled.printf("OLED OK @ 0x%02X\n", g_oledAddr);
      oled.display();
      Serial.printf("  -> OLED test pattern ditampilkan pada 0x%02X.\n", g_oledAddr);
    }
  }
}

static void scanOneWire() {
  Serial.println(F("\n[2/5] Scanning OneWire (DS18B20) pada pin GPIO..."));
  bool foundAny = false;

  for (size_t i = 0; i < PIN_COUNT; i++) {
    uint8_t gpio = ALL_PINS[i].gpio;
    // Skip D1/D2 jika I2C aktif agar tidak mengganggu bus I2C
    if (g_i2cFound && (gpio == D1 || gpio == D2)) continue;
    // D0 (GPIO16) tidak mendukung internal pull-up standar untuk OneWire, tapi tetap aman diuji singkat
    OneWire ow(gpio);
    uint8_t addr[8];
    ow.reset_search();
    delay(10);

    uint8_t foundAddrs[4][8];
    uint8_t foundCount = 0;
    while (foundCount < 4 && ow.search(addr)) {
      if (OneWire::crc8(addr, 7) != addr[7]) {
        continue;
      }
      // Abaikan alamat all-zero atau all-FF (noise)
      bool allZero = true, allFF = true;
      for (int b = 0; b < 8; b++) {
        if (addr[b] != 0x00) allZero = false;
        if (addr[b] != 0xFF) allFF = false;
      }
      if (allZero || allFF) continue;

      memcpy(foundAddrs[foundCount], addr, 8);
      foundCount++;
      yield();
    }

    if (foundCount > 0) {
      foundAny = true;
      DallasTemperature sensors(&ow);
      sensors.begin();
      sensors.requestTemperatures();
      delay(800);
      for (uint8_t d = 0; d < foundCount; d++) {
        Serial.printf("  -> FOUND OneWire on %s (GPIO%u) | ROM=", ALL_PINS[i].label, gpio);
        for (int b = 0; b < 8; b++) {
          Serial.printf("%02X", foundAddrs[d][b]);
        }
        if (foundAddrs[d][0] == 0x28) {
          float tempC = sensors.getTempC(foundAddrs[d]);
          Serial.printf(" | Type=DS18B20 | Temp=%.2f C\n", tempC);
        } else {
          Serial.printf(" | Family=0x%02X\n", foundAddrs[d][0]);
        }
      }
    }
  }

  if (!foundAny) {
    Serial.println(F("  -> Tidak ada sensor OneWire/DS18B20 terdeteksi."));
  }
}

static bool tryReadDHT(uint8_t gpio, uint8_t type, float& tempOut, float& humOut) {
  DHT dht(gpio, type);
  dht.begin();
  delay(250);
  for (int attempt = 0; attempt < 2; attempt++) {
    float h = dht.readHumidity(true);
    float t = dht.readTemperature(false, false);
    if (!isnan(h) && !isnan(t) && h >= 0.0f && h <= 100.0f && t > -40.0f && t < 85.0f) {
      tempOut = t;
      humOut = h;
      return true;
    }
    delay(1200);
    yield();
  }
  return false;
}

static void scanDHT() {
  Serial.println(F("\n[3/5] Scanning Sensor DHT11 / DHT22 pada pin GPIO..."));
  bool foundAny = false;

  for (size_t i = 0; i < PIN_COUNT; i++) {
    uint8_t gpio = ALL_PINS[i].gpio;
    if (g_i2cFound && (gpio == D1 || gpio == D2)) continue;
    // Hindari D8 saat scan cepat jika pull-down menahan line, tapi tetap aman diuji setelah boot
    float t = 0, h = 0;
    if (tryReadDHT(gpio, DHT11, t, h)) {
      foundAny = true;
      Serial.printf("  -> FOUND DHT11 on %s (GPIO%u) | Temp=%.1f C | Hum=%.1f %%\n",
                    ALL_PINS[i].label, gpio, t, h);
    } else if (tryReadDHT(gpio, DHT22, t, h)) {
      foundAny = true;
      Serial.printf("  -> FOUND DHT22 on %s (GPIO%u) | Temp=%.1f C | Hum=%.1f %%\n",
                    ALL_PINS[i].label, gpio, t, h);
    }
    yield();
  }

  if (!foundAny) {
    Serial.println(F("  -> Tidak ada sensor DHT11/DHT22 terdeteksi."));
  }
}

static void scanAnalogAndDigitalState() {
  Serial.println(F("\n[4/5] Membaca Pin Analog (A0) & Kondisi Awal GPIO..."));
  int rawAdc = analogRead(A0);
  float voltage = (rawAdc / 1023.0f) * 3.3f;
  Serial.printf("  -> A0 Raw=%d / 1023 (approx %.2f V)\n", rawAdc, voltage);

  Serial.println(F("  -> Digital Pin Snapshot (FLOAT vs PULLUP):"));
  for (size_t i = 0; i < PIN_COUNT; i++) {
    uint8_t gpio = ALL_PINS[i].gpio;
    if (g_i2cFound && (gpio == D1 || gpio == D2)) {
      Serial.printf("     %s (GPIO%2u): [I2C BUS]\n", ALL_PINS[i].label, gpio);
      continue;
    }
    pinMode(gpio, INPUT);
    delay(2);
    int vFloat = digitalRead(gpio);
    int vPullup = -1;
    if (gpio != D0 && gpio != D8) {
      pinMode(gpio, INPUT_PULLUP);
      delay(2);
      vPullup = digitalRead(gpio);
      pinMode(gpio, INPUT);
    }
    Serial.printf("     %s (GPIO%2u): FLOAT=%d, PULLUP=%s\n",
                  ALL_PINS[i].label,
                  gpio,
                  vFloat,
                  vPullup < 0 ? "N/A" : (vPullup ? "1" : "0"));
  }
}

static void runFullScan() {
  Serial.println(F("\n======================================================="));
  Serial.println(F("   SMART TEMP MONITOR - HARDWARE AUTO-SCANNER (v1.0)"));
  Serial.println(F("======================================================="));
  Serial.printf("Chip ID    : 0x%06X\n", ESP.getChipId());
  Serial.printf("Flash Size : %u bytes (%.1f MB)\n", ESP.getFlashChipRealSize(),
                ESP.getFlashChipRealSize() / (1024.0f * 1024.0f));
  Serial.printf("CPU Freq   : %u MHz | Free Heap: %u bytes\n", ESP.getCpuFreqMHz(), ESP.getFreeHeap());

  scanI2C();
  scanOneWire();
  scanDHT();
  scanAnalogAndDigitalState();

  Serial.println(F("\n[5/5] SCAN SELESAI!"));
  Serial.println(F("Ketik perintah di Serial Monitor:"));
  Serial.println(F("  RESCAN        -> Ulangi scan sensor & I2C"));
  Serial.println(F("  TEST D5       -> Toggle pin D0..D8 (uji Relay/Buzzer/LED)"));
  Serial.println(F("=======================================================\n"));
}

static void handleCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd == "RESCAN") {
    runFullScan();
    return;
  }
  if (cmd.startsWith("TEST ")) {
    String pinName = cmd.substring(5);
    pinName.trim();
    for (size_t i = 0; i < PIN_COUNT; i++) {
      if (pinName == ALL_PINS[i].label) {
        uint8_t gpio = ALL_PINS[i].gpio;
        Serial.printf("Testing %s (GPIO%u): LOW -> HIGH -> LOW...\n", ALL_PINS[i].label, gpio);
        pinMode(gpio, OUTPUT);
        digitalWrite(gpio, LOW);
        delay(600);
        digitalWrite(gpio, HIGH);
        delay(600);
        digitalWrite(gpio, LOW);
        delay(400);
        pinMode(gpio, INPUT);
        Serial.printf("Selesai test %s.\n", ALL_PINS[i].label);
        return;
      }
    }
    Serial.println(F("Pin tidak dikenali. Gunakan D0..D8."));
  }
}

void setup() {
  Serial.begin(115200);
  delay(2200); // Tunggu serial & stabilisasi power-on DHT11/OLED
  runFullScan();
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    handleCommand(line);
  }
  delay(20);
}
