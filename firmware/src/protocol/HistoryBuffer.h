#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

// In-RAM history for the mobile chart. One point per minute, 24 hours.
// Nothing is written to flash: a reboot starts a new history.
// A value that was not read in that cycle is stored as "unavailable" and is
// sent as null, never as zero.
namespace HistoryBuffer {
  // 60 s step, 1440 points.
  const uint16_t STEP_SECONDS = 60;
  const uint16_t CAPACITY = 1440;

  // Takes the values of one successful poll cycle and stores a point when the
  // step has passed. Safe to call from the poller task.
  void noteTelemetry(JsonVariantConst telemetry);

  // JSON for GET /api/history. Long ranges are thinned to maxPoints points.
  // {"step_s": 60, "points": [[ts, pv, load, grid, battery, soc], ...]}
  String json(uint16_t maxPoints);

  void clear();

  // Number of stored points (for diagnostics).
  uint16_t count();
}
