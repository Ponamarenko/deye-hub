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
  if (cycleDeadlineMs && (int32_t)(millis() - cycleDeadlineMs) >= 0) {
    lastError = "Poll cycle timeout (60s)";
    return false;
  }
  transport->setCycleDeadlineMs(cycleDeadlineMs);
  if (!transport->readHoldingRegisters(addr, count, out, count)) {
    lastError = transport->getLastError();
    return false;
  }
  return true;
}

// Reads a block wider than one request allows (BLE: 16 regs) by splitting it
// at the transport's limit. Used by the SG04LP3 map, whose blocks are 40..59
// registers. A failed chunk fails the whole block so the caller can cache the
// last complete copy instead of publishing a half-filled snapshot.
bool DeyeProtocol::readBlockChunked(uint16_t addr, uint16_t count, uint16_t* out) {
  if (!transport) {
    lastError = "No transport";
    return false;
  }
  const uint16_t maxChunk = transport->maxBlockRegisters();
  uint16_t done = 0;
  while (done < count) {
    const uint16_t room = (uint16_t)(count - done);
    const uint16_t chunk = (room < maxChunk) ? room : maxChunk;
    if (!readBlock(addr + done, chunk, out + done)) return false;
    done += chunk;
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
  (void)addr;
  (void)value;
  // Production firmware is absolutely read-only. This must not reach any
  // transport, regardless of configuration or transport state.
  lastError = "WRITE BLOCKED (read_only)";
  Serial.println("DeyeProtocol: WRITE BLOCKED (read_only)");
  return false;
}

// A factory serial is 8..10 ASCII letters/digits. Anything else is a stale or
// cached reply to a different block, not an identity.
static bool plausibleInverterSerial(const String& s) {
  if (s.length() < 8 || s.length() > 10) return false;
  for (size_t i = 0; i < s.length(); i++) {
    if (!isAlphaNumeric(s[i])) return false;
  }
  return true;
}

bool DeyeProtocol::identifyInverter() {
  if (!transport) {
    lastError = "No transport";
    return false;
  }

  // Identity by serial first: it is the one block every tested logger answers
  // reliably. The serial is accepted only when it looks like a serial AND two
  // consecutive reads agree; otherwise `identified` stays false and the next
  // cycle tries again (it used to latch the first reply, junk included).
  auto readSerial = [&](String& out) -> bool {
    uint16_t snRegs[5];
    if (!readBlock(REG_SERIAL, 5, snRegs)) return false;
    String t;
    for (int i = 0; i < 5; i++) {
      const char hi = (char)(snRegs[i] >> 8);
      const char lo = (char)(snRegs[i] & 0xFF);
      if (hi >= 0x20 && hi < 0x7F) t += hi;
      if (lo >= 0x20 && lo < 0x7F) t += lo;
    }
    t.trim();
    out = t;
    return true;
  };

  String first, second;
  bool confirmed = false;
  for (int attempt = 0; attempt < 3 && !confirmed; attempt++) {
    if (!readSerial(first)) {
      lastError = "Failed to read serial: " + lastError;
      return false;
    }
    if (!plausibleInverterSerial(first)) {
      lastError = "Implausible inverter serial '" + first + "' (stale reply?)";
      vTaskDelay(pdMS_TO_TICKS(300));
      continue;
    }
    if (!readSerial(second)) {
      lastError = "Failed to re-read serial: " + lastError;
      return false;
    }
    if (second == first) {
      confirmed = true;
    } else {
      lastError = "Inverter serial unstable: '" + first + "' vs '" + second + "'";
      vTaskDelay(pdMS_TO_TICKS(300));
    }
  }
  if (!confirmed) return false;

  // Device type is informational; a failure here must not abort the cycle.
  uint16_t type = 0;
  if (readBlock(REG_DEVICE_TYPE, 1, &type)) {
    deviceType = type;
  }

  serialNumber = first;
  bool numeric = true;
  for (size_t i = 0; i < first.length(); i++) {
    if (!isDigit(first[i])) { numeric = false; break; }
  }
  inverterSN = numeric ? (uint32_t)strtoul(first.c_str(), nullptr, 10) : 0;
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
// Exact AM3 map is not officially confirmed; power/current values use the
// legacy blocks (166..178, 182..194) with the shared scale detector instead
// of assuming a scale. Contiguous FC03 blocks reduce bus occupancy while
// keeping the three-MPPT LP1 layout within the known ranges.
bool DeyeProtocol::readSg02FamilyTelemetry(JsonDocument& out, bool includeSlow) {
  uint16_t battery[13] = {0};      // 182..194: temp, voltage, SOC, reserved, PV1..3 power, status, power, current, relay
  uint16_t power[13] = {0};        // 166..178: gen, grid, CT, inverter, load (legacy LP1 power block)
  uint16_t pv[7] = {0};            // 108..114: daily energy, PV1..PV3 V/A
  uint16_t gridV = 0, status = 0, energy[2] = {0, 0};
  uint16_t meters[17] = {0};       // 70..86: battery/grid/load energy counters
  const bool batteryOk = readBlock(182, 13, battery);
  const bool powerOk = readBlock(166, 13, power);
  const bool pvOk = readBlock(108, 7, pv);
  const bool gridOk = readU16(150, gridV);
  const bool statusOk = readU16(59, status);
  if (batteryOk && battery[0] >= 600 && battery[0] <= 2200) {
    cachedSg02BatteryTemp = battery[0];
    haveSg02BatteryTemp = true;
  }
  bool totalReadOk = false, metersReadOk = false;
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
  }
  // Per-register reads confirmed valid by register_scan.json:
  uint16_t battRatedVoltage = 0, battRatedCapacity = 0, battMaxVoltage = 0, battMinVoltage = 0;
  uint16_t pv3V = 0, pv3A = 0, pv3W = 0, pv4V = 0, pv4A = 0, pv4W = 0;
  uint16_t battSoh = 0; uint32_t battCycles = 0;
  bool regsOk = true;
  if (includeSlow && regsOk) {
    regsOk = readU16(0x0128, battRatedVoltage) && readU16(0x0129, battRatedCapacity) &&
             readU16(0x012A, battMaxVoltage) && readU16(0x012B, battMinVoltage) &&
             readU16(0x0130, pv3V) && readU16(0x0131, pv3A) && readU16(0x0132, pv3W) &&
             readU16(0x0133, pv4V) && readU16(0x0134, pv4A) && readU16(0x0135, pv4W) &&
             readU16(0x0140, battSoh) && readU32(0x0141, battCycles);
    lastBlocksTotal += 12;
    lastBlocksOk += (uint8_t)regsOk ? 12 : 0;
  }
  lastBlocksOk = (uint8_t)batteryOk + (uint8_t)powerOk + (uint8_t)pvOk + (uint8_t)gridOk +
                 (uint8_t)statusOk + (uint8_t)totalReadOk + (uint8_t)metersReadOk;
  lastBlocksOk += (uint8_t)regsOk ? 12 : 0;
  lastPartial = lastBlocksOk < lastBlocksTotal;
  if (!lastBlocksOk) {
    lastError = transport ? transport->getLastError() : "No transport";
    return false;
  }

  // Power/current scale handling shared with the legacy profile: the same
  // detector (energy-balance voting, manual override from config) scales
  // grid/CT/load power and battery current. Battery power itself is 1 W/LSB.
  int32_t gridRaw = 0, ctRaw = 0, inverterW = 0, loadRaw = 0, batteryW = 0, batteryRawA = 0;
  float batteryV = 0.0f;
  if (powerOk) {
    gridRaw = (int16_t)power[3];    // 0x00A9
    ctRaw = (int16_t)power[6];      // 0x00AC
    inverterW = (int16_t)power[9];  // 0x00AF
    loadRaw = (int16_t)power[12];   // 0x00B2
  }
  if (batteryOk) {
    batteryW = (int16_t)battery[8];     // 0x00BE
    batteryRawA = (int16_t)battery[9];  // 0x00BF
    batteryV = battery[1] * 0.01f;      // 0x00B7
  }
  {
    scale::CycleInput ci;
    ci.allBlocks = powerOk && batteryOk;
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
      Preferences prefs;
      if (prefs.begin("deye-scale", false)) {
        prefs.putUChar("power", scaleDetector.power);
        prefs.putUChar("current", scaleDetector.current);
        prefs.end();
      }
    }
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
    static const char* batStates[] = {"charge", "standby", "discharge"};
    JsonObject bat = root.createNestedObject("battery");
    if (batteryOk) {
      bat["voltage_v"] = battery[1] * 0.01f;
      if (battery[2] <= 100) bat["soc"] = battery[2];
      bat["power_w"] = batteryW;                             // - charge, + discharge
      bat["current_a"] = (float)batteryRawA * (scaleDetector.current == 10 ? 0.1f : 0.01f);
      bat["status"] = (battery[7] <= 2) ? batStates[battery[7]] : "unknown";  // 0x00BD (provisional mapping, see docs)
      bat["status_raw"] = battery[7];                                        // 0x00BD raw word, no interpretation
    }
    if (haveSg02BatteryTemp) bat["temperature_c"] = s16Celsius(cachedSg02BatteryTemp);
    if (haveSg02Meters) {
      bat["charge_today_kwh"] = cachedSg02Meters[0] * 0.1f;
      bat["discharge_today_kwh"] = cachedSg02Meters[1] * 0.1f;
      bat["charge_total_kwh"] = u32lo(&cachedSg02Meters[2]) * 0.1f;
      bat["discharge_total_kwh"] = u32lo(&cachedSg02Meters[4]) * 0.1f;
    }
    if (regsOk) {
      bat["rated_voltage"] = battRatedVoltage * 1.0f;
      bat["rated_capacity"] = battRatedCapacity * 1.0f;
      bat["max_voltage"] = battMaxVoltage * 1.0f;
      bat["min_voltage"] = battMinVoltage * 1.0f;
      bat["soh"] = battSoh * 1.0f;
      bat["cycles"] = (double)battCycles;
    }
  }
  if (pvOk || haveSg02PvTotal) {
    JsonObject solar = root.createNestedObject("pv");
    if (pvOk) {
      solar["today_kwh"] = pv[0] * 0.1f;
      solar["pv1_v"] = pv[1] * 0.1f;
      solar["pv1_a"] = pv[2] * 0.1f;
      solar["pv3_v"] = pv[5] * 0.1f;
      solar["pv2_v"] = pv[3] * 0.1f;
      solar["pv2_a"] = pv[4] * 0.1f;
      solar["pv3_a"] = pv[6] * 0.1f;
      if (regsOk) {
        solar["pv4_v"] = pv4V * 0.1f;
        solar["pv4_a"] = pv4A * 0.1f;
      }
    }
    if (batteryOk) {
      solar["pv1_w"] = battery[4];
      solar["pv2_w"] = battery[5];
      solar["pv3_w"] = battery[6];
    }
    if (regsOk) {
      solar["pv3_w"] = pv3W * 1.0f;
      solar["pv4_w"] = pv4W * 1.0f;
    }
    if (haveSg02PvTotal) solar["total_kwh"] = u32lo(cachedSg02PvTotal) * 0.1f;
  }
  if (gridOk || powerOk || haveSg02Meters) {
    JsonObject grid = root.createNestedObject("grid");
    if (gridOk) grid["voltage_v"] = gridV * 0.1f;
    if (powerOk) {
      grid["power_w"] = gridRaw * scaleDetector.power;
      grid["ct_power_w"] = ctRaw * scaleDetector.power;
    }
    if (batteryOk) grid["relay"] = (battery[12] & 0x01) != 0;  // 0x00C2
    if (haveSg02Meters) {
      grid["import_today_kwh"] = cachedSg02Meters[6] * 0.1f;
      grid["export_today_kwh"] = cachedSg02Meters[7] * 0.1f;
    }
  }
  if (powerOk || haveSg02Meters) {
    JsonObject load = root.createNestedObject("load");
    if (powerOk) {
      load["power_w"] = loadRaw * scaleDetector.power;
      load["inverter_w"] = inverterW;
      load["gen_w"] = power[0];  // 0x00A6
    }
    if (haveSg02Meters) {
      load["today_kwh"] = cachedSg02Meters[14] * 0.1f;
      load["total_kwh"] = u32lo(&cachedSg02Meters[15]) * 0.1f;
    }
  }
  lastError = "";
  return true;
}

