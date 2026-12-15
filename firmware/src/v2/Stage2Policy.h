#pragma once
#include <cstdint>

// Stage 2 pure policy helpers (host-testable, no Arduino deps).
// The deployed inverter is SUN-12K-SG02LP1-EU-AM3; its write register map and
// scales are unconfirmed, so writes stay physically blocked for every profile
// (including the legacy candidate) until a model-verified write map exists.
namespace stage2 {

inline bool inverterWritesBlocked(bool readOnly, bool localLock, bool profileConfirmed) {
  (void)readOnly;
  (void)localLock;
  (void)profileConfirmed;
  return true;  // Stage 2: no FC06/FC16 to the inverter at all.
}

enum class LinkState { NoData, Live, Stale, Lost };

inline LinkState deriveLinkState(bool transportConnected, bool hasValidTelemetry,
                                 uint32_t ageMs, uint32_t pollMs) {
  if (!hasValidTelemetry) return LinkState::NoData;
  if (!transportConnected) return LinkState::Lost;
  if (pollMs && ageMs > pollMs * 3UL) return LinkState::Stale;
  return LinkState::Live;
}

inline const char* linkStateText(LinkState s) {
  switch (s) {
    case LinkState::Live: return "Транспорт подключён";
    case LinkState::Stale: return "Данные устарели";
    case LinkState::Lost: return "Связь потеряна";
    default: return "Нет данных";
  }
}

// Per-field presence from one telemetry cycle. Absent != zero.
struct TelemetryPresence {
  bool pv = false, batt = false, soc = false, grid = false;
  bool gridL1 = false, gridL2 = false, gridL3 = false, load = false, serial = false;
  bool any() const { return pv || batt || soc || grid || gridL1 || gridL2 || gridL3 || load; }
};

}  // namespace stage2
