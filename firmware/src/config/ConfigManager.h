#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

enum TransportMode {
  TRANSPORT_BLE = 0,
  TRANSPORT_WIFI_SOLARMAN = 1,
  TRANSPORT_RS485 = 2
};

struct Config {
  // WiFi (ESP32 connects to this AP)
  String wifi_ssid;
  String wifi_password;

  // Inverter transport
  TransportMode transport_mode = TRANSPORT_WIFI_SOLARMAN;
  uint8_t protocol_version = 0;          // 0 = old (Solarman V5 / Modbus), 1 = new (WiBLE BLE)
  String inverter_ip;                    // for Solarman V5
  uint32_t inverter_sn = 0;              // Serial Number for Solarman V5 header
  uint8_t modbus_slave_id = 1;           // Modbus slave ID (usually 1)
  uint16_t rs485_baud = 9600;            // RS-485 baud rate
  bool ble_keep_connected = false;       // true = persistent BLE connection
  String ble_mac;                        // BLE logger MAC address (optional, for direct connect)
  String ble_name;                       // BLE logger name prefix (e.g., "AP_" for auto-discovery)

  // Read-only mode: block all writes to inverter
  bool read_only = true;

  // MQTT / Server
  String mqtt_server;                    // host or IP
  uint16_t mqtt_port = 8883;             // 8883 (TLS) or 1883 (plain)
  bool mqtt_use_tls = true;              // verify server certificate
  String mqtt_client_id;                 // unique device ID (device_id)
  String mqtt_username;                  // username / client_id
  String mqtt_password;                  // password or API key

  // Polling
  uint16_t poll_interval_sec = 30;       // 5..300

  // Power scale: 0=auto, 1=1x, 10=10x (for LSW5 coarse scale)
  int power_scale = 0;

  // Local web access (optional)
  String web_username = "admin";
  String web_password = "admin";
};

class ConfigManager {
private:
  StaticJsonDocument<1536> config;
  bool provisioningMode = false;

  void setDefaults();
  bool validateConfig();
  String generateDeviceId();

public:
  void ensureDeviceId();
  ConfigManager();

  bool load();
  bool save(const Config& cfg);
  bool save(); // saves current internal config
  void startProvisioning();

  Config get() const;
  void set(const Config& cfg);

  // Individual getters (for backward compatibility)
  String getWiFiSSID() const { return config["wifi_ssid"] | ""; }
  String getWiFiPassword() const { return config["wifi_password"] | ""; }
  TransportMode getTransportMode() const { return TransportMode(config["transport_mode"] | TRANSPORT_BLE); }
  uint8_t getProtocolVersion() const { return config["protocol_version"] | 0; }
  String getInverterIP() const { return config["inverter_ip"] | ""; }
  uint32_t getInverterSN() const { return config["inverter_sn"] | 0; }
  uint8_t getModbusSlaveId() const { return config["modbus_slave_id"] | 1; }
  uint16_t getRs485Baud() const { return config["rs485_baud"] | 9600; }
  bool getBleKeepConnected() const { return config["ble_keep_connected"] | false; }
  String getBleMac() const { return config["ble_mac"] | ""; }
  String getBleName() const { return config["ble_name"] | "AP_"; }

  String getMqttServer() const { return config["mqtt_server"] | ""; }
  uint16_t getMqttPort() const { return config["mqtt_port"] | 1883; }
  bool getMqttUseTls() const { return config["mqtt_use_tls"] | false; }
  String getMqttClientId() const { return config["mqtt_client_id"] | "deye-001"; }
  String getMqttUsername() const { return config["mqtt_username"] | ""; }
  String getMqttPassword() const { return config["mqtt_password"] | ""; }

  uint16_t getPollIntervalSec() const { return config["poll_interval_sec"] | 30; }
  int getPowerScale() const { return config["power_scale"] | 0; }

  String getWebUsername() const { return config["web_username"] | "admin"; }
  String getWebPassword() const { return config["web_password"] | "admin"; }

  bool getReadOnly() const { return config["read_only"] | true; }

  bool isProvisioningMode() const { return provisioningMode; }
  void setProvisioningMode(bool mode) { provisioningMode = mode; }

  // Safe getters/setters that don't clear the internal JSON document
  String getWiFiSSIDSafe() const;
  void setWiFiSSID(const String& ssid);
};