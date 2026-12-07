#include "DeyeProtocol.h"

DeyeProtocol::DeyeProtocol(IModbusTransport* transport) : transport(transport) {
}

DeyeProtocol::~DeyeProtocol() {
}

bool DeyeProtocol::readU16(uint16_t addr, uint16_t& out) {
  return transport->readHoldingRegisters(addr, 1, &out, 1);
}

bool DeyeProtocol::readU32(uint16_t addr, uint32_t& out) {
  uint16_t regs[2];
  if (!transport->readHoldingRegisters(addr, 2, regs, 2)) {
    return false;
  }
  // Low word first (little-endian)
  out = ((uint32_t)regs[1] << 16) | regs[0];
  return true;
}

bool DeyeProtocol::readI16(uint16_t addr, int16_t& out) {
  uint16_t val;
  if (!readU16(addr, val)) return false;
  out = (int16_t)val;
  return true;
}

bool DeyeProtocol::writeU16(uint16_t addr, uint16_t value) {
  if (transport->getReadOnly()) {
    lastError = "WRITE BLOCKED (read_only)";
    Serial.println("DeyeProtocol: WRITE BLOCKED (read_only)");
    return false;
  }
  return transport->writeMultipleRegisters(addr, &value, 1);
}

bool DeyeProtocol::identifyInverter() {
  uint16_t deviceType;
  if (!readU16(REG_DEVICE_TYPE, deviceType)) {
    lastError = "Failed to read device type";
    return false;
  }
  
  uint32_t sn;
  if (!readU32(REG_SERIAL_NUM, sn)) {
    lastError = "Failed to read serial number";
    return false;
  }
  
  inverterSN = sn;
  Serial.printf("DeyeProtocol: Identified inverter SN=%u, Type=0x%04X\n", sn, deviceType);
  return true;
}

bool DeyeProtocol::readPVData(JsonObject& pv) {
  uint16_t regs[16];
  
  // PV1 block (0x0000-0x0007)
  if (!transport->readHoldingRegisters(REG_PV1_POWER, 8, regs, 16)) {
    lastError = "Failed to read PV1 registers";
    return false;
  }
  
  pv["pv1_w"] = regs[0];
  pv["pv1_v"] = regs[1] / 10.0;
  pv["pv1_a"] = regs[2] / 10.0;
  pv["today_kwh"] = ((uint32_t)regs[4] << 16 | regs[3]) / 100.0;
  pv["total_kwh"] = ((uint32_t)regs[6] << 16 | regs[5]) / 100.0;
  
  // PV2 block (0x0008-0x000A)
  if (!transport->readHoldingRegisters(REG_PV2_POWER, 3, regs, 16)) {
    lastError = "Failed to read PV2 registers";
    return false;
  }
  
  pv["pv2_w"] = regs[0];
  pv["pv2_v"] = regs[1] / 10.0;
  pv["pv2_a"] = regs[2] / 10.0;
  
  return true;
}

bool DeyeProtocol::readBatteryData(JsonObject& bat) {
  uint16_t regs[8];
  
  if (!transport->readHoldingRegisters(REG_BAT_SOC, 8, regs, 16)) {
    lastError = "Failed to read battery registers";
    return false;
  }
  
  bat["soc"] = regs[0];
  bat["voltage_v"] = regs[1] / 10.0;
  bat["current_a"] = (int16_t)regs[2] / 10.0;
  bat["power_w"] = (int16_t)regs[3];
  bat["temp_c"] = regs[4] / 10.0;
  bat["today_charge_kwh"] = ((uint32_t)regs[6] << 16 | regs[5]) / 100.0;
  bat["today_discharge_kwh"] = ((uint32_t)regs[8] << 16 | regs[7]) / 100.0;
  
  return true;
}

bool DeyeProtocol::readGridData(JsonObject& grid) {
  uint16_t regs[8];
  
  if (!transport->readHoldingRegisters(REG_GRID_VOLTAGE, 8, regs, 16)) {
    lastError = "Failed to read grid registers";
    return false;
  }
  
  grid["voltage_v"] = regs[0] / 10.0;
  grid["freq_hz"] = regs[1] / 100.0;
  grid["power_w"] = (int16_t)regs[2];
  grid["ct_power_w"] = (int16_t)regs[3];
  grid["relay"] = (regs[4] != 0);
  grid["today_import_kwh"] = ((uint32_t)regs[6] << 16 | regs[5]) / 100.0;
  grid["today_export_kwh"] = ((uint32_t)regs[8] << 16 | regs[7]) / 100.0;
  
  return true;
}

bool DeyeProtocol::readLoadData(JsonObject& load) {
  uint16_t regs[4];
  
  if (!transport->readHoldingRegisters(REG_LOAD_POWER, 4, regs, 16)) {
    lastError = "Failed to read load registers";
    return false;
  }
  
  load["power_w"] = regs[0];
  load["inverter_w"] = regs[1];
  load["today_kwh"] = ((uint32_t)regs[3] << 16 | regs[2]) / 100.0;
  
  return true;
}

