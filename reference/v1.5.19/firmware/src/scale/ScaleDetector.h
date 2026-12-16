#pragma once

// Pure (Arduino-free) power-scale detector for single-phase Deye hybrids.
// Some models report grid/CT/load power in 10 W steps and battery current in
// 0.1 A steps. We detect this from the energy balance, with hysteresis, so
// one bad cycle cannot flip the scale.

#include <stdint.h>

namespace scale {

enum Decision { DEC_UNKNOWN = 0, DEC_FINE = 1, DEC_COARSE = 2 };

struct CycleInput {
  bool allBlocks;      // every needed block read in this cycle
  int32_t inverterW;   // 0x00AF, 1 W/LSB
  int32_t gridRaw;     // 0x00A9, unknown scale
  int32_t loadRaw;     // 0x00B2, unknown scale
  int32_t batteryW;    // 0x00BE, 1 W/LSB
  float   batteryV;    // 0x00B7, volts
  int32_t batteryRawA; // 0x00BF, 0.01 A/LSB when fine
};

// Power decision: grid + inverter ~= load.
inline Decision evalPower(const CycleInput& c) {
  if (!c.allBlocks) return DEC_UNKNOWN;
  int32_t inv = c.inverterW < 0 ? -c.inverterW : c.inverterW;
  if (inv < 100) return DEC_UNKNOWN;          // too small to tell
  int32_t fine = (int32_t)c.gridRaw + (int32_t)c.inverterW - (int32_t)c.loadRaw;
  if (fine < 0) fine = -fine;
  int32_t coarse = 10 * (int32_t)c.gridRaw + (int32_t)c.inverterW - 10 * (int32_t)c.loadRaw;
  if (coarse < 0) coarse = -coarse;
  int32_t limit = (int32_t)(0.3f * (float)inv);
  if (limit < 1) limit = 1;
  if (coarse <= limit && fine > limit) return DEC_COARSE;
  if (fine <= limit && coarse > limit) return DEC_FINE;
  return DEC_UNKNOWN;
}

// Battery current decision.
inline Decision evalCurrent(const CycleInput& c) {
  if (!c.allBlocks) return DEC_UNKNOWN;
  if (c.batteryV <= 10.0f) return DEC_UNKNOWN;
  if (c.batteryRawA == 0) return DEC_UNKNOWN;
  int32_t bw = c.batteryW < 0 ? -c.batteryW : c.batteryW;
  if (bw < 20) return DEC_UNKNOWN;            // too small
  float implied = (float)bw / c.batteryV;     // A
  if (implied < 0.1f) return DEC_UNKNOWN;
  float measured = (float)c.batteryRawA * 0.01f; // A, fine assumption
  float ratio = measured / implied;
  if (ratio >= 0.07f && ratio <= 0.14f) return DEC_COARSE;
  if (ratio >= 0.7f && ratio <= 1.4f) return DEC_FINE;
  return DEC_UNKNOWN;
}

// Stateful detector with hysteresis.
struct ScaleDetector {
  uint8_t manualPower = 0;   // 0 = auto, 1 or 10 = forced
  // committed resolved values
  uint8_t power = 1;
  uint8_t current = 1;
  bool hasCommitted = false;
  // streaks
  int powerCoarseStreak = 0;
  int powerFineStreak = 0;
  int curCoarseStreak = 0;
  int curFineStreak = 0;
  bool lastChanged = false;

  void setManual(uint8_t m) {
    manualPower = m;
    if (m == 1 || m == 10) {
      if (power != m) { power = m; lastChanged = true; }
      else lastChanged = false;
      hasCommitted = true;
    } else {
      lastChanged = false;
    }
  }

  void loadStored(uint8_t p, uint8_t c) {
    if (p == 1 || p == 10) power = p;
    if (c == 1 || c == 10) current = c;
    hasCommitted = true;
  }

  void resetStreaks() {
    powerCoarseStreak = powerFineStreak = 0;
    curCoarseStreak = curFineStreak = 0;
  }

  void ingest(const CycleInput& ci) {
    lastChanged = false;
    // current is always auto-evaluated
    Decision cd = evalCurrent(ci);
    if (cd == DEC_COARSE) { curCoarseStreak++; curFineStreak = 0; }
    else if (cd == DEC_FINE) { curFineStreak++; curCoarseStreak = 0; }
    else { curCoarseStreak = 0; curFineStreak = 0; }
    if (curCoarseStreak >= 3) {
      if (current != 10) { current = 10; lastChanged = true; }
      hasCommitted = true;
      curCoarseStreak = curFineStreak = 0;
    } else if (curFineStreak >= 3) {
      if (current != 1) { current = 1; lastChanged = true; }
      hasCommitted = true;
      curCoarseStreak = curFineStreak = 0;
    }

    if (manualPower == 1 || manualPower == 10) {
      // power forced; do not auto-detect
      if (power != manualPower) { power = manualPower; lastChanged = true; }
      return;
    }
    Decision pd = evalPower(ci);
    if (pd == DEC_COARSE) { powerCoarseStreak++; powerFineStreak = 0; }
    else if (pd == DEC_FINE) { powerFineStreak++; powerCoarseStreak = 0; }
    else { powerCoarseStreak = 0; powerFineStreak = 0; }
    if (powerCoarseStreak >= 3) {
      if (power != 10) { power = 10; lastChanged = true; }
      hasCommitted = true;
      powerCoarseStreak = powerFineStreak = 0;
    } else if (powerFineStreak >= 3) {
      if (power != 1) { power = 1; lastChanged = true; }
      hasCommitted = true;
      powerCoarseStreak = powerFineStreak = 0;
    }
  }

  const char* confidence() const {
    if (manualPower == 1 || manualPower == 10) return "manual";
    return hasCommitted ? "high" : "low";
  }
};

} // namespace scale
