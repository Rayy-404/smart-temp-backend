# Product Requirements Document (PRD)
## Sistem Monitoring & Otomatisasi Suhu Ruangan Berbasis IoT (Smart Temp Monitor)

---

## 1. Informasi Umum Proyek
* **Instansi:** SMKN 1 Boyolangu
* **Jenis Proyek:** Tugas Final Project IoT (Berkelompok)
* **Durasi Pengerjaan:** 2 Desember 2026 – 24 Desember 2026
* **Jadwal Presentasi:** 28 – 30 Desember 2026
* **Platform Utama:** NodeMCU ESP8266 (Bluino Starter Shield), Web App (Responsif Smartphone), MQTT, Supabase, dan Bot Telegram.

---

## 2. Latar Belakang & Tujuan
Proyek ini bertujuan untuk membangun purwarupa (*prototype*) sistem pemantauan suhu dan kelembapan ruangan secara *realtime* yang terintegrasi dengan otomatisasi pendingin (kipas) dan sistem peringatan dini. Sistem dapat dipantau dan dikendalikan dari jarak jauh melalui browser *smartphone* serta aplikasi Telegram, dengan seluruh riwayat data tersimpan di *database cloud* dan dapat diekspor ke format CSV/Excel.

---

## 3. Kebutuhan Perangkat Keras (Hardware)

### 3.1. Komponen pada Board Bluino NodeMCU Starter Shield
Proyek ini memaksimalkan komponen bawaan yang sudah terpasang pada papan **Bluino NodeMCU Starter Shield** dan mikrokontroler **NodeMCU ESP8266 (ESP-12E USB Type-C)**.

| No | Komponen | Fungsi dalam Proyek | Letak Fisik pada Board Bluino | Jalur / Pin NodeMCU & Catatan Jumper |
| :--- | :--- | :--- | :--- | :--- |
| 1 | **NodeMCU ESP8266 (ESP-12E)** | Otak sistem, pembaca sensor, pengontrol aktuator, dan konektivitas Wi-Fi. | Bagian tengah-bawah (terpasang pada soket header utama). | Seluruh pin GPIO (`D0`–`D8`, `A0`). |
| 2 | **Sensor DHT11** *(Kotak biru muda)* | Mengukur suhu ruangan ($^\circ\text{C}$) dan kelembapan udara ($\%$). | Pojok kiri atas papan. | Terhubung melalui deretan jumper hijau bertuliskan **`DHT`** (umumnya diarahkan ke `D4` atau `D3`). |
| 3 | **Sensor DS18B20** *(Opsional / Tambahan)* | Mengukur suhu dengan akurasi lebih presisi ($\pm 0.5^\circ\text{C}$). | Sebelah kanan sensor DHT11 (komponen hitam kecil berkaki 3). | Terhubung melalui deretan jumper hijau bertuliskan **`DS`**. |
| 4 | **Layar OLED 128x64 (I2C)** | Menampilkan suhu, kelembapan, status Wi-Fi, dan status kipas langsung di alat. | Bagian kiri-tengah, tepat di bawah DHT11. | Jalur I2C: **`D1` (SCL)** dan **`D2` (SDA)**. Pastikan jumper `SCL` & `SDA` di bawah OLED terpasang. |
| 5 | **Relay 5V (1 Channel)** *(Kotak biru besar)* | Saklar elektronik otomatis untuk menyalakan/mematikan kipas pendingin. | Pojok kanan atas papan (terdapat terminal blok biru 2/3 lubang di atasnya). | Terhubung melalui jumper bertuliskan **`RELAY`** di bawah modul relay. |
| 6 | **Buzzer** *(Tabung hitam bulat)* | Alarm peringatan berbunyi saat suhu melewati batas bahaya (*overheat*). | Sisi kanan-tengah, tepat di bawah Relay 5V. | Terhubung melalui pin jumper buzzer di sisi kanan. |
| 7 | **4 LED Indikator** *(Kuning, Biru, Hijau, Merah)* | Penanda visual level suhu (misal: Hijau = Normal, Kuning = Hangat, Merah = Panas). | Sisi kiri-bawah, berderet vertikal di bawah layar OLED. | Terhubung melalui deretan jumper **`LED1`–`LED4`**. Gunakan 2–3 LED saja agar pin cukup. |
| 8 | **Sensor PIR AM312** *(Opsional)* | Mendeteksi keberadaan orang untuk fitur hemat energi (kipas nyala hanya jika panas **dan** ada orang). | Bagian atas-tengah (kubah putih kecil). | Terhubung melalui deretan jumper hijau bertuliskan **`PIR`**. |
| 9 | **Slot Micro-SD Card** *(Tidak Dipakai)* | Penyimpanan lokal *offline*. | Pojok kiri bawah. | **WAJIB CABUT** ke-4 jumper hitam (`MISO`, `CLK`, `MOSI`, `CS`) agar pin `D5`–`D8` tidak bentrok dengan komponen lain. |

