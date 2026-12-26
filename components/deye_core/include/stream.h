#pragma once

#include "types.h"

namespace deye {

// Abstraction of a byte stream. Implementations: socket (platform), UART
// (platform), simulated logger / RS485 (tests). Core never calls OS timers
// directly; deadlines are passed in milliseconds.
class IStream {
public:
  virtual ~IStream() = default;

  // Open the stream (connect TCP / begin UART). Returns kOk on success.
  virtual Result connect(ClockMs deadline) = 0;

  // Close the stream.
  virtual void close() = 0;

  // Is the stream currently open?
  virtual bool is_connected() const = 0;

  // Write exactly `size` bytes (may write fewer if deadline passes; returns
  // number of bytes actually written via `written` when non-null).
  virtual Result write(const uint8_t* data, size_t size, ClockMs deadline,
                       size_t* written = nullptr) = 0;

  // Read up to `size` bytes into `buf`. Returns kOk when at least one byte
  // was read, kTimeout when nothing arrived before deadline. `read` receives
  // the number of bytes actually read.
  virtual Result read(uint8_t* buf, size_t size, ClockMs deadline,
                      size_t* read = nullptr) = 0;

  // Number of bytes available to read without blocking (0 if none).
  virtual size_t available(ClockMs deadline) = 0;

  // Human-readable name for diagnostics.
  virtual const char* name() const = 0;
};

}  // namespace deye
