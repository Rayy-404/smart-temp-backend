# Smart Temp Monitor (Firmware ESP8266 & Backend Supabase + Bot Telegram)

Sistem pemantauan & otomatisasi suhu ruangan berbasis IoT. Repositori ini mencakup **Firmware NodeMCU ESP8266** (adaptif untuk komponen parsial) serta **Backend Supabase PostgreSQL & Bot Telegram** sesuai PRD.

---

## 1. Perangkat Keras Terdeteksi & Pemetaan Pin

Hasil pemindaian otomatis (`Hardware Auto-Scanner`) pada `COM3` (`ESP8266EX`, 4MB Flash, MAC `ec:fa:bc:d5:1a:6a`, **Bluino NodeMCU Starter Shield**):

| Komponen | Pin NodeMCU | Alamat / Tipe | Status |
| :--- | :--- | :--- | :--- |
| **OLED 128x64 I2C** | `D1` (SCL), `D2` (SDA) | `0x3C` (SSD1306) | Terdeteksi & Aktif (`HAS_OLED`) |
| **LCD 16x2 I2C** | `D1` (SCL), `D2` (SDA), `VV` (5V) | `0x27` / `0x3F` (PCF8574) | Aktif (`HAS_LCD_I2C`) |
| **Sensor DS18B20** | `D3` (GPIO0) | OneWire | Terdeteksi & Aktif (suhu utama, `HAS_DS18B20`) |
| **Sensor DHT11** | `D7` (GPIO13) | Digital | Aktif (kelembapan + fallback suhu, `HAS_DHT11`) |
| **Relay 5V** | `D5` (GPIO14) | Output Active-HIGH | Aktif (`HAS_RELAY`) |
| **Buzzer Pasif** | `D6` (GPIO12) | Output PWM / Melodi (`BUZZER_PASSIVE=1`) | Aktif (`HAS_BUZZER`) |
| **LED Indikator** | `D0` (Hijau), `D8` (Kuning), `D4` (Merah) | Output (konfigurasi di `config.h`) | Opsional (`HAS_LEDS = 0`) |
| **PIR AM312** | `D8` (GPIO15) | Input (jika dipakai, nonaktifkan LED Kuning) | Nonaktif default (`HAS_PIR = 0`) |

> **Catatan:** Seluruh komponen dapat diaktifkan/dinonaktifkan secara modular melalui *feature flags* di `include/config.h` jika ada komponen fisik yang tidak tersedia.

---

## 2. Struktur Proyek

```text
Smart_Temp_Monitor/
├── platformio.ini                 # Konfigurasi PlatformIO (env: nodemcuv2 & scanner)
├── include/
│   ├── config.h                   # Feature flags hardware & pemetaan pin
│   ├── types.h                    # Struct state sistem
│   └── secrets.example.h          # Template kredensial (salin ke include/secrets.h)
├── src/
│   ├── main.cpp                   # Entry point firmware utama & Serial CLI
│   ├── sensors.cpp / .h           # Pembacaan non-blocking DS18B20, DHT11, PIR
│   ├── actuators.cpp / .h         # Kontrol Relay, Buzzer, LED, & uji pin
│   ├── display.cpp / .h           # Tampilan dual display OLED 128x64 & LCD 16x2 I2C
│   ├── automation.cpp / .h        # Logika AUTO/MANUAL, hysteresis, EEPROM
│   ├── network.cpp / .h           # Wi-Fi, MQTT (LWT + 2-way), Supabase REST API
│   └── scanner_main.cpp           # Firmware diagnostik auto-scanner (env: scanner)
└── supabase/
    ├── schema.sql                 # Skema tabel temperature_logs, cooldown, & RLS
    ├── README.md                  # Panduan lengkap deploy Supabase & Bot Telegram
    └── functions/
        ├── telegram-alert/        # Edge Function notifikasi darurat anti-spam
        └── telegram-bot/          # Edge Function perintah /status di Telegram
```

---

## 3. Cara Instalasi & Penggunaan

### A. Firmware ESP8266 (PlatformIO)
1. Salin `include/secrets.example.h` menjadi `include/secrets.h`, lalu isi:
   - `WIFI_SSID` & `WIFI_PASSWORD` (wajib 2.4 GHz)
   - `MQTT_HOST` (default `broker.emqx.io`) & `MQTT_TOPIC_PREFIX`
   - `SUPABASE_URL` & `SUPABASE_ANON_KEY` (mendukung format baru `sb_publishable_...` maupun JWT `anon` key)