> **Catatan Penting Pemetaan Pin:** Karena NodeMCU ESP8266 hanya memiliki 9 pin digital (`D0`–`D8`), **jangan memasang jumper untuk komponen yang tidak dipakai** (seperti MPU-6050, BMP180, Servo, Micro-SD, atau LED RGB). Selalu cek label pin kecil yang tercetak di PCB dekat jumper saat menulis definisi pin di Arduino IDE.

---

### 3.2. Alat & Bahan Tambahan (Di Luar Board Bluino)
Untuk melengkapi purwarupa agar bisa didemokan secara nyata:
1. **Kipas Mini DC 5V (*Cooling Fan* 5x5 cm):** Berfungsi sebagai simulasi pendingin ruangan yang dikendalikan oleh Relay.
2. **Kabel Data USB Type-C:** Wajib kabel **data** (bukan sekadar kabel *charger*), untuk *upload* program dari laptop dan suplai daya.
3. **Kabel Jumper / Kabel Serabut Kecil (2–3 helai):** Untuk menghubungkan kipas DC 5V ke terminal blok Relay dan sumber daya 5V.
4. **Kepala Charger HP Standar (5V / 1A–2A) & Powerbank:** Sebagai sumber energi alat saat beroperasi mandiri dan saat presentasi.
5. **Obeng Min (-) Kecil:** Untuk mengencangkan baut pada terminal blok biru milik Relay 5V.

---

### 3.3. Cara Menyambungkan Kipas DC 5V ke Relay pada Board Bluino
Relay bekerja seperti saklar lampu biasa yang **memutus dan menyambung kabel positif (`+`)** dari sumber daya ke kipas.

**Langkah Pemasangan:**
1. Siapkan **Kipas DC 5V** (memiliki 2 kabel: **Merah = `+5V`** dan **Hitam = `GND/-`**).
2. Ambil sumber tegangan **`5V`** (`Vin` / `VU` pada papan) dan **`GND`** dari pin header yang tersedia di board (atau dari kabel USB terpisah khusus kipas agar daya NodeMCU tetap stabil).
3. Hubungkan **Kabel Hitam (`-`) Kipas** langsung ke pin **`GND`** sumber daya.
4. Hubungkan pin **`+5V`** sumber daya ke salah satu lubang pada **Terminal Blok Biru Relay** (lubang **`COM`** / Common).
5. Hubungkan **Kabel Merah (`+`) Kipas** ke lubang satunya lagi pada **Terminal Blok Biru Relay** (lubang **`NO`** / Normally Open).
6. Kencangkan kedua baut pada terminal blok menggunakan obeng min kecil.

#### Skema Jalur Kabel (NodeMCU Bluino + Relay + Kipas DC 5V)
*(Otomatis tampil sebagai diagram grafis saat dibuka di GitHub Web / GitHub Mobile)*

```mermaid
flowchart TD
    PWR["🔌 Sumber Daya 5V DC<br/>(Charger HP / Powerbank)"]

    subgraph SHIELD ["📟 Board Bluino Starter Shield"]
        MCU["NodeMCU ESP8266<br/>(Daya via USB Type-C)"]
        COM(("Relay: COM<br/>(Terminal Tengah)"))
        NO(("Relay: NO<br/>(Normally Open)"))
        COM -. "Terhubung otomatis<br/>saat suhu panas" .-> NO
    end

    FAN["🌀 Kipas Mini DC 5V"]

    PWR -- "Kabel USB Type-C" --> MCU
    PWR -- "Kabel Positif (+5V)" --> COM
    NO -- "Kabel Merah (+)" --> FAN
    FAN -- "Kabel Hitam (GND / -)" --> PWR
```

