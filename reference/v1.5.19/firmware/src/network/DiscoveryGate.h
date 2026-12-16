#pragma once

#include <Arduino.h>

// Pauses telemetry polling while the web UI searches for loggers.
//
// Some loggers accept only a few TCP clients, and the gateway keeps one open for
// polling. The TCP probe of the search gets refused while that slot is busy, so
// the poller stops and releases its connection first.
namespace DiscoveryGate {

// Ask the poller to stop and release its connection. maxMs is a safety limit:
// polling starts again even when end() is never called.
void begin(uint32_t maxMs = 45000);

// Start polling again at once.
void end();

// True while the search holds the pause.
bool active();

}  // namespace DiscoveryGate
