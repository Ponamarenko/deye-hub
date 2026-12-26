#pragma once

#include <stdint.h>
#include <stddef.h>

namespace deye {

// Result codes used across the core. All functions return one of these;
// no exceptions are used.
enum class Result : int8_t {
  kOk = 0,
  kError = -1,
  kTimeout = -2,
  kNotConnected = -3,
  kInvalidFrame = -4,
  kCrcMismatch = -5,
  kStale = -6,            // reply carries an unexpected sequence
  kShortReply = -7,       // reply shorter than expected
  kNotFound = -8,
  kNoMemory = -9,
  kBusy = -10,
  kException = -11,       // protocol exception frame (e.g. Modbus exception code)
};

// Monotonic time in milliseconds. Core receives time from the outside (host
// tests or platform layer) so it stays timer-free and deterministic.
using ClockMs = uint32_t;

inline constexpr ClockMs kNoDeadline = 0;

}  // namespace deye
