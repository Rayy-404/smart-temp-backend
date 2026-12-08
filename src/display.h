#pragma once
#include "types.h"

namespace Display {
  void begin();
  void render(const SystemState& state);
  void showSplash(const char* line1, const char* line2);
}
