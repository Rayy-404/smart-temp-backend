#include "network.h"
#include "config.h"
#include "secrets.h"
#include "automation.h"

#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <ESP8266HTTPClient.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

namespace {
  WiFiClient g_wifiClient;
  PubSubClient g_mqtt(g_wifiClient);
  SystemState* g_statePtr = nullptr;

  String g_topicSensor;
  String g_topicStatus;
  String g_topicCtrlRelay;
  String g_topicCtrlMode;
  String g_topicCtrlThreshold;
  String g_topicCtrlBuzzer;

  unsigned long g_lastWifiAttemptMs = 0;
  unsigned long g_lastMqttAttemptMs = 0;
  unsigned long g_lastMqttPubMs     = 0;
  unsigned long g_lastSupaPostMs    = 0;
  float         g_lastSupaTemp      = NAN;
  AlertLevel    g_lastSupaAlert     = AlertLevel::NORMAL;

  bool isPlaceholder(const char* val) {
    if (!val || val[0] == '\0') return true;
    return (strstr(val, "YOUR_") != nullptr);
  }

  void publishTelemetry(const SystemState& state) {
    if (!g_mqtt.connected()) return;

    JsonDocument doc;
    doc["suhu"] = state.hasTemperature ? roundf(state.temperatureC * 100.0f) / 100.0f : 0.0f;
    doc["kelembapan"] = state.hasHumidity ? roundf(state.humidityPct * 10.0f) / 10.0f : 0.0f;
    doc["kipas"] = state.relayOn ? "ON" : "OFF";
    doc["mode"] = state.modeAuto ? "AUTO" : "MANUAL";
    doc["threshold"] = roundf(state.thresholdC * 10.0f) / 10.0f;
    doc["status"] = alertLevelToStr(state.alertLevel);
    doc["buzzer_muted"] = state.buzzerMuted;
    doc["sensor_ok"] = state.hasTemperature;
    doc["has_humidity"] = state.hasHumidity;
    doc["pir"] = state.pirDetected;

    JsonObject hw = doc["hw"].to<JsonObject>();
    hw["ds18b20"] = (HAS_DS18B20 == 1);
    hw["dht11"]   = (HAS_DHT11 == 1);
    hw["oled"]    = (HAS_OLED == 1);
    hw["lcd1602"] = (HAS_LCD_I2C == 1);
    hw["relay"]   = (HAS_RELAY == 1);
    hw["buzzer"]  = (HAS_BUZZER == 1);
    hw["leds"]    = (HAS_LEDS == 1);
    hw["pir"]     = (HAS_PIR == 1);

    char payload[384];
    size_t len = serializeJson(doc, payload, sizeof(payload));
    g_mqtt.publish(g_topicSensor.c_str(), reinterpret_cast<const uint8_t*>(payload), len, true);
  }

  void onMqttMessage(char* topic, byte* payload, unsigned int length) {
    if (!g_statePtr) return;

    String msg;
    msg.reserve(length + 1);
    for (unsigned int i = 0; i < length; i++) {
      msg += static_cast<char>(payload[i]);
    }
    msg.trim();
    String upper = msg;
    upper.toUpperCase();

    Serial.printf("[MQTT] RX %s => %s\n", topic, msg.c_str());

    if (g_topicCtrlMode.equals(topic)) {
      if (upper == "AUTO") {
        Automation::setMode(*g_statePtr, true);
      } else if (upper == "MANUAL") {
        Automation::setMode(*g_statePtr, false);
      }
    } else if (g_topicCtrlRelay.equals(topic)) {
      if (upper == "ON" || upper == "1" || upper == "TRUE") {
        Automation::setManualRelay(*g_statePtr, true);
      } else if (upper == "OFF" || upper == "0" || upper == "FALSE") {
        Automation::setManualRelay(*g_statePtr, false);
      }
    } else if (g_topicCtrlThreshold.equals(topic)) {
      float val = msg.toFloat();
      if (val >= MIN_THRESHOLD_C && val <= MAX_THRESHOLD_C) {
        Automation::setThreshold(*g_statePtr, val);
      }
    } else if (g_topicCtrlBuzzer.equals(topic)) {
      if (upper == "MUTE" || upper == "OFF") {
        g_statePtr->buzzerMuted = true;
      } else if (upper == "UNMUTE" || upper == "ON") {
        g_statePtr->buzzerMuted = false;
      }
    }

    // Kirim balik status terbaru segera agar UI dashboard responsif
    publishTelemetry(*g_statePtr);
  }

