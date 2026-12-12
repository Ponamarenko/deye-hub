#pragma once
#include <stdint.h>
#include <stdio.h>

namespace memory_json_stream {
template <typename Sink>
void live(uint32_t ageMs, const char* telemetry, const char* fields, Sink sink) {
  char number[16];
  const bool never = ageMs == UINT32_MAX;
  snprintf(number, sizeof(number), "%ld", never ? -1L : (long)ageMs);
  sink("{\"age_ms\":"); sink(number);
  sink(",\"stale\":"); sink((never || ageMs > 30000U) ? "true" : "false");
  sink(",\"telemetry\":"); sink((telemetry && *telemetry) ? telemetry : "null");
  sink(",\"fields\":"); sink((fields && *fields) ? fields : "{}");
  sink("}");
}

template <typename Sink>
void settings(uint32_t ageMs, bool available, bool readOnly, bool localLock,
              const char* cached, Sink sink) {
  char age[16];
  snprintf(age, sizeof(age), "%ld", available ? (long)(ageMs / 1000U) : -1L);
  sink("{\"available\":"); sink(available ? "true" : "false");
  sink(",\"age_sec\":"); sink(age);
  sink(",\"read_only\":"); sink(readOnly ? "true" : "false");
  sink(",\"local_lock\":"); sink(localLock ? "true" : "false");
  sink(",\"writes_enabled\":"); sink((!readOnly && !localLock) ? "true" : "false");
  sink(",\"settings\":"); sink(available && cached && *cached ? cached : "null");
  sink("}");
}
}
