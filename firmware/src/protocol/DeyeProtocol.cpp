#include "DeyeProtocol.h"
#include "WriteGuard.h"
#include <Preferences.h>

static inline uint32_t u32lo(const uint16_t* r) {
  return ((uint32_t)r[1] << 16) | r[0];
}

// Deye stores temperatures as (raw - 1000) * 0.1 degC.
static inline float s16Celsius(uint16_t raw) {
  return ((int32_t)raw - 1000) * 0.1f;
}

DeyeProtocol::DeyeProtocol(IModbusTransport* transport) : transport(transport) {
  // Load persisted scale from NVS (if any).
  Preferences prefs;
  if (prefs.begin("deye-scale", true)) {
    uint8_t p = prefs.getUChar("power", 0);
    uint8_t c = prefs.getUChar("current", 0);
    prefs.end();
    if (p == 1 || p == 10) loadScaleFromNvs(p, (c == 1 || c == 10) ? c : p);
  }
}

DeyeProtocol::~DeyeProtocol() {
}

bool DeyeProtocol::readBlock(uint16_t addr, uint16_t count, uint16_t* out) {
  if (!transport) {
    lastError = "No transport";
    return false;
  }
  if (!transport->readHoldingRegisters(addr, count, out, count)) {
    lastError = transport->getLastError();
    return false;
  }
  return true;
}

bool DeyeProtocol::readU16(uint16_t addr, uint16_t& out) {
  return readBlock(addr, 1, &out);
}

bool DeyeProtocol::readU32(uint16_t addr, uint32_t& out) {
  uint16_t regs[2];
  if (!readBlock(addr, 2, regs)) return false;
  out = u32lo(regs);
  return true;
}

bool DeyeProtocol::readI16(uint16_t addr, int16_t& out) {
  uint16_t val;
  if (!readU16(addr, val)) return false;
  out = (int16_t)val;
  return true;
}

bool DeyeProtocol::writeU16(uint16_t addr, uint16_t value) {
  if (!transport) {
    lastError = "No transport";
    return false;
  }
  if (transport->getReadOnly()) {
    lastError = "WRITE BLOCKED (read_only)";
    Serial.println("DeyeProtocol: WRITE BLOCKED (read_only)");
    return false;
  }
  return transport->writeMultipleRegisters(addr, &value, 1);
}

bool DeyeProtocol::identifyInverter() {
  if (!transport) {
    lastError = "No transport";
    return false;
  }

  // Identity by serial first: it is the one block every tested logger answers
  // reliably, while 0x0000 may come back as a wider cached block or as junk
  // while the logger SN is still unknown.
  String serial;
  uint16_t snRegs[5];
  if (!readBlock(REG_SERIAL, 5, snRegs)) {
    lastError = "Failed to read serial: " + lastError;
    return false;
  }
  {
    // Device type is informational; a failure here must not abort the cycle.
    uint16_t type = 0;
    if (readBlock(REG_DEVICE_TYPE, 1, &type)) {
      deviceType = type;
    }
    for (int i = 0; i < 5; i++) {
      char hi = (char)(snRegs[i] >> 8);
      char lo = (char)(snRegs[i] & 0xFF);
      if (hi >= 0x20 && hi < 0x7F) serial += hi;
      if (lo >= 0x20 && lo < 0x7F) serial += lo;
    }
    serial.trim();
  }

  serialNumber = serial;

  bool numeric = serial.length() > 0;
  for (size_t i = 0; i < serial.length(); i++) {
    if (!isDigit(serial[i])) {
      numeric = false;
      break;
    }
  }
  inverterSN = numeric ? (uint32_t)strtoul(serial.c_str(), nullptr, 10) : 0;
  identified = true;

  Serial.printf("DeyeProtocol: identified type=0x%04X serial='%s'\n",
                deviceType, serialNumber.c_str());
  return true;
}


bool DeyeProtocol::readIdentityOnly(JsonDocument& out) {
  JsonObject root = out.to<JsonObject>();
  root["ts"] = (uint32_t)time(nullptr);
  root["inverter_sn"] = inverterSN;
  root["serial"] = serialNumber;
  root["device_type"] = deviceType;
  root["profile_id"] = "identity_only";
  root["profile_status"] = "unknown_model_safe_mode";
  root["partial"] = true;
  root["blocks_ok"] = 0;
  root["blocks_total"] = 0;
  lastBlocksOk = 0; lastBlocksTotal = 0; lastPartial = true;
  lastError = "Модель не выбрана: доступны только идентификационные данные";
  return true;
}

