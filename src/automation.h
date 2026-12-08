#pragma once
#include "types.h"

namespace Automation {
  void begin(SystemState& state);
  void evaluate(SystemState& state);
  void setMode(SystemState& state, bool modeAuto);
  void setManualRelay(SystemState& state, bool relayOn);
  void setThreshold(SystemState& state, float thresholdC);
}
