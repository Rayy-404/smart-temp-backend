# Panduan Setup Backend Supabase & Bot Telegram

Ikuti langkah berikut untuk mengaktifkan penyimpanan riwayat data dan notifikasi peringatan darurat ke Telegram (100% gratis menggunakan Supabase Free Tier).

## 1. Buat Proyek Supabase & Jalankan Skema SQL
1. Buka [supabase.com](https://supabase.com) dan buat **New Project**.
2. Buka menu **SQL Editor → New Query**.
3. Salin seluruh isi file `schema.sql`, tempel di SQL Editor, lalu klik **Run**.
4. Ambil kredensial dari menu **Project Settings → API**:
   - **Project URL** (`https://xxxxx.supabase.co`)
   - **anon public key**
5. Masukkan keduanya ke firmware ESP8266 pada `include/secrets.h`, dan berikan **Project URL** + **anon public key** (hanya akses `SELECT`) kepada rekan tim Frontend untuk integrasi grafik & Export CSV.

## 2. Buat Bot Telegram via `@BotFather`
1. Buka Telegram, cari `@BotFather`, kirim `/newbot`, lalu ikuti instruksi hingga mendapat **Bot Token**.
2. Kirim minimal satu pesan (mis. `/start`) ke bot baru Anda (atau masukkan bot ke grup).
3. Buka di browser: `https://api.telegram.org/bot<BOT_TOKEN>/getUpdates` untuk melihat angka **`chat.id`** Anda.

## 3. Deploy Edge Function `telegram-alert`
Menggunakan Supabase CLI (`npx supabase`):

```bash
npx supabase login
npx supabase link --project-ref <PROJECT_REF>

npx supabase secrets set TELEGRAM_BOT_TOKEN="<BOT_TOKEN>"
npx supabase secrets set TELEGRAM_CHAT_ID="<CHAT_ID>"
npx supabase secrets set ALERT_THRESHOLD_LABEL="30"
npx supabase secrets set ALERT_COOLDOWN_SECONDS="180"

npx supabase functions deploy telegram-alert --no-verify-jwt
```

*(Opsional)* Jika ingin bot juga membalas perintah `/status`:
```bash
npx supabase functions deploy telegram-bot --no-verify-jwt
```
Lalu aktifkan webhook Telegram dengan membuka URL berikut di browser (pastikan slug di akhir URL sesuai slug Edge Function Anda di Supabase Dashboard):
`https://api.telegram.org/bot<BOT_TOKEN>/setWebhook?url=https://<PROJECT_REF>.supabase.co/functions/v1/<FUNCTION_SLUG>`

## 4. Aktifkan Database Webhook di Supabase
1. Di Supabase Dashboard, buka **Database → Webhooks → Create a new hook**.
2. Isi konfigurasi:
   - **Name:** `notify_hot_temperature`
   - **Table:** `public.temperature_logs`
   - **Events:** Centang **`Insert`**
   - **Type:** `Supabase Edge Functions`
   - **Edge Function:** Pilih `telegram-alert`
3. Klik **Create webhook**.

## 5. Uji Coba Notifikasi Telegram
Uji langsung tanpa harus memanaskan sensor terlebih dahulu:
```bash
curl -X POST "https://<PROJECT_REF>.supabase.co/functions/v1/telegram-alert?test=true" \
  -H "Content-Type: application/json" \
  -d '{"test": true}'
```
Pesan uji coba akan langsung masuk ke chat Telegram Anda.