bool DeyeProtocol::readTempData(JsonObject& temp) {
  uint16_t regs[2];
  
  if (!transport->readHoldingRegisters(REG_TEMP_DC, 2, regs, 16)) {
    lastError = "Failed to read temperature registers";
    return false;
  }
  
  temp["dc_c"] = regs[0] / 10.0;
  temp["ac_c"] = regs[1] / 10.0;
  
  return true;
}

bool DeyeProtocol::readSettingsData(JsonObject& settings) {
  uint16_t regs[16];
  
  // Work mode
  if (!readU16(REG_WORK_MODE, regs[0])) {
    lastError = "Failed to read work mode";
    return false;
  }
  
  const char* modes[] = {
    "using_pv", "using_battery", "using_grid", "save_battery",
    "load_first", "zero_export_to_ct", "unknown"
  };
  settings["work_mode"] = (regs[0] < 6) ? modes[regs[0]] : modes[6];
  
  // Grid charge
  if (!readU16(REG_GRID_CHARGE, regs[1])) {
    lastError = "Failed to read grid charge";
    return false;
  }
  settings["grid_charge"] = (regs[1] != 0);
  
  // Current limits
  if (!readU16(REG_MAX_CHARGE_A, regs[2]) ||
      !readU16(REG_MAX_DISCHARGE_A, regs[3]) ||
      !readU16(REG_GRID_CHARGE_A, regs[4])) {
    lastError = "Failed to read current limits";
    return false;
  }
  settings["max_charge_a"] = regs[2];
  settings["max_discharge_a"] = regs[3];
  settings["grid_charge_a"] = regs[4];
  
  // TODO: Read TOU settings from 0x0600+
  settings["tou_enabled"] = false;
  
  return true;
}

bool DeyeProtocol::readTelemetry(JsonDocument& out) {
  if (!isIdentified()) {
    if (!identifyInverter()) {
      return false;
    }
  }
  
  StaticJsonDocument<2048> doc;
  
  doc["ts"] = time(nullptr);
  doc["inverter_sn"] = inverterSN;
  doc["state"] = "normal";
  doc["alarm"] = "OK";
  doc["fault"] = "OK";
  
  JsonObject pv = doc.createNestedObject("pv");
  if (!readPVData(pv)) return false;
  
  JsonObject bat = doc.createNestedObject("battery");
  if (!readBatteryData(bat)) return false;
  
  JsonObject grid = doc.createNestedObject("grid");
  if (!readGridData(grid)) return false;
  
  JsonObject load = doc.createNestedObject("load");
  if (!readLoadData(load)) return false;
  
  JsonObject temp = doc.createNestedObject("temp");
  if (!readTempData(temp)) return false;
  
  out.set(doc);
  return true;
}

bool DeyeProtocol::readSettings(JsonDocument& out) {
  if (!isIdentified()) {
    if (!identifyInverter()) {
      return false;
    }
  }
  
  StaticJsonDocument<1024> doc;
  
  JsonObject settings = doc.createNestedObject("settings");
  if (!readSettingsData(settings)) return false;
  
  out.set(doc);
  return true;
}

bool DeyeProtocol::writeRegisterWithVerify(uint16_t addr, uint16_t value, uint32_t verifyTimeoutMs) {
  if (!writeU16(addr, value)) {
    lastError = transport->getLastError();
    return false;
  }
  
  // Read-back verification with retries
  uint32_t start = millis();
  uint32_t delayMs = 2000; // Start with 2 second delay
  
  while (millis() - start < verifyTimeoutMs) {
    vTaskDelay(pdMS_TO_TICKS(delayMs));
    
    uint16_t readBack;
    if (readU16(addr, readBack)) {
      if (readBack == value) {
        return true; // Verified
      }
      // Value not yet updated, continue waiting
    }
    
    // Exponential backoff up to 5 seconds
    delayMs = min(delayMs * 2, (uint32_t)5000);
  }
  
  lastError = "Write verification timeout (register not updated)";
  return false;
}

bool DeyeProtocol::setWorkMode(uint16_t mode) {
  return writeRegisterWithVerify(REG_WORK_MODE, mode);
}

bool DeyeProtocol::setGridCharge(bool enable) {
  return writeRegisterWithVerify(REG_GRID_CHARGE, enable ? 1 : 0);
}

bool DeyeProtocol::setMaxChargeCurrent(uint16_t amps) {
  return writeRegisterWithVerify(REG_MAX_CHARGE_A, amps);
}

bool DeyeProtocol::setMaxDischargeCurrent(uint16_t amps) {
  return writeRegisterWithVerify(REG_MAX_DISCHARGE_A, amps);
}

bool DeyeProtocol::setGridChargeCurrent(uint16_t amps) {
  return writeRegisterWithVerify(REG_GRID_CHARGE_A, amps);
}