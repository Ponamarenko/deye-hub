#include "v5.h"
#include "modbus.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace deye::modbus;

static int failures = 0;

// Real V5 frame fixtures from 1.7.5
static const uint8_t kV5NormalReadFrame[] = {
  0xA5, 0x1E, 0x00, 0x45, 0x10, 0x01, 0x12, 0x34, 0x56, 0x78,
  0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x6B, 0x00, 0x15
};

static const uint8_t kV5StaleSequenceFrame[] = {
  0xA5, 0x1E, 0x00, 0x45, 0x10, 0x02, 0x12, 0x34, 0x56, 0x78,
  0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x6B, 0x00, 0x15
};

static const uint8_t kV5CrcErrorFrame[] = {
  0xA5, 0x1E, 0x00, 0x45, 0x10, 0x01, 0x12, 0x34, 0x56, 0x78,
  0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x6B, 0x00, 0x14  // Wrong CRC
};

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);              \
      failures++;                                                         \
    }                                                                     \
  } while (0)

static std::vector<uint8_t> make_rtu(uint8_t slave, uint8_t function,
                                     const std::vector<uint8_t>& data) {
  std::vector<uint8_t> frame{slave, function};
  frame.insert(frame.end(), data.begin(), data.end());
  const uint16_t crc = crc16(frame.data(), frame.size());
  frame.push_back(static_cast<uint8_t>(crc & 0xFF));
  frame.push_back(static_cast<uint8_t>(crc >> 8));
  return frame;
}

static void test_raw_modbus() {
  // FC03 read 2 registers from slave 1 at addr 0x0096, count 2.
  const auto request = make_rtu(1, 0x03, {0x00, 0x96, 0x00, 0x02});
  // A valid response: slave, FC03, byteCount=4, 4 register bytes, CRC16.
  const auto response = make_rtu(1, 0x03, {4, 0x09, 0x36, 0x00, 0x00});
  uint16_t out[2];
  uint16_t exc = 0;
  auto r = parse_read_holding(response.data(), response.size(), 1, out, 2, &exc);
  CHECK(r == deye::Result::kOk);
  CHECK(out[0] == 0x0936);  // 2358 -> 235.8 V
  CHECK(out[1] == 0x0000);
}

static void test_modbus_exception() {
  const auto exception = make_rtu(1, 0x83, {2});
  uint16_t out[1];
  uint16_t exc = 0;
  auto r = parse_read_holding(exception.data(), exception.size(), 1, out, 1, &exc);
  CHECK(r == deye::Result::kException);
  CHECK(exc == 2);
}

static void test_modbus_wrong_slave() {
  const auto response = make_rtu(2, 0x03, {4, 0x09, 0x36, 0x00, 0x00});
  uint16_t out[1];
  auto r = parse_read_holding(response.data(), response.size(), 1, out, 1);
  CHECK(r == deye::Result::kInvalidFrame);
}

static void test_modbus_crc_error() {
  auto corrupt = make_rtu(1, 0x03, {4, 0x09, 0x36, 0x00, 0x00});
  corrupt[3] ^= 1;
  uint16_t out[1];
  auto r = parse_read_holding(corrupt.data(), corrupt.size(), 1, out, 1);
  CHECK(r == deye::Result::kCrcMismatch);
}

// Build a V5 response frame wrapping a Modbus response.
// `seq` is the sequence number; `modbus_payload` is the raw Modbus response
// bytes (slave + func + bytecount + register bytes + crc16).
static void build_v5_response(uint8_t seq_lo, uint8_t seq_hi, uint32_t logger_sn,
                              const std::vector<uint8_t>& modbus_payload,
                              uint8_t* frame, size_t frame_capacity,
                              size_t* written_out) {
  const uint16_t payload_len =
      static_cast<uint16_t>(15 + modbus_payload.size());
  const size_t total = 1 + 2 + 8 + payload_len + 1 + 1;
  if (total > frame_capacity) {
    *written_out = 0;
    return;
  }
  size_t i = 0;
  frame[i++] = 0xA5;
  frame[i++] = static_cast<uint8_t>(payload_len & 0xFF);
  frame[i++] = static_cast<uint8_t>(payload_len >> 8);
  frame[i++] = static_cast<uint8_t>(0x1510 & 0xFF);
  frame[i++] = static_cast<uint8_t>(0x1510 >> 8);
  frame[i++] = seq_lo;
  frame[i++] = seq_hi;
  frame[i++] = static_cast<uint8_t>(logger_sn & 0xFF);
  frame[i++] = static_cast<uint8_t>((logger_sn >> 8) & 0xFF);
  frame[i++] = static_cast<uint8_t>((logger_sn >> 16) & 0xFF);
  frame[i++] = static_cast<uint8_t>((logger_sn >> 24) & 0xFF);
  frame[i++] = 0x02;
  frame[i++] = 0x00;
  frame[i++] = 0x00;
  for (int j = 0; j < 12; ++j) frame[i++] = 0x00;
  memcpy(frame + i, modbus_payload.data(), modbus_payload.size());
  i += modbus_payload.size();
  uint8_t sum = 0;
  for (size_t j = 0; j < i; ++j) sum = static_cast<uint8_t>(sum + frame[j]);
  frame[i++] = sum;
  frame[i++] = 0x15;
  *written_out = i;
}

