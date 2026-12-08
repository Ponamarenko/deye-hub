#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "../transport/IModbusTransport.h"

struct BlockStatus {
  const char* name;
  uint16_t addr;
  uint16_t count;
  bool ok = false;
  int fail = 0;
  const char* last_error = nullptr;
  uint32_t last_ms = 0;
  uint32_t age_s = 0;  // seconds since last successful read
  
  BlockStatus() : name(nullptr), addr(0), count(0) {}
  BlockStatus(const char* n, uint16_t a, uint16_t c) : name(n), addr(a), count(c) {}
};

class DeyeProtocol {
private:
  IModbusTransport* transport;
  uint32_t inverterSN = 0;
  String lastError;
  
  // Power scale handling
  int powerScale = 1;  // 1, 10, or 0 (auto)
  int lastAutoScale = 1;
  bool scaleDetermined = false;
  
  // Block status tracking
  BlockStatus blockPV = {"pv", 0x0000, 11};      // 0x0000-0x000A (11 regs)
  BlockStatus blockBattery = {"battery", 0x0100, 9}; // 0x0100-0x0108 (9 regs)
  BlockStatus blockGrid = {"grid", 0x0200, 9};    // 0x0200-0x0208 (9 regs)
  BlockStatus blockLoad = {"load", 0x0300, 4};    // 0x0300-0x0303 (4 regs)
  BlockStatus blockTemp = {"temp", 0x0400, 2};    // 0x0400-0x0401 (2 regs)
  BlockStatus* blocks[5] = {&blockPV, &blockBattery, &blockGrid, &blockLoad, &blockTemp};
  
  // Cached last successful values for each block
  JsonObject lastPV;
  JsonObject lastBattery;
  JsonObject lastGrid;
  JsonObject lastLoad;
  JsonObject lastTemp;
  bool hasLastPV = false;
  bool hasLastBattery = false;
  bool hasLastGrid = false;
  bool hasLastLoad = false;
  bool hasLastTemp = false;
  
  // Register map for Deye 1-phase inverters
  // All addresses are holding registers (FC 0x03/0x10)
  // U32 registers are low-word first (little-endian)
  
  // Identity registers
  static constexpr uint16_t REG_DEVICE_TYPE = 0x0000;    // U16
  static constexpr uint16_t REG_SERIAL_NUM = 0x0003;     // U32 (2 registers)
  
  // PV registers
  static constexpr uint16_t REG_PV1_POWER = 0x0000;      // U16, W
  static constexpr uint16_t REG_PV1_VOLTAGE = 0x0001;    // U16, 0.1V
  static constexpr uint16_t REG_PV1_CURRENT = 0x0002;    // U16, 0.1A
  static constexpr uint16_t REG_PV1_TODAY_KWH = 0x0003;  // U32, 0.01kWh
  static constexpr uint16_t REG_PV1_TOTAL_KWH = 0x0005;  // U32, 0.01kWh
  
  static constexpr uint16_t REG_PV2_POWER = 0x0008;      // U16, W
  static constexpr uint16_t REG_PV2_VOLTAGE = 0x0009;    // U16, 0.1V
  static constexpr uint16_t REG_PV2_CURRENT = 0x000A;    // U16, 0.1A
  
  // Battery registers
  static constexpr uint16_t REG_BAT_SOC = 0x0100;        // U16, %
  static constexpr uint16_t REG_BAT_VOLTAGE = 0x0101;    // U16, 0.1V
  static constexpr uint16_t REG_BAT_CURRENT = 0x0102;    // I16, 0.1A (signed!)
  static constexpr uint16_t REG_BAT_POWER = 0x0103;      // I16, W (signed)
  static constexpr uint16_t REG_BAT_TEMP = 0x0104;       // U16, 0.1°C
  static constexpr uint16_t REG_BAT_CHARGE_TODAY = 0x0105;  // U32, 0.01kWh
  static constexpr uint16_t REG_BAT_DISCHARGE_TODAY = 0x0107; // U32, 0.01kWh
  
