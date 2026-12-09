#pragma once

#include <Arduino.h>

// Last successful settings snapshot (the inner "settings" object of
// DeyeProtocol::readSettings), shared between the poller/writer tasks and the
// web task. Fixed-size buffer: no allocation inside the critical section.
namespace SettingsCache {
  // Stores (a copy of) the serialized settings JSON.
  void set(const String& json);

  // Returns the last snapshot, or an empty string if nothing was read yet.
  String get();

  // Milliseconds since the last successful read; UINT32_MAX if never.
  uint32_t ageMs();

  void clear();
}