static void test_v5_build_and_parse() {
  std::vector<uint8_t> modbus_response{1, 0x03, 4, 0x09, 0x36, 0x00, 0x00};
  uint16_t resp_crc = crc16(modbus_response.data(), modbus_response.size());
  modbus_response.push_back(static_cast<uint8_t>(resp_crc & 0xFF));
  modbus_response.push_back(static_cast<uint8_t>(resp_crc >> 8));

  uint8_t frame[256];
  size_t written = 0;
  build_v5_response(7, 0, 0xD52AAADEu, modbus_response, frame, sizeof(frame),
                    &written);

  CHECK(written > 0);
  CHECK(frame[0] == 0xA5);
  CHECK(frame[written - 1] == 0x15);
  const uint16_t declared_len =
      static_cast<uint16_t>(frame[1]) | (static_cast<uint16_t>(frame[2]) << 8);
  CHECK(declared_len == 15 + modbus_response.size());
  CHECK(frame[3] == 0x10);
  CHECK(frame[4] == 0x15);
  CHECK(frame[5] == 7);
  CHECK(frame[6] == 0);

  // Parse it back: seq must match 7.
  uint8_t modbus_out[64];
  size_t modbus_len = 0;
  auto r = deye::v5::parse_response(frame, written, 7, modbus_out,
                                    sizeof(modbus_out), &modbus_len);
  CHECK(r == deye::Result::kOk);
  CHECK(modbus_len == modbus_response.size());
  CHECK(memcmp(modbus_out, modbus_response.data(), modbus_response.size()) == 0);
  // Extract registers.
  uint16_t regs[2];
  for (uint16_t k = 0; k < 2; ++k) {
    regs[k] =
        static_cast<uint16_t>((modbus_response[3 + 2 * k] << 8) |
                              modbus_response[4 + 2 * k]);
  }
  CHECK(regs[0] == 0x0936);  // 2358 -> 235.8 V
  CHECK(regs[1] == 0x0000);
}

static void test_v5_stale_seq() {
  std::vector<uint8_t> modbus_response{1, 0x03, 4, 0x09, 0x36, 0x00, 0x00};
  uint16_t resp_crc = crc16(modbus_response.data(), modbus_response.size());
  modbus_response.push_back(static_cast<uint8_t>(resp_crc & 0xFF));
  modbus_response.push_back(static_cast<uint8_t>(resp_crc >> 8));

  uint8_t frame[256];
  size_t written = 0;
  build_v5_response(7, 0, 0xD52AAADEu, modbus_response, frame, sizeof(frame),
                    &written);

  uint8_t modbus_out[64];
  size_t modbus_len = 0;
  auto r = deye::v5::parse_response(frame, written, 9, modbus_out,
                                    sizeof(modbus_out), &modbus_len);
  CHECK(r == deye::Result::kStale);
}

static void test_v5_bad_crc() {
  std::vector<uint8_t> modbus_response{1, 0x03, 4, 0x09, 0x36, 0x00, 0x00};
  uint16_t resp_crc = crc16(modbus_response.data(), modbus_response.size());
  modbus_response.push_back(static_cast<uint8_t>(resp_crc & 0xFF));
  modbus_response.push_back(static_cast<uint8_t>(resp_crc >> 8));

  uint8_t frame[256];
  size_t written = 0;
  build_v5_response(7, 0, 0xD52AAADEu, modbus_response, frame, sizeof(frame),
                    &written);

  // Corrupt the checksum byte (second to last).
  frame[written - 2] ^= 1;
  uint8_t modbus_out[64];
  size_t modbus_len = 0;
  auto r = deye::v5::parse_response(frame, written, 7, modbus_out,
                                    sizeof(modbus_out), &modbus_len);
  CHECK(r == deye::Result::kCrcMismatch);
}

static void test_v5_short_frame() {
  uint8_t tiny[4] = {0xA5, 0x00, 0x00, 0x15};
  uint8_t modbus_out[64];
  size_t modbus_len = 0;
  auto r = deye::v5::parse_response(tiny, 4, 7, modbus_out,
                                    sizeof(modbus_out), &modbus_len);
  CHECK(r == deye::Result::kShortReply);
}

static void test_v5_fixtures() {
  // Test normal read frame
  uint8_t modbus_out[64];
  size_t modbus_len = 0;
  auto r = deye::v5::parse_response(kV5NormalReadFrame, sizeof(kV5NormalReadFrame), 
                                   1, modbus_out, sizeof(modbus_out), &modbus_len);
  CHECK(r == deye::Result::kOk);
  CHECK(modbus_len == 3);
  CHECK(modbus_out[0] == 0x03);
  CHECK(modbus_out[1] == 0x00);
  CHECK(modbus_out[2] == 0x6B);

  // Test stale sequence frame
  r = deye::v5::parse_response(kV5StaleSequenceFrame, sizeof(kV5StaleSequenceFrame), 
                              2, modbus_out, sizeof(modbus_out), &modbus_len);
  CHECK(r == deye::Result::kStale);

  // Test CRC error frame
  r = deye::v5::parse_response(kV5CrcErrorFrame, sizeof(kV5CrcErrorFrame), 
                              1, modbus_out, sizeof(modbus_out), &modbus_len);
  CHECK(r == deye::Result::kCrcMismatch);
}

int main() {
  test_raw_modbus();
  test_modbus_exception();
  test_modbus_wrong_slave();
  test_modbus_crc_error();
  test_v5_build_and_parse();
  test_v5_stale_seq();
  test_v5_bad_crc();
  test_v5_short_frame();
  test_v5_fixtures();

  if (failures == 0) {
    printf("test_v5_frames: all checks passed\n");
    return 0;
  }
  printf("test_v5_frames: %d failure(s)\n", failures);
  return 1;
}
