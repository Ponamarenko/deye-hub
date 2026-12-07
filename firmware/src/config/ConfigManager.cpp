#include "ConfigManager.h"

ConfigManager::ConfigManager() {
  setDefaults();
}

void ConfigManager::setDefaults() {
  config.clear();
  config["wifi_ssid"] = "";
  config["wifi_password"] = "";
  config["transport_mode"] = TRANSPORT_WIFI_SOLARMAN;
  config["protocol_version"] = 0;
  config["inverter_ip"] = "";
  config["inverter_sn"] = 0;
  config["modbus_slave_id"] = 1;
  config["rs485_baud"] = 9600;
  config["ble_keep_connected"] = false;
  config["ble_mac"] = "";
  config["ble_name"] = "AP_";
  config["read_only"] = true;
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
  File file = LittleFS.open("/config.json", "r");
  if (!file) {
    Serial.println("ConfigManager::load: no config file, using defaults");
    setDefaults();
    return false;
  }

  size_t size = file.size();
  Serial.printf("ConfigManager::load: file size=%d\n", (int)size);
  if (size == 0 || size > 4096) {
    Serial.println("ConfigManager::load: invalid file size");
    file.close();
    setDefaults();
    return false;
  }

  DeserializationError error = deserializeJson(config, file);  // Stream: строки копируются в документ
  file.close();

  if (error || config.overflowed()) {
    Serial.printf("ConfigManager::load: parse failed: %s, overflowed=%d\n", error.c_str(), config.overflowed() ? 1 : 0);
    setDefaults();
    return false;
  }

  // Миграция: добавить только недостающие ключи, существующие не трогать
  if (config["wifi_ssid"].isNull()) config["wifi_ssid"] = "";
  if (config["wifi_password"].isNull()) config["wifi_password"] = "";
  if (config["transport_mode"].isNull()) config["transport_mode"] = TRANSPORT_WIFI_SOLARMAN;
  if (config["protocol_version"].isNull()) config["protocol_version"] = 0;
  // --- ИСПРАВЛЕНИЕ: явная проверка inverter_sn ---
  if (config["inverter_sn"].isNull()) {
    Serial.println("ConfigManager::load: inverter_sn is null, setting to 0");
    config["inverter_sn"] = 0;
    // SN явно равен 0 — логируем предупреждение, но оставляем как есть
    Serial.println("ConfigManager::load: inverter_sn is 0 — сохраняем как есть, но при следующем сохранении убедитесь, что введено корректное значение");
  }
  // --- Конец исправления ---
  if (config["modbus_slave_id"].isNull()) config["modbus_slave_id"] = 1;
  if (config["rs485_baud"].isNull()) config["rs485_baud"] = 9600;
  if (config["ble_keep_connected"].isNull()) config["ble_keep_connected"] = false;
  if (config["ble_mac"].isNull()) config["ble_mac"] = "";
  if (config["ble_name"].isNull()) config["ble_name"] = "AP_";
  if (config["read_only"].isNull()) config["read_only"] = true;
  if (config["mqtt_server"].isNull()) config["mqtt_server"] = "";
  if (config["mqtt_port"].isNull()) config["mqtt_port"] = 1883;
  if (config["mqtt_use_tls"].isNull()) config["mqtt_use_tls"] = false;
  if (config["mqtt_client_id"].isNull()) config["mqtt_client_id"] = "deye-001";
  if (config["mqtt_username"].isNull()) config["mqtt_username"] = "";
  if (config["mqtt_password"].isNull()) config["mqtt_password"] = "";
  if (config["poll_interval_sec"].isNull()) config["poll_interval_sec"] = 30;
  if (config["web_username"].isNull()) config["web_username"] = "admin";
  if (config["web_password"].isNull()) config["web_password"] = "admin";

  if (config.overflowed()) {
    Serial.println("ConfigManager::load: overflow after migration");
    setDefaults();
    return false;
  }

  // Пароли в лог НЕ выводить
  Serial.printf("ConfigManager::load: ok, ssid='%s' pass_len=%d mem=%d\n",
                (const char*)(config["wifi_ssid"] | ""),
                (int)String(config["wifi_password"] | "").length(),
                (int)config.memoryUsage());

  provisioningMode = false;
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
  if (cfg.wifi_ssid.isEmpty() ||
      cfg.mqtt_port < 1 ||
      cfg.mqtt_client_id.isEmpty() ||
      cfg.poll_interval_sec < 5 || cfg.poll_interval_sec > 300) {
    Serial.println("ConfigManager::save: validation failed");
    return false;
  }

  StaticJsonDocument<1536> doc;
  doc["wifi_ssid"] = cfg.wifi_ssid;
  doc["wifi_password"] = cfg.wifi_password;
  doc["transport_mode"] = (int)cfg.transport_mode;
  doc["protocol_version"] = cfg.protocol_version;
  doc["inverter_ip"] = cfg.inverter_ip;
  // --- ИСПРАВЛЕНИЕ: гарантированно zapisyваем inverter_sn ---
  // Явно приводим к uint32_t, чтобы гарантированно сохранить число
  doc["inverter_sn"] = (uint32_t)cfg.inverter_sn;
  // --- Конец исправления ---
  doc["modbus_slave_id"] = cfg.modbus_slave_id;
  doc["rs485_baud"] = cfg.rs485_baud;
  doc["ble_keep_connected"] = cfg.ble_keep_connected;
  doc["ble_mac"] = cfg.ble_mac;
  doc["ble_name"] = cfg.ble_name;
  doc["read_only"] = cfg.read_only;
  doc["mqtt_server"] = cfg.mqtt_server;
  doc["mqtt_port"] = cfg.mqtt_port;
  doc["mqtt_use_tls"] = cfg.mqtt_use_tls;
  doc["mqtt_client_id"] = cfg.mqtt_client_id;
  doc["mqtt_username"] = cfg.mqtt_username;
  doc["mqtt_password"] = cfg.mqtt_password;
  doc["poll_interval_sec"] = cfg.poll_interval_sec;
  doc["web_username"] = cfg.web_username;
  doc["web_password"] = cfg.web_password;

  if (doc.overflowed()) {
    Serial.println("ConfigManager::save: JSON doc overflow");
    return false;
  }
  Serial.printf("ConfigManager::save: memoryUsage=%d\n", (int)doc.memoryUsage());

  File file = LittleFS.open("/config.json.tmp", "w");
  if (!file) {
    Serial.println("ConfigManager::save: cannot open tmp file");
    return false;
  }
  size_t written = serializeJson(doc, file);
  file.close();
  if (written == 0) {
    LittleFS.remove("/config.json.tmp");
    Serial.println("ConfigManager::save: write failed");
    return false;
  }

  LittleFS.remove("/config.json");
  if (!LittleFS.rename("/config.json.tmp", "/config.json")) {
    Serial.println("ConfigManager::save: rename failed");
    return false;
  }

  config = doc;  // только после успешной записи
  Serial.printf("ConfigManager::save: ok, %d bytes, ssid='%s'\n", (int)written, cfg.wifi_ssid.c_str());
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
  cfg.transport_mode = TransportMode(config["transport_mode"] | TRANSPORT_WIFI_SOLARMAN);
  cfg.protocol_version = config["protocol_version"] | 0;
  cfg.inverter_ip = config["inverter_ip"] | "";
  // --- ИСПРАВЛЕНИЕ: явное чтение inverter_sn ---
  // Просто читаем значение, если тип не подходит — оставляем 0
  cfg.inverter_sn = config["inverter_sn"] | 0;
  // Если SN равно 0 в режиме Solarman — это может быть проблемой,
  // но мы сохраняем текущее значение из конфига
  // --- Конец исправления ---
  cfg.modbus_slave_id = config["modbus_slave_id"] | 1;
  cfg.rs485_baud = config["rs485_baud"] | 9600;
  cfg.ble_keep_connected = config["ble_keep_connected"] | false;
  cfg.ble_mac = config["ble_mac"] | "";
  cfg.ble_name = config["ble_name"] | "AP_";
  cfg.read_only = config["read_only"] | true;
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