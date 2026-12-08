// Supabase Edge Function: telegram-bot (Interaktif - Cek Status via Chat Telegram)
// Aktifkan Telegram Webhook ke:
//   https://api.telegram.org/bot<TOKEN>/setWebhook?url=https://<PROJECT>.supabase.co/functions/v1/telegram-bot

import { createClient } from "https://esm.sh/@supabase/supabase-js@2";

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

async function replyTelegram(botToken: string, chatId: number | string, text: string) {
  await fetch(`https://api.telegram.org/bot${botToken}/sendMessage`, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({
      chat_id: chatId,
      text,
      parse_mode: "Markdown",
    }),
  });
}

Deno.serve(async (req: Request) => {
  if (req.method !== "POST") {
    return new Response("OK", { status: 200 });
  }

  const botToken = Deno.env.get("TELEGRAM_BOT_TOKEN");
  const supabaseUrl = Deno.env.get("SUPABASE_URL");
  const serviceRoleKey = Deno.env.get("SUPABASE_SERVICE_ROLE_KEY");

  if (!botToken || !supabaseUrl || !serviceRoleKey) {
    return new Response("Missing env", { status: 500 });
  }

  const update = await req.json().catch(() => null);
  const chatId = update?.message?.chat?.id;
  const text: string = (update?.message?.text ?? "").trim().toLowerCase();

  if (!chatId) {
    return new Response("OK", { status: 200 });
  }

  if (text.startsWith("/status") || text === "status" || text === "cek" || text === "suhu") {
    const supabase = createClient(supabaseUrl, serviceRoleKey);
    const { data, error } = await supabase
      .from("temperature_logs")
      .select("created_at, temperature, humidity, relay_status, alert_status")
      .order("created_at", { ascending: false })
      .limit(1)
      .maybeSingle();

    if (error || !data) {
      await replyTelegram(botToken, chatId, "ℹ️ Belum ada data suhu yang tercatat di database.");
      return new Response("OK", { status: 200 });
    }

    const icon = data.alert_status === "PANAS" ? "🔥" : data.alert_status === "HANGAT" ? "🌤️" : "✅";
    const humText = Number(data.humidity) > 0 ? `${Number(data.humidity).toFixed(0)}%` : "N/A";
    await replyTelegram(
      botToken,
      chatId,
      [
        `${icon} *Status Ruangan Terkini*`,
        `Suhu: *${Number(data.temperature).toFixed(1)}°C*`,
        `Kelembapan: *${humText}*`,
        `Status: *${data.alert_status}*`,
        `Kipas/Relay: *${data.relay_status ? "MENYALA (ON)" : "MATI (OFF)"}*`,
        `Terakhir diperbarui: ${formatWIB(data.created_at)}`,
      ].join("\n")
    );
    return new Response("OK", { status: 200 });
  }

  await replyTelegram(
    botToken,
    chatId,
    [
      "🌡️ *Smart Temp Monitor Bot*",
      "Sistem Monitoring & Otomatisasi Suhu Ruangan",
      "",
      "Perintah tersedia:",
      "• `/status` atau `cek` — Cek suhu, kelembapan, & status kipas terakhir",
      "• `/help` — Tampilkan daftar perintah",
    ].join("\n")
  );
  return new Response("OK", { status: 200 });
});
