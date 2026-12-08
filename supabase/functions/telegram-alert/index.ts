// Supabase Edge Function: telegram-alert
// Dipicu otomatis oleh Supabase Database Webhook (INSERT pada public.temperature_logs)
//
// Environment Secrets yang wajib diatur di Supabase:
//   TELEGRAM_BOT_TOKEN      : Token dari @BotFather
//   TELEGRAM_CHAT_ID        : Chat ID / Group ID tujuan peringatan
//   ALERT_THRESHOLD_LABEL   : (Opsional) Label batas suhu default, mis. "30"
//   ALERT_COOLDOWN_SECONDS  : (Opsional) Jeda minimal antar pesan, default 180 detik
//   WEBHOOK_SECRET          : (Opsional) Header x-webhook-secret untuk keamanan ekstra

import { createClient } from "https://esm.sh/@supabase/supabase-js@2";

interface TemperatureLogRecord {
  id?: number;
  created_at?: string;
  temperature: number;
  humidity: number;
  relay_status: boolean;
  alert_status: "NORMAL" | "HANGAT" | "PANAS" | string;
}

interface WebhookPayload {
  type?: string;
  table?: string;
  record?: TemperatureLogRecord;
  test?: boolean;
}

function formatWIB(isoDate?: string): string {
  const date = isoDate ? new Date(isoDate) : new Date();
  const formatted = new Intl.DateTimeFormat("id-ID", {
    timeZone: "Asia/Jakarta",
    day: "2-digit",
    month: "2-digit",
    year: "numeric",
    hour: "2-digit",
    minute: "2-digit",
    hour12: false,
  }).format(date);
  return `${formatted.replace(".", ":")} WIB`;
}

Deno.serve(async (req: Request) => {
  if (req.method !== "POST") {
    return new Response(JSON.stringify({ error: "Method not allowed" }), {
      status: 405,
      headers: { "Content-Type": "application/json" },
    });
  }

  // Validasi optional webhook secret header
  const expectedSecret = Deno.env.get("WEBHOOK_SECRET");
  if (expectedSecret) {
    const provided = req.headers.get("x-webhook-secret");
    if (provided !== expectedSecret) {
      return new Response(JSON.stringify({ error: "Unauthorized" }), {
        status: 401,
        headers: { "Content-Type": "application/json" },
      });
    }
  }

  const botToken = Deno.env.get("TELEGRAM_BOT_TOKEN");
  const chatId = Deno.env.get("TELEGRAM_CHAT_ID");
  if (!botToken || !chatId) {
    return new Response(
      JSON.stringify({ error: "Missing TELEGRAM_BOT_TOKEN or TELEGRAM_CHAT_ID" }),
      { status: 500, headers: { "Content-Type": "application/json" } }
    );
  }

  let payload: WebhookPayload;
  try {
    payload = await req.json();
  } catch {
    return new Response(JSON.stringify({ error: "Invalid JSON body" }), {
      status: 400,
      headers: { "Content-Type": "application/json" },
    });
  }

  const isTest = payload.test === true || new URL(req.url).searchParams.get("test") === "true";
  const record: TemperatureLogRecord | undefined = payload.record ?? (isTest
    ? {
        temperature: 33.5,
        humidity: 72,
        relay_status: true,
        alert_status: "PANAS",
        created_at: new Date().toISOString(),
      }
    : undefined);

  if (!record) {
    return new Response(JSON.stringify({ status: "ignored", reason: "No record in payload" }), {
      status: 200,
      headers: { "Content-Type": "application/json" },
    });
  }

  // Hanya kirim alert jika status PANAS (kecuali mode test)
  if (!isTest && String(record.alert_status).toUpperCase() !== "PANAS") {
    return new Response(
      JSON.stringify({ status: "skipped_not_hot", alert_status: record.alert_status }),
      { status: 200, headers: { "Content-Type": "application/json" } }
    );
  }

  // Cek cooldown di database agar Telegram tidak kebanjiran pesan
  const supabaseUrl = Deno.env.get("SUPABASE_URL");
  const serviceRoleKey = Deno.env.get("SUPABASE_SERVICE_ROLE_KEY");
  const envCooldown = Number(Deno.env.get("ALERT_COOLDOWN_SECONDS") ?? "180");

  if (!isTest && supabaseUrl && serviceRoleKey) {
    const supabase = createClient(supabaseUrl, serviceRoleKey);
    const { data: state } = await supabase
      .from("alert_cooldown")
      .select("last_sent_at, cooldown_seconds")
      .eq("id", 1)
      .maybeSingle();

    const cooldownSec = state?.cooldown_seconds ?? envCooldown;
    if (state?.last_sent_at) {
      const elapsedSec = (Date.now() - new Date(state.last_sent_at).getTime()) / 1000;
      if (elapsedSec < cooldownSec) {
        return new Response(
          JSON.stringify({
            status: "skipped_cooldown",
            retry_after_seconds: Math.ceil(cooldownSec - elapsedSec),
          }),
          { status: 200, headers: { "Content-Type": "application/json" } }
        );
      }
    }

    await supabase
      .from("alert_cooldown")
      .upsert({ id: 1, last_sent_at: new Date().toISOString(), cooldown_seconds: cooldownSec });
  }

  const thresholdLabel = Deno.env.get("ALERT_THRESHOLD_LABEL") ?? "30";
  const tempText = Number(record.temperature).toFixed(1);
  const humText = Number(record.humidity) > 0 ? `${Number(record.humidity).toFixed(0)}%` : "N/A";
  const fanText = record.relay_status ? "OTOMATIS MENYALA" : "MATI";
  const timeText = formatWIB(record.created_at);

  const message = [
    isTest ? "🧪 *UJI COBA NOTIFIKASI SMART TEMP*" : "⚠️ *PERINGATAN SUHU PANAS!*",
    `Suhu saat ini: *${tempText}°C* (Batas: ${thresholdLabel}°C)`,
    `Kelembapan: *${humText}*`,
    `Status Kipas: *${fanText}*`,
    `Waktu: ${timeText}`,
  ].join("\n");

  const tgResp = await fetch(`https://api.telegram.org/bot${botToken}/sendMessage`, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({
      chat_id: chatId,
      text: message,
      parse_mode: "Markdown",
    }),
  });

  const tgResult = await tgResp.json();
  if (!tgResp.ok) {
    return new Response(JSON.stringify({ status: "telegram_error", detail: tgResult }), {
      status: 502,
      headers: { "Content-Type": "application/json" },
    });
  }

  return new Response(JSON.stringify({ status: "sent", telegram_message_id: tgResult.result?.message_id }), {
    status: 200,
    headers: { "Content-Type": "application/json" },
  });
});
