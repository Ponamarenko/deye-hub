// Host tests for transport timeout migration and serial validation helpers.
#include "../../include/ConfigMigration.h"
#include "../../include/LoggerIdentity.h"
#include <cassert>
#include <iostream>
#include <string>

int main() {
  uint16_t schema = 1, timeout = 5000;
  assert(migrateTransportTimeoutMs(schema, timeout));
  assert(schema == 2 && timeout == 10000);

  schema = 1; timeout = 0;
  assert(migrateTransportTimeoutMs(schema, timeout));
  assert(schema == 2 && timeout == 10000);

  // Explicit user values survive the one-time schema bump.
  schema = 1; timeout = 7000;
  assert(!migrateTransportTimeoutMs(schema, timeout));
  assert(schema == 2 && timeout == 7000);

  schema = 2; timeout = 5000;
  assert(!migrateTransportTimeoutMs(schema, timeout));
  assert(schema == 2 && timeout == 5000);

  // Unified inverter serial validation: [0-9A-Za-z]{8,10}, no spaces/NUL.
  assert(autoconfig::validInverterSerial("2507245705"));
  assert(autoconfig::validInverterSerial("AB12CD34"));
  assert(autoconfig::validInverterSerial("AbCdEfGhIj"));
  assert(!autoconfig::validInverterSerial("1234567"));
  assert(!autoconfig::validInverterSerial("12345678901"));
  assert(!autoconfig::validInverterSerial("2507 45705"));
  assert(!autoconfig::validInverterSerial(std::string("25072457\0", 9)));
  assert(!autoconfig::validInverterSerial("25072457-5"));

  // Register decoding accepts letters and trims only trailing NUL/space padding.
  const uint16_t regs[8] = {0,0,0, 0x3235,0x3037,0x3234,0x3537,0x3035};
  assert(autoconfig::inverterSerialFromRegisters(regs) == "2507245705");
  const uint16_t alpha[8] = {0,0,0, 0x4142,0x4344,0x4546,0x4748,0x0000};
  assert(autoconfig::inverterSerialFromRegisters(alpha) == "ABCDEFGH");
  const uint16_t spaced[8] = {0,0,0, 0x4142,0x2020,0x4344,0x0000,0x0000};
  assert(autoconfig::inverterSerialFromRegisters(spaced).empty());

  std::cout << "ConfigMigration tests passed!" << std::endl;
  return 0;
}
