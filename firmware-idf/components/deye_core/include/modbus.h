#pragma once

#include "types.h"

#include <stdint.h>

namespace deye::modbus {

// Modbus function codes.
inline constexpr uint8_t kFCReadHolding = 0x03;
inline constexpr uint8_t kFCException = 0x80;

// CRC16 (Modbus, polynomial 0xA001 reflected).
uint16_t crc16(const uint8_t* data, size_t len);

// Build a Modbus FC03 request: slave, func, addr_hi, addr_lo, count_hi, count_lo, crc16.
// Returns bytes written to out (<= out_capacity).
size_t build_read_holding(uint8_t slave, uint16_t addr, uint16_t count,
                          uint8_t* out, size_t out_capacity);

// Parse a Modbus FC03 response (or exception). On success writes `count`
// big-endian register values into `out` (<= out_capacity).
// Returns kOk, kException, kShortReply, kCrcMismatch, kInvalidFrame.
Result parse_read_holding(const uint8_t* frame, size_t len, uint8_t slave,
                          uint16_t* out, size_t out_capacity,
                          uint16_t* exception_code = nullptr);

}  // namespace deye::modbus
