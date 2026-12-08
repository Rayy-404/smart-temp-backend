#include <Arduino.h>
#include "config.h"
#include "types.h"
#include "sensors.h"
#include "actuators.h"
#include "display.h"
#include "automation.h"
#include "network.h"

static SystemState g_state;
static unsigned long g_lastLogMs = 0;

static void printStatus() {
  Serial.println(F("\n--- SMART TEMP MONITOR STATUS ---"));
  Serial.printf("Suhu Utama : %s (%.2f C) | DS18B20=%.2f C | DHT11=%.1f C\n",
                g_state.hasTemperature ? "OK" : "ERR",
                g_state.temperatureC,
                g_state.temperatureDsC,
                g_state.temperatureDhtC);
  Serial.printf("Kelembapan : %s (%.1f %%)\n",
                g_state.hasHumidity ? "OK" : "N/A",
                g_state.humidityPct);
  Serial.printf("Mode       : %s | Kipas/Relay: %s | Alert: %s | Threshold: %.1f C\n",
                g_state.modeAuto ? "AUTO" : "MANUAL",
                g_state.relayOn ? "ON" : "OFF",
                alertLevelToStr(g_state.alertLevel),
                g_state.thresholdC);
  Serial.printf("Wi-Fi      : %s (%s) | MQTT: %s | Supabase: %s (HTTP %d)\n",
                g_state.wifiConnected ? "CONNECTED" : (g_state.wifiConfigured ? "CONNECTING" : "LOCAL_ONLY"),
                g_state.deviceIp,
                g_state.mqttConnected ? "CONNECTED" : "OFFLINE",
                g_state.supaConfigured ? "ENABLED" : "DISABLED",
                g_state.lastSupaHttpCode);
  Serial.println(F("Perintah: STATUS | MODE AUTO|MANUAL | FAN ON|OFF | THRESH <num> | MUTE | UNMUTE | TEST D0..D8\n"));
}

static void handleSerialCommand(String line) {
  line.trim();
  if (line.isEmpty()) return;
  String upper = line;
  upper.toUpperCase();

  if (upper == "STATUS" || upper == "HELP") {
    printStatus();
  } else if (upper == "MODE AUTO") {
    Automation::setMode(g_state, true);
    Network::publishNow(g_state);
    Serial.println(F("[CLI] Mode diubah ke AUTO"));
  } else if (upper == "MODE MANUAL") {
    Automation::setMode(g_state, false);
    Network::publishNow(g_state);
    Serial.println(F("[CLI] Mode diubah ke MANUAL"));
  } else if (upper == "FAN ON") {
    Automation::setMode(g_state, false);
    Automation::setManualRelay(g_state, true);
    Network::publishNow(g_state);
    Serial.println(F("[CLI] Mode MANUAL -> Kipas ON"));
  } else if (upper == "FAN OFF") {
    Automation::setMode(g_state, false);
    Automation::setManualRelay(g_state, false);
    Network::publishNow(g_state);
    Serial.println(F("[CLI] Mode MANUAL -> Kipas OFF"));
  } else if (upper.startsWith("THRESH ")) {
    float v = upper.substring(7).toFloat();
    Automation::setThreshold(g_state, v);
    Network::publishNow(g_state);
    Serial.printf("[CLI] Threshold diubah ke %.1f C\n", g_state.thresholdC);
  } else if (upper == "MUTE") {
    g_state.buzzerMuted = true;
    Network::publishNow(g_state);
    Serial.println(F("[CLI] Buzzer muted"));
  } else if (upper == "UNMUTE") {
    g_state.buzzerMuted = false;
    Network::publishNow(g_state);
    Serial.println(F("[CLI] Buzzer unmuted"));
  } else if (upper.startsWith("TEST ")) {
    Actuators::testPin(upper.substring(5));
  } else {
    Serial.printf("[CLI] Perintah tidak dikenali: %s (ketik HELP)\n", line.c_str());
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println(F("\n==========================================="));
  Serial.println(F("  SMART TEMP MONITOR - ESP8266 FIRMWARE"));
  Serial.println(F("  IoT Temperature Monitoring & Cooling"));
  Serial.println(F("==========================================="));

  Display::begin();
  Automation::begin(g_state);
  Actuators::begin();
  Sensors::begin();
  Network::begin(g_state);

  printStatus();
}

void loop() {
  if (Sensors::update(g_state)) {
    Automation::evaluate(g_state);

    unsigned long now = millis();
    if (now - g_lastLogMs >= 4000UL || g_lastLogMs == 0) {
      g_lastLogMs = now;
      Serial.printf("[TELEMETRY] T=%.2f C (DS=%.2f, DHT=%.1f) | H=%.1f%% | %s | MODE=%s | FAN=%s | THR=%.1f C\n",
                    g_state.temperatureC,
                    g_state.temperatureDsC,
                    g_state.temperatureDhtC,
                    g_state.humidityPct,
                    alertLevelToStr(g_state.alertLevel),
                    g_state.modeAuto ? "AUTO" : "MANUAL",
                    g_state.relayOn ? "ON" : "OFF",
                    g_state.thresholdC);
    }
  }

  Actuators::apply(g_state);
  Display::render(g_state);
  Network::loop(g_state);

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    handleSerialCommand(cmd);
  }
}