  void ensureWifi(SystemState& state) {
    if (!state.wifiConfigured) return;

    bool connected = (WiFi.status() == WL_CONNECTED);
    if (connected) {
      if (!state.wifiConnected) {
        state.wifiConnected = true;
        String ip = WiFi.localIP().toString();
        strncpy(state.deviceIp, ip.c_str(), sizeof(state.deviceIp) - 1);
        state.deviceIp[sizeof(state.deviceIp) - 1] = '\0';
        Serial.printf("[WIFI] Connected! IP=%s RSSI=%d dBm\n", state.deviceIp, WiFi.RSSI());
      }
      return;
    }

    if (state.wifiConnected) {
      state.wifiConnected = false;
      state.mqttConnected = false;
      strncpy(state.deviceIp, "OFFLINE", sizeof(state.deviceIp));
      Serial.println(F("[WIFI] Disconnected, mencoba reconnect..."));
    }

    unsigned long now = millis();
    if (now - g_lastWifiAttemptMs >= 10000UL || g_lastWifiAttemptMs == 0) {
      g_lastWifiAttemptMs = now;
      Serial.printf("[WIFI] Connecting to '%s'...\n", WIFI_SSID);
      WiFi.mode(WIFI_STA);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  }

  void ensureMqtt(SystemState& state) {
    if (!state.wifiConnected) {
      state.mqttConnected = false;
      return;
    }

    if (g_mqtt.connected()) {
      state.mqttConnected = true;
      g_mqtt.loop();
      return;
    }

    state.mqttConnected = false;
    unsigned long now = millis();
    if (now - g_lastMqttAttemptMs < 5000UL && g_lastMqttAttemptMs != 0) {
      return;
    }
    g_lastMqttAttemptMs = now;

    String clientId = String("SmartTemp-") + String(ESP.getChipId(), HEX);
    Serial.printf("[MQTT] Connecting to %s:%d as %s...\n", MQTT_HOST, MQTT_PORT, clientId.c_str());

    bool ok = false;
    if (strlen(MQTT_USERNAME) > 0) {
      ok = g_mqtt.connect(clientId.c_str(), MQTT_USERNAME, MQTT_PASSWORD,
                          g_topicStatus.c_str(), 1, true, "offline");
    } else {
      ok = g_mqtt.connect(clientId.c_str(),
                          g_topicStatus.c_str(), 1, true, "offline");
    }

    if (ok) {
      state.mqttConnected = true;
      Serial.println(F("[MQTT] Connected!"));
      g_mqtt.publish(g_topicStatus.c_str(), "online", true);
      g_mqtt.subscribe(g_topicCtrlRelay.c_str());
      g_mqtt.subscribe(g_topicCtrlMode.c_str());
      g_mqtt.subscribe(g_topicCtrlThreshold.c_str());
      g_mqtt.subscribe(g_topicCtrlBuzzer.c_str());
      publishTelemetry(state);
    } else {
      Serial.printf("[MQTT] Connect gagal (rc=%d), coba lagi 5 detik...\n", g_mqtt.state());
    }
  }

  void postToSupabase(SystemState& state) {
    if (!state.supaConfigured || !state.wifiConnected || !state.hasTemperature) return;

    unsigned long now = millis();
    // Tunggu minimal 8 detik setelah boot agar DHT11 & DS18B20 stabil sebelum POST pertama
    if (now < 8000UL) return;

    bool firstPost = (g_lastSupaPostMs == 0);
    bool intervalElapsed = (now - g_lastSupaPostMs >= SUPA_LOG_INTERVAL_MS);
    bool tempJumped = !isnan(g_lastSupaTemp) && (fabsf(state.temperatureC - g_lastSupaTemp) >= SUPA_DELTA_TEMP_C);
    bool escalatedToHot = (state.alertLevel == AlertLevel::PANAS && g_lastSupaAlert != AlertLevel::PANAS);

    // Rate-limit minimal 10 detik antar POST darurat, atau setiap 20 detik normal
    if (!firstPost && !intervalElapsed && !((tempJumped || escalatedToHot) && (now - g_lastSupaPostMs >= 10000UL))) {
      return;
    }
    g_lastSupaPostMs = now;
    g_lastSupaTemp = state.temperatureC;
    g_lastSupaAlert = state.alertLevel;

    // Matikan sementara tone buzzer saat TLS handshake untuk menjaga kestabilan daya & CPU
#if HAS_BUZZER && BUZZER_PASSIVE
    noTone(PIN_BUZZER);
#endif
    yield();

    BearSSL::WiFiClientSecure secureClient;
    secureClient.setInsecure();
    secureClient.setBufferSizes(2048, 512);

    HTTPClient http;
    String baseUrl(SUPABASE_URL);
    while (baseUrl.endsWith("/")) baseUrl.remove(baseUrl.length() - 1);
    if (baseUrl.endsWith("/rest/v1")) {
      baseUrl.remove(baseUrl.length() - 8);
    }
    String endpoint = baseUrl + "/rest/v1/temperature_logs";
    if (!http.begin(secureClient, endpoint)) {
      Serial.println(F("[SUPABASE] HTTP begin gagal"));
      return;
    }

    http.setTimeout(5000);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("apikey", SUPABASE_ANON_KEY);
    // Hanya kirim Authorization: Bearer jika memakai legacy JWT key (eyJ...), bukan sb_publishable_
    if (strncmp(SUPABASE_ANON_KEY, "sb_publishable_", 15) != 0) {
      http.addHeader("Authorization", String("Bearer ") + SUPABASE_ANON_KEY);
    }
    http.addHeader("Prefer", "return=minimal");

    JsonDocument doc;
    doc["temperature"] = roundf(state.temperatureC * 100.0f) / 100.0f;
    doc["humidity"] = state.hasHumidity ? roundf(state.humidityPct * 10.0f) / 10.0f : 0.0f;
    doc["relay_status"] = state.relayOn;
    doc["alert_status"] = alertLevelToStr(state.alertLevel);

    String body;
    serializeJson(doc, body);

    int code = http.POST(body);
    state.lastSupaHttpCode = code;
    if (code >= 200 && code < 300) {
      g_lastSupaTemp = state.temperatureC;
      g_lastSupaAlert = state.alertLevel;
      Serial.printf("[SUPABASE] Logged OK (HTTP %d): %.2f C, %.1f%%, %s\n",
                    code, state.temperatureC, state.humidityPct, alertLevelToStr(state.alertLevel));
    } else {
      Serial.printf("[SUPABASE] POST gagal (HTTP %d): %s\n", code, http.errorToString(code).c_str());
    }
    http.end();
  }
}

namespace Network {

void begin(SystemState& state) {
  g_statePtr = &state;

  String prefix(MQTT_TOPIC_PREFIX);
  while (prefix.endsWith("/")) {
    prefix.remove(prefix.length() - 1);
  }
  g_topicSensor        = prefix + "/sensor";
  g_topicStatus        = prefix + "/status";
  g_topicCtrlRelay     = prefix + "/control/relay";
  g_topicCtrlMode      = prefix + "/control/mode";
  g_topicCtrlThreshold = prefix + "/control/threshold";
  g_topicCtrlBuzzer    = prefix + "/control/buzzer";

  state.wifiConfigured = !isPlaceholder(WIFI_SSID);
  state.supaConfigured = !isPlaceholder(SUPABASE_URL) && !isPlaceholder(SUPABASE_ANON_KEY);

  g_mqtt.setServer(MQTT_HOST, MQTT_PORT);
  g_mqtt.setBufferSize(512);
  g_mqtt.setCallback(onMqttMessage);

  if (!state.wifiConfigured) {
    Serial.println(F("[NET] WIFI_SSID belum diisi di include/secrets.h -> Mode Lokal aktif."));
  } else {
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);
    ensureWifi(state);
  }

  if (!state.supaConfigured) {
    Serial.println(F("[NET] Supabase belum diisi di include/secrets.h -> Cloud logging nonaktif."));
  }
}

void loop(SystemState& state) {
  ensureWifi(state);
  ensureMqtt(state);

  unsigned long now = millis();
  if (state.mqttConnected && (now - g_lastMqttPubMs >= MQTT_PUB_INTERVAL_MS)) {
    g_lastMqttPubMs = now;
    publishTelemetry(state);
  }

  postToSupabase(state);
}

void publishNow(const SystemState& state) {
  publishTelemetry(state);
}

} // namespace Network
