#pragma once
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_idf_version.h>
#if ESP_IDF_VERSION_MAJOR >= 5
#include <esp_memory_utils.h>
#else
#include <soc/soc.h>
// Arduino-ESP32 2.0.x uses ESP-IDF 4.4, which has no public esp_memory_utils.h.
// Keep the esp_ptr_external_ram API shape using the SoC's official PSRAM range.
static inline bool esp_ptr_external_ram(const void* p) {
#if CONFIG_SPIRAM
  const uintptr_t address = reinterpret_cast<uintptr_t>(p);
  return address >= SOC_EXTRAM_DATA_LOW && address < SOC_EXTRAM_DATA_HIGH;
#else
  (void)p;
  return false;
#endif
}
#endif
#include "../../include/BuildFeatures.h"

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
