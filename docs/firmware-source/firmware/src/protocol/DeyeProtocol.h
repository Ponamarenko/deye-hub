#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "../transport/IModbusTransport.h"
#include "../scale/ScaleDetector.h"

// Register map for single-phase hybrid Deye (SUN-*K-SG01/SG02/SG03LP1).
// All addresses are holding registers (FC 0x03 read, FC 0x10 write).
// 32-bit values are low-word first.
class DeyeProtocol {
private:
  IModbusTransport* transport;
  uint32_t inverterSN = 0;
  String serialNumber;
  uint16_t deviceType = 0;
  bool identified = false;
  String lastError;
  String registerProfile = "deye_single_phase_hybrid_legacy_candidate";
  bool readSg02FamilyTelemetry(JsonDocument& out, bool includeSlow);
  bool readSg04Lp3Telemetry(JsonDocument& out, bool includeSlow);
  bool readIdentityOnly(JsonDocument& out);
  bool readBlockChunked(uint16_t addr, uint16_t count, uint16_t* out);

  // Power/battery-current scale detector (hysteresis, NVS-backed).
  scale::ScaleDetector scaleDetector;

  // Slow registers (energy counters, temperatures, alarms) are read once a
  // minute and cached, so a fast cycle still publishes a complete snapshot.
  uint16_t cachedEnergy[15];
  uint16_t cachedTemps[2];
  uint16_t cachedPvTotal[2];
  uint16_t cachedAlarms[12];
  bool haveEnergy = false;
  bool haveTemps = false;
  bool havePvTotal = false;
  bool haveAlarms = false;

  uint16_t cachedSg02PvTotal[2];
  uint16_t cachedSg02Meters[17];
  uint16_t cachedSg02BatteryTemp = 0;
  bool haveSg02PvTotal = false;
  bool haveSg02Meters = false;
  bool haveSg02BatteryTemp = false;

  // SG04LP3 / SG05LP3 three-phase LV: cold blocks are large (59 + 40 regs),
  // so they are cached and refreshed only on the slow cycle.
  uint16_t cachedLp3Cold[59];
  uint16_t cachedLp3Cold2[40];
  bool haveLp3Cold = false;
  bool haveLp3Cold2 = false;

  uint32_t cycleDeadlineMs = 0;
  uint8_t lastBlocksOk = 0;
  uint8_t lastBlocksTotal = 0;
  bool lastPartial = false;

  // Identity
  static constexpr uint16_t REG_DEVICE_TYPE = 0x0000;   // U16
  static constexpr uint16_t REG_SERIAL = 0x0003;        // 5 regs, ASCII

  // Live data
  static constexpr uint16_t REG_STATUS = 0x003B;        // U16 0..4
  static constexpr uint16_t REG_ENERGY = 0x0046;        // 15 regs
  static constexpr uint16_t REG_TEMPS = 0x005A;         // 2 regs, (raw-1000)*0.1
  static constexpr uint16_t REG_PV_TOTAL = 0x0060;      // U32, 0.1 kWh
  static constexpr uint16_t REG_ALARM = 0x0065;         // 12 regs: alarm/fault/PV
  static constexpr uint16_t REG_GRID_VOLTAGE = 0x0096;  // 16 regs
  static constexpr uint16_t REG_GEN_POWER = 0x00A6;     // 16 regs
  static constexpr uint16_t REG_BATTERY_TEMP = 0x00B6;  // 16 regs

  // Settings
  static constexpr uint16_t REG_SETTINGS = 0x00CE;      // 43 regs (0x00CE..0x00F8)

  // SG04LP3 / SG05LP3 three-phase LV read-only map (decimal addresses, FC03).
  // Source: FMDHET/deye-inverter-modbus-master (kbialek/deye-inverter-mqtt,
  // kellerza/sunsynk three_phase_lv). Read-only until an exact model write map
  // is verified; no settings/write registers are taken from this map.
  static constexpr uint16_t REG_LP3_HOT = 586;          // 586..638, 53 regs
  static constexpr uint16_t REG_LP3_HOT_COUNT = 53;
  static constexpr uint16_t REG_LP3_COLD = 500;         // 500..558, 59 regs
  static constexpr uint16_t REG_LP3_COLD_COUNT = 59;
  static constexpr uint16_t REG_LP3_COLD2 = 644;        // 644..683, 40 regs
  static constexpr uint16_t REG_LP3_COLD2_COUNT = 40;

  // Internal helpers
  bool readBlock(uint16_t addr, uint16_t count, uint16_t* out);
  bool readU16(uint16_t addr, uint16_t& out);
  bool readU32(uint16_t addr, uint32_t& out);
  bool readI16(uint16_t addr, int16_t& out);
  bool writeU16(uint16_t addr, uint16_t value);
  bool identifyInverter();

public:
  DeyeProtocol(IModbusTransport* transport);
  ~DeyeProtocol();

  // The poller binds the transport once it is created (after WiFi is up).
  void setTransport(IModbusTransport* t) { transport = t; identified = false; if (transport) transport->setCycleDeadlineMs(cycleDeadlineMs); }
  void setRegisterProfile(const String& id) {
    registerProfile = id;
    identified = false;
    haveEnergy = haveTemps = havePvTotal = haveAlarms = false;
    haveSg02PvTotal = haveSg02Meters = haveSg02BatteryTemp = false;
    haveLp3Cold = haveLp3Cold2 = false;
    scaleDetector.resetStreaks();
  }
  String getRegisterProfile() const { return registerProfile; }
  bool identify() { return identifyInverter(); }
  bool identifyPublic() { return identifyInverter(); }

  // Main operations. includeSlow = false reads only the live blocks and fills
  // the rest from the last slow read; the returned JSON is still complete.
  bool readTelemetry(JsonDocument& out, bool includeSlow = true);
  bool readSettings(JsonDocument& out);

  // Write operations with read-back verification
  bool setWorkMode(uint16_t mode);
  bool setGridCharge(bool enable);
  bool setMaxChargeCurrent(uint16_t amps);
  bool setMaxDischargeCurrent(uint16_t amps);
  bool setGridChargeCurrent(uint16_t amps);

  // Generic write with read-back
  bool writeRegisterWithVerify(uint16_t addr, uint16_t value, uint32_t verifyTimeoutMs = 20000);

  uint32_t getInverterSN() const { return inverterSN; }
  String getSerial() const { return serialNumber; }
  uint16_t getDeviceType() const { return deviceType; }
  uint8_t getCoarseDivisor() const { return scaleDetector.power; }
  uint8_t getCurrentDivisor() const { return scaleDetector.current; }
  const char* getScaleConfidence() const { return scaleDetector.confidence(); }
  void setPowerScaleSetting(uint8_t v) { scaleDetector.setManual(v); }
  void loadScaleFromNvs(uint8_t p, uint8_t c) { scaleDetector.loadStored(p, c); }
  void resetScaleStreaks() { scaleDetector.resetStreaks(); }
  bool scaleChanged() const { return scaleDetector.lastChanged; }
  const char* getLastError() const { return lastError.c_str(); }
  bool isIdentified() const { return identified; }
  IModbusTransport* getTransport() const { return transport; }
  void setCycleDeadlineMs(uint32_t deadlineMs) {
    cycleDeadlineMs = deadlineMs;
    if (transport) transport->setCycleDeadlineMs(deadlineMs);
  }

  uint8_t getLastBlocksOk() const { return lastBlocksOk; }
  uint8_t getLastBlocksTotal() const { return lastBlocksTotal; }
  bool getLastPartial() const { return lastPartial; }
};
