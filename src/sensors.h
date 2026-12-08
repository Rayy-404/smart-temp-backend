#pragma once
#include "types.h"

namespace Sensors {
  void begin();
  // Memperbarui pembacaan secara non-blocking; mengembalikan true jika ada sampel baru.
  bool update(SystemState& state);
  // Menyetel suhu simulasi saat USE_SIMULATED_SENSOR = 1 (atau override tes sementara).
  void setSimulatedValues(float tempC, float humPct);
}