// SG02LP1 family candidate map: only independent-source read-only fields.
// Exact AM3 scales/settings are not assumed; disputed 0x00BD and scale-dependent
// power/current registers are not queried. Contiguous FC03 blocks reduce bus
// occupancy while keeping the three-MPPT LP1 layout within the known ranges.
bool DeyeProtocol::readSg02FamilyTelemetry(JsonDocument& out, bool includeSlow) {
  uint16_t battery[6] = {0};       // 183..188: voltage, SOC, reserved, PV1..PV3 power
  uint16_t pv[7] = {0};            // 108..114: daily energy, PV1..PV3 V/A
  uint16_t gridV = 0, status = 0, energy[2] = {0, 0};
  uint16_t meters[17] = {0};       // 70..86: battery/grid/load energy counters
  uint16_t batteryTemp = 0;        // 182: (raw - 1000) * 0.1 C
  const bool batteryOk = readBlock(183, 6, battery);
  const bool pvOk = readBlock(108, 7, pv);
  const bool gridOk = readU16(150, gridV);
  const bool statusOk = readU16(59, status);
  bool totalReadOk = false, metersReadOk = false, batteryTempReadOk = false;
  if (includeSlow) {
    totalReadOk = readBlock(96, 2, energy);
    if (totalReadOk) {
      cachedSg02PvTotal[0] = energy[0];
      cachedSg02PvTotal[1] = energy[1];
      haveSg02PvTotal = true;
    }
    metersReadOk = readBlock(70, 17, meters);
    if (metersReadOk) {
      memcpy(cachedSg02Meters, meters, sizeof(meters));
      haveSg02Meters = true;
    }
    batteryTempReadOk = readU16(182, batteryTemp);
    if (batteryTempReadOk && batteryTemp >= 600 && batteryTemp <= 2200) {
      cachedSg02BatteryTemp = batteryTemp;
      haveSg02BatteryTemp = true;
    }
  }
  lastBlocksTotal = includeSlow ? 7 : 4;
  lastBlocksOk = (uint8_t)batteryOk + (uint8_t)pvOk + (uint8_t)gridOk +
                 (uint8_t)statusOk + (uint8_t)totalReadOk +
                 (uint8_t)metersReadOk + (uint8_t)batteryTempReadOk;
  lastPartial = lastBlocksOk < lastBlocksTotal;
  if (!lastBlocksOk) {
    lastError = transport ? transport->getLastError() : "No transport";
    return false;
  }

  JsonObject root = out.to<JsonObject>();
  root["ts"] = (uint32_t)time(nullptr);
  root["inverter_sn"] = inverterSN;
  root["serial"] = serialNumber;
  root["device_type"] = deviceType;
  root["profile_id"] = "deye_sg02lp1_family_candidate";
  root["profile_status"] = "family_candidate_read_only";
  root["profile_note"] = "Семейная карта SG02LP1; точная карта AM3 официально не подтверждена";
  root["partial"] = lastPartial;
  root["blocks_ok"] = lastBlocksOk;
  root["blocks_total"] = lastBlocksTotal;

  if (statusOk) {
    static const char* states[] = {"standby", "self_test", "normal", "alarm", "fault"};
    root["state_code"] = status;
    root["state"] = status <= 4 ? states[status] : "unknown";
  }
  if (batteryOk || haveSg02BatteryTemp || haveSg02Meters) {
    JsonObject bat = root.createNestedObject("battery");
    if (batteryOk) {
      bat["voltage_v"] = battery[0] * 0.01f;
      if (battery[1] <= 100) bat["soc"] = battery[1];
    }
    if (haveSg02BatteryTemp) bat["temperature_c"] = s16Celsius(cachedSg02BatteryTemp);
    if (haveSg02Meters) {
      bat["charge_today_kwh"] = cachedSg02Meters[0] * 0.1f;
      bat["discharge_today_kwh"] = cachedSg02Meters[1] * 0.1f;
      bat["charge_total_kwh"] = u32lo(&cachedSg02Meters[2]) * 0.1f;
      bat["discharge_total_kwh"] = u32lo(&cachedSg02Meters[4]) * 0.1f;
    }
  }
  if (pvOk || haveSg02PvTotal) {
    JsonObject solar = root.createNestedObject("pv");
    if (pvOk) {
      solar["today_kwh"] = pv[0] * 0.1f;
      solar["pv1_v"] = pv[1] * 0.1f;
      solar["pv1_a"] = pv[2] * 0.1f;
      solar["pv2_v"] = pv[3] * 0.1f;
      solar["pv2_a"] = pv[4] * 0.1f;
      solar["pv3_v"] = pv[5] * 0.1f;
      solar["pv3_a"] = pv[6] * 0.1f;
    }
    if (batteryOk) {
      solar["pv1_w"] = battery[3];
      solar["pv2_w"] = battery[4];
      solar["pv3_w"] = battery[5];
    }
    if (haveSg02PvTotal) solar["total_kwh"] = u32lo(cachedSg02PvTotal) * 0.1f;
  }
  if (gridOk || haveSg02Meters) {
    JsonObject grid = root.createNestedObject("grid");
    if (gridOk) grid["voltage_v"] = gridV * 0.1f;
    if (haveSg02Meters) {
      grid["import_today_kwh"] = cachedSg02Meters[6] * 0.1f;
      grid["export_today_kwh"] = cachedSg02Meters[7] * 0.1f;
    }
  }
  if (haveSg02Meters) {
    JsonObject load = root.createNestedObject("load");
    load["today_kwh"] = cachedSg02Meters[14] * 0.1f;
    load["total_kwh"] = u32lo(&cachedSg02Meters[15]) * 0.1f;
  }
  lastError = "";
  return true;
}

