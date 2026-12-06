#include "ConfigManager.h"

ConfigManager::ConfigManager() {
  setDefaults();
}

void ConfigManager::setDefaults() {
  config.clear();
  config["wifi_ssid"] = "";
  config["wifi_password"] = "";
  config["transport_mode"] = TRANSPORT_BLE;
  config["protocol_version"] = 0;
  config["inverter_ip"] = "";
  config["inverter_sn"] = 0;
  config["modbus_slave_id"] = 1;
  config["rs485_baud"] = 9600;
  config["ble_keep_connected"] = false;
  config["ble_mac"] = "";
  config["ble_name"] = "AP_";
  config["mqtt_server"] = "";
  config["mqtt_port"] = 1883;
  config["mqtt_use_tls"] = false;
  config["mqtt_client_id"] = "deye-001";
  config["mqtt_username"] = "";
  config["mqtt_password"] = "";
  config["poll_interval_sec"] = 30;
  config["web_username"] = "admin";
  config["web_password"] = "admin";
}

bool ConfigManager::validateConfig() {
  // Minimal validation: allow WiFi-only setup. Other fields can be configured later.
  if (config["wifi_ssid"].isNull() || config["wifi_ssid"].as<String>().isEmpty()) {
    Serial.println("Config validation failed: wifi_ssid is empty");
    return false;
  }
  uint16_t port = config["mqtt_port"] | 1883;
  if (port < 1 || port > 65535) {
    Serial.println("Config validation failed: invalid mqtt_port");
    return false;
  }
  if (config["mqtt_client_id"].isNull() || config["mqtt_client_id"].as<String>().isEmpty()) {
    Serial.println("Config validation failed: mqtt_client_id is empty");
    return false;
  }
  uint16_t interval = config["poll_interval_sec"] | 30;
  if (interval < 5 || interval > 300) {
    Serial.println("Config validation failed: poll_interval_sec out of range (5-300)");
    return false;
  }
  return true;
}

bool ConfigManager::load() {
  Serial.println("ConfigManager::load: start");
  bool exists = LittleFS.exists("/config.json");
  Serial.printf("ConfigManager::load: LittleFS.exists(/config.json)=%d\n", exists ? 1 : 0);
  File file = LittleFS.open("/config.json", "r");
  if (!file) {
    Serial.println("ConfigManager::load: No config file found, using defaults");
    setDefaults();
    return false;
  }

  size_t size = file.size();
  Serial.printf("ConfigManager::load: file size=%d\n", size);
  if (size == 0 || size > 4096) {
    Serial.println("Config file size invalid");
    file.close();
    return false;
  }

  std::unique_ptr<char[]> buf(new char[size]);
  file.readBytes(buf.get(), size);
  file.close();

  Serial.printf("ConfigManager::load: raw content: %.*s\n", size, buf.get());

  DeserializationError error = deserializeJson(config, buf.get());
  if (error) {
    Serial.print("Failed to parse config: ");
    Serial.println(error.c_str());
    setDefaults();
    return false;
  }

  // Ensure all fields exist (migration from older versions) - only set defaults for missing keys
  if (config["wifi_ssid"].isNull()) config["wifi_ssid"] = "";
  if (config["wifi_password"].isNull()) config["wifi_password"] = "";
  if (config["transport_mode"].isNull()) config["transport_mode"] = TRANSPORT_BLE;
  if (config["protocol_version"].isNull()) config["protocol_version"] = 0;
  if (config["inverter_ip"].isNull()) config["inverter_ip"] = "";
  if (config["inverter_sn"].isNull()) config["inverter_sn"] = 0;
  if (config["modbus_slave_id"].isNull()) config["modbus_slave_id"] = 1;
  if (config["rs485_baud"].isNull()) config["rs485_baud"] = 9600;
  if (config["ble_keep_connected"].isNull()) config["ble_keep_connected"] = false;
  if (config["ble_mac"].isNull()) config["ble_mac"] = "";
  if (config["ble_name"].isNull()) config["ble_name"] = "AP_";
  if (config["mqtt_server"].isNull()) config["mqtt_server"] = "";
  if (config["mqtt_port"].isNull()) config["mqtt_port"] = 1883;
  if (config["mqtt_use_tls"].isNull()) config["mqtt_use_tls"] = false;
  if (config["mqtt_client_id"].isNull()) config["mqtt_client_id"] = "deye-001";
  if (config["mqtt_username"].isNull()) config["mqtt_username"] = "";
  if (config["mqtt_password"].isNull()) config["mqtt_password"] = "";
  if (config["poll_interval_sec"].isNull()) config["poll_interval_sec"] = 30;
  if (config["web_username"].isNull()) config["web_username"] = "admin";
  if (config["web_password"].isNull()) config["web_password"] = "admin";

  Serial.printf("ConfigManager::load: loaded ssid='%s' pass_len=%d\n", 
                config["wifi_ssid"] | "", 
                String(config["wifi_password"] | "").length());

  provisioningMode = false;
  Serial.println("Config loaded successfully");
  return true;
}

String ConfigManager::getWiFiSSIDSafe() const {
  return config["wifi_ssid"] | "";
}

void ConfigManager::setWiFiSSID(const String& ssid) {
  if (config["wifi_ssid"].isNull() || config["wifi_ssid"].as<String>().isEmpty()) {
    config["wifi_ssid"] = ssid;
  }
}

bool ConfigManager::save(const Config& cfg) {
  StaticJsonDocument<1536> doc;
  doc["wifi_ssid"] = cfg.wifi_ssid;
  doc["wifi_password"] = cfg.wifi_password;
  doc["transport_mode"] = cfg.transport_mode;
  doc["protocol_version"] = cfg.protocol_version;
  doc["inverter_ip"] = cfg.inverter_ip;
  doc["inverter_sn"] = cfg.inverter_sn;
  doc["modbus_slave_id"] = cfg.modbus_slave_id;
  doc["rs485_baud"] = cfg.rs485_baud;
  doc["ble_keep_connected"] = cfg.ble_keep_connected;
  doc["ble_mac"] = cfg.ble_mac;
  doc["ble_name"] = cfg.ble_name;
  doc["mqtt_server"] = cfg.mqtt_server;
  doc["mqtt_port"] = cfg.mqtt_port;
  doc["mqtt_use_tls"] = cfg.mqtt_use_tls;
  doc["mqtt_client_id"] = cfg.mqtt_client_id;
  doc["mqtt_username"] = cfg.mqtt_username;
  doc["mqtt_password"] = cfg.mqtt_password;
  doc["poll_interval_sec"] = cfg.poll_interval_sec;
  doc["web_username"] = cfg.web_username;
  doc["web_password"] = cfg.web_password;

  // Validate before saving
  config = doc; // temporarily assign for validation
  if (!validateConfig()) {
    Serial.println("ConfigManager::save: validation failed");
    return false;
  }

  File file = LittleFS.open("/config.json", "w");
  if (!file) {
    Serial.println("ConfigManager::save: Failed to open config file for writing");
    return false;
  }

  size_t written = serializeJson(doc, file);
  file.flush();
  file.close();

  // Update internal config
  config = doc;

  Serial.printf("ConfigManager::save: Config saved successfully, wrote %d bytes, ssid='%s'\n", written, cfg.wifi_ssid.c_str());
  return true;
}

bool ConfigManager::save() {
  Config cfg = get();
  return save(cfg);
}

Config ConfigManager::get() const {
  Config cfg;
  cfg.wifi_ssid = config["wifi_ssid"] | "";
  cfg.wifi_password = config["wifi_password"] | "";
  cfg.transport_mode = TransportMode(config["transport_mode"] | TRANSPORT_BLE);
  cfg.protocol_version = config["protocol_version"] | 0;
  cfg.inverter_ip = config["inverter_ip"] | "";
  cfg.inverter_sn = config["inverter_sn"] | 0;
  cfg.modbus_slave_id = config["modbus_slave_id"] | 1;
  cfg.rs485_baud = config["rs485_baud"] | 9600;
  cfg.ble_keep_connected = config["ble_keep_connected"] | false;
  cfg.ble_mac = config["ble_mac"] | "";
  cfg.ble_name = config["ble_name"] | "AP_";
  cfg.mqtt_server = config["mqtt_server"] | "";
  cfg.mqtt_port = config["mqtt_port"] | 1883;
  cfg.mqtt_use_tls = config["mqtt_use_tls"] | false;
  cfg.mqtt_client_id = config["mqtt_client_id"] | "deye-001";
  cfg.mqtt_username = config["mqtt_username"] | "";
  cfg.mqtt_password = config["mqtt_password"] | "";
  cfg.poll_interval_sec = config["poll_interval_sec"] | 30;
  cfg.web_username = config["web_username"] | "admin";
  cfg.web_password = config["web_password"] | "admin";
  return cfg;
}

void ConfigManager::set(const Config& cfg) {
  save(cfg);
}

void ConfigManager::startProvisioning() {
  provisioningMode = true;
  Serial.println("Provisioning mode started");
}