#include "automation.h"
#include "config.h"
#include <EEPROM.h>

namespace {
  struct PersistedSettings {
    uint32_t magic;
    float    thresholdC;
    uint8_t  modeAuto;
    uint8_t  checksum;
  };

  constexpr uint32_t EEPROM_MAGIC = 0x53544D31; // "STM1"
  constexpr size_t   EEPROM_SIZE  = 64;

  uint8_t calcChecksum(const PersistedSettings& s) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&s);
    uint8_t sum = 0;
    for (size_t i = 0; i < sizeof(PersistedSettings) - 1; i++) {
      sum ^= p[i];
    }
    return sum;
  }

  void saveSettings(const SystemState& state) {
    PersistedSettings s{};
    s.magic = EEPROM_MAGIC;
    s.thresholdC = state.thresholdC;
    s.modeAuto = state.modeAuto ? 1 : 0;
    s.checksum = calcChecksum(s);
    EEPROM.put(0, s);
    EEPROM.commit();
  }
}

namespace Automation {

void begin(SystemState& state) {
  EEPROM.begin(EEPROM_SIZE);
  PersistedSettings s{};
  EEPROM.get(0, s);

  if (s.magic == EEPROM_MAGIC &&
      s.checksum == calcChecksum(s) &&
      !isnan(s.thresholdC) &&
      s.thresholdC >= MIN_THRESHOLD_C &&
      s.thresholdC <= MAX_THRESHOLD_C) {
    state.thresholdC = s.thresholdC;
    state.modeAuto = (s.modeAuto != 0);
    Serial.printf("[AUTO] Loaded EEPROM: threshold=%.1f C, mode=%s\n",
                  state.thresholdC, state.modeAuto ? "AUTO" : "MANUAL");
  } else {
    state.thresholdC = DEFAULT_THRESHOLD_C;
    state.modeAuto = true;
    saveSettings(state);
    Serial.printf("[AUTO] Default settings saved: threshold=%.1f C, mode=AUTO\n",
                  state.thresholdC);
  }
}

void evaluate(SystemState& state) {
  if (!state.hasTemperature) {
    state.alertLevel = AlertLevel::NORMAL;
    if (state.modeAuto) {
      state.relayOn = false;
    } else {
      state.relayOn = state.manualRelay;
    }
    return;
  }

  const float t = state.temperatureC;
  const float thr = state.thresholdC;
  const float warmMin = thr - WARM_OFFSET_C;

  // Tentukan level peringatan dengan hysteresis agar tidak bergetar di titik batas
  if (state.alertLevel == AlertLevel::PANAS) {
    if (t < thr - HYSTERESIS_C) {
      state.alertLevel = (t >= warmMin) ? AlertLevel::HANGAT : AlertLevel::NORMAL;
    }
  } else {
    if (t >= thr) {
      state.alertLevel = AlertLevel::PANAS;
    } else if (t >= warmMin) {
      state.alertLevel = AlertLevel::HANGAT;
    } else {
      state.alertLevel = AlertLevel::NORMAL;
    }
  }

  // Kontrol kipas/relay berdasarkan mode AUTO vs MANUAL
  if (state.modeAuto) {
    bool shouldCool = (state.alertLevel == AlertLevel::PANAS);
#if HAS_PIR
    shouldCool = shouldCool && state.pirDetected;
#endif
    state.relayOn = shouldCool;
  } else {
    state.relayOn = state.manualRelay;
  }
}

void setMode(SystemState& state, bool modeAuto) {
  if (state.modeAuto != modeAuto) {
    // Sinkronkan status kipas saat pindah AUTO -> MANUAL (bumpless handover)
    if (state.modeAuto && !modeAuto) {
      state.manualRelay = state.relayOn;
    }
    state.modeAuto = modeAuto;
    saveSettings(state);
  }
  evaluate(state);
}

void setManualRelay(SystemState& state, bool relayOn) {
  state.manualRelay = relayOn;
  if (!state.modeAuto) {
    state.relayOn = relayOn;
  }
}

void setThreshold(SystemState& state, float thresholdC) {
  if (isnan(thresholdC)) return;
  thresholdC = constrain(thresholdC, MIN_THRESHOLD_C, MAX_THRESHOLD_C);
  if (fabsf(state.thresholdC - thresholdC) >= 0.05f) {
    state.thresholdC = thresholdC;
    saveSettings(state);
  }
  evaluate(state);
}

} // namespace Automation