bool DeyeProtocol::readTelemetry(JsonDocument& out, bool includeSlow) {
  if (!transport) {
    lastError = "No transport";
    return false;
  }
  if (!identified && !identifyInverter()) {
    return false;
  }
  if (registerProfile == "identity_only") return readIdentityOnly(out);
  if (registerProfile == "deye_sg02lp1_family_candidate") return readSg02FamilyTelemetry(out, includeSlow);

  // Fast blocks: state + live voltages/power. Small and cheap, read every cycle.
  // The first failing block keeps its reason, so a partial cycle still says
  // why it is partial; a full cycle clears the text (it was stale before).
  String firstBlockError;
  auto keepError = [&](bool ok) {
    if (!ok && firstBlockError.isEmpty()) firstBlockError = lastError;
  };

  uint16_t status = 0;
  uint16_t g[16];
  uint16_t p[16];
  uint16_t b[16];
  bool okStatus = readBlock(REG_STATUS, 1, &status);
  keepError(okStatus);
  bool okGrid = readBlock(REG_GRID_VOLTAGE, 16, g);
  keepError(okGrid);
  bool okPower = readBlock(REG_GEN_POWER, 16, p);
  keepError(okPower);
  bool okBat = readBlock(REG_BATTERY_TEMP, 16, b);
  keepError(okBat);

  // Slow blocks: cumulative counters, temperatures, alarm masks, PV strings.
  // They never change between two fast cycles, so caching them keeps each
  // published snapshot complete without spending bus time every 5 seconds.
  bool okEnergy = false, okTemps = false, okPvTotal = false, okAlarm = false;
  if (includeSlow) {
    okEnergy = readBlock(REG_ENERGY, 15, cachedEnergy);
    keepError(okEnergy);
    if (okEnergy) haveEnergy = true;
    okTemps = readBlock(REG_TEMPS, 2, cachedTemps);
    keepError(okTemps);
    if (okTemps) haveTemps = true;
    okPvTotal = readBlock(REG_PV_TOTAL, 2, cachedPvTotal);
    keepError(okPvTotal);
    if (okPvTotal) havePvTotal = true;
    okAlarm = readBlock(REG_ALARM, 12, cachedAlarms);
    keepError(okAlarm);
    if (okAlarm) haveAlarms = true;
  }

  const uint16_t* en = haveEnergy ? cachedEnergy : nullptr;
  const uint16_t* temps = haveTemps ? cachedTemps : nullptr;
  const uint16_t* pvTotal = havePvTotal ? cachedPvTotal : nullptr;
  const uint16_t* al = haveAlarms ? cachedAlarms : nullptr;

  lastBlocksTotal = includeSlow ? 8 : 4;
  lastBlocksOk = (uint8_t)okStatus + (uint8_t)okGrid + (uint8_t)okPower + (uint8_t)okBat +
                 (uint8_t)okEnergy + (uint8_t)okTemps + (uint8_t)okPvTotal + (uint8_t)okAlarm;
  lastPartial = lastBlocksOk < lastBlocksTotal;

  if (lastBlocksOk == 0) {
    lastError = firstBlockError.isEmpty() ? transport->getLastError() : firstBlockError;
    return false;
  }

  JsonObject root = out.to<JsonObject>();
  root["ts"] = (uint32_t)time(nullptr);
  root["inverter_sn"] = inverterSN;
  root["serial"] = serialNumber;
  root["device_type"] = deviceType;
  root["partial"] = lastPartial;
  root["blocks_ok"] = lastBlocksOk;
  root["blocks_total"] = lastBlocksTotal;

  static const char* states[] = {"standby", "self_test", "normal", "alarm", "fault"};
  if (okStatus) {
    root["state_code"] = status;
    root["state"] = (status <= 4) ? states[status] : "unknown";
  }

  // --- Power / current scale handling ---
  // Raw values for one cycle (may be partial; detector ignores partial cycles).
  int32_t gridRaw = 0, ctRaw = 0, inverterW = 0, loadRaw = 0, batteryW = 0, batteryRawA = 0;
  float batteryV = 0.0f;
  if (okPower) {
    gridRaw = (int16_t)p[3];    // 0x00A9
    ctRaw = (int16_t)p[6];      // 0x00AC
    inverterW = (int16_t)p[9];  // 0x00AF
    loadRaw = (int16_t)p[12];   // 0x00B2
  }
  if (okBat) {
    batteryW = (int16_t)b[8];     // 0x00BE
    batteryRawA = (int16_t)b[9];  // 0x00BF
    batteryV = b[1] * 0.01f;      // 0x00B7
  }

  bool allBlocks = okPower && okBat;
  scale::CycleInput ci;
  ci.allBlocks = allBlocks;
  ci.inverterW = inverterW;
  ci.gridRaw = gridRaw;
  ci.loadRaw = loadRaw;
  ci.batteryW = batteryW;
  ci.batteryV = batteryV;
  ci.batteryRawA = batteryRawA;

  scaleDetector.ingest(ci);
  if (scaleDetector.lastChanged) {
    Serial.printf("DeyeProtocol: scale changed -> power x%d, current x%d (confidence %s)\n",
                  scaleDetector.power, scaleDetector.current, scaleDetector.confidence());
    // Persist to NVS.
    Preferences prefs;
    if (prefs.begin("deye-scale", false)) {
      prefs.putUChar("power", scaleDetector.power);
      prefs.putUChar("current", scaleDetector.current);
      prefs.end();
    }
  }

  // --- PV ---
  if (okBat || al || pvTotal) {
    JsonObject pv = root.createNestedObject("pv");
    if (okBat) {
      pv["pv1_w"] = (int16_t)b[4];   // 0x00BA
      pv["pv2_w"] = (int16_t)b[5];   // 0x00BB
    }
    if (al) {
      pv["pv1_v"] = al[8] * 0.1f;    // 0x006D
      pv["pv1_a"] = al[9] * 0.1f;    // 0x006E
      pv["pv2_v"] = al[10] * 0.1f;   // 0x006F
      pv["pv2_a"] = al[11] * 0.1f;   // 0x0070
      pv["today_kwh"] = al[7] * 0.1f;  // 0x006C
    }
    if (pvTotal) {
      pv["total_kwh"] = u32lo(pvTotal) * 0.1f;  // 0x0060..0x0061
    }
  }

  // --- Battery ---
  if (okBat || en) {
    static const char* batStates[] = {"charge", "standby", "discharge"};
    JsonObject bat = root.createNestedObject("battery");
    if (okBat) {
      bat["soc"] = b[2];                                     // 0x00B8
      bat["voltage_v"] = batteryV;
      bat["current_a"] = (float)batteryRawA * (scaleDetector.current == 10 ? 0.1f : 0.01f);
      float calcA = (batteryV > 0.0f) ? ((float)batteryW / batteryV) : 0.0f;
      bat["current_a_calc"] = calcA;
      bool suspect = false;
      if (fabsf((float)batteryW) > 20.0f && calcA != 0.0f) {
        float r = fabsf(((float)batteryRawA * (scaleDetector.current == 10 ? 0.1f : 0.01f)) / calcA);
        if (r > 2.0f || r < 0.5f) suspect = true;
      }
      bat["current_suspect"] = suspect;
      bat["power_w"] = batteryW;                             // - charge, + discharge
      bat["temp_c"] = s16Celsius(b[0]);                      // 0x00B6
      bat["status"] = (b[7] <= 2) ? batStates[b[7]] : "unknown";  // 0x00BD
    }
    if (en) {
      bat["today_charge_kwh"] = en[0] * 0.1f;
      bat["today_discharge_kwh"] = en[1] * 0.1f;
      bat["total_charge_kwh"] = u32lo(&en[2]) * 0.1f;
      bat["total_discharge_kwh"] = u32lo(&en[4]) * 0.1f;
    }
  }

  // --- Grid ---
  if (okGrid || okPower || en || okBat) {
    JsonObject grid = root.createNestedObject("grid");
    if (okGrid) grid["voltage_v"] = g[0] * 0.1f;             // 0x0096
    if (en) {
      grid["freq_hz"] = en[9] * 0.01f;                       // 0x004F
      grid["today_import_kwh"] = en[6] * 0.1f;               // 0x004C
      grid["today_export_kwh"] = en[7] * 0.1f;               // 0x004D
      grid["total_import_kwh"] = (((uint32_t)en[10] << 16) | en[8]) * 0.1f;  // 0x004E + 0x0050
      grid["total_export_kwh"] = u32lo(&en[11]) * 0.1f;      // 0x0051..0x0052
    }
    if (okPower) {
      grid["power_w"] = gridRaw * scaleDetector.power;
      grid["ct_power_w"] = ctRaw * scaleDetector.power;
    }
    if (okBat) grid["relay"] = (b[12] & 0x01) != 0;          // 0x00C2
  }

  // --- Load ---
  if (okGrid || okPower || en) {
    JsonObject load = root.createNestedObject("load");
    if (okGrid) load["voltage_v"] = g[6] * 0.1f;             // 0x009C
    if (okPower) {
      load["power_w"] = loadRaw * scaleDetector.power;
      load["inverter_w"] = inverterW;
      load["gen_w"] = p[0];                                  // 0x00A6
    }
    if (en) load["today_kwh"] = en[14] * 0.1f;               // 0x0054
  }

  // --- Temperatures ---
  if (temps) {
    JsonObject temp = root.createNestedObject("temp");
    temp["dc_c"] = s16Celsius(temps[0]);    // 0x005A
    temp["ac_c"] = s16Celsius(temps[1]);    // 0x005B
  }

  // --- Alarms / faults ---
  if (al) {
    uint32_t alarmMask = ((uint32_t)al[1] << 16) | al[0];  // 0x0065..0x0066
    uint64_t faultMask = ((uint64_t)al[5] << 48) | ((uint64_t)al[4] << 32) |
                         ((uint32_t)al[3] << 16) | al[2];    // 0x0067..0x006A

    char maskBuf[32];
    if (alarmMask == 0) {
      root["alarm"] = "OK";
    } else {
      snprintf(maskBuf, sizeof(maskBuf), "0x%08lX", (unsigned long)alarmMask);
      root["alarm"] = maskBuf;
    }
    if (faultMask == 0) {
      root["fault"] = "OK";
    } else {
      snprintf(maskBuf, sizeof(maskBuf), "0x%08lX%08lX",
               (unsigned long)(faultMask >> 32), (unsigned long)(faultMask & 0xFFFFFFFFULL));
      root["fault"] = maskBuf;
    }
  }
  root["coarse_scale"] = scaleDetector.power;
  root["scale_confidence"] = scaleDetector.confidence();

  lastError = firstBlockError;                   // empty when every block read
  return true;
}

