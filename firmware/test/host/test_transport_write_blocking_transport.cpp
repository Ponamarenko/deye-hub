// Actual SolarmanV5Transport and Rs485Transport write-blocking tests (host).
// BLE is covered by the model test + firmware build (NimBLE has no host stub).
#include "Arduino.h"
#include "WiFi.h"
#include "esp_task_wdt.h"
#define private public
#include "../../src/transport/SolarmanV5Transport.cpp"
#include "../../src/transport/Rs485Transport.cpp"
#undef private
#include <cassert>
#include <iostream>

static void resetWorld() {
  g_logger.reset();
  g_serialLog.clear();
  g_nowMs = 1000;
}

static void testSolarmanWriteBlockedEvenWhenSetFalse() {
  resetWorld();
  SolarmanV5Transport t("192.168.0.9", 3576343262u, 1);
  t.setTimeout(500);
  t.setReadOnly(false);
  assert(t.getReadOnly() == true);

  const uint16_t one[] = {0x1234};
  const uint16_t many[] = {0x1234, 0x5678};
  assert(!t.writeMultipleRegisters(0x0001, one, 1));
  assert(!t.writeMultipleRegisters(0x0001, many, 2));
  assert(std::string(t.getLastError()) == "WRITE BLOCKED (read_only)");
  assert(g_logger.writes.empty());
  std::cout << "actual transport: Solarman FC16 blocked, 0 bytes PASS\n";
}

static void testRs485WriteBlockedEvenWhenSetFalse() {
  resetWorld();
  HardwareSerial serial;
  Rs485Transport t(serial, -1);
  t.setReadOnly(false);
  assert(t.getReadOnly() == true);

  const uint16_t one[] = {0x1234};
  const uint16_t many[] = {0x1234, 0x5678};
  assert(!t.writeMultipleRegisters(0x0001, one, 1));
  assert(!t.writeMultipleRegisters(0x0001, many, 2));
  assert(std::string(t.getLastError()) == "WRITE BLOCKED (read_only)");
  assert(serial.sent.empty());
  std::cout << "actual transport: RS485 FC16 blocked, 0 bytes PASS\n";
}

static void testSolarmanReadReachesTransport() {
  resetWorld();
  SolarmanV5Transport t("192.168.0.9", 3576343262u, 1);
  t.setTimeout(300);
  uint16_t out[2] = {0, 0};
  const bool ok = t.readHoldingRegisters(0x00A0, 2, out, 64);
  assert(!ok);  // no scripted reply in this test
  assert(!g_logger.writes.empty());  // FC03 request was sent
  assert(std::string(t.getLastError()).find("WRITE BLOCKED") == std::string::npos);
  std::cout << "actual transport: FC03 read reaches transport PASS\n";
}

int main() {
  testSolarmanWriteBlockedEvenWhenSetFalse();
  testRs485WriteBlockedEvenWhenSetFalse();
  testSolarmanReadReachesTransport();
  std::cout << "ALL ACTUAL TRANSPORT WRITE-PATH TESTS PASSED\n";
  return 0;
}