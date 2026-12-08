#pragma once
#include <Arduino.h>

enum class AlertLevel : uint8_t {
  NORMAL = 0,
  HANGAT = 1,
  PANAS  = 2
};

inline const char* alertLevelToStr(AlertLevel level) {
  switch (level) {
    case AlertLevel::PANAS:  return "PANAS";
    case AlertLevel::HANGAT: return "HANGAT";
    default:                 return "NORMAL";
  }
}

struct SystemState {
  // Pembacaan sensor
  float temperatureC     = 0.0f;   // Suhu utama (DS18B20 -> fallback DHT11)
  float temperatureDsC   = NAN;    // Suhu mentah DS18B20
  float temperatureDhtC  = NAN;    // Suhu mentah DHT11
  float humidityPct      = 0.0f;   // Kelembapan DHT11 (%)
  bool  hasTemperature   = false;
  bool  hasHumidity      = false;
  bool  pirDetected      = true;   // Default true jika HAS_PIR = 0

  // Otomatisasi & kontrol
  bool       modeAuto    = true;   // true = AUTO, false = MANUAL
  bool       relayOn     = false;  // Status kipas/relay aktual
  bool       manualRelay = false;  // Permintaan kipas saat mode MANUAL
  bool       buzzerMuted = false;  // Opsi mute sementara
  float      thresholdC  = 30.0f;  // Batas suhu panas (C)
  AlertLevel alertLevel  = AlertLevel::NORMAL;

  // Status konektivitas
  bool wifiConfigured    = false;
  bool wifiConnected     = false;
  bool mqttConnected     = false;
  bool supaConfigured    = false;
  int  lastSupaHttpCode  = 0;

  // Identitas perangkat
  char deviceIp[20]      = "OFFLINE";
};
