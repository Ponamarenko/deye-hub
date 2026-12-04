#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

enum TransportMode {
  TRANSPORT_BLE,
  TRANSPORT_WIFI_SOLARMAN,
  TRANSPORT_RS485
};

class ConfigManager {
private:
  StaticJsonDocument<512> config;
  bool provisioningMode;
  
public:
  ConfigManager();
  
  bool load();
  bool save();
  void startProvisioning();
  
  // Getters
  String getWiFiSSID() const { return config["wifi_ssid"] | ""; }
  String getWiFiPassword() const { return config["wifi_password"] | ""; }
  TransportMode getTransportMode() const { 
    return TransportMode(config["transport_mode"] | TRANSPORT_BLE); 
  }
  String getBleMac() const { return config["ble_mac"] | ""; }
  String getBleName() const { return config["ble_name"] | ""; }
  bool getBleKeepConnected() const { return config["ble_keep_connected"] | false; }
  String getSolarmanIp() const { return config["solarman_ip"] | ""; }
  uint32_t getSolarmanSn() const { return config["solarman_sn"] | 0; }
  uint8_t getModbusSlaveId() const { return config["modbus_slave_id"] | 1; }
  uint16_t getRs485Baud() const { return config["rs485_baud"] | 9600; }
  uint16_t getPollIntervalSec() const { return config["poll_interval_sec"] | 30; }
  
  String getMqttServer() const { return config["mqtt_server"] | "mqtt.example.com"; }
  uint16_t getMqttPort() const { return config["mqtt_port"] | 8883; }
  String getMqttUsername() const { return config["mqtt_username"] | ""; }
  String getMqttPassword() const { return config["mqtt_password"] | ""; }
  String getDeviceId() const { return config["device_id"] | "deye-001"; }
  
  // Setters
  void setWiFiSSID(const String& ssid) { config["wifi_ssid"] = ssid; }
  void setWiFiPassword(const String& password) { config["wifi_password"] = password; }
  void setTransportMode(TransportMode mode) { config["transport_mode"] = mode; }
  void setBleMac(const String& mac) { config["ble_mac"] = mac; }
  void setBleName(const String& name) { config["ble_name"] = name; }
  void setBleKeepConnected(bool keep) { config["ble_keep_connected"] = keep; }
  void setSolarmanIp(const String& ip) { config["solarman_ip"] = ip; }
  void setSolarmanSn(uint32_t sn) { config["solarman_sn"] = sn; }
  void setModbusSlaveId(uint8_t id) { config["modbus_slave_id"] = id; }
  void setRs485Baud(uint16_t baud) { config["rs485_baud"] = baud; }
  void setPollIntervalSec(uint16_t interval) { config["poll_interval_sec"] = interval; }
  
  void setMqttServer(const String& server) { config["mqtt_server"] = server; }
  void setMqttPort(uint16_t port) { config["mqtt_port"] = port; }
  void setMqttUsername(const String& username) { config["mqtt_username"] = username; }
  void setMqttPassword(const String& password) { config["mqtt_password"] = password; }
  void setDeviceId(const String& id) { config["device_id"] = id; }
  
  bool isProvisioningMode() const { return provisioningMode; }
};