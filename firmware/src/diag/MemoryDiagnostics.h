#pragma once
#include <Arduino.h>
#include <esp_heap_caps.h>
// Arduino-ESP32 exposes esp_ptr_external_ram() through soc_memory_types.h.#include "../../include/BuildFeatures.h"

inline void deyeLogMemoryStage(const char* stage) {
  Serial.printf("MEM stage=%s heap_free=%u heap_min=%u heap_largest_block=%u psram_free=%u psram_size=%u\n",
    stage, (unsigned)ESP.getFreeHeap(),
    (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT),
    (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
    (unsigned)ESP.getFreePsram(), (unsigned)ESP.getPsramSize());
}

inline void deyeRunMemoryProbe() {
#if DEYE_MEM_PROBE
  constexpr size_t kProbeBytes = 32 * 1024;
  void* internal = malloc(kProbeBytes);
  void* external = heap_caps_malloc(kProbeBytes, MALLOC_CAP_SPIRAM);
  Serial.printf("MEM probe psram_found=%u psram_free=%u internal_ptr=%p internal_external=%u external_ptr=%p external_is_external=%u\n",
    psramFound() ? 1U : 0U, (unsigned)ESP.getFreePsram(),
    internal, internal && esp_ptr_external_ram(internal) ? 1U : 0U,
    external, external && esp_ptr_external_ram(external) ? 1U : 0U);
  free(internal);
  heap_caps_free(external);
#endif
}
