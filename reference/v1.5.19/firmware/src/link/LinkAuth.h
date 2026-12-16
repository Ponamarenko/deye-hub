#pragma once

// Glue between ArduinoJson commands and the pure link policy.
//
// Signed text is:
//   v1|<device_id>|<cmd_id>|<ts>|<command>|<sorted params>
// The server signs the same text with the device secret (HMAC-SHA256, hex).

#include <Arduino.h>
#include <ArduinoJson.h>

#include "CanonicalParams.h"
#include "CommandGate.h"

namespace devlink {

// Returns the length the full text needs. Writes at most cap-1 chars plus NUL.
// Returns 0 when the params are not flat or do not fit the canonical form.
size_t buildCanonical(const char* deviceId, const char* cmdId, uint32_t ts,
                      const char* command, JsonObjectConst params, char* out, size_t cap);

// Convenience wrapper: fills params from the document, builds the text and asks
// the gate. `nowUnix` comes from time(nullptr), 0 when NTP has not synced yet.
Verdict checkCommand(CommandGate& gate, const char* deviceId, const JsonDocument& doc,
                     const char* cmdId, const char* command, uint32_t nowUnix, uint32_t nowMs);

// Prints the exact text a server must sign (for troubleshooting in the log).
void logCanonical(const char* deviceId, const char* cmdId, uint32_t ts,
                  const char* command, JsonObjectConst params);

}  // namespace devlink
