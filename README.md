# Smart Temp Monitor (Firmware ESP8266 & Backend Supabase + Bot Telegram)

Sistem pemantauan & otomatisasi suhu ruangan berbasis IoT (**SMKN 1 Boyolangu**). Repositori ini mencakup **Firmware NodeMCU ESP8266** (adaptif untuk komponen parsial) serta **Backend Supabase PostgreSQL & Bot Telegram** sesuai PRD.

---

## 1. Perangkat Keras Terdeteksi & Pemetaan Pin

Hasil pemindaian otomatis (`Hardware Auto-Scanner`) pada `COM3` (`ESP8266EX`, 4MB Flash, MAC `ec:fa:bc:d5:1a:6a`, **Bluino NodeMCU Starter Shield**):

| Komponen | Pin NodeMCU | Alamat / Tipe | Status |
| :--- | :--- | :--- | :--- |
| **OLED 128x64 I2C** | `D1` (SCL), `D2` (SDA) | `0x3C` (SSD1306) | Terdeteksi & Aktif |
| **Sensor DS18B20** | `D3` (GPIO0) | OneWire (`2845C249F6163C55`) | Terdeteksi & Aktif (suhu utama) |
| **Sensor DHT11** | `D4` (GPIO2) | Digital | Terdeteksi & Aktif (kelembapan + fallback suhu) |
| **Relay 5V** | `D5` (GPIO14) | Output (konfigurasi di `config.h`) | Opsional (`HAS_RELAY`) |
| **Buzzer** | `D6` (GPIO12) | Output (konfigurasi di `config.h`) | Opsional (`HAS_BUZZER`) |
| **LED Indikator** | `D0` (Hijau), `D8` (Kuning), `D7` (Merah) | Output (konfigurasi di `config.h`) | Opsional (`HAS_LEDS`) |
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
│   ├── display.cpp / .h           # Tampilan OLED 128x64 I2C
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
   - `MQTT_HOST` (default `broker.emqx.io`) & `MQTT_TOPIC_PREFIX` (default `smkn1boyolangu/kel1`)
   - `SUPABASE_URL` & `SUPABASE_ANON_KEY`
2. Sesuaikan flag komponen di `include/config.h` bila ada komponen yang tidak terpasang.
3. Build & upload ke `COM3`:
   ```powershell
   pio run -e nodemcuv2 -t upload
   pio device monitor -b 115200
   ```
4. Perintah diagnostik lewat Serial Monitor (`115200` baud):
   - `STATUS` — Lihat seluruh pembacaan sensor, mode, & status cloud
   - `MODE AUTO` / `MODE MANUAL` — Ganti mode otomatisasi
   - `FAN ON` / `FAN OFF` — Nyalakan/matikan relay secara manual
   - `THRESH 32.0` — Ubah batas suhu panas (tersimpan di EEPROM)
   - `MUTE` / `UNMUTE` — Matikan/aktifkan bunyi buzzer
   - `TEST D5` — Uji pin output (`D0`, `D5`, `D6`, `D7`, `D8`) untuk memastikan posisi jumper

5. Untuk memindai ulang perangkat keras I2C/OneWire/DHT kapan saja:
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
| `<prefix>/status` | ESP $\rightarrow$ Web | `online` atau `offline` | Retained + LWT (status alat hidup/mati) |
| `<prefix>/sensor` | ESP $\rightarrow$ Web | `{"suhu":33.5,"kelembapan":78.0,"kipas":"ON","mode":"AUTO","threshold":30.0,"status":"PANAS","buzzer_muted":false,"hw":{"ds18b20":true,"dht11":true,"oled":true,"relay":true,"buzzer":true,"leds":true,"pir":false}}` | Data sensor & status aktuator realtime (tiap 2.5 detik, retained) |
| `<prefix>/control/mode` | Web $\rightarrow$ ESP | `AUTO` atau `MANUAL` | Ubah mode otomatisasi |
| `<prefix>/control/relay` | Web $\rightarrow$ ESP | `ON` atau `OFF` | Kontrol kipas saat mode `MANUAL` |
| `<prefix>/control/threshold` | Web $\rightarrow$ ESP | `32.0` | Ubah batas suhu panas (`15.0`–`50.0`) |
| `<prefix>/control/buzzer` | Web $\rightarrow$ ESP | `MUTE` atau `UNMUTE` | Mute/unmute alarm buzzer |

### Tabel Supabase (`public.temperature_logs`)
- **Akses Frontend:** Gunakan `SUPABASE_URL` dan `SUPABASE_ANON_KEY` (kebijakan RLS mengizinkan `SELECT`).
- **Kolom:** `id`, `created_at` (TIMESTAMPTZ), `temperature` (REAL), `humidity` (REAL), `relay_status` (BOOLEAN), `alert_status` (`'NORMAL' | 'HANGAT' | 'PANAS'`).
