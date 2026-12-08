#pragma once
#include "types.h"

namespace Network {
  void begin(SystemState& state);
  void loop(SystemState& state);
  void publishNow(const SystemState& state);
}
