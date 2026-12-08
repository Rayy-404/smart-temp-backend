#include "actuators.h"
#include "config.h"

static unsigned long g_lastBuzzerStepMs = 0;
static uint8_t g_melodyStep = 0;
static bool g_buzzerActive = false;

struct MelodyStep {
  uint16_t freqHz;     // 0 = jeda hening
  uint16_t durationMs;
};

// Pola alarm bernada saat status PANAS (arpeggio C6 -> E6 -> G6 -> C7 -> jeda)
static const MelodyStep HOT_ALARM_MELODY[] = {
  {1047, 120}, // C6
  {1319, 120}, // E6
  {1568, 120}, // G6
  {2093, 180}, // C7
  {0,    900}, // jeda hening sebelum mengulang
};
static const uint8_t HOT_ALARM_LEN = sizeof(HOT_ALARM_MELODY) / sizeof(HOT_ALARM_MELODY[0]);

static void writeRelay(bool on) {
#if HAS_RELAY
  #if RELAY_ACTIVE_LOW
    digitalWrite(PIN_RELAY, on ? LOW : HIGH);
  #else
    digitalWrite(PIN_RELAY, on ? HIGH : LOW);
  #endif
#else
  (void)on;
#endif
}

static void writeBuzzerFreq(uint16_t freqHz) {
#if HAS_BUZZER
  #if BUZZER_PASSIVE
    if (freqHz > 0) {
      tone(PIN_BUZZER, freqHz);
    } else {
      noTone(PIN_BUZZER);
    }
  #else
    digitalWrite(PIN_BUZZER, freqHz > 0 ? HIGH : LOW);
  #endif
#else
  (void)freqHz;
#endif
}

static void playStartupChime() {
#if HAS_BUZZER && BUZZER_PASSIVE
  tone(PIN_BUZZER, 1047, 90);
  delay(110);
  tone(PIN_BUZZER, 1568, 130);
  delay(150);
  noTone(PIN_BUZZER);
#endif
}

namespace Actuators {

void begin() {
#if HAS_RELAY
  pinMode(PIN_RELAY, OUTPUT);
  writeRelay(false);
  Serial.printf("[ACTUATORS] Relay ready (Active-%s)\n", RELAY_ACTIVE_LOW ? "LOW" : "HIGH");
#endif

#if HAS_BUZZER
  pinMode(PIN_BUZZER, OUTPUT);
  writeBuzzerFreq(0);
  playStartupChime();
  Serial.println(F("[ACTUATORS] Buzzer ready (melodic alarm)"));
#endif

#if HAS_LEDS
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_RED, LOW);
  #if !HAS_PIR
    pinMode(PIN_LED_YELLOW, OUTPUT);
    digitalWrite(PIN_LED_YELLOW, LOW);
  #endif
  Serial.println(F("[ACTUATORS] LED indicators ready"));
#endif
}

void apply(const SystemState& state) {
  // 1. Relay / Kipas Pendingin
  writeRelay(state.relayOn);

  // 2. LED Indikator Level Suhu
#if HAS_LEDS
  digitalWrite(PIN_LED_GREEN, state.alertLevel == AlertLevel::NORMAL ? HIGH : LOW);
  digitalWrite(PIN_LED_RED,   state.alertLevel == AlertLevel::PANAS  ? HIGH : LOW);
  #if !HAS_PIR
    digitalWrite(PIN_LED_YELLOW, state.alertLevel == AlertLevel::HANGAT ? HIGH : LOW);
  #endif
#endif

  // 3. Buzzer Alarm Bernada (non-blocking saat PANAS & tidak muted)
#if HAS_BUZZER
  if (state.alertLevel == AlertLevel::PANAS && !state.buzzerMuted) {
    unsigned long now = millis();
    if (!g_buzzerActive) {
      g_buzzerActive = true;
      g_melodyStep = 0;
      g_lastBuzzerStepMs = now;
      writeBuzzerFreq(HOT_ALARM_MELODY[0].freqHz);
    } else if (now - g_lastBuzzerStepMs >= HOT_ALARM_MELODY[g_melodyStep].durationMs) {
      g_melodyStep = (g_melodyStep + 1) % HOT_ALARM_LEN;
      g_lastBuzzerStepMs = now;
      writeBuzzerFreq(HOT_ALARM_MELODY[g_melodyStep].freqHz);
    }
  } else if (g_buzzerActive) {
    g_buzzerActive = false;
    g_melodyStep = 0;
    writeBuzzerFreq(0);
  }
#endif
}

void testPin(const String& pinName) {
  struct PinMap { const char* name; uint8_t gpio; };
  static const PinMap PINS[] = {
    {"D0", D0}, {"D4", D4}, {"D5", D5}, {"D6", D6}, {"D8", D8}
  };
  for (const auto& p : PINS) {
    if (pinName.equalsIgnoreCase(p.name)) {
      Serial.printf("[TEST] Pulsing %s (GPIO%u): HIGH 700ms -> LOW 700ms\n", p.name, p.gpio);
      pinMode(p.gpio, OUTPUT);
      digitalWrite(p.gpio, HIGH);
      delay(700);
      digitalWrite(p.gpio, LOW);
      delay(400);
      Serial.println(F("[TEST] Selesai."));
      return;
    }
  }
  Serial.println(F("[TEST] Pin tidak valid atau sedang dipakai sensor/I2C (gunakan D0, D4, D5, D6, D8)."));
}

} // namespace Actuators
