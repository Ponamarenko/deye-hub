#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <NimBLEDevice.h>
#include <HardwareSerial.h>
#include "../config/ConfigManager.h"
#include "../protocol/DeyeProtocol.h"

class TransportManager {
private:
  ConfigManager& config;
  TransportMode currentMode;
  
  // BLE
  NimBLEClient* bleClient;
  bool bleConnected;
  
  // WiFi Solarman
  WiFiClient solarmanClient;
  bool solarmanConnected;
  
  // RS-485
  HardwareSerial rs485Serial;
  bool rs485Connected;
  
  // Протокол
  DeyeProtocol protocol;
  
  // Таймеры
  unsigned long lastPollTime;
  unsigned long lastSettingsTime;
  
public:
  TransportManager(ConfigManager& config);
  ~TransportManager();
  
  void initialize(TransportMode mode, const String& bleMac, const String& solarmanIp, uint8_t modbusSlaveId);
  void processMQTTCommands(PubSubClient& mqtt);
  void pollInverter();
  
  bool isConnected() const;
  TransportMode getCurrentMode() const { return currentMode; }
  
private:
  bool connectBLE(const String& mac);
  bool connectSolarman(const String& ip);
  bool connectRS485(uint8_t slaveId, uint16_t baud);
  
  void disconnectBLE();
  void disconnectSolarman();
  void disconnectRS485();
  
  void handleMQTTCommand(const String& topic, const String& payload);
};