#include "v5.h"

#include <string.h>

namespace deye::v5 {

namespace {

uint16_t read_u16_le(const uint8_t* p) {
  return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

}  // namespace

// Frame layout:
//   [0]     start 0xA5
//   [1..2]  len LE = 15 + modbus_len   (fixed_header 15 + modbus)
//   [3..4]  ctrl 0x10 0x45
//   [5..6]  seq LE
//   [7..10] logger SN LE
//   [11..25] fixed_header (15 bytes)
//   [26..26+modbus_len-1] modbus payload
//   [26+modbus_len] crc = sum of bytes [0 .. 25+modbus_len-1]
//   [27+modbus_len] end 0x15
size_t build_request(uint8_t seq_lo, uint8_t seq_hi, uint32_t logger_sn,
                     const uint8_t* modbus, size_t modbus_len,
                     uint8_t* out, size_t out_capacity) {
  const uint16_t payload_len = static_cast<uint16_t>(15 + modbus_len);
  const size_t total = 1 + 2 + 8 + payload_len + 1 + 1;  // start+len+ctrl+seq+sn+payload+crc+end
  if (total > out_capacity) return 0;

  size_t i = 0;
  out[i++] = kFrameStart;
  out[i++] = static_cast<uint8_t>(payload_len & 0xFF);
  out[i++] = static_cast<uint8_t>(payload_len >> 8);
  out[i++] = static_cast<uint8_t>(kCtrlRequest & 0xFF);
  out[i++] = static_cast<uint8_t>(kCtrlRequest >> 8);
  out[i++] = seq_lo;
  out[i++] = seq_hi;
  out[i++] = static_cast<uint8_t>(logger_sn & 0xFF);
  out[i++] = static_cast<uint8_t>((logger_sn >> 8) & 0xFF);
  out[i++] = static_cast<uint8_t>((logger_sn >> 16) & 0xFF);
  out[i++] = static_cast<uint8_t>((logger_sn >> 24) & 0xFF);
  // fixed_header (15 bytes): frame type + sensor type + 12 time bytes
  out[i++] = 0x02;
  out[i++] = 0x00;
  out[i++] = 0x00;
  for (int j = 0; j < 12; ++j) out[i++] = 0x00;
  memcpy(out + i, modbus, modbus_len);
  i += modbus_len;

  uint8_t sum = 0;
  for (size_t j = 0; j < i; ++j) sum = static_cast<uint8_t>(sum + out[j]);
  out[i++] = sum;
  out[i++] = kFrameEnd;
  return i;
}

uint8_t checksum(const uint8_t* data, size_t len) {
  uint8_t sum = 0;
  for (size_t i = 0; i < len; ++i) sum = static_cast<uint8_t>(sum + data[i]);
  return sum;
}

bool validate_trailer(const uint8_t* buf, size_t len) {
  if (len < 28) return false;  // minimal frame with zero-length modbus
  if (buf[0] != kFrameStart) return false;
  if (buf[len - 1] != kFrameEnd) return false;
  const uint8_t sum = checksum(buf, len - 2);
  return sum == buf[len - 2];
}

Result parse_response(const uint8_t* buf, size_t len, uint8_t expected_seq_lo,
                      uint8_t* modbus_out, size_t modbus_capacity,
                      size_t* modbus_len_out) {
  if (!validate_trailer(buf, len)) {
    if (len < 28) return Result::kShortReply;
    if (buf[0] != kFrameStart || buf[len - 1] != kFrameEnd)
      return Result::kInvalidFrame;
    return Result::kCrcMismatch;
  }

  const uint16_t ctrl = read_u16_le(buf + 3);
  if (ctrl != kCtrlResponse) return Result::kInvalidFrame;

  const uint8_t seq_lo = buf[5];
  if (seq_lo != expected_seq_lo) return Result::kStale;

  const uint16_t payload_len = read_u16_le(buf + 1);
  const size_t modbus_len =
      payload_len > 15 ? static_cast<size_t>(payload_len) - 15 : 0;
  if (modbus_len > modbus_capacity) return Result::kNoMemory;
  if (modbus_out) memcpy(modbus_out, buf + 26, modbus_len);
  if (modbus_len_out) *modbus_len_out = modbus_len;
  return Result::kOk;
}

}  // namespace deye::v5
