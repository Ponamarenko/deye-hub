#pragma once

#include "types.h"
#include "stream.h"

namespace deye {

// Statistics collected by each link implementation.
struct LinkStats {
  uint32_t requests = 0;
  uint32_t replies_ok = 0;
  uint32_t timeouts = 0;
  uint32_t reconnects = 0;
  uint32_t stale_replies = 0;
  uint32_t bad_crc = 0;
  uint32_t short_replies = 0;
  uint32_t rtt_sum_ms = 0;
  uint32_t rtt_max_ms = 0;
  uint32_t rtt_count = 0;
};

// A link wraps a stream with a request/response protocol (Solarman V5 or
// Modbus RTU). It owns connection state and sequence numbers.
class ILink {
public:
  virtual ~ILink() = default;

  // Connect (open stream + protocol handshake if needed).
  virtual Result connect(ClockMs now, ClockMs deadline) = 0;

  // Close the underlying stream.
  virtual void close() = 0;

  // Is the link online?
  virtual bool is_online() const = 0;

  // Read `count` holding registers starting at `addr`. Results are stored
  // big-endian per Modbus convention into `out` (count entries).
  virtual Result read_holding_registers(uint16_t addr, uint16_t count,
                                        uint16_t* out, ClockMs now,
                                        ClockMs deadline) = 0;
                                        
  // Legacy request method for compatibility
  virtual size_t request(uint16_t start_addr, uint16_t count, ClockMs deadline,
                        uint8_t* buffer, size_t buffer_size) = 0;

  // Link name for diagnostics.
  virtual const char* name() const = 0;

  // Cumulative statistics.
  virtual LinkStats stats() const = 0;

  // Last error text (valid after a failed call).
  virtual const char* last_error() const = 0;
};

}  // namespace deye