bool DeyeProtocol::readSettings(JsonDocument& out) {
  if (registerProfile != "deye_single_phase_hybrid_legacy_candidate") { lastError = "Настройки отключены: для выбранного профиля нет подтверждённой карты регистров"; return false; }
  if (!transport) {
    lastError = "No transport";
    return false;
  }
  if (!identified && !identifyInverter()) {
    return false;
  }

  // Settings live in 0x00CE..0x00F8; read in 16-register chunks.
  uint16_t s[43];
  if (!readBlock(REG_SETTINGS, 16, s)) return false;
  if (!readBlock(REG_SETTINGS + 16, 16, s + 16)) return false;
  if (!readBlock(REG_SETTINGS + 32, 11, s + 32)) return false;

  auto at = [](uint16_t addr) -> uint16_t { return addr - REG_SETTINGS; };

  JsonObject settings = out.to<JsonObject>().createNestedObject("settings");
  settings["work_mode_code"] = s[at(0x00F4)];
  static const char* modes[] = {"selling_first", "zero_export_to_load", "zero_export_to_ct"};
  uint16_t mode = s[at(0x00F4)];
  settings["work_mode"] = (mode <= 2) ? modes[mode] : "unknown";
  settings["energy_pattern"] = (s[at(0x00F3)] == 0) ? "battery_first" : "load_first";
  settings["grid_charge"] = s[at(0x00E8)] != 0;
  settings["generator_charge"] = s[at(0x00E7)] != 0;
  settings["max_charge_a"] = s[at(0x00D2)];
  settings["max_discharge_a"] = s[at(0x00D3)];
  settings["grid_charge_a"] = s[at(0x00E6)];
  settings["grid_charge_start_soc"] = s[at(0x00E5)];
  settings["shutdown_soc"] = s[at(0x00D9)];
  settings["restart_soc"] = s[at(0x00DA)];
  settings["zero_export_w"] = s[at(0x00CE)];
  settings["max_sell_w"] = s[at(0x00F5)];
  settings["tou_enabled"] = (s[at(0x00F8)] & 0x0001) != 0;
  settings["read_only"] = transport->getReadOnly();
  return true;
}

