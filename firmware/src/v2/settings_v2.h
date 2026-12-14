#pragma once
#include <Arduino.h>

// Engine-side cache of settings. Filled from PairsFile at boot; widgets are
// bound directly to PairsFile in build(), so changes land in LittleFS without
// JSON parsing on our side.
struct SettingsV2 {
  // Wi-Fi
  String wifiSsid;
  String wifiPass;
  String apSSID = "DeyeHub-";
  String apPass = "admin123";
  String hostname;
  String staticIp, gateway, subnet, dns1;
  bool apAlwaysOn = false;
  bool fallbackAp = true;

  // Inverter / transport
  uint8_t transportMode = 1;      // 0 BLE, 1 Solarman V5, 2 RS-485
  String inverterIp;
  uint32_t inverterSn = 0;        // logger SN for V5 header
  String inverterSerial;          // ASCII inverter SN from 0x0003..0x0007
  String inverterProfile = "deye_single_phase_hybrid_legacy_candidate";
  String inverterModel = "legacy_map";
  uint8_t modbusSlaveId = 1;
  uint16_t rs485Baud = 9600;
  String bleMac, bleName;
  bool bleKeepConnected = false;
  uint16_t transportTimeoutMs = 5000;
  uint16_t pollIntervalSec = 5;
  uint16_t pollColdEvery = 0;
  uint8_t powerScale = 0;         // 0 auto, 1, 10

  // Safety
  bool readOnly = true;
  bool localLock = false;
  uint32_t pin = 0;               // GyverHub local portal PIN (0 disables)
  String hubPrefix = "deye";      // network name == discovery password

  // Cloud
  bool mqttEn = false;
  uint8_t cloudPreset = 0;
  String mqttHost;
  uint16_t mqttPort = 1883;
  uint8_t tlsMode = 0;            // 0 plain, 1 insecure TLS, 2 CA TLS
  String mqttUser, mqttPass;
  String prefix = "deye";         // MQTT topic prefix
  String clientId;                // fixed MQTT client id (auto from MAC if empty)
  bool caUploaded = false;

  // Scanner
  uint8_t scanPageSize = 20;

  // Cached live telemetry for build() (no allocations in the builder)
  float pvW = 0, battW = 0, gridW = 0, loadW = 0;
  float battV = 0, battTempC = 0;
  float gridL1V = 0, gridL2V = 0, gridL3V = 0;
  int invMaxChargeA = 0, invMaxDischargeA = 0, invGridChargeA = 0;
  bool invGridCharge = false;
  int soc = 0;
  bool transportConnected = false;
  // Per-field validity from the last cycle. Absent register != zero value.
  bool pvValid = false, battValid = false, socValid = false;
  bool gridValid = false, gridL1Valid = false, gridL2Valid = false, gridL3Valid = false;
  bool loadValid = false, serialValid = false;
};

// Read a key from PairsFile into the cache. Implemented in settings_v2.cpp.
void settingsV2Load(class PairsFile& pf, SettingsV2& out);
// Generate a random prefix for the public-broker preset from MAC/chip id.
String settingsV2RandomPrefix();
