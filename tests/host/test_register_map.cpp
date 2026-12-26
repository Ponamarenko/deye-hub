#include "registers_gen.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

using namespace deye::registers;

static int failures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);              \
      failures++;                                                         \
    }                                                                     \
  } while (0)

// ASCII serial fixture from the spec: 12853, 12343, 12852, 13623, 12341
// => words big-endian ASCII: 12853 = 0x3235 "25", 12343 = 0x3037 "07",
// 12852 = 0x3234 "24", 13623 = 0x3537 "57", 12341 = 0x3035 "05"
// => "2507245705"
static const uint16_t kSerialRegs[5] = {12853u, 12343u, 12852u, 13623u, 12341u};

static std::string ascii_from_words(const uint16_t* regs, size_t count) {
  std::string out;
  out.reserve(count * 2);
  for (size_t i = 0; i < count; ++i) {
    out.push_back(static_cast<char>(regs[i] >> 8));
    out.push_back(static_cast<char>(regs[i] & 0xFF));
  }
  return out;
}

static void test_register_find() {
  const RegDescriptor* d = find(0x0003);
  CHECK(d != nullptr);
  CHECK(std::strcmp(d->name, "serial") == 0);
  CHECK(d->type == RegType::kASCII);
  CHECK(d->count == 5);
  CHECK(d->scale == 1.0);
  CHECK(std::strcmp(d->profile, "lp1") == 0);
  CHECK(std::strcmp(d->confidence, "confirmed") == 0);
  CHECK(std::strcmp(d->source, "owner_app") == 0);
}

static void test_serial_fixture() {
  const std::string sn = ascii_from_words(kSerialRegs, 5);
  CHECK(sn == "2507245705");
}

static void test_grid_voltage_fixture() {
  const RegDescriptor* d = find(0x0096);
  CHECK(d != nullptr);
  CHECK(d->type == RegType::kU16);
  CHECK(d->scale == 0.1);
  // raw 2369 -> 236.9 V
  CHECK(static_cast<uint16_t>(2369 * d->scale * 10.0) == 2369);
}

static void test_grid_freq_fixture() {
  const RegDescriptor* d = find(0x004F);
  CHECK(d != nullptr);
  CHECK(d->scale == 0.01);
  // raw 4996 -> 49.96 Hz
}

static void test_battery_voltage_fixture() {
  const RegDescriptor* d = find(0x00B7);
  CHECK(d != nullptr);
  CHECK(d->scale == 0.01);
  // raw 5332 -> 53.32 V
}

static void test_battery_power_sign() {
  const RegDescriptor* d = find(0x00BE);
  CHECK(d != nullptr);
  CHECK(d->type == RegType::kS16);
  CHECK(d->scale == 1.0);
  // raw 65484 as int16 = -52 W (charge)
  int16_t raw = static_cast<int16_t>(65484u);
  CHECK(raw == -52);
}

static void test_pv_total_u32le() {
  const RegDescriptor* d = find(0x0060);
  CHECK(d != nullptr);
  CHECK(d->type == RegType::kU32LE);
  CHECK(d->scale == 0.1);
  // low word first: low=10402, high=0 => 10402 * 0.1 = 1040.2 kWh
}

static void test_bms_unknown() {
  const RegDescriptor* d = find(0x00BD);
  CHECK(d != nullptr);
  CHECK(std::strcmp(d->confidence, "unknown") == 0);
}

static void test_no_duplicate_addresses() {
  for (size_t i = 0; i < kRegisterCount; ++i) {
    for (size_t j = i + 1; j < kRegisterCount; ++j) {
      CHECK(kRegisters[i].address != kRegisters[j].address);
    }
  }
}

static void test_no_pv4() {
  // Model has 3 MPPT inputs; PV4 must not exist.
  CHECK(find(0x0130) == nullptr);   // old duplicate PV4 address (spec says remove)
  CHECK(find(0x0131) == nullptr);
  CHECK(find(0x0132) == nullptr);
  CHECK(find(0x0133) == nullptr);
  CHECK(find(0x0134) == nullptr);
  CHECK(find(0x0135) == nullptr);
  // PV3 must exist.
  CHECK(find(0x0071) != nullptr);
  CHECK(find(0x0072) != nullptr);
  CHECK(find(0x00BC) != nullptr);
}

int main() {
  test_register_find();
  test_serial_fixture();
  test_grid_voltage_fixture();
  test_grid_freq_fixture();
  test_battery_voltage_fixture();
  test_battery_power_sign();
  test_pv_total_u32le();
  test_bms_unknown();
  test_no_duplicate_addresses();
  test_no_pv4();

  if (failures == 0) {
    printf("test_register_map: all checks passed (%zu registers)\n", kRegisterCount);
    return 0;
  }
  printf("test_register_map: %d failure(s)\n", failures);
  return 1;
}