2. *(Jika baru clone dari GitHub)* Folder `.pio/` tidak ikut disimpan di Git. Instal 10 library yang tercantum di header `platformio.ini` ke `.pio/custom_libs` menggunakan `pio pkg install -e nodemcuv2 --no-save --skip-dependencies -l "<nama_library>"` (lalu pindahkan isi `.pio/libdeps/nodemcuv2` ke `.pio/custom_libs`), atau aktifkan `lib_deps` standar PlatformIO bila environment global tidak bermasalah.
3. Sesuaikan flag komponen di `include/config.h` bila ada komponen yang tidak terpasang.
4. Build & upload ke NodeMCU (port terdeteksi otomatis, atau atur `upload_port` jika perlu):
   ```powershell
   pio run -e nodemcuv2 -t upload
   pio device monitor -b 115200
   ```
5. Perintah diagnostik lewat Serial Monitor (`115200` baud):
   - `STATUS` — Lihat seluruh pembacaan sensor, mode, & status cloud
   - `MODE AUTO` / `MODE MANUAL` — Ganti mode otomatisasi
   - `FAN ON` / `FAN OFF` — Nyalakan/matikan relay secara manual
   - `THRESH 32.0` — Ubah batas suhu panas (tersimpan di EEPROM)
   - `MUTE` / `UNMUTE` — Matikan/aktifkan bunyi buzzer
   - `TEST D5` — Uji pin output (`D0`, `D4`, `D5`, `D6`, `D8`) untuk memastikan posisi jumper

6. Untuk memindai ulang perangkat keras I2C/OneWire/DHT kapan saja:
   ```powershell
   pio run -e scanner -t upload
   ```

### B. Backend Supabase & Bot Telegram
Ikuti panduan lengkap di [`supabase/README.md`](supabase/README.md) untuk:
1. Menjalankan `supabase/schema.sql` di Supabase SQL Editor.
2. Membuat bot di `@BotFather` dan men-deploy Edge Function `telegram-alert` (dan opsional `telegram-bot`).
3. Mengaktifkan Database Webhook pada tabel `public.temperature_logs` (`INSERT`).

---

## 4. Kontrak API & MQTT (Untuk Integrasi Rekan Tim Frontend)

### Topik MQTT (`broker.emqx.io` • WebSocket TLS: `wss://broker.emqx.io:8084/mqtt`)
Prefix default: `smkn1boyolangu/kel1`

| Topik | Arah | Contoh Payload | Keterangan |
| :--- | :--- | :--- | :--- |
| `<prefix>/status` | ESP → Web | `online` atau `offline` | Retained + LWT (status alat hidup/mati) |
| `<prefix>/sensor` | ESP → Web | `{"suhu":33.5,"kelembapan":78.0,"kipas":"ON","mode":"AUTO","threshold":30.0,"status":"PANAS","buzzer_muted":false,"sensor_ok":true,"has_humidity":true,"pir":false,"hw":{"ds18b20":true,"dht11":true,"oled":true,"lcd1602":true,"relay":true,"buzzer":true,"leds":false,"pir":false}}` | Data sensor & status aktuator realtime (tiap 2.5 detik, retained) |
| `<prefix>/control/mode` | Web → ESP | `AUTO` atau `MANUAL` | Ubah mode otomatisasi (status kipas dipertahankan saat pindah ke `MANUAL`) |
| `<prefix>/control/relay` | Web → ESP | `ON` atau `OFF` | Kontrol kipas saat mode `MANUAL` |
| `<prefix>/control/threshold` | Web → ESP | `32.0` | Ubah batas suhu panas (`15.0`–`50.0`) |
| `<prefix>/control/buzzer` | Web → ESP | `MUTE` atau `UNMUTE` | Mute/unmute alarm buzzer |

### Tabel Supabase (`public.temperature_logs`)
- **Akses Frontend:** Gunakan `SUPABASE_URL` dan `SUPABASE_ANON_KEY` (kebijakan RLS mengizinkan `SELECT`).
- **Kolom:** `id`, `created_at` (TIMESTAMPTZ), `temperature` (REAL), `humidity` (REAL), `relay_status` (BOOLEAN), `alert_status` (`'NORMAL' | 'HANGAT' | 'PANAS'`).