  // Grid registers
  static constexpr uint16_t REG_GRID_VOLTAGE = 0x0200;   // U16, 0.1V
  static constexpr uint16_t REG_GRID_FREQ = 0x0201;      // U16, 0.01Hz
  static constexpr uint16_t REG_GRID_POWER = 0x0202;     // I16, W (signed)
  static constexpr uint16_t REG_GRID_CT_POWER = 0x0203;  // I16, W (signed)
  static constexpr uint16_t REG_GRID_RELAY = 0x0204;     // U16, 0/1
  static constexpr uint16_t REG_GRID_IMPORT_TODAY = 0x0205; // U32, 0.01kWh
  static constexpr uint16_t REG_GRID_EXPORT_TODAY = 0x0207; // U32, 0.01kWh
  
  // Load registers
  static constexpr uint16_t REG_LOAD_POWER = 0x0300;     // U16, W
  static constexpr uint16_t REG_LOAD_INV_POWER = 0x0301; // U16, W
  static constexpr uint16_t REG_LOAD_TODAY_KWH = 0x0302; // U32, 0.01kWh
  
  // Temperature registers
  static constexpr uint16_t REG_TEMP_DC = 0x0400;        // U16, 0.1°C
  static constexpr uint16_t REG_TEMP_AC = 0x0401;        // U16, 0.1°C
  
  // Settings registers (read/write)
  static constexpr uint16_t REG_WORK_MODE = 0x0500;      // U16
  static constexpr uint16_t REG_GRID_CHARGE = 0x0501;    // U16, 0/1
  static constexpr uint16_t REG_MAX_CHARGE_A = 0x0502;   // U16, A
  static constexpr uint16_t REG_MAX_DISCHARGE_A = 0x0503; // U16, A
  static constexpr uint16_t REG_GRID_CHARGE_A = 0x0504;  // U16, A
  
  // Time of Use registers (6 slots)
  static constexpr uint16_t REG_TOU_ENABLE = 0x0600;
  static constexpr uint16_t REG_TOU_START = 0x0601;      // 6 slots x 4 regs each
  
  // Internal methods
  bool readU16(uint16_t addr, uint16_t& out);
  bool readU32(uint16_t addr, uint32_t& out);
  bool readI16(uint16_t addr, int16_t& out);
  bool writeU16(uint16_t addr, uint16_t value);
  
  // Block reading with status tracking
  bool readBlock(uint16_t addr, uint16_t count, uint16_t* outBuffer, BlockStatus& status);
  
  // Read blocks with status tracking
  bool readPVData(JsonObject& pv, BlockStatus& status);
  bool readBatteryData(JsonObject& bat, BlockStatus& status);
  bool readGridData(JsonObject& grid, BlockStatus& status);
  bool readLoadData(JsonObject& load, BlockStatus& status);
  bool readTempData(JsonObject& temp, BlockStatus& status);
  bool readSettingsData(JsonObject& settings);
  
  // Identity
  bool identifyInverter();
  
  // Scale handling
  int determineCoarseScale(uint16_t pv1Power, uint16_t pv2Power, uint16_t loadPower, uint16_t gridPower);
  void applyScale(JsonObject& obj, const char* key, float value);
  void copyOrNull(JsonObject& dst, JsonObjectConst src, BlockStatus& status);
  
public:
  // Public access to identifyInverter
  bool identify() { return identifyInverter(); }
  
  // Public wrapper for private identifyInverter
  bool identifyPublic() { return identifyInverter(); }
  
  DeyeProtocol(IModbusTransport* transport);
  ~DeyeProtocol();
  
  // Main operations
  bool readTelemetry(JsonDocument& out);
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
  const char* getLastError() const { return lastError.c_str(); }
  bool isIdentified() const { return inverterSN != 0; }
  IModbusTransport* getTransport() const { return transport; }
  
  // Power scale config
  void setPowerScale(int scale) { powerScale = scale; scaleDetermined = (scale != 0); }
  int getPowerScale() const { return powerScale; }
  
  // Block status for /status endpoint
  void fillBlockStatus(JsonArray& arr);
};