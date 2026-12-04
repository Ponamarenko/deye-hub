#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "../config/ConfigManager.h"

class DeyeProtocol {
private:
  ConfigManager& config;
  
  // Буферы для данных
  StaticJsonDocument<2048> telemetryData;
  StaticJsonDocument<1024> settingsData;
  
  // Внутренние состояния
  uint32_t inverterSn;
  String inverterModel;
  
public:
  DeyeProtocol(ConfigManager& config);
  
  // Основные методы
  bool readTelemetry();
  bool readSettings();
  bool writeSettings(const String& setting, const JsonVariant& value);
  
  // Доступ к данным
  const JsonDocument& getTelemetry() const { return telemetryData; }
  const JsonDocument& getSettings() const { return settingsData; }
  
  // Вспомогательные методы
  uint32_t getInverterSN() const { return inverterSn; }
  String getInverterModel() const { return inverterModel; }
  bool isInverterIdentified() const { return inverterSn != 0; }
  
private:
  // Чтение идентификации
  bool readIdentity();
  
  // Чтение регистров телеметрии
  bool readPVRegisters();
  bool readBatteryRegisters();
  bool readGridRegisters();
  bool readLoadRegisters();
  bool readTempRegisters();
  
  // Чтение регистров настроек
  bool readWorkModeRegister();
  bool readTimeOfUseRegisters();
  bool readCurrentLimitsRegisters();
  
  // Запись регистров
  bool writeMultipleRegisters(uint16_t startAddr, const uint16_t* values, uint16_t count);
  
  // Вспомогательные функции
  uint32_t readU32Register(uint16_t addr);
  float readFloatRegister(uint16_t addr);
  bool readHoldingRegisters(uint16_t startAddr, uint16_t count, uint16_t* buffer);
};