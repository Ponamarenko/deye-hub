#include "../../src/transport/SolarmanFrameChecks.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
static std::vector<uint8_t> makeRtu(uint8_t slave, uint8_t function,
                                    const std::vector<uint8_t>& data) {
  std::vector<uint8_t> frame{slave, function};
  frame.insert(frame.end(), data.begin(), data.end());
  const uint16_t crc = solarman::modbusCrc16(frame.data(), frame.size());
  frame.push_back(static_cast<uint8_t>(crc & 0xFF));
  frame.push_back(static_cast<uint8_t>(crc >> 8));
  return frame;
}
static void rawModbusChecks() {
  const auto response = makeRtu(1, 0x03, {4, 0x12, 0x34, 0x56, 0x78});
  assert(solarman::validModbusReadResponse(response.data(), response.size(), 1, 32));
  assert(!solarman::validModbusReadResponse(response.data(), response.size(), 2, 32));
  assert(!solarman::validModbusReadResponse(response.data(), response.size(), 1, 2));
  auto corrupt = response; corrupt[3] ^= 1;
  assert(!solarman::validModbusReadResponse(corrupt.data(), corrupt.size(), 1, 32));
  const auto exception = makeRtu(1, 0x83, {2});
  assert(solarman::validModbusReadResponse(exception.data(), exception.size(), 1, 32));
  std::cout << "raw Modbus RTU: FC03, exception, slave, byte count and CRC PASS\n";
}
static void v5Checks() {
  uint8_t header[10] = {19, 0, 0x10, 0x15, 7, 0, 0xDE, 0xAA, 0x2A, 0xD5};
  uint8_t rest[21] = {};
  for (size_t i = 0; i < 19; ++i) rest[i] = static_cast<uint8_t>(i + 1);
  uint8_t sum = 0;
  for (uint8_t byte : header) sum = static_cast<uint8_t>(sum + byte);
  for (size_t i = 0; i < 19; ++i) sum = static_cast<uint8_t>(sum + rest[i]);
  rest[19] = sum; rest[20] = 0x15;
  assert(solarman::v5PayloadLengthMatches(19, 19));
  assert(solarman::v5PayloadLengthMatches(18, 19));
  assert(solarman::v5PayloadLengthMatches(20, 19));
  assert(!solarman::v5PayloadLengthMatches(17, 19));
  assert(solarman::validV5Trailer(header, rest, 19));
  rest[19] ^= 1;
  assert(!solarman::validV5Trailer(header, rest, 19));
  std::cout << "Solarman V5: declared length +/-1 and trailer checksum/end PASS\n";
}
int main() {
  rawModbusChecks(); v5Checks();
  std::cout << "ALL SOLARMAN FRAME TESTS PASSED\n";
  return 0;
}
