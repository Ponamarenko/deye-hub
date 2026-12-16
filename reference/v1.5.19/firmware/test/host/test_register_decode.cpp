// Host tests for pure register decoding (firmware/src/diag/RegisterDecode.h).
// Covers: uint16 scaling, int16 sign, uint32 word order (both), uint64,
// temperature formula, BIT mask, ASCII serial trim. Scan-loop "skip on
// error, keep going" is firmware behaviour in RegisterScanner::loop()
// (failCount++ + noteLog, stops only after 5 consecutive timeouts) and is
// not exercised here (needs a transport).
#include <cmath>
#include <cstdio>
#include <cstring>

#include "diag/RegisterDecode.h"

static int failures = 0;
static void checkFloat(const char* name, float got, float want) {
  if (std::fabs(got - want) > 0.001f) {
    std::printf("FAIL %s: got %.4f want %.4f\n", name, got, want);
    failures++;
  } else {
    std::printf("ok %s = %.4f\n", name, got);
  }
}
static void checkStr(const char* name, const char* got, const char* want) {
  if (std::strcmp(got, want) != 0) {
    std::printf("FAIL %s: got '%s' want '%s'\n", name, got, want);
    failures++;
  } else {
    std::printf("ok %s = '%s'\n", name, got);
  }
}

int main() {
  using namespace RegisterDecode;

  // UINT16 scaled (e.g. grid voltage raw*0.1)
  checkFloat("u16 scale", scaleU16(2305, 0.1f), 230.5f);
  checkFloat("u16 scale 0.01", scaleU16(4800, 0.01f), 48.0f);
  checkFloat("u16 raw", scaleU16(87, 1.0f), 87.0f);

  // INT16 sign (negative battery/grid power)
  checkFloat("i16 negative", scaleI16(0xFF9C, 1.0f), -100.0f);
  checkFloat("i16 negative scaled", scaleI16(0xFF9C, 0.1f), -10.0f);
  checkFloat("i16 positive", scaleI16(1500, 1.0f), 1500.0f);

  // UINT32 low-word-first (energy counters verified vs telemetry)
  {
    const uint16_t raw[2] = {0x4240, 0x0001};  // lo=16960, hi=1 -> 82496
    checkFloat("u32 lo-first", u32LoFirst(raw, 0.1f), 8249.6f);
  }
  // UINT32 high-word-first (generic registers)
  {
    const uint16_t raw[2] = {0x0001, 0x4240};  // hi=1, lo=16960 -> 82496
    checkFloat("u32 hi-first", u32HiFirst(raw, 0.1f), 8249.6f);
    const uint16_t raw2[2] = {0x4240, 0x0001};
    checkFloat("u32 hi-first swapped differs", u32HiFirst(raw2, 1.0f), 1111490561.0f);
  }

  // UINT64 big-endian words
  {
    const uint16_t raw[4] = {0x0000, 0x0000, 0x0002, 0x0003};  // value 0x20003 = 131075
    checkFloat("u64 be", u64Be(raw, 1.0f), 131075.0f);
  }

  // Temperature proper formula (raw-1000)*0.1
  checkFloat("temp 25C", tempC(1250), 25.0f);
  checkFloat("temp 0C", tempC(1000), 0.0f);
  checkFloat("temp negative", tempC(950), -5.0f);

  // BIT
  checkFloat("bit0 set", bit0(0x8003), 1.0f);
  checkFloat("bit0 clear", bit0(0x8002), 0.0f);

  // ASCII serial: regs 3..7, high byte first, trailing NUL padding trimmed
  {
    char buf[32];
    const uint16_t serial[5] = {0x3235, 0x3037, 0x3234, 0x3537, 0x3035};  // "2507245705"
    asciiU16(serial, 5, buf, sizeof(buf));
    checkStr("serial 10 chars", buf, "2507245705");

    const uint16_t shortSerial[5] = {0x4142, 0x3100, 0x0000, 0x0000, 0x0000};  // "AB","1",pad
    asciiU16(shortSerial, 5, buf, sizeof(buf));
    checkStr("serial short trimmed", buf, "AB1");

    const uint16_t spaced[5] = {0x4142, 0x2020, 0x0000, 0x0000, 0x0000};  // "AB  " + pad
    asciiU16(spaced, 5, buf, sizeof(buf));
    checkStr("serial spaces trimmed", buf, "AB");

    asciiU16(serial, 0, buf, sizeof(buf));
    checkStr("serial empty count", buf, "");
  }

  if (failures) {
    std::printf("test_register_decode: %d FAILURES\n", failures);
    return 1;
  }
  std::printf("test_register_decode: all checks passed\n");
  return 0;
}
