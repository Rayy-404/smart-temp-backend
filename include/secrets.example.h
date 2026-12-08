#pragma once

// ============================================================================
// TEMPLATE KREDENSIAL SMART TEMP MONITOR
// Salin file ini menjadi `include/secrets.h` lalu isi sesuai akun Anda.
// File `include/secrets.h` sudah masuk .gitignore agar aman saat push ke GitHub.
// ============================================================================

// 1. Koneksi Wi-Fi (2.4 GHz - ESP8266 tidak mendukung Wi-Fi 5 GHz)
#define WIFI_SSID           "YOUR_WIFI_SSID"
#define WIFI_PASSWORD       "YOUR_WIFI_PASSWORD"

// 2. MQTT Broker (default PRD: broker.emqx.io atau EMQX Cloud Serverless)
#define MQTT_HOST           "broker.emqx.io"
#define MQTT_PORT           1883
#define MQTT_USERNAME       ""
#define MQTT_PASSWORD       ""
#define MQTT_TOPIC_PREFIX   "smkn1boyolangu/kel1"

// 3. Supabase REST API (Settings -> API di Dashboard Supabase)
#define SUPABASE_URL        "https://YOUR_PROJECT_ID.supabase.co"
#define SUPABASE_ANON_KEY   "YOUR_SUPABASE_ANON_KEY"
