#include "DeyeProtocol.h"

DeyeProtocol::DeyeProtocol(ConfigManager& config) : config(config) {
  inverterSn = 0;
  inverterModel = "";
}

bool DeyeProtocol::readIdentity() {
  // Чтение типа устройства (0x0000)
  uint16_t deviceType = readU32Register(0x0000);
  if (deviceType == 0) {
    Serial.println("Failed to read device type");
    return false;
  }
  
  // Чтение серийного номера (0x0003-0x0007)
  inverterSn = readU32Register(0x0003);
  if (inverterSn == 0) {
    Serial.println("Failed to read serial number");
    return false;
  }
  
  // Сохранение модели
  inverterModel = "Deye-" + String(deviceType, HEX);
  
  Serial.printf("Inverter identified: SN=%lu, Model=%s\n", inverterSn, inverterModel.c_str());
  return true;
}

bool DeyeProtocol::readTelemetry() {
  if (!isInverterIdentified() && !readIdentity()) {
    return false;
  }
  
  bool success = true;
  
  // Чтение блоков телеметрии
  success &= readPVRegisters();
  success &= readBatteryRegisters();
  success &= readGridRegisters();
  success &= readLoadRegisters();
  success &= readTempRegisters();
  
  if (success) {
    telemetryData["ts"] = millis() / 1000;
    telemetryData["inverter_sn"] = inverterSn;
    telemetryData["state"] = "normal";
    telemetryData["alarm"] = "OK";
    telemetryData["fault"] = "OK";
  }
  
  return success;
}

bool DeyeProtocol::readSettings() {
  if (!isInverterIdentified()) {
    return false;
  }
  
  bool success = true;
  
  success &= readWorkModeRegister();
  success &= readTimeOfUseRegisters();
  success &= readCurrentLimitsRegisters();
  
  if (success) {
    settingsData["last_updated"] = millis() / 1000;
  }
  
  return success;
}

bool DeyeProtocol::readPVRegisters() {
  uint16_t regs[8];
  
  // PV1 данные (0x0000-0x0007)
  if (!readHoldingRegisters(0x0000, 8, regs)) {
    return false;
  }
  
  telemetryData["pv"]["pv1_w"] = regs[0];
  telemetryData["pv"]["pv1_v"] = regs[1] / 10.0;
  telemetryData["pv"]["pv1_a"] = regs[2] / 10.0;
  telemetryData["pv"]["today_kwh"] = regs[3] / 100.0;
  telemetryData["pv"]["total_kwh"] = regs[4] / 100.0;
  
  // PV2 данные (0x0008-0x000F)
  if (!readHoldingRegisters(0x0008, 8, regs)) {
    return false;
  }
  
  telemetryData["pv"]["pv2_w"] = regs[0];
  telemetryData["pv"]["pv2_v"] = regs[1] / 10.0;
  telemetryData["pv"]["pv2_a"] = regs[2] / 10.0;
  
  return true;
}

bool DeyeProtocol::readBatteryRegisters() {
  uint16_t regs[8];
  
  // Батарея (0x0100-0x0107)
  if (!readHoldingRegisters(0x0100, 8, regs)) {
    return false;
  }
  
  telemetryData["battery"]["soc"] = regs[0];
  telemetryData["battery"]["voltage_v"] = regs[1] / 10.0;
  telemetryData["battery"]["current_a"] = (int16_t)regs[2] / 10.0;
  telemetryData["battery"]["power_w"] = (int16_t)regs[3];
  telemetryData["battery"]["temp_c"] = regs[4] / 10.0;
  telemetryData["battery"]["today_charge_kwh"] = regs[5] / 100.0;
  telemetryData["battery"]["today_discharge_kwh"] = regs[6] / 100.0;
  
  return true;
}

bool DeyeProtocol::readGridRegisters() {
  uint16_t regs[8];
  
  // Сеть (0x0200-0x0207)
  if (!readHoldingRegisters(0x0200, 8, regs)) {
    return false;
  }
  
  telemetryData["grid"]["voltage_v"] = regs[0] / 10.0;
  telemetryData["grid"]["freq_hz"] = regs[1] / 100.0;
  telemetryData["grid"]["power_w"] = (int16_t)regs[2];
  telemetryData["grid"]["ct_power_w"] = (int16_t)regs[3];
  telemetryData["grid"]["relay"] = regs[4] != 0;
  telemetryData["grid"]["today_import_kwh"] = regs[5] / 100.0;
  telemetryData["grid"]["today_export_kwh"] = regs[6] / 100.0;
  
  return true;
}

bool DeyeProtocol::readLoadRegisters() {
  uint16_t regs[4];
  
  // Нагрузка (0x0300-0x0303)
  if (!readHoldingRegisters(0x0300, 4, regs)) {
    return false;
  }
  
  telemetryData["load"]["power_w"] = regs[0];
  telemetryData["load"]["inverter_w"] = regs[1];
  telemetryData["load"]["today_kwh"] = regs[2] / 100.0;
  
  return true;
}

bool DeyeProtocol::readTempRegisters() {
  uint16_t regs[2];
  
  // Температуры (0x0400-0x0401)
  if (!readHoldingRegisters(0x0400, 2, regs)) {
    return false;
  }
  
  telemetryData["temp"]["dc_c"] = regs[0] / 10.0;
  telemetryData["temp"]["ac_c"] = regs[1] / 10.0;
  
  return true;
}

bool DeyeProtocol::readWorkModeRegister() {
  uint16_t workMode = readU32Register(0x0500);
  if (workMode == 0) return false;
  
  const char* modes[] = {"unknown", "using_pv", "using_battery", "using_grid", "save_battery", "load_first", "zero_export"};
  if (workMode < 7) {
    settingsData["work_mode"] = modes[workMode];
  } else {
    settingsData["work_mode"] = "unknown";
  }
  
  return true;
}

uint32_t DeyeProtocol::readU32Register(uint16_t addr) {
  uint16_t regs[2];
  if (!readHoldingRegisters(addr, 2, regs)) {
    return 0;
  }
  
  // Low word first (little-endian)
  return (uint32_t)regs[0] | ((uint32_t)regs[1] << 16);
}

float DeyeProtocol::readFloatRegister(uint16_t addr) {
  uint32_t value = readU32Register(addr);
  return *(float*)&value;
}

bool DeyeProtocol::readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* buffer) {
  // TODO: Реализация чтения регистров через текущий транспорт
  // Временная заглушка
  for (int i = 0; i < count; i++) {
    buffer[i] = 0;
  }
  return true;
}

bool DeyeProtocol::writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count) {
  // TODO: Реализация записи регистров через текущий транспорт
  return false;
}