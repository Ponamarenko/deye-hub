#pragma once

#include <stdint.h>

namespace ota {

// Give the scheduler and all core services time to start before accepting a
// newly installed image. This is independent of Wi-Fi and inverter presence.
static const uint32_t kBootValidationGraceMs = 30000;

inline bool shouldConfirmBoot(bool pendingVerify, bool filesystemReady,
                              bool criticalTasksStarted, uint32_t elapsedMs) {
  return pendingVerify && filesystemReady && criticalTasksStarted &&
         elapsedMs >= kBootValidationGraceMs;
}

}  // namespace ota
