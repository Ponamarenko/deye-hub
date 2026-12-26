#include "modbus.h"

#include <string.h>

namespace deye::modbus {

uint16_t crc16(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFFu;
  for (size_t i = 0; i < len; ++i) {
    crc ^= static_cast<uint16_t>(data[i]);
    for (uint8_t bit = 0; bit < 8; ++bit) {
      crc = (crc & 1u) ? static_cast<uint16_t>((crc >> 1) ^ 0xA001u)
                       : static_cast<uint16_t>(crc >> 1);
    }
  }
  return crc;
}

size_t build_read_holding(uint8_t slave, uint16_t addr, uint16_t count,
                          uint8_t* out, size_t out_capacity) {
  const size_t total = 8;
  if (out_capacity < total) return 0;
  out[0] = slave;
  out[1] = kFCReadHolding;
  out[2] = static_cast<uint8_t>(addr >> 8);
  out[3] = static_cast<uint8_t>(addr & 0xFF);
  out[4] = static_cast<uint8_t>(count >> 8);
  out[5] = static_cast<uint8_t>(count & 0xFF);
  const uint16_t crc = crc16(out, 6);
  out[6] = static_cast<uint8_t>(crc & 0xFF);
  out[7] = static_cast<uint8_t>(crc >> 8);
  return total;
}

Result parse_read_holding(const uint8_t* frame, size_t len, uint8_t slave,
                          uint16_t* out, size_t out_capacity,
                          uint16_t* exception_code) {
  if (len < 5) return Result::kShortReply;
  if (frame[0] != slave) return Result::kInvalidFrame;

  const uint8_t func = frame[1];
  if (func & kFCException) {
    if (exception_code) *exception_code = frame[2];
    return Result::kException;
  }
  if (func != kFCReadHolding) return Result::kInvalidFrame;

  const uint8_t byte_count = frame[2];
  if (byte_count == 0 || (byte_count & 1u) != 0) return Result::kInvalidFrame;
  const size_t expected_len = 3 + byte_count + 2;
  if (len < expected_len) return Result::kShortReply;

  const uint16_t expected_crc = crc16(frame, len - 2);
  const uint16_t received_crc =
      static_cast<uint16_t>(frame[len - 2]) |
      (static_cast<uint16_t>(frame[len - 1]) << 8);
  if (expected_crc != received_crc) return Result::kCrcMismatch;

  const uint16_t count = byte_count / 2;
  if (count > out_capacity) return Result::kNoMemory;
  for (uint16_t i = 0; i < count; ++i) {
    out[i] = static_cast<uint16_t>((frame[3 + 2 * i] << 8) | frame[4 + 2 * i]);
  }
  return Result::kOk;
}

}  // namespace deye::modbus