#### Tabel Koneksi (Versi Ringkas untuk Layar HP)

| Dari Komponen | Pin / Kabel | Ke Komponen | Pin / Terminal | Fungsi |
| :--- | :--- | :--- | :--- | :--- |
| **Charger HP / Powerbank** | USB Type-C | **NodeMCU ESP8266** | Port USB-C | Suplai daya utama board & sensor |
| **Sumber 5V Eksternal** | Jalur Positif (`+`) | **Relay Bluino** | `COM` *(Tengah)* | Input arus positif ke saklar relay |
| **Relay Bluino** | `NO` *(Normally Open)* | **Kipas Mini 5V** | Kabel Merah (`+`) | Memutus/menyambung daya ke kipas |
| **Kipas Mini 5V** | Kabel Hitam (`-`) | **Sumber 5V Eksternal** | Jalur Negatif (`GND`) | Menutup rangkaian arus kipas |

*Dengan konfigurasi `COM` dan `NO`, kipas dalam keadaan **MATI** secara default, dan akan otomatis **MENYALA** ketika NodeMCU mengaktifkan Relay.*

---

### 3.4. Sumber Energi
* **Operasional Harian / Pengujian:** Colokkan kabel USB Type-C dari NodeMCU ke **Kepala Charger HP 5V** standar. Kode yang sudah di-*upload* tersimpan permanen di memori *Flash* ESP8266 sehingga alat bekerja mandiri tanpa laptop.
* **Saat Presentasi:** Gunakan **Powerbank** agar praktis tanpa perlu mencari colokan listrik. Pastikan layar OLED atau minimal 1 LED menyala agar powerbank tidak masuk mode *auto-off*.

---

## 4. Kebutuhan Perangkat Lunak (Software) & Bahasa Pemrograman

Seluruh *tools* dan layanan *cloud* di bawah ini **100% Gratis** (tanpa perlu kartu kredit).

### 4.1. Software Development (Di Laptop)
| Software | Fungsi |
| :--- | :--- |
| **Arduino IDE 2.x** | Menulis, mengompilasi, dan mengunggah kode ke NodeMCU ESP8266. |
| **Visual Studio Code (VS Code)** | *Code editor* utama untuk membuat Web Dashboard dan skrip Supabase Edge Function. |
| **MQTTX** *(Desktop / Web)* | Aplikasi simulasi untuk menguji kirim/terima pesan MQTT sebelum *hardware* selesai. |
| **Git & GitHub** | Manajemen versi kode, kolaborasi tim, dan syarat pengumpulan *source code*. |

### 4.2. Layanan Cloud & Hosting Gratis
| Layanan | Platform | Fungsi |
| :--- | :--- | :--- |
| **MQTT Broker** | **EMQX Cloud (Serverless)** atau **Public Broker (`broker.emqx.io`)** | Perantara komunikasi data *realtime* antara NodeMCU dan Web Dashboard (mendukung MQTT over WebSockets). |
| **Backend & Database** | **Supabase (Free Tier)** | Menyediakan Database **PostgreSQL** (penyimpanan riwayat suhu + *timestamp* otomatis), **REST API**, dan **Edge Functions** (untuk memicu Bot Telegram). |
| **Hosting Web Frontend** | **Vercel** atau **Netlify** | Menghosting Web Dashboard agar memiliki link HTTPS publik dan mudah diakses lewat *smartphone*. |
| **Bot Messaging** | **Telegram Bot API (`@BotFather`)** | Mengirim notifikasi peringatan suhu panas dan menerima perintah cek status. |

### 4.3. Bahasa Pemrograman & Library yang Digunakan
1. **Firmware (NodeMCU ESP8266):**
   * **Bahasa:** C / C++ (Arduino Framework)
   * **Library Wajib:** `ESP8266WiFi`, `PubSubClient` (MQTT), `ESP8266HTTPClient` (kirim data ke Supabase), `DHT` / `DallasTemperature` (sensor suhu), `Adafruit_GFX` & `Adafruit_SSD1306` (layar OLED), `ArduinoJson`.
