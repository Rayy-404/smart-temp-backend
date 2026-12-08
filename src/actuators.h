#pragma once
#include "types.h"

namespace Actuators {
  void begin();
  void apply(const SystemState& state);
  void testPin(const String& pinName);
}