bool DeyeProtocol::readSg04Lp3Telemetry(JsonDocument& out, bool includeSlow) {
  // Three-phase LV map (SG04LP3 / SG05LP3). Addresses are decimal and follow
  // FMDHET/deye-inverter-modbus-master: HOT 586..638, COLD 500..558,
  // COLD2 644..683. Values are published as-is (W, V, A); no write registers
  // are exposed here, so the profile stays read-only regardless of read_only.
  uint16_t hot[REG_LP3_HOT_COUNT];
  uint16_t cold[REG_LP3_COLD_COUNT];
  uint16_t cold2[REG_LP3_COLD2_COUNT];

  const bool okHot = readBlockChunked(REG_LP3_HOT, REG_LP3_HOT_COUNT, hot);
  bool okCold = false, okCold2 = false;
  if (includeSlow) {
    okCold = readBlockChunked(REG_LP3_COLD, REG_LP3_COLD_COUNT, cold);
    if (okCold) {
      memcpy(cachedLp3Cold, cold, sizeof(cold));
      haveLp3Cold = true;
    }
    okCold2 = readBlockChunked(REG_LP3_COLD2, REG_LP3_COLD2_COUNT, cold2);
    if (okCold2) {
      memcpy(cachedLp3Cold2, cold2, sizeof(cold2));
      haveLp3Cold2 = true;
    }
  }
  const uint16_t* c  = haveLp3Cold ? cachedLp3Cold : nullptr;
  const uint16_t* c2 = haveLp3Cold2 ? cachedLp3Cold2 : nullptr;

  lastBlocksTotal = includeSlow ? 3 : 1;
  lastBlocksOk = (uint8_t)okHot + (uint8_t)(includeSlow && okCold) +
                 (uint8_t)(includeSlow && okCold2);
  lastPartial = lastBlocksOk < lastBlocksTotal;
  if (!okHot && !c && !c2) {
    lastError = transport ? transport->getLastError() : "No transport";
    return false;
  }

  auto u16 = [](uint16_t v) { return v; };
  auto s16 = [](uint16_t v) { return (int16_t)v; };
  // Offsets are relative to each block start.
  auto H = [&](uint16_t addr) -> uint16_t { return hot[addr - REG_LP3_HOT]; };
  auto C = [&](uint16_t addr) -> uint16_t { return c[addr - REG_LP3_COLD]; };
  auto C2 = [&](uint16_t addr) -> uint16_t { return c2[addr - REG_LP3_COLD2]; };

  JsonObject root = out.to<JsonObject>();
  root["ts"] = (uint32_t)time(nullptr);
  root["inverter_sn"] = inverterSN;
  root["serial"] = serialNumber;
  root["device_type"] = deviceType;
  root["profile_id"] = "deye_sg04lp3_lv_readonly";
  root["profile_status"] = "read_only_independent_source";
  root["profile_note"] = "SG04LP3/SG05LP3 three-phase LV; запись не поддерживается";
  root["partial"] = lastPartial;
  root["blocks_ok"] = lastBlocksOk;
  root["blocks_total"] = lastBlocksTotal;

  static const char* states[] = {"standby", "self_test", "normal", "alarm", "fault"};
  if (c) {
    const uint16_t run = C(500);
    root["state_code"] = run;
    root["state"] = (run <= 4) ? states[run] : "unknown";
  }

  // --- PV (power and V/A live in COLD2, daily/total energy in COLD) ---
  if (c2 || c) {
    JsonObject pv = root.createNestedObject("pv");
    if (c2) {
      pv["pv1_w"] = u16(C2(672));
      pv["pv2_w"] = u16(C2(673));
      pv["pv1_v"] = C2(676) * 0.1f;
      pv["pv1_a"] = C2(677) * 0.1f;
      pv["pv2_v"] = C2(678) * 0.1f;
      pv["pv2_a"] = C2(679) * 0.1f;
      pv["power_w"] = (uint32_t)C2(672) + (uint32_t)C2(673);
    }
    if (c) {
      pv["today_kwh"] = u16(C(529)) * 0.1f;
      pv["total_kwh"] = u32lo(&c[534 - REG_LP3_COLD]) * 0.1f;
    }
  }

  // --- Battery (all live values in HOT; counters in COLD) ---
  if (okHot || c) {
    JsonObject bat = root.createNestedObject("battery");
    if (okHot) {
      bat["soc"] = u16(H(588));
      bat["voltage_v"] = H(587) * 0.01f;
      bat["current_a"] = s16(H(591)) * 0.02f;   // LV: 0.02 A/LSB
      bat["power_w"] = s16(H(590));             // - charge, + discharge
      bat["temp_c"] = s16Celsius(H(586));
    }
    if (c) {
      bat["today_charge_kwh"] = u16(C(514)) * 0.1f;
      bat["today_discharge_kwh"] = u16(C(515)) * 0.1f;
      bat["total_charge_kwh"] = u32lo(&c[516 - REG_LP3_COLD]) * 0.1f;
      bat["total_discharge_kwh"] = u32lo(&c[518 - REG_LP3_COLD]) * 0.1f;
    }
  }

  // --- Grid / CT / relay ---
  if (okHot || c) {
    JsonObject grid = root.createNestedObject("grid");
    if (okHot) {
      grid["voltage_l1_v"] = H(598) * 0.1f;
      grid["voltage_l2_v"] = H(599) * 0.1f;
      grid["voltage_l3_v"] = H(600) * 0.1f;
      grid["freq_hz"] = H(609) * 0.01f;
      grid["ct_power_l1_w"] = s16(H(616));
      grid["ct_power_l2_w"] = s16(H(617));
      grid["ct_power_l3_w"] = s16(H(618));
      grid["ct_power_w"] = s16(H(619));
      grid["power_l1_w"] = s16(H(622));
      grid["power_l2_w"] = s16(H(623));
      grid["power_l3_w"] = s16(H(624));
      grid["power_w"] = s16(H(625));
    }
    if (c) {
      grid["today_import_kwh"] = u16(C(520)) * 0.1f;
      grid["today_export_kwh"] = u16(C(521)) * 0.1f;
      grid["total_import_kwh"] = u32lo(&c[522 - REG_LP3_COLD]) * 0.1f;
      grid["total_export_kwh"] = u32lo(&c[524 - REG_LP3_COLD]) * 0.1f;
      const uint16_t relay = C(552);
      grid["relay_raw"] = relay;
      grid["relay"] = (relay & 0x04) != 0;      // Bit2 = grid relay on LP3
    }
  }

  // --- Load / inverter output ---
  if (okHot || c2 || c) {
    JsonObject load = root.createNestedObject("load");
    if (c2) {
      load["voltage_l1_v"] = C2(644) * 0.1f;
      load["voltage_l2_v"] = C2(645) * 0.1f;
      load["voltage_l3_v"] = C2(646) * 0.1f;
      load["power_l1_w"] = s16(C2(650));
      load["power_l2_w"] = s16(C2(651));
      load["power_l3_w"] = s16(C2(652));
      load["power_w"] = s16(C2(653));
      load["freq_hz"] = C2(655) * 0.01f;
    }
    if (okHot) {
      load["inverter_w"] = s16(H(636));
      load["inverter_l1_w"] = s16(H(633));
      load["inverter_l2_w"] = s16(H(634));
      load["inverter_l3_w"] = s16(H(635));
    }
    if (c) load["today_kwh"] = u16(C(526)) * 0.1f;
  }

  if (c) {
    JsonObject temp = root.createNestedObject("temp");
    temp["dc_c"] = s16Celsius(C(540));
    temp["ac_c"] = s16Celsius(C(541));

    const uint16_t f1 = C(555), f2 = C(556), f3 = C(557), f4 = C(558);
    char maskBuf[24];
    if (!(f1 | f2 | f3 | f4)) {
      root["fault"] = "OK";
    } else {
      snprintf(maskBuf, sizeof(maskBuf), "0x%04X%04X%04X%04X",
               (unsigned)f1, (unsigned)f2, (unsigned)f3, (unsigned)f4);
      root["fault"] = maskBuf;
    }
  }

  root["coarse_scale"] = 1;
  root["scale_confidence"] = "map_fixed";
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
  if (registerProfile == "deye_sg04lp3_lv_readonly") return readSg04Lp3Telemetry(out, includeSlow);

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
      bat["status"] = (b[7] <= 2) ? batStates[b[7]] : "unknown";  // 0x00BD (provisional mapping, see docs)
      bat["status_raw"] = b[7];                                  // 0x00BD raw word, no interpretation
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