2. **Frontend (Web Dashboard Responsif HP):**
   * **Bahasa:** HTML5, CSS3 (Tailwind CSS), JavaScript (Vanilla JS atau React + Vite).
   * **Library Wajib:** `mqtt.js` (koneksi *realtime* ke broker), `@supabase/supabase-js` (ambil riwayat data & *export* CSV), `Chart.js` (grafik garis suhu).
3. **Backend & Database (Supabase):**
   * **Bahasa:** **SQL (PostgreSQL)** untuk struktur tabel & *trigger*, serta **TypeScript / JavaScript (Deno)** untuk *Supabase Edge Function* pengirim pesan ke Telegram.

---

## 5. Rancangan Arsitektur Sistem

### 5.1. Alur Data Sistem
1. **Pembacaan & Otomatisasi Lokal:** NodeMCU membaca suhu & kelembapan setiap 2 detik, menampilkannya di layar OLED, dan menyalakan LED sesuai level suhu. Jika Mode = **AUTO** dan suhu $> 30^\circ\text{C}$, Relay (kipas) dan Buzzer otomatis menyala.
2. **Realtime Monitoring (via MQTT):** NodeMCU mem-*publish* data JSON ke MQTT Broker setiap 2–3 detik. Web Dashboard yang melakukan *subscribe* langsung memperbarui angka dan status kipas secara *realtime* di layar HP.
3. **Kontrol Jarak Jauh (via MQTT):** Pengguna menekan tombol di Web Dashboard (misal: ubah Mode Auto/Manual, nyalakan/matikan Kipas, atau ubah batas suhu *threshold*). Web mem-*publish* perintah ke MQTT, lalu NodeMCU langsung mengeksekusinya.
4. **Penyimpanan Riwayat (via Supabase):** Setiap 15–30 detik (atau saat terjadi perubahan suhu drastis), NodeMCU mengirim data melalui HTTP POST ke **Supabase REST API**. Database otomatis menambahkan kolom waktu (`created_at`).
5. **Notifikasi Darurat (via Bot Telegram):** Saat data masuk ke Supabase dengan status `PANAS` ($> \text{threshold}$), **Supabase Database Webhook** memanggil **Edge Function** untuk mengirim pesan peringatan ke grup/chat Telegram.

---

### 5.2. Rancangan Topik MQTT
Gunakan *prefix* unik agar tidak bentrok dengan pengguna lain di broker publik (misal: `smkn1boyolangu/kel1/`):

| Topik MQTT | Arah | Format Payload (Contoh) | Fungsi |
| :--- | :--- | :--- | :--- |
| `smkn1boyolangu/kel1/sensor` | ESP $\rightarrow$ Web | `{"suhu": 31.5, "kelembapan": 68, "kipas": "ON", "mode": "AUTO"}` | Data sensor & status aktuator *realtime*. |
| `smkn1boyolangu/kel1/control/relay` | Web $\rightarrow$ ESP | `ON` atau `OFF` | Kontrol manual kipas/relay dari Web. |
| `smkn1boyolangu/kel1/control/mode` | Web $\rightarrow$ ESP | `AUTO` atau `MANUAL` | Mengganti mode otomatisasi. |
| `smkn1boyolangu/kel1/control/threshold` | Web $\rightarrow$ ESP | `32.0` | Mengubah batas suhu pemicu kipas & alarm. |

---

### 5.3. Rancangan Database (Supabase PostgreSQL)
Cukup buat 1 tabel utama bernama `temperature_logs`:

```sql
CREATE TABLE temperature_logs (
  id BIGINT GENERATED BY DEFAULT AS IDENTITY PRIMARY KEY,
  created_at TIMESTAMPTZ DEFAULT NOW() NOT NULL,
  temperature REAL NOT NULL,
  humidity REAL NOT NULL,
  relay_status BOOLEAN DEFAULT FALSE,
  alert_status TEXT DEFAULT 'NORMAL' -- 'NORMAL', 'HANGAT', 'PANAS'
);
```
*Kolom `created_at` otomatis terisi tanggal dan jam akurat dari server, sehingga tidak memerlukan modul sensor waktu (RTC) tambahan di hardware.*

---

### 5.4. Fitur Utama Web Dashboard (Mobile-Friendly)
1. **Kartu Status Realtime:** Menampilkan angka suhu ($^\circ\text{C}$), kelembapan ($\%$), status alat (*Online/Offline*), dan status kipas (*ON/OFF*).
2. **Panel Kontrol:**
   * *Toggle* Mode (**Otomatis / Manual**).
   * Tombol saklar **Kipas ON/OFF** (aktif saat mode Manual).
   * Input pengaturan **Batas Suhu Maksimal (*Threshold*)**.
