#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "../../include/ConfigMigration.h"

#ifndef DEYE_POLL_INTERVAL_DEFAULT
#define DEYE_POLL_INTERVAL_DEFAULT 5
#endif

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
  String inverter_profile = "deye_single_phase_hybrid_legacy_candidate";
  String inverter_model = "legacy_map";
  TransportMode transport_mode = TRANSPORT_WIFI_SOLARMAN;
  uint8_t protocol_version = 0;          // 0 = old (Solarman V5 / Modbus), 1 = new (WiBLE BLE)
  String inverter_ip;                    // for Solarman V5
  uint32_t inverter_sn = 0;              // Logger serial for Solarman V5 header
  String logger_http_user = "admin";     // logger web UI login (status.html identity probe)
  String logger_http_pass = "admin";     // logger web UI password; never exposed via /api/config
  bool inverter_auto = true;              // Allow verified automatic logger IP replacement
  uint8_t modbus_slave_id = 1;           // Modbus slave ID (usually 1)
  uint16_t rs485_baud = 9600;            // RS-485 baud rate
  bool ble_enabled = false;              // BLE stack compiled in but radio/init off unless enabled
  bool ble_keep_connected = false;       // true = persistent BLE connection
  String ble_mac;                        // BLE logger MAC address (optional, for direct connect)
  String ble_name;                       // BLE logger name prefix (e.g., "AP_" for auto-discovery)

  // Power scale for grid/CT/load: 0 = auto, 1 or 10 = forced.
  uint8_t power_scale = 0;

  // Read-only mode: block all writes to inverter
  bool read_only = true;
  // Local hardware-independent lock: blocks writes even if read_only is off
  bool local_lock = false;

  // MQTT / Server
  String mqtt_server;                    // host or IP
  uint16_t mqtt_port = 8883;             // 8883 (TLS) or 1883 (plain)
  bool mqtt_use_tls = true;              // verify server certificate
  String mqtt_client_id;                 // unique device ID (device_id)
  String mqtt_username;                  // username / client_id
  String mqtt_password;                  // password or API key
  String mqtt_ca_cert;                   // CA certificate for TLS (PEM format)

  // MQTT Bridge: dual-topic publishing (deye/... + deyehub/v1/...)
  bool mqtt_bridge_enabled = true;       // publish to both old and new topics
  String mqtt_bridge_device_id;          // override for deyehub/v1/... deviceId; empty = use mqtt_client_id

  // Signed MQTT commands: HMAC-SHA256 over the canonical text (see src/link).
  String link_secret;                    // shared secret, empty = unsigned mode
  bool link_require_sig = false;         // refuse unsigned commands
  bool mqtt_allow_insecure = false;      // TLS without a certificate check
  bool remote_write_enabled = false;     // allow inverter writes via MQTT (default off)

  // HTTP(S) ingest (alternative to MQTT); empty URL = disabled
  String ingest_url;                     // e.g. https://host/api/v1/ingest
  String ingest_token;                   // device token, sent as Bearer

  // Self-update: JSON manifest checked every 6 hours; empty = no pull OTA
  String ota_manifest_url;               // e.g. https://host/api/v1/ota/manifest


  // Polling
  uint16_t poll_interval_sec = DEYE_POLL_INTERVAL_DEFAULT;       // 5..300
  uint16_t transport_timeout_ms = 10000; // per Modbus request, 500..10000
  // Read slow (COLD) blocks every N poll cycles; 0 = auto (once per 60 s).
  uint16_t poll_cold_every = 0;

  // Network
  String hostname;                      // empty = device_id (.local name)
  bool ap_always_on = false;            // keep DeyeHub-XXXX AP up next to the LAN
  bool fallback_ap = true;               // open the AP when the station link is lost
  String static_ip;                     // empty = DHCP
  String gateway;
  String subnet;
  String dns1;

  // Local web access (optional)
  String web_username = "admin";
  String web_password = "admin";

  // Config schema version. cfg_schema < 2 means transport_timeout_ms may
  // still hold the old default 5000 ms; migrate once to 10000 ms.
  uint16_t cfg_schema = 1;
};

class ConfigManager {
private:
  StaticJsonDocument<3072> config;
  bool provisioningMode = false;
  bool bleStackActive = false;

  void setDefaults();
  bool validateConfig();

public:
  ConfigManager();

  // Device ID: "deye-XXXXXX" from the last 6 hex digits of the WiFi MAC.
  // Generated after the radio is initialized (see ensureDeviceId).
  String generateDeviceId();
  // Replaces an empty or broken auto-generated ID ("deye-001", "deye-0000")
  // with a real MAC-derived one and persists it.
  String ensureDeviceId();
  static bool isPlaceholderDeviceId(const String& id);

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
  String getInverterProfile() const { return config["inverter_profile"] | "deye_single_phase_hybrid_legacy_candidate"; }
  String getInverterIP() const { return config["inverter_ip"] | ""; }
  bool getInverterAuto() const { return config["inverter_auto"] | true; }
  // inverter_sn is stored as a string (see save()), so `| 0` always yielded 0:
  // every V5 frame went out with SN = 0 and the LSW5 answered with garbage.
  uint32_t getInverterSN() const {
    JsonVariantConst v = config["inverter_sn"];
    if (v.is<const char*>()) {
      const char* s = v.as<const char*>();
      if (!s || !*s) return 0;
      char* end = nullptr;
      unsigned long val = strtoul(s, &end, 10);
      if (end == s || *end != '\0' || val == 0 || val > 4294967295UL) return 0;
      return (uint32_t)val;
    }
    return v.as<uint32_t>();
  }
  uint8_t getModbusSlaveId() const { return config["modbus_slave_id"] | 1; }
  uint16_t getRs485Baud() const { return config["rs485_baud"] | 9600; }
  bool getBleKeepConnected() const { return config["ble_keep_connected"] | false; }
  String getBleMac() const { return config["ble_mac"] | ""; }
  String getBleName() const { return config["ble_name"] | "AP_"; }

  String getMqttServer() const { return config["mqtt_server"] | ""; }
  uint16_t getMqttPort() const { return config["mqtt_port"] | 1883; }
  bool getMqttUseTls() const { return config["mqtt_use_tls"] | false; }
  String getMqttClientId() const { return config["mqtt_client_id"] | ""; }
  String getMqttUsername() const { return config["mqtt_username"] | ""; }
  String getMqttPassword() const { return config["mqtt_password"] | ""; }
  bool getMqttBridgeEnabled() const { return config["mqtt_bridge_enabled"] | true; }
  String getMqttBridgeDeviceId() const { return config["mqtt_bridge_device_id"] | ""; }
  String getIngestUrl() const { return config["ingest_url"] | ""; }
  String getOtaManifestUrl() const { return config["ota_manifest_url"] | ""; }
  String getLinkSecret() const { return config["link_secret"] | ""; }
  bool getLinkRequireSig() const { return config["link_require_sig"] | false; }
  bool getMqttAllowInsecure() const { return config["mqtt_allow_insecure"] | false; }
  bool getRemoteWriteEnabled() const { return config["remote_write_enabled"] | false; }
  String getIngestToken() const { return config["ingest_token"] | ""; }
  String getMqttCaCert() const { return config["mqtt_ca_cert"] | ""; }

  uint16_t getPollIntervalSec() const { return config["poll_interval_sec"] | DEYE_POLL_INTERVAL_DEFAULT; }
  uint16_t getTransportTimeoutMs() const { return config["transport_timeout_ms"] | DEYE_DEFAULT_TRANSPORT_TIMEOUT_MS; }
  bool getBleEnabled() const { return config["ble_enabled"] | false; }
  String getInverterModel() const { return config["inverter_model"] | "legacy_map"; }
  bool isBleStackActive() const { return bleStackActive; }
  uint16_t getPollColdEvery() const { return config["poll_cold_every"] | 0; }
  String getHostname() const { return config["hostname"] | ""; }
  bool getApAlwaysOn() const { return config["ap_always_on"] | false; }
  bool getFallbackAp() const { return config["fallback_ap"] | true; }
  String getStaticIp() const { return config["static_ip"] | ""; }
  String getGateway() const { return config["gateway"] | ""; }
  String getSubnet() const { return config["subnet"] | ""; }
  String getDns1() const { return config["dns1"] | ""; }

  String getWebUsername() const { return config["web_username"] | "admin"; }
  String getWebPassword() const { return config["web_password"] | "admin"; }

  uint8_t getPowerScale() const { return config["power_scale"] | 0; }
  bool getReadOnly() const { return config["read_only"] | true; }
  bool getLocalLock() const { return config["local_lock"] | false; }
  bool writesEnabled() const { return !getReadOnly() && !getLocalLock(); }

  bool isProvisioningMode() const { return provisioningMode; }
  void setProvisioningMode(bool mode) { provisioningMode = mode; }
  void setBleStackActive(bool active) { bleStackActive = active; }

  // Safe getters/setters that don't clear the internal JSON document
  String getWiFiSSIDSafe() const;
  void setWiFiSSID(const String& ssid);
};