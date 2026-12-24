#pragma once
#include <stdint.h>

// Transport request timeout: 10 s default, 500..10000 ms accepted.
// Schema < 2 configs may still hold the old 5000 ms default (or 0);
// those migrate once to 10000 ms. Explicit user values survive.
constexpr uint16_t DEYE_DEFAULT_TRANSPORT_TIMEOUT_MS = 10000;
constexpr uint16_t DEYE_CFG_SCHEMA = 2;

// Poll interval default for NEW devices: 15 s (was 5 s). Existing configs
// with 5 s are migrated once to 15 s; user-set values are preserved.
constexpr uint16_t DEYE_POLL_INTERVAL_DEFAULT_NEW = 15;
constexpr uint16_t DEYE_POLL_INTERVAL_LEGACY = 5;

// Poll cycle limit: 15..120 s, default 60 s.
constexpr uint16_t DEYE_CYCLE_LIMIT_DEFAULT = 60;
constexpr uint16_t DEYE_CYCLE_LIMIT_MIN = 15;
constexpr uint16_t DEYE_CYCLE_LIMIT_MAX = 120;

inline bool migrateTransportTimeoutMs(uint16_t& schema, uint16_t& timeoutMs) {
  bool migrated = false;
  if (schema < DEYE_CFG_SCHEMA) {
    if (timeoutMs == 0 || timeoutMs == 5000) {
      timeoutMs = DEYE_DEFAULT_TRANSPORT_TIMEOUT_MS;
      migrated = true;
    }
    schema = DEYE_CFG_SCHEMA;
  }
  return migrated;
}

// Migrate poll_interval: legacy default 5 s -> 15 s once (schema < 3).
// Explicit user values (anything != 5) are preserved.
inline bool migratePollIntervalMs(uint16_t& schema, uint16_t& intervalMs) {
  bool migrated = false;
  if (schema < 3 && intervalMs == DEYE_POLL_INTERVAL_LEGACY) {
    intervalMs = DEYE_POLL_INTERVAL_DEFAULT_NEW;
    migrated = true;
  }
  if (schema < 3) schema = 3;
  return migrated;
}
