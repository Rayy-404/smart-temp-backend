#pragma once
#include <Arduino.h>

// ============================================================================
// SMART TEMP MONITOR - KONFIGURASI HARDWARE & FEATURE FLAGS
// Hasil Auto-Scan COM3 (NodeMCU ESP8266EX 4MB + Bluino Starter Shield)
// ============================================================================
// Ubah nilai 1 (aktif) / 0 (nonaktif) sesuai komponen fisik yang Anda pasang.

// --- Sensor & Layar Terdeteksi / Terpasang ---
#define HAS_DS18B20           1   // TERDETEKSI di D3 (GPIO0) - suhu presisi (+/-0.5 C)
#define HAS_DHT11             1   // TERDETEKSI di D4 (GPIO2) - suhu & kelembapan
#define HAS_OLED              1   // TERDETEKSI di I2C 0x3C (D1=SCL, D2=SDA)
#define HAS_LCD_I2C           1   // LCD 16x2 I2C PCF8574 (auto-detect 0x27 / 0x3F di D1/D2)

// --- Komponen Opsional / Aktuator ---
// Catatan: Pin output tidak dapat dideteksi otomatis secara elektrikal.
// Sesuaikan pin di bawah dengan posisi jumper pada Bluino Shield / breadboard Anda.
// Gunakan perintah Serial `TEST D5` (dll.) untuk menguji tiap pin secara langsung.
#define HAS_RELAY             1   // Relay 5V bawaan Bluino Shield (kipas DC 5V opsional)
#define HAS_BUZZER            1   // Buzzer alarm saat suhu PANAS
#define HAS_LEDS              0   // LED indikator (set 1 jika kabel LED dipasang)
#define HAS_PIR               0   // Sensor PIR AM312 (set 1 jika jumper PIR terpasang)

// Set 1 HANYA jika tidak ada sensor suhu fisik sama sekali (mode uji coba simulasi)
#define USE_SIMULATED_SENSOR  0

// --- Pemetaan Pin NodeMCU ESP8266 ---
// PERINGATAN: D4 (GPIO2) digunakan oleh DHT11, jangan dipakai sebagai LED_BUILTIN!
#define PIN_I2C_SCL           D1  // GPIO5 - OLED SCL
#define PIN_I2C_SDA           D2  // GPIO4 - OLED SDA
#define OLED_I2C_ADDR         0x3C
#define OLED_WIDTH            128
#define OLED_HEIGHT           64
#define LCD_I2C_COLS          16
#define LCD_I2C_ROWS          2

#define PIN_DS18B20           D3  // GPIO0  - OneWire DS18B20 (terverifikasi scan)
#define PIN_DHT               D7  // GPIO13 - DHT11 (dipindah ke D7 agar bebas konflik boot/D4)
#define DHT_TYPE              DHT11

#define PIN_RELAY             D5  // GPIO14 - Jumper RELAY
#define PIN_BUZZER            D6  // GPIO12 - Jumper BUZZER
#define PIN_LED_RED           D4  // GPIO2  - LED Merah (jika HAS_LEDS = 1)
#define PIN_LED_GREEN         D0  // GPIO16 - LED Hijau (NORMAL)
#define PIN_LED_YELLOW        D8  // GPIO15 - LED Kuning (HANGAT) - cabut jika bentrok boot
#define PIN_PIR               D8  // GPIO15 - Hanya dipakai jika HAS_PIR = 1 (nonaktifkan LED_YELLOW)

// --- Karakteristik Elektrikal Aktuator ---
// 0 = Active-HIGH (umum pada transistor driver Bluino Shield)
// 1 = Active-LOW  (umum pada modul relay optocoupler biru eksternal)
#define RELAY_ACTIVE_LOW      0

// 0 = Buzzer Aktif (cukup HIGH/LOW), 1 = Buzzer Pasif (menggunakan tone 2500Hz)
#define BUZZER_PASSIVE        1
#define BUZZER_FREQ_HZ        2500

// --- Parameter Otomatisasi & Interval ---
#define DEFAULT_THRESHOLD_C   30.0f   // Batas suhu PANAS default (sesuai PRD)
#define WARM_OFFSET_C         2.0f    // HANGAT = (threshold - 2.0) s/d threshold
#define HYSTERESIS_C          0.5f    // Cegah relay hidup-mati cepat di batas suhu
#define MIN_THRESHOLD_C       15.0f
#define MAX_THRESHOLD_C       50.0f

#define SENSOR_INTERVAL_MS    2000UL  // Baca sensor & update OLED setiap 2 detik
#define MQTT_PUB_INTERVAL_MS  2500UL  // Publish MQTT realtime setiap 2.5 detik
#define SUPA_LOG_INTERVAL_MS  20000UL // Simpan riwayat ke Supabase setiap 20 detik
#define SUPA_DELTA_TEMP_C     1.5f    // Atau langsung kirim jika perubahan suhu >= 1.5 C
#define OLED_REFRESH_MS       1000UL
