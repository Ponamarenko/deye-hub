#pragma once

#include <Arduino.h>

// Last successful telemetry snapshot, shared between the poller task (writer)
// and the web task (reader). Fixed-size buffer: no allocation inside the
// critical section.
namespace TelemetryCache {
  // Stores (a copy of) the serialized telemetry JSON and stamps it with millis().
  void set(const String& json);

  // Returns the last snapshot, or an empty string if nothing was read yet.
  String get();

  // Milliseconds since the last successful read; UINT32_MAX if never.
  uint32_t ageMs();

  // Drops the snapshot (used when the transport goes down).
  void clear();
}