3. **Grafik Riwayat (*History Chart*):** Menampilkan tren kenaikan/penurunan suhu dari database Supabase (misal: 20 data terakhir atau data hari ini).
4. **Tombol Export Data (CSV):** Mengunduh tabel riwayat suhu lengkap dengan tanggal dan jam (`created_at`) untuk dibuka di Microsoft Excel.

---

### 5.5. Fitur Bot Telegram
* **Peringatan Otomatis:** Mengirim pesan otomatis saat suhu melebihi batas:
  > ⚠️ **PERINGATAN SUHU PANAS!**
  > Suhu saat ini: **32.4°C** (Batas: 30°C)
  > Kelembapan: **65%**
  > Status Kipas: **OTOMATIS MENYALA**
  > Waktu: 10/12/2026 14:20 WIB

---

## 6. Pembagian Tugas Kelompok & Jadwal Pengerjaan

### 6.1. Pembagian Peran (Untuk 3–4 Anggota)
* **Anggota 1 — Hardware & Firmware Engineer:** Mengatur jumper board Bluino, merangkai kipas DC 5V ke Relay, menulis kode Arduino IDE (sensor, OLED, MQTT, HTTP POST ke Supabase).
* **Anggota 2 — Backend & Bot Engineer:** Membuat proyek Supabase, menyusun tabel database, mengatur Database Webhook + Edge Function, dan mengintegrasikan Bot Telegram (`@BotFather`).
* **Anggota 3 — Frontend Developer:** Membuat Web Dashboard responsif HP (HTML/Tailwind/JS), mengintegrasikan `mqtt.js`, grafik `Chart.js`, fitur *Export CSV*, dan *deploy* ke Vercel/Netlify.
* **Anggota 4 — Dokumentasi, GitHub & Video Demo:** Merapikan repositori GitHub (`README.md` & panduan instalasi), melakukan pengujian sistem (*testing*), serta merekam dan mengedit video demo purwarupa. *(Jika 3 orang, peran ini dibagi bersama).*

### 6.2. Jadwal Pengerjaan (Timeline)
* **Minggu 1 (4 – 10 Desember 2026):**
  * Setup repositori GitHub, akun Supabase, Bot Telegram, dan beli kipas DC 5V + kabel jumper.
  * Uji coba baca sensor DHT11, OLED, Relay, dan Buzzer di board Bluino.
  * Mulai membuat desain UI Web Dashboard (dengan *dummy data*).
* **Minggu 2 (11 – 17 Desember 2026):**
  * Integrasi NodeMCU dengan MQTT Broker dan Supabase REST API.
  * Integrasi Web Dashboard dengan `mqtt.js` (kontrol *realtime*) dan Supabase (grafik & *export* CSV).
  * Integrasi notifikasi otomatis Bot Telegram.
* **Minggu 3 (18 – 24 Desember 2026):**
  * Perakitan akhir kipas ke Relay dan pengujian menggunakan *Powerbank* / *Charger HP* + Hotspot HP.
  * Perbaikan *bug*, penyusunan panduan instalasi di `README.md` GitHub, dan perekaman video demo purwarupa.
* **Presentasi (28 – 30 Desember 2026):** Demo langsung di depan penguji.

---

## 7. Daftar Deliverables (Syarat Pengumpulan)
Pastikan seluruh komponen berikut sudah lengkap sebelum **24 Desember 2026**:
- [ ] **Judul / Nama Proyek** yang jelas.
- [ ] **Daftar Alat dan Bahan** lengkap.
- [ ] **Panduan Pembuatan & Instalasi** (ditulis rapi di `README.md` GitHub).
- [ ] **Source Code di GitHub** dengan struktur folder rapi (`firmware/`, `frontend/`, `supabase/`).
- [ ] **Link Web Monitoring** aktif yang bisa dibuka dari *smartphone*.
- [ ] **Video Demo Prototipe** (menunjukkan perubahan suhu, kipas menyala otomatis, layar OLED, dashboard HP, dan notifikasi masuk di Telegram).