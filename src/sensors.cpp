#include "sensors.h"
#include "config.h"

#if HAS_DHT11
#include <DHT.h>
static DHT g_dht(PIN_DHT, DHT_TYPE);
#endif

#if HAS_DS18B20
#include <OneWire.h>
#include <DallasTemperature.h>
static OneWire g_oneWire(PIN_DS18B20);
static DallasTemperature g_ds(&g_oneWire);
static bool g_dsPresent = false;
static bool g_dsConverting = false;
static unsigned long g_dsReqMs = 0;
#endif

static unsigned long g_lastReadMs = 0;
static float g_simTemp = 28.5f;
static float g_simHum = 65.0f;

namespace Sensors {

void begin() {
#if HAS_DS18B20
  g_ds.begin();
  g_ds.setWaitForConversion(false);
  g_ds.setResolution(10); // 10-bit = 0.25 C presisi, konversi ~188 ms
  g_dsPresent = (g_ds.getDeviceCount() > 0);
  Serial.printf("[SENSORS] DS18B20 on D3: %s (%d device)\n",
                g_dsPresent ? "OK" : "NOT FOUND", g_ds.getDeviceCount());
  if (g_dsPresent) {
    g_ds.requestTemperatures();
    g_dsConverting = true;
    g_dsReqMs = millis();
  }
#endif

#if HAS_DHT11
  g_dht.begin();
  Serial.printf("[SENSORS] DHT11 (GPIO%d): initialized\n", PIN_DHT);
#endif

#if HAS_PIR
  pinMode(PIN_PIR, INPUT);
  Serial.println(F("[SENSORS] PIR sensor: initialized"));
#endif
}

void setSimulatedValues(float tempC, float humPct) {
  g_simTemp = tempC;
  g_simHum = humPct;
}

bool update(SystemState& state) {
  const unsigned long now = millis();

#if HAS_PIR
  state.pirDetected = (digitalRead(PIN_PIR) == HIGH);
#else
  state.pirDetected = true;
#endif

#if HAS_DS18B20
  // Selesaikan konversi DS18B20 secara non-blocking (>= 250ms setelah request)
  if (g_dsPresent && g_dsConverting && (now - g_dsReqMs >= 250UL)) {
    float t = g_ds.getTempCByIndex(0);
    g_dsConverting = false;
    if (t > -55.0f && t < 125.0f && t != DEVICE_DISCONNECTED_C) {
      state.temperatureDsC = t;
    }
  }
#endif

  if (now < 2200UL) {
    return false;
  }
  if (now - g_lastReadMs < SENSOR_INTERVAL_MS && g_lastReadMs != 0) {
    return false;
  }
  g_lastReadMs = now;

#if USE_SIMULATED_SENSOR
  state.temperatureC = g_simTemp;
  state.humidityPct = g_simHum;
  state.hasTemperature = true;
  state.hasHumidity = true;
  return true;
#else
  bool gotTemp = false;
  bool gotHum = false;

#if HAS_DHT11
  // Hentikan sementara PWM buzzer (jika pasif) agar interrupt tone() tidak merusak timing DHT11
#if HAS_BUZZER && BUZZER_PASSIVE
  noTone(PIN_BUZZER);
  delay(2);
#endif
  float dhtH = g_dht.readHumidity(true);
  float dhtT = g_dht.readTemperature(false, false);
  if (!isnan(dhtH) && dhtH >= 0.0f && dhtH <= 100.0f) {
    state.humidityPct = dhtH;
    gotHum = true;
  } else if (state.hasHumidity && state.humidityPct > 0.0f) {
    // Pertahankan nilai kelembapan valid terakhir jika 1 siklus baca gagal sesaat
    gotHum = true;
  }
  if (!isnan(dhtT) && dhtT > -40.0f && dhtT < 85.0f) {
    state.temperatureDhtC = dhtT;
  }
#endif

#if HAS_DS18B20
  if (g_dsPresent) {
    if (!isnan(state.temperatureDsC)) {
      state.temperatureC = state.temperatureDsC;
      gotTemp = true;
    }
    // Mulai konversi untuk siklus pembacaan berikutnya
    if (!g_dsConverting) {
      g_ds.requestTemperatures();
      g_dsConverting = true;
      g_dsReqMs = now;
    }
  }
#endif

  // Fallback ke suhu DHT11 jika DS18B20 belum siap / tidak terpasang
  if (!gotTemp && !isnan(state.temperatureDhtC)) {
    state.temperatureC = state.temperatureDhtC;
    gotTemp = true;
  }

  state.hasTemperature = gotTemp;
  state.hasHumidity = gotHum;
  return true;
#endif
}

} // namespace Sensors