bool DeyeProtocol::writeRegisterWithVerify(uint16_t addr, uint16_t value, uint32_t verifyTimeoutMs) {
  if (registerProfile != "deye_single_phase_hybrid_legacy_candidate") { lastError = "Запись запрещена: выбранный профиль не имеет подтверждённой карты записи"; return false; }
  // Whitelist first, then rate limit: neither the server nor the web UI can
  // bypass this, and a rejected write never reaches the transport.
  String guardError;
  if (!WriteGuard::check(addr, value, guardError)) {
    lastError = guardError;
    WriteGuard::record(addr, value, false, guardError.c_str());
    return false;
  }
  if (!WriteGuard::allowRate(guardError)) {
    lastError = guardError;
    WriteGuard::record(addr, value, false, guardError.c_str());
    return false;
  }

  if (!writeU16(addr, value)) {
    lastError = transport ? transport->getLastError() : "No transport";
    WriteGuard::record(addr, value, false, lastError.c_str());
    return false;
  }

  uint32_t start = millis();
  uint32_t delayMs = 2000;  // Deye caches writes for 2-5 s

  while (millis() - start < verifyTimeoutMs) {
    vTaskDelay(pdMS_TO_TICKS(delayMs));

    uint16_t readBack;
    if (readU16(addr, readBack) && readBack == value) {
      WriteGuard::record(addr, value, true, "");
      return true;
    }
    delayMs = min(delayMs * 2, (uint32_t)5000);
  }

  lastError = "Write verification timeout (register not updated)";
  WriteGuard::record(addr, value, false, lastError.c_str());
  return false;
}

bool DeyeProtocol::setWorkMode(uint16_t mode) {
  return writeRegisterWithVerify(0x00F4, mode);
}

bool DeyeProtocol::setGridCharge(bool enable) {
  return writeRegisterWithVerify(0x00E8, enable ? 1 : 0);
}

bool DeyeProtocol::setMaxChargeCurrent(uint16_t amps) {
  return writeRegisterWithVerify(0x00D2, amps);
}

bool DeyeProtocol::setMaxDischargeCurrent(uint16_t amps) {
  return writeRegisterWithVerify(0x00D3, amps);
}

bool DeyeProtocol::setGridChargeCurrent(uint16_t amps) {
  return writeRegisterWithVerify(0x00E6, amps);
}
