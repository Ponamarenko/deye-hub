#include "TelemetryCache.h"

namespace {
  const size_t CACHE_SIZE = 1800;
  char cacheBuf[CACHE_SIZE];
  size_t cacheLen = 0;
  uint32_t cacheStamp = 0;
  bool cacheValid = false;

  portMUX_TYPE cacheMux = portMUX_INITIALIZER_UNLOCKED;
}

void TelemetryCache::set(const String& json) {
  size_t len = json.length();
  if (len >= CACHE_SIZE) {
    // Never store a truncated snapshot: invalid JSON is worse than stale data.
    Serial.printf("TelemetryCache: payload too large (%u bytes), dropped\n", (unsigned)len);
    return;
  }

  portENTER_CRITICAL(&cacheMux);
  memcpy(cacheBuf, json.c_str(), len);
  cacheBuf[len] = '\0';
  cacheLen = len;
  cacheStamp = millis();
  cacheValid = true;
  portEXIT_CRITICAL(&cacheMux);
}

String TelemetryCache::get() {
  String out;
  portENTER_CRITICAL(&cacheMux);
  if (cacheValid) {
    out.reserve(cacheLen);
    out.concat(cacheBuf, cacheLen);
  }
  portEXIT_CRITICAL(&cacheMux);
  return out;
}

uint32_t TelemetryCache::ageMs() {
  uint32_t age = UINT32_MAX;
  portENTER_CRITICAL(&cacheMux);
  if (cacheValid) age = millis() - cacheStamp;
  portEXIT_CRITICAL(&cacheMux);
  return age;
}

void TelemetryCache::clear() {
  portENTER_CRITICAL(&cacheMux);
  cacheValid = false;
  cacheLen = 0;
  portEXIT_CRITICAL(&cacheMux);
}
