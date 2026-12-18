#pragma once
// Gate for the AUTOMATIC logger rescan (a manual search from the portal is not
// affected). Free of Arduino types so it can be unit-tested on the host.
#include <stdint.h>

namespace autoconfig {

// A /24 sweep must not cause the outage it is meant to cure: at a weak signal
// it saturates the radio, and the poller stays paused (DiscoveryGate) for
// minutes. Allow an automatic rescan only with Wi-Fi up, RSSI better than
// -85 dBm and at most once per 15 minutes. lastRescanMs == 0 means "never".
inline bool rescanAllowed(bool wifiUp, int rssiDbm, uint32_t nowMs, uint32_t lastRescanMs) {
  if (!wifiUp || rssiDbm < -85) return false;
  return lastRescanMs == 0 || (uint32_t)(nowMs - lastRescanMs) >= 900000UL;
}

}  // namespace autoconfig