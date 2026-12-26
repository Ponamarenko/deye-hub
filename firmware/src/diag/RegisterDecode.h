#pragma once

// Pure register decoding helpers (no Arduino/FreeRTOS deps) so the logic can
// be unit-tested on the host (firmware/test/host/test_register_decode.cpp).
// Formulas mirror the tables in RegisterScanner.cpp / register-profiles.json:
// uint16/int16 scaled, uint32 energy counters low-word-first, other uint32
// high-word-first, temperatures (raw-1000)*0.1, ASCII serial high byte first.

#include <stddef.h>
#include <stdint.h>

namespace RegisterDecode {

inline float scaleU16(uint16_t raw, float scale) { return raw * scale; }

inline float scaleI16(uint16_t raw, float scale) { return (int16_t)raw * scale; }

// raw[0] is the low word (verified energy counters, e.g. pv_total_kwh).
inline float u32LoFirst(const uint16_t* raw, float scale) {
  const uint32_t val = (static_cast<uint32_t>(raw[1]) << 16) | raw[0];
  return val * scale;
}

// raw[0] is the high word.
inline float u32HiFirst(const uint16_t* raw, float scale) {
  const uint32_t val = (static_cast<uint32_t>(raw[0]) << 16) | raw[1];
  return val * scale;
}

inline float u64Be(const uint16_t* raw, float scale) {
  const uint64_t val = (static_cast<uint64_t>(raw[0]) << 48) |
                       (static_cast<uint64_t>(raw[1]) << 32) |
                       (static_cast<uint64_t>(raw[2]) << 16) |
                       raw[3];
  return static_cast<float>(val) * scale;
}

// Deye temperature encoding: (raw - 1000) * 0.1 degC.
inline float tempC(uint16_t raw) { return (raw - 1000.0f) * 0.1f; }

inline float bit0(uint16_t raw) { return raw & 0x01; }

// ASCII serial from holding registers: high byte first per register, e.g.
// 5 registers at 0x0003..0x0007 -> 10 chars. Trailing NUL/space padding is
// trimmed; interior non-printable bytes become '.'.
inline void asciiU16(const uint16_t* raw, uint8_t count, char* out, size_t outSize) {
  if (!out || outSize == 0) return;
  out[0] = '\0';
  if (!raw) return;
  uint8_t bytes[64];
  size_t m = 0;
  for (uint8_t j = 0; j < count && m + 2 <= sizeof(bytes); j++) {
    bytes[m++] = (uint8_t)(raw[j] >> 8);
    bytes[m++] = (uint8_t)(raw[j] & 0xFF);
  }
  while (m > 0 && (bytes[m - 1] == 0 || bytes[m - 1] == ' ')) m--;
  size_t n = 0;
  for (size_t i = 0; i < m && n + 1 < outSize; i++) {
    const uint8_t b = bytes[i];
    out[n++] = (b >= 0x20 && b < 0x7F) ? (char)b : '.';
  }
  out[n] = '\0';
}

}  // namespace RegisterDecode
