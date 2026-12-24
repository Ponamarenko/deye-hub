#pragma once

#include <Arduino.h>

// Pauses telemetry polling while the register scanner runs, so both never hold
// transportMutex at the same time (fixes Mutex timeout during scans).
namespace ScanGate {

// Ask the poller to stop and release its connection. maxMs is a safety limit:
// polling starts again even when end() is never called (default 10 min).
void begin(uint32_t maxMs = 600000);

// Start polling again at once.
void end();

// True while the scan holds the pause.
bool active();

// Millis when the gate was opened (0 if never).
uint32_t startTimeMs();

}  // namespace ScanGate
