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

bool DeyeProtocol::readBlock(uint16_t addr, uint16_t count, uint16_t* outBuffer, BlockStatus& status) {
  status.last_ms = millis();
  bool ok = transport->readHoldingRegisters(addr, count, outBuffer, count);
  if (ok) {
    status.ok = true;
    status.last_error = nullptr;
    status.age_s = 0;
  } else {
    status.ok = false;
    status.fail++;
    status.last_error = transport->getLastError();
  }
  return ok;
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

bool DeyeProtocol::readPVData(JsonObject& pv, BlockStatus& status) {
  uint16_t regs[16];
  
  // PV1 block (0x0000-0x0007)
  if (!readBlock(REG_PV1_POWER, 8, regs, status)) {
    return false;
  }
  
  // PV2 block (0x0008-0x000A)
  if (!readBlock(REG_PV2_POWER, 3, regs + 8, status)) {
    return false;
  }
  
  // All reads succeeded - populate JSON
  pv["pv1_w"] = regs[0];
  pv["pv1_v"] = regs[1] / 10.0;
  pv["pv1_a"] = regs[2] / 10.0;
  pv["today_kwh"] = ((uint32_t)regs[4] << 16 | regs[3]) / 100.0;
  pv["total_kwh"] = ((uint32_t)regs[6] << 16 | regs[5]) / 100.0;
  
  pv["pv2_w"] = regs[8];
  pv["pv2_v"] = regs[9] / 10.0;
  pv["pv2_a"] = regs[10] / 10.0;
  
  return true;
}

bool DeyeProtocol::readBatteryData(JsonObject& bat, BlockStatus& status) {
  uint16_t regs[16];
  
  if (!readBlock(REG_BAT_SOC, 9, regs, status)) {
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

bool DeyeProtocol::readGridData(JsonObject& grid, BlockStatus& status) {
  uint16_t regs[16];
  
  if (!readBlock(REG_GRID_VOLTAGE, 9, regs, status)) {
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

bool DeyeProtocol::readLoadData(JsonObject& load, BlockStatus& status) {
  uint16_t regs[4];
  
  if (!readBlock(REG_LOAD_POWER, 4, regs, status)) {
    return false;
  }
  
  load["power_w"] = regs[0];
  load["inverter_w"] = regs[1];
  load["today_kwh"] = ((uint32_t)regs[3] << 16 | regs[2]) / 100.0;
  
  return true;
}

bool DeyeProtocol::readTempData(JsonObject& temp, BlockStatus& status) {
  uint16_t regs[2];
  
  if (!readBlock(REG_TEMP_DC, 2, regs, status)) {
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

// Copy successful block data to cached last value, or mark as stale
void DeyeProtocol::copyOrNull(JsonObject& dst, JsonObjectConst src, BlockStatus& status) {
  uint32_t now = millis() / 1000;
  status.age_s = hasLastPV || hasLastBattery || hasLastGrid || hasLastLoad || hasLastTemp 
                 ? now - (status.last_ms / 1000) 
                 : 0;
  
  if (status.ok) {
    // Copy all keys from src to dst
    for (auto kv : src) {
      dst[kv.key().c_str()] = kv.value();
    }
  } else if (status.age_s > 180) {  // older than 3 minutes
    // Leave dst empty (null in JSON)
  } else {
    // Use cached last values if available
    // We'll handle this at a higher level
  }
}

int DeyeProtocol::determineCoarseScale(uint16_t pv1Power, uint16_t pv2Power, uint16_t loadPower, uint16_t gridPower) {
  // Heuristic: if values look like they're 10x too large, scale is 10
  // Typical residential: PV 1000-10000W, Load 100-5000W
  // If we see values like 50000+, probably scale=10
  uint32_t maxVal = pv1Power;
  if (pv2Power > maxVal) maxVal = pv2Power;
  if (loadPower > maxVal) maxVal = loadPower;
  if (gridPower > maxVal) maxVal = gridPower;
  
  if (maxVal > 20000) return 10;
  return 1;
}

void DeyeProtocol::applyScale(JsonObject& obj, const char* key, float value) {
  if (powerScale == 10) {
    obj[key] = value / 10.0;
  } else if (powerScale == 1) {
    obj[key] = value;
  } else {
    // Auto mode - should not reach here if called after scale determination
    obj[key] = value;
  }
}

bool DeyeProtocol::readTelemetry(JsonDocument& out) {
  if (!isIdentified()) {
    if (!identifyInverter()) {
      return false;
    }
  }
  
  StaticJsonDocument<4096> doc;
  
  doc["ts"] = time(nullptr);
  doc["inverter_sn"] = inverterSN;
  doc["state"] = "normal";
  doc["alarm"] = "OK";
  doc["fault"] = "OK";
  
  // Track which blocks we read successfully this cycle
  bool allBlocksOk = true;
  
  // PV block
  JsonObject pv = doc.createNestedObject("pv");
  if (readPVData(pv, blockPV)) {
    // Cache successful read
    lastPV = pv;
    hasLastPV = true;
  } else {
    allBlocksOk = false;
  }
  
  // Battery block
  JsonObject bat = doc.createNestedObject("battery");
  if (readBatteryData(bat, blockBattery)) {
    lastBattery = bat;
    hasLastBattery = true;
  } else {
    allBlocksOk = false;
  }
  
  // Grid block
  JsonObject grid = doc.createNestedObject("grid");
  if (readGridData(grid, blockGrid)) {
    lastGrid = grid;
    hasLastGrid = true;
  } else {
    allBlocksOk = false;
  }
  
  // Load block
  JsonObject load = doc.createNestedObject("load");
  if (readLoadData(load, blockLoad)) {
    lastLoad = load;
    hasLastLoad = true;
  } else {
    allBlocksOk = false;
  }
  
  // Temp block
  JsonObject temp = doc.createNestedObject("temp");
  if (readTempData(temp, blockTemp)) {
    lastTemp = temp;
    hasLastTemp = true;
  } else {
    allBlocksOk = false;
  }
  
  // Update block ages
  uint32_t now = millis() / 1000;
  for (BlockStatus* bs : blocks) {
    if (bs->ok) {
      bs->age_s = 0;
    } else if (bs->last_ms > 0) {
      bs->age_s = now - (bs->last_ms / 1000);
    }
  }
  
  // Handle failed blocks - use cached data or null
  if (!blockPV.ok && hasLastPV) {
    if (blockPV.age_s <= 180) {
      // Copy cached data
      for (auto kv : lastPV) {
        pv[kv.key().c_str()] = kv.value();
      }
    }
    // else leave as null (empty object)
  }
  if (!blockBattery.ok && hasLastBattery) {
    if (blockBattery.age_s <= 180) {
      for (auto kv : lastBattery) {
        bat[kv.key().c_str()] = kv.value();
      }
    }
  }
  if (!blockGrid.ok && hasLastGrid) {
    if (blockGrid.age_s <= 180) {
      for (auto kv : lastGrid) {
        grid[kv.key().c_str()] = kv.value();
      }
    }
  }
  if (!blockLoad.ok && hasLastLoad) {
    if (blockLoad.age_s <= 180) {
      for (auto kv : lastLoad) {
        load[kv.key().c_str()] = kv.value();
      }
    }
  }
  if (!blockTemp.ok && hasLastTemp) {
    if (blockTemp.age_s <= 180) {
      for (auto kv : lastTemp) {
        temp[kv.key().c_str()] = kv.value();
      }
    }
  }
  
  // Auto-determine coarse scale if enabled (powerScale == 0) AND all blocks ok
  if (powerScale == 0 && allBlocksOk) {
    int newScale = determineCoarseScale(
      blockPV.ok ? pv["pv1_w"] | 0 : 0,
      blockPV.ok ? pv["pv2_w"] | 0 : 0,
      blockLoad.ok ? load["power_w"] | 0 : 0,
      blockGrid.ok ? grid["power_w"] | 0 : 0
    );
    if (newScale != lastAutoScale) {
      lastAutoScale = newScale;
      powerScale = newScale;
      Serial.printf("DeyeProtocol: Power scale auto-detected: %d\n", powerScale);
    }
  }
  
  // Apply power scale if needed
  if (powerScale == 10) {
    // Scale down power values
    if (pv.containsKey("pv1_w")) pv["pv1_w"] = pv["pv1_w"].as<float>() / 10.0;
    if (pv.containsKey("pv2_w")) pv["pv2_w"] = pv["pv2_w"].as<float>() / 10.0;
    if (bat.containsKey("power_w")) bat["power_w"] = bat["power_w"].as<float>() / 10.0;
    if (grid.containsKey("power_w")) grid["power_w"] = grid["power_w"].as<float>() / 10.0;
    if (grid.containsKey("ct_power_w")) grid["ct_power_w"] = grid["ct_power_w"].as<float>() / 10.0;
    if (load.containsKey("power_w")) load["power_w"] = load["power_w"].as<float>() / 10.0;
    if (load.containsKey("inverter_w")) load["inverter_w"] = load["inverter_w"].as<float>() / 10.0;
  }
  
  // Add blocks status array
  JsonArray blocksArr = doc.createNestedArray("blocks");
  for (BlockStatus* bs : blocks) {
    JsonObject b = blocksArr.createNestedObject();
    b["name"] = bs->name;
    b["addr"] = bs->addr;
    b["ok"] = bs->ok;
    b["fail"] = bs->fail;
    b["age_s"] = bs->age_s;
    if (bs->last_error) b["last_error"] = bs->last_error;
  }
  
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

void DeyeProtocol::fillBlockStatus(JsonArray& arr) {
  uint32_t now = millis() / 1000;
  for (BlockStatus* bs : blocks) {
    JsonObject b = arr.createNestedObject();
    b["name"] = bs->name;
    b["addr"] = bs->addr;
    b["ok"] = bs->ok;
    b["fail"] = bs->fail;
    b["last_ms"] = bs->last_ms;
    b["age_s"] = bs->last_ms > 0 ? now - (bs->last_ms / 1000) : 0;
    if (bs->last_error) b["last_error"] = bs->last_error;
  }
}