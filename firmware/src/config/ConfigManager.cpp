#include "ConfigManager.h"
#include <WiFi.h>
#include "../../include/LoggerIdentity.h"

ConfigManager::ConfigManager() {
  setDefaults();
}

// WiFi MAC of the radio, efuse MAC as a fallback: the efuse one is readable
// before the radio is initialized, the WiFi one is what users expect.
static String readHardwareMac() {
  String mac = WiFi.macAddress();   // "84:CC:A8:12:34:56"
  mac.replace(":", "");
  mac.toUpperCase();

  bool valid = mac.length() == 12;
  for (size_t i = 0; valid && i < mac.length(); i++) {
    char c = mac[i];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) valid = false;
  }
  if (valid && mac == "000000000000") valid = false;  // radio not initialized yet

  if (!valid) {
    uint64_t efuse = ESP.getEfuseMac();                // 48-bit factory MAC
    char buf[13];
    snprintf(buf, sizeof(buf), "%04X%08X",
             (unsigned)(uint16_t)(efuse >> 32), (unsigned)(uint32_t)efuse);
    mac = buf;
  }
  return mac;
}

String ConfigManager::generateDeviceId() {
  // "deye-" + last 6 hex digits of the MAC: stable per board, ~16.7M variants
  String mac = readHardwareMac();
  if (mac.length() < 6) return "";
  return "deye-" + mac.substring(mac.length() - 6);   // "deye-123456"
}

bool ConfigManager::isPlaceholderDeviceId(const String& id) {
  if (id.isEmpty()) return true;
  if (!id.startsWith("deye-")) return false;          // user-defined name - keep it
  String suffix = id.substring(5);
  if (suffix.isEmpty()) return true;
  if (suffix == "001") return true;                   // old hard-coded default
  for (size_t i = 0; i < suffix.length(); i++) {
    if (suffix[i] != '0') return false;                // real hex suffix
  }
  return true;                                        // "deye-0000" from an uninitialized MAC
}

String ConfigManager::ensureDeviceId() {
  String current = config["mqtt_client_id"] | "";
  if (!isPlaceholderDeviceId(current)) return current;

  String generated = generateDeviceId();
  if (generated.isEmpty()) {
    Serial.println("ConfigManager::ensureDeviceId: MAC unavailable, keeping old id");
    return current;
  }

  config["mqtt_client_id"] = generated;
  Serial.printf("ConfigManager::ensureDeviceId: '%s' -> '%s'\n", current.c_str(), generated.c_str());
  save();  // may fail while SSID is empty; the value is saved with the next config save
  return generated;
}

void ConfigManager::setDefaults() {
  config.clear();
  config["wifi_ssid"] = "";
  config["wifi_password"] = "";
  config["transport_mode"] = TRANSPORT_WIFI_SOLARMAN;
  config["inverter_profile"] = "deye_single_phase_hybrid_legacy_candidate";
  config["inverter_model"] = "legacy_map";
  config["protocol_version"] = 0;
  config["inverter_ip"] = "";
  config["inverter_auto"] = true;
  config["inverter_sn"] = 0;
  config["modbus_slave_id"] = 1;
  config["rs485_baud"] = 9600;
  config["ble_enabled"] = false;
  config["ble_keep_connected"] = false;
  config["ble_mac"] = "";
  config["ble_name"] = "AP_";
  config["read_only"] = true;
  config["power_scale"] = 0;
  config["local_lock"] = false;
  config["mqtt_server"] = "";
  config["mqtt_port"] = 1883;
  config["mqtt_use_tls"] = false;
  config["mqtt_client_id"] = "";  // auto: derived from MAC after WiFi init (ensureDeviceId)
  config["mqtt_username"] = "";
  config["mqtt_password"] = "";
  config["mqtt_ca_cert"] = "";
  config["mqtt_bridge_enabled"] = true;
  config["mqtt_bridge_device_id"] = "";
  config["ingest_url"] = "";
  config["ingest_token"] = "";
  config["ota_manifest_url"] = "";
  config["link_secret"] = "";
  config["link_require_sig"] = false;
  config["mqtt_allow_insecure"] = false;
  config["remote_write_enabled"] = false;
  config["poll_interval_sec"] = DEYE_POLL_INTERVAL_DEFAULT;
  config["transport_timeout_ms"] = DEYE_DEFAULT_TRANSPORT_TIMEOUT_MS;
  config["poll_cold_every"] = 0;
  config["cfg_schema"] = DEYE_CFG_SCHEMA;
  config["hostname"] = "";
  config["ap_always_on"] = false;
  config["fallback_ap"] = true;
  config["static_ip"] = "";
  config["gateway"] = "";
  config["subnet"] = "";
  config["dns1"] = "";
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
  uint16_t interval = config["poll_interval_sec"] | DEYE_POLL_INTERVAL_DEFAULT;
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
  bool knownLoggerSnCorrected = false;
  bool transportTimeoutMigrated = false;
  if (config["wifi_ssid"].isNull()) config["wifi_ssid"] = "";
  if (config["wifi_password"].isNull()) config["wifi_password"] = "";
  if (config["transport_mode"].isNull()) config["transport_mode"] = TRANSPORT_WIFI_SOLARMAN;
  if (config["protocol_version"].isNull()) config["protocol_version"] = 0;
  if (config["inverter_profile"].isNull()) config["inverter_profile"] = "deye_single_phase_hybrid_legacy_candidate";
  if (config["inverter_model"].isNull()) {
    const String oldProfile = config["inverter_profile"] | "deye_single_phase_hybrid_legacy_candidate";
    config["inverter_model"] = oldProfile == "deye_sg02lp1_family_candidate" ? "sg02lp1_family"
                             : oldProfile == "deye_sg04lp3_lv_readonly" ? "sg04lp3_eu"
                             : (oldProfile == "identity_only" ? "unknown_model" : "legacy_map");
  }
  // --- ИСПРАВЛЕНИЕ: миграция inverter_sn в строку ---
  if (config["inverter_auto"].isNull()) config["inverter_auto"] = true;
  if (config["inverter_sn"].isNull()) {
    Serial.println("ConfigManager::load: inverter_sn is null, setting to \"\"");
    config["inverter_sn"] = "";
  } else if (config["inverter_sn"].is<uint32_t>()) {
    // Старый формат: число — конвертируем в строку
    uint32_t sn_val = config["inverter_sn"].as<uint32_t>();
    Serial.printf("ConfigManager::load: migrating inverter_sn from number %u to string\n", sn_val);
    config["inverter_sn"] = String(sn_val);
  } else if (config["inverter_sn"].is<int>()) {
    // Старый формат: signed int — конвертируем в строку
    int sn_val = config["inverter_sn"].as<int>();
    Serial.printf("ConfigManager::load: migrating inverter_sn from signed int %d to string\n", sn_val);
    config["inverter_sn"] = String((uint32_t)sn_val);
  }
  // --- Конец исправления ---
  // Correct only the exact known typo reported by this device/logger pair.
  // Never infer or replace an arbitrary logger serial number.
  if ((config["transport_mode"] | 0) == TRANSPORT_WIFI_SOLARMAN) {
    const String loggerIp = config["inverter_ip"] | "";
    const String snText = config["inverter_sn"] | "";
    char* snEnd = nullptr;
    const unsigned long parsedSn = strtoul(snText.c_str(), &snEnd, 10);
    if (snEnd != snText.c_str() && *snEnd == '\0' && parsedSn > 0 &&
        parsedSn <= 4294967295UL) {
      const uint32_t correctedSn = autoconfig::migrateKnownLoggerSerial(
          std::string(loggerIp.c_str()), static_cast<uint32_t>(parsedSn));
      if (correctedSn != static_cast<uint32_t>(parsedSn)) {
        config["inverter_sn"] = String(correctedSn);
        knownLoggerSnCorrected = true;
        Serial.printf("ConfigManager: corrected known LSW5 SN typo for %s: %lu -> %u\n",
                      loggerIp.c_str(), parsedSn, static_cast<unsigned>(correctedSn));
      }
    }
  }
  if (config["modbus_slave_id"].isNull()) config["modbus_slave_id"] = 1;
  if (config["rs485_baud"].isNull()) config["rs485_baud"] = 9600;
  if (config["ble_keep_connected"].isNull()) config["ble_keep_connected"] = false;
  if (config["ble_mac"].isNull()) config["ble_mac"] = "";
  if (config["ble_name"].isNull()) config["ble_name"] = "AP_";
  if (config["read_only"].isNull()) config["read_only"] = true;
  if (config["power_scale"].isNull()) config["power_scale"] = 0;
  if (config["local_lock"].isNull()) config["local_lock"] = false;
  if (config["mqtt_server"].isNull()) config["mqtt_server"] = "";
  if (config["mqtt_port"].isNull()) config["mqtt_port"] = 1883;
  if (config["mqtt_use_tls"].isNull()) config["mqtt_use_tls"] = false;
  if (isPlaceholderDeviceId(config["mqtt_client_id"] | "")) {
    String generated = generateDeviceId();
    if (!generated.isEmpty()) {
      config["mqtt_client_id"] = generated;
      Serial.printf("ConfigManager::load: device_id generated from MAC: %s\n", generated.c_str());
    }
  }
  if (config["mqtt_username"].isNull()) config["mqtt_username"] = "";
  if (config["mqtt_password"].isNull()) config["mqtt_password"] = "";
  if (config["ingest_url"].isNull()) config["ingest_url"] = "";
  if (config["ota_manifest_url"].isNull()) config["ota_manifest_url"] = "";
  if (config["link_secret"].isNull()) config["link_secret"] = "";
  if (config["link_require_sig"].isNull()) config["link_require_sig"] = false;
  if (config["mqtt_allow_insecure"].isNull()) config["mqtt_allow_insecure"] = false;
  if (config["remote_write_enabled"].isNull()) config["remote_write_enabled"] = false;
  if (config["mqtt_bridge_enabled"].isNull()) config["mqtt_bridge_enabled"] = true;
  if (config["mqtt_bridge_device_id"].isNull()) config["mqtt_bridge_device_id"] = "";
  if (config["ingest_token"].isNull()) config["ingest_token"] = "";
  if (config["poll_interval_sec"].isNull()) config["poll_interval_sec"] = DEYE_POLL_INTERVAL_DEFAULT;
  if (config["transport_timeout_ms"].isNull()) config["transport_timeout_ms"] = DEYE_DEFAULT_TRANSPORT_TIMEOUT_MS;
  if (config["ble_enabled"].isNull()) config["ble_enabled"] = false;
  if (config["poll_cold_every"].isNull()) config["poll_cold_every"] = 0;
  // Миграция transport_timeout_ms: старые конфиги имеют 5000, новое дефолтное значение 10000.
  // Мигрируем один раз, когда cfg_schema < 2; явные значения пользователя сохраняются.
  if (config["cfg_schema"].isNull()) config["cfg_schema"] = 1;
  uint16_t cfgSchema = config["cfg_schema"] | 1;
  uint16_t curTimeout = config["transport_timeout_ms"] | 0;
  if (migrateTransportTimeoutMs(cfgSchema, curTimeout)) {
    config["transport_timeout_ms"] = curTimeout;
    transportTimeoutMigrated = true;
    Serial.println("ConfigManager: migrated transport_timeout_ms 5000 -> 10000 ms (cfg_schema 1 -> 2)");
  }
  if ((uint16_t)(config["cfg_schema"] | 1) != cfgSchema) config["cfg_schema"] = cfgSchema;
  if (config["hostname"].isNull()) config["hostname"] = "";
  if (config["ap_always_on"].isNull()) config["ap_always_on"] = false;
  if (config["fallback_ap"].isNull()) config["fallback_ap"] = true;
  if (config["static_ip"].isNull()) config["static_ip"] = "";
  if (config["gateway"].isNull()) config["gateway"] = "";
  if (config["subnet"].isNull()) config["subnet"] = "";
  if (config["dns1"].isNull()) config["dns1"] = "";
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
  if (knownLoggerSnCorrected || transportTimeoutMigrated) {
    if (save()) {
      Serial.println("ConfigManager: startup configuration migration persisted");
    } else {
      Serial.println("ConfigManager: startup configuration migration active in RAM; persistence failed");
    }
  }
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
      cfg.poll_interval_sec < 5 || cfg.poll_interval_sec > 300 ||
      cfg.transport_timeout_ms < 500 || cfg.transport_timeout_ms > 10000 ||
      cfg.poll_cold_every > 100) {
    Serial.println("ConfigManager::save: validation failed");
    return false;
  }

  // Config save is also called during setup()/load() on Arduino's loopTask.
  // Keep the 3 KB JSON pool off that small task stack to prevent a boot panic.
  DynamicJsonDocument doc(3072);
  if (doc.capacity() < 3072) {
    Serial.println("ConfigManager::save: JSON allocation failed");
    return false;
  }
  doc["wifi_ssid"] = cfg.wifi_ssid;
  doc["wifi_password"] = cfg.wifi_password;
  doc["transport_mode"] = (int)cfg.transport_mode;
  doc["inverter_profile"] = cfg.inverter_profile;
  doc["inverter_model"] = cfg.inverter_model;
  doc["protocol_version"] = cfg.protocol_version;
  doc["inverter_ip"] = cfg.inverter_ip;
  doc["inverter_auto"] = cfg.inverter_auto;
  // --- ИСПРАВЛЕНИЕ: храним inverter_sn как строку, чтобы избежать проблем ArduinoJson с uint32_t > INT32_MAX ---
  doc["inverter_sn"] = String(cfg.inverter_sn);
  doc["logger_http_user"] = cfg.logger_http_user;
  doc["logger_http_pass"] = cfg.logger_http_pass;
  // --- Конец исправления ---
  doc["modbus_slave_id"] = cfg.modbus_slave_id;
  doc["rs485_baud"] = cfg.rs485_baud;
  doc["ble_enabled"] = cfg.ble_enabled;
  doc["ble_keep_connected"] = cfg.ble_keep_connected;
  doc["ble_mac"] = cfg.ble_mac;
  doc["ble_name"] = cfg.ble_name;
  doc["read_only"] = cfg.read_only;
  doc["power_scale"] = cfg.power_scale;
  doc["local_lock"] = cfg.local_lock;
  doc["mqtt_server"] = cfg.mqtt_server;
  doc["mqtt_port"] = cfg.mqtt_port;
  doc["mqtt_use_tls"] = cfg.mqtt_use_tls;
  doc["mqtt_client_id"] = cfg.mqtt_client_id;
  doc["mqtt_username"] = cfg.mqtt_username;
  doc["mqtt_password"] = cfg.mqtt_password;
  doc["mqtt_ca_cert"] = cfg.mqtt_ca_cert;
  doc["ingest_url"] = cfg.ingest_url;
  doc["ingest_token"] = cfg.ingest_token;
  doc["ota_manifest_url"] = cfg.ota_manifest_url;
  doc["link_secret"] = cfg.link_secret;
  doc["link_require_sig"] = cfg.link_require_sig;
  doc["mqtt_allow_insecure"] = cfg.mqtt_allow_insecure;
  doc["remote_write_enabled"] = cfg.remote_write_enabled;
  doc["mqtt_bridge_enabled"] = cfg.mqtt_bridge_enabled;
  doc["mqtt_bridge_device_id"] = cfg.mqtt_bridge_device_id;
  doc["poll_interval_sec"] = cfg.poll_interval_sec;
  doc["transport_timeout_ms"] = cfg.transport_timeout_ms;
  doc["poll_cold_every"] = cfg.poll_cold_every;
  doc["cfg_schema"] = cfg.cfg_schema;
  doc["hostname"] = cfg.hostname;
  doc["ap_always_on"] = cfg.ap_always_on;
  doc["fallback_ap"] = cfg.fallback_ap;
  doc["static_ip"] = cfg.static_ip;
  doc["gateway"] = cfg.gateway;
  doc["subnet"] = cfg.subnet;
  doc["dns1"] = cfg.dns1;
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
  cfg.inverter_profile = config["inverter_profile"] | "deye_single_phase_hybrid_legacy_candidate";
  cfg.inverter_model = config["inverter_model"] | "legacy_map";
  cfg.protocol_version = config["protocol_version"] | 0;
  cfg.inverter_ip = config["inverter_ip"] | "";
  cfg.inverter_auto = config["inverter_auto"] | true;
  // --- ИСПРАВЛЕНИЕ: читаем inverter_sn как строку и парсим через strtoul ---
  String sn_str = config["inverter_sn"] | "";
  if (sn_str.length() > 0) {
    char* end = nullptr;
    unsigned long sn_val = strtoul(sn_str.c_str(), &end, 10);
    if (end == sn_str.c_str() || *end != '\0' || sn_val == 0 || sn_val > 4294967295UL) {
      // (no Serial spam: get() is called in hot loops from several tasks)
      cfg.inverter_sn = 0;
    } else {
      cfg.inverter_sn = (uint32_t)sn_val;
      // (see above: keep get() quiet)
    }
  } else {
    cfg.inverter_sn = 0;
  }
  cfg.logger_http_user = config["logger_http_user"] | "admin";
  cfg.logger_http_pass = config["logger_http_pass"] | "admin";
  // --- Конец исправления ---
  cfg.modbus_slave_id = config["modbus_slave_id"] | 1;
  cfg.rs485_baud = config["rs485_baud"] | 9600;
  cfg.ble_enabled = config["ble_enabled"] | false;
  cfg.ble_keep_connected = config["ble_keep_connected"] | false;
  cfg.ble_mac = config["ble_mac"] | "";
  cfg.ble_name = config["ble_name"] | "AP_";
  cfg.read_only = config["read_only"] | true;
  cfg.power_scale = config["power_scale"] | 0;
  cfg.local_lock = config["local_lock"] | false;
  cfg.mqtt_server = config["mqtt_server"] | "";
  cfg.mqtt_port = config["mqtt_port"] | 1883;
  cfg.mqtt_use_tls = config["mqtt_use_tls"] | false;
  cfg.mqtt_client_id = config["mqtt_client_id"] | "";
  cfg.mqtt_username = config["mqtt_username"] | "";
  cfg.mqtt_password = config["mqtt_password"] | "";
  cfg.ingest_url = config["ingest_url"] | "";
  cfg.ingest_token = config["ingest_token"] | "";
  cfg.ota_manifest_url = config["ota_manifest_url"] | "";
  cfg.link_secret = config["link_secret"] | "";
  cfg.link_require_sig = config["link_require_sig"] | false;
  cfg.mqtt_allow_insecure = config["mqtt_allow_insecure"] | false;
  cfg.poll_interval_sec = config["poll_interval_sec"] | DEYE_POLL_INTERVAL_DEFAULT;
  cfg.transport_timeout_ms = config["transport_timeout_ms"] | DEYE_DEFAULT_TRANSPORT_TIMEOUT_MS;
  cfg.cfg_schema = config["cfg_schema"] | 1;
  cfg.poll_cold_every = config["poll_cold_every"] | 0;
  cfg.hostname = config["hostname"] | "";
  cfg.ap_always_on = config["ap_always_on"] | false;
  cfg.fallback_ap = config["fallback_ap"] | true;
  cfg.static_ip = config["static_ip"] | "";
  cfg.gateway = config["gateway"] | "";
  cfg.subnet = config["subnet"] | "";
  cfg.dns1 = config["dns1"] | "";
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