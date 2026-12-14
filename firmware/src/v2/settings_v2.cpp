#include "settings_v2.h"
#include <PairsFile.h>
#include <Arduino.h>

// Helper: read a Pairs key as String with fallback.
static String pfStr(PairsFile& pf, const char* key, const String& def = String()) {
  auto p = pf.get(key);
  return p ? p.toString() : def;
}
static uint32_t pfUInt(PairsFile& pf, const char* key, uint32_t def) {
  auto p = pf.get(key);
  return p ? (uint32_t)p.toInt() : def;
}
static bool pfBool(PairsFile& pf, const char* key, bool def) {
  auto p = pf.get(key);
  if (!p) return def;
  String s = p.toString();
  return s == "1" || s.equalsIgnoreCase("true") || s.equalsIgnoreCase("on");
}

void settingsV2Load(PairsFile& pf, SettingsV2& o) {
  // Wi-Fi
  o.wifiSsid = pfStr(pf, "wifi_ssid");
  o.wifiPass = pfStr(pf, "wifi_pass");
  o.hostname = pfStr(pf, "hostname");
  o.staticIp = pfStr(pf, "static_ip");
  o.gateway = pfStr(pf, "gateway");
  o.subnet = pfStr(pf, "subnet_mask");
  o.dns1 = pfStr(pf, "dns1");
  o.apAlwaysOn = pfBool(pf, "ap_always_on", false);
  o.fallbackAp = pfBool(pf, "fallback_ap", true);

  // Transport / inverter
  o.transportMode = (uint8_t)pfUInt(pf, "transport_mode", 1);
  o.inverterIp = pfStr(pf, "inverter_ip");
  o.inverterSn = pfUInt(pf, "inverter_sn", 0);
  o.inverterSerial = pfStr(pf, "inverter_serial");
  String prof = pfStr(pf, "inverter_profile");
  if (prof.length()) o.inverterProfile = prof;
  o.inverterModel = pfStr(pf, "inverter_model", "legacy_map");
  o.modbusSlaveId = (uint8_t)pfUInt(pf, "modbus_slave_id", 1);
  o.rs485Baud = (uint16_t)pfUInt(pf, "rs485_baud", 9600);
  o.bleMac = pfStr(pf, "ble_mac");
  o.bleName = pfStr(pf, "ble_name");
  o.bleKeepConnected = pfBool(pf, "ble_keep_connected", false);
  o.transportTimeoutMs = (uint16_t)pfUInt(pf, "transport_timeout_ms", 5000);
  o.pollIntervalSec = (uint16_t)pfUInt(pf, "poll_interval_sec", 5);
  o.pollColdEvery = (uint16_t)pfUInt(pf, "poll_cold_every", 0);
  o.powerScale = (uint8_t)pfUInt(pf, "power_scale", 0);

  // Safety
  o.readOnly = pfBool(pf, "read_only", true);
  o.localLock = pfBool(pf, "local_lock", false);
  o.pin = pfUInt(pf, "hub_pin", 0);
  o.hubPrefix = pfStr(pf, "hub_prefix", "deye");

  // Cloud
  o.mqttEn = pfBool(pf, "mqtt_en", false);
  o.cloudPreset = (uint8_t)pfUInt(pf, "cloud_preset", 0);
  o.mqttHost = pfStr(pf, "mqtt_host");
  o.mqttPort = (uint16_t)pfUInt(pf, "mqtt_port", 1883);
  o.tlsMode = (uint8_t)pfUInt(pf, "tls_mode", 0);
  o.mqttUser = pfStr(pf, "mqtt_user");
  o.mqttPass = pfStr(pf, "mqtt_pass");
  o.prefix = pfStr(pf, "prefix", "deye");
  o.clientId = pfStr(pf, "client_id");
  o.caUploaded = pfBool(pf, "ca_uploaded", false);

  o.scanPageSize = (uint8_t)pfUInt(pf, "scan_page_size", 20);
}

String settingsV2RandomPrefix() {
  uint32_t mac = (uint32_t)(ESP.getEfuseMac() & 0xFFFFFF);
  uint32_t r = esp_random();
  char buf[16];
  snprintf(buf, sizeof(buf), "deye%06x%04x", (unsigned)mac, (unsigned)(r & 0xFFFF));
  return String(buf);
}
