#pragma once
#include <stddef.h>
#include <stdint.h>
namespace solarman {
inline uint16_t modbusCrc16(const uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < length; ++i) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; ++bit)
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : (crc >> 1);
  }
  return crc;
}
inline bool validModbusReadResponse(const uint8_t* frame, size_t length,
                                    uint8_t slaveId, size_t maxByteCount) {
  if (!frame || length < 5 || frame[0] != slaveId) return false;
  size_t expectedLength = 0;
  if (frame[1] == 0x03) {
    const uint8_t byteCount = frame[2];
    if (byteCount == 0 || (byteCount & 1) || byteCount > maxByteCount) return false;
    expectedLength = 3u + byteCount + 2u;
  } else if (frame[1] == 0x83) {
    expectedLength = 5;
  } else return false;
  if (length != expectedLength) return false;
  const uint16_t expected = modbusCrc16(frame, length - 2);
  const uint16_t received = static_cast<uint16_t>(frame[length - 2]) |
                            (static_cast<uint16_t>(frame[length - 1]) << 8);
  return expected == received;
}
inline bool v5PayloadLengthMatches(uint16_t declaredLength, size_t actualLength) {
  if (actualLength < 14) return false;
  const size_t declared = declaredLength;
  return actualLength == declared || actualLength + 1 == declared ||
         actualLength == declared + 1;
}
inline bool validV5Trailer(const uint8_t header[10], const uint8_t* rest,
                           size_t payloadLength) {
  if (!header || !rest || payloadLength < 14) return false;
  uint8_t sum = 0;
  for (size_t i = 0; i < 10; ++i) sum = static_cast<uint8_t>(sum + header[i]);
  for (size_t i = 0; i < payloadLength; ++i)
    sum = static_cast<uint8_t>(sum + rest[i]);
  return sum == rest[payloadLength] && rest[payloadLength + 1] == 0x15;
}
}  // namespace solarman
