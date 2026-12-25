#include "ScanGate.h"

namespace ScanGate {

namespace {

volatile int32_t startMs = -1;
volatile uint32_t limitMs = 0;

}  // namespace

void begin(uint32_t maxMs) {
  limitMs = maxMs;
  startMs = (int32_t)(millis() | 1);  // never 0, so -1 stays the only sentinel
}

void end() { startMs = -1; }

bool active() {
  const int32_t started = startMs;
  if (started < 0) return false;
  if ((uint32_t)millis() - (uint32_t)started < limitMs) return true;
  startMs = -1;  // safety limit reached
  return false;
}

uint32_t startTimeMs() {
  const int32_t started = startMs;
  return started < 0 ? 0 : (uint32_t)started;
}

}  // namespace ScanGate
