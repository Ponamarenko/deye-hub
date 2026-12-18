#pragma once
#include <stdint.h>

// Transport request timeout: 10 s default, 500..10000 ms accepted.
// Schema < 2 configs may still hold the old 5000 ms default (or 0);
// those migrate once to 10000 ms. Explicit user values survive.
constexpr uint16_t DEYE_DEFAULT_TRANSPORT_TIMEOUT_MS = 10000;
constexpr uint16_t DEYE_CFG_SCHEMA = 2;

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
