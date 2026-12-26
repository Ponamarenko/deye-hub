#pragma once

#include "ilink.h"
#include "stream.h"

namespace deye::v5 {

// Solarman V5 frame constants (as in firmware 1.7.x SolarmanV5Transport).
inline constexpr uint8_t kFrameStart = 0xA5;
inline constexpr uint8_t kFrameEnd = 0x15;
inline constexpr uint16_t kCtrlRequest = 0x4510;
inline constexpr uint16_t kCtrlResponse = 0x1510;

// Build a Solarman V5 request frame wrapping a Modbus RTU request.
// `modbus` is the raw Modbus FC03 request (slave + function + addr + count + CRC).
// Returns number of bytes written to `out` (<= out_capacity).
size_t build_request(uint8_t seq_lo, uint8_t seq_hi, uint32_t logger_sn,
                     const uint8_t* modbus, size_t modbus_len,
                     uint8_t* out, size_t out_capacity);

// Parse a Solarman V5 response frame from `buf` (len bytes).
// On success fills `modbus_out` with the inner Modbus RTU response (up to
// `modbus_capacity`) and returns the number of bytes written.
// Returns kStale if the frame's seq does not match `expected_seq_lo`.
// Returns kCrcMismatch / kInvalidFrame / kShortReply on other failures.
Result parse_response(const uint8_t* buf, size_t len, uint8_t expected_seq_lo,
                      uint8_t* modbus_out, size_t modbus_capacity,
                      size_t* modbus_len_out);

// Compute the V5 checksum byte: sum of all header+payload bytes, low 8 bits.
uint8_t checksum(const uint8_t* data, size_t len);

// Validate V5 trailer: last byte == kFrameEnd and checksum matches.
bool validate_trailer(const uint8_t* header, const uint8_t* rest, size_t rest_len);

}  // namespace deye::v5
