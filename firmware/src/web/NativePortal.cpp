#include "NativePortal.h"
#include "PortalPage.h"
#include "../protocol/TelemetryCache.h"
#include "../protocol/HistoryBuffer.h"
#include "../diag/RuntimeStats.h"
#include "../diag/RegisterScanner.h"
#include "../../include/version.h"
#include "../v2/scanner_view.h"
#include <WiFi.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <LittleFS.h>

extern RegisterScanner registerScanner;

NativePortal::NativePortal(SettingsV2& settings, PairsFile& config, FallbackAp& fallback, CloudMqtt& cloud)
    : settings_(settings), config_(config), fallback_(fallback), cloud_(cloud), server_(80) {}

bool NativePortal::authenticate() {
  if (settings_.pin <= 1000) return true;
  const String pin = String(settings_.pin);
  if (server_.authenticate("admin", pin.c_str())) return true;
  server_.requestAuthentication(BASIC_AUTH, "Deye Hub Portal");
  return false;
}

void NativePortal::sendJson(int code, JsonDocument& doc) {
  String body;
  serializeJson(doc, body);
  server_.send(code, "application/json; charset=utf-8", body);
}

void NativePortal::handleRoot() {
  if (!authenticate()) return;
  server_.send_P(200, "text/html; charset=utf-8", DEYE_HUB_PORTAL_HTML);
}

void NativePortal::handleStatus() {
  if (!authenticate()) return;
  DynamicJsonDocument doc(8192);
  doc["version"] = DEYE_HUB_VERSION;
  doc["uptime_s"] = millis() / 1000UL;
  JsonObject wifi = doc.createNestedObject("wifi");
  wifi["connected"] = WiFi.isConnected();
  wifi["ssid"] = WiFi.isConnected() ? WiFi.SSID() : settings_.wifiSsid;
  wifi["ip"] = WiFi.isConnected() ? WiFi.localIP().toString() : "";
  wifi["rssi"] = WiFi.isConnected() ? WiFi.RSSI() : 0;
  JsonObject ap = doc.createNestedObject("ap");
  ap["active"] = WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA;
  ap["ssid"] = fallback_.getSsid();
  ap["ip"] = WiFi.softAPIP().toString();
  JsonObject transport = doc.createNestedObject("transport");
  transport["connected"] = settings_.transportConnected;
  transport["mode"] = settings_.transportMode;
  JsonObject inverter = doc.createNestedObject("inverter");
  inverter["ip"] = settings_.inverterIp;
  inverter["serial"] = settings_.serialValid ? settings_.inverterSerial : "";
  if (TelemetryCache::ageMs() == UINT32_MAX) doc["telemetry_age_ms"] = nullptr;
  else doc["telemetry_age_ms"] = TelemetryCache::ageMs();
  String telemetry = TelemetryCache::get();
  if (telemetry.length()) {
    DynamicJsonDocument telemetryDoc(4096);
    DeserializationError err = deserializeJson(telemetryDoc, telemetry);
    if (err) {
      doc["telemetry_error"] = err.c_str();
    } else {
      doc["telemetry"] = telemetryDoc.as<JsonVariantConst>();
    }
  } else {
    doc["telemetry"] = nullptr;
  }
  JsonObject safety = doc.createNestedObject("safety");
  safety["read_only"] = true;
  safety["writes_enabled"] = false;
  JsonObject scanner = doc.createNestedObject("scanner");
  scanner["running"] = registerScanner.isRunning();
  scanner["progress"] = scannerViewProgress();
  JsonObject system = doc.createNestedObject("system");
  system["heap_free"] = ESP.getFreeHeap();
  system["heap_min"] = ESP.getMinFreeHeap();
  system["heap_largest"] = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
  system["chip_model"] = ESP.getChipModel();
  system["cpu_mhz"] = ESP.getCpuFreqMHz();
  JsonObject settings = doc.createNestedObject("settings");
  settings["wifi_ssid"] = settings_.wifiSsid;
  settings["hostname"] = settings_.hostname;
  settings["transport_mode"] = settings_.transportMode;
  settings["inverter_model"] = settings_.inverterModel;
  settings["inverter_ip"] = settings_.inverterIp;
  settings["inverter_sn"] = settings_.inverterSn;
  settings["modbus_slave_id"] = settings_.modbusSlaveId;
  settings["rs485_baud"] = settings_.rs485Baud;
  settings["poll_interval_sec"] = settings_.pollIntervalSec;
  settings["inverter_profile"] = settings_.inverterProfile;
  settings["mqtt_en"] = settings_.mqttEn;
  settings["mqtt_host"] = settings_.mqttHost;
  settings["mqtt_port"] = settings_.mqttPort;
  settings["tls_mode"] = settings_.tlsMode;
  settings["mqtt_user"] = settings_.mqttUser;
  settings["prefix"] = settings_.prefix;
  settings["client_id"] = settings_.clientId;
  JsonObject cloud = doc.createNestedObject("cloud");
  cloud["state"] = cloud_.lastError();
  cloud["connected"] = cloud_.connected();
  cloud["ca_uploaded"] = settings_.caUploaded;
  sendJson(200, doc);
}

void NativePortal::handleWifiScan() {
  if (!authenticate()) return;
  if (server_.method() == HTTP_POST) {
    const int state = WiFi.scanComplete();
    if (state != WIFI_SCAN_RUNNING) {
      WiFi.scanDelete();
      WiFi.scanNetworks(true, true);
    }
    StaticJsonDocument<128> doc;
    doc["state"] = "scanning";
    sendJson(202, doc);
    return;
  }
  StaticJsonDocument<2048> doc;
  const int state = WiFi.scanComplete();
  if (state == WIFI_SCAN_RUNNING || state == WIFI_SCAN_FAILED) {
    doc["state"] = state == WIFI_SCAN_RUNNING ? "scanning" : "failed";
  } else {
    doc["state"] = "done";
    JsonArray list = doc.createNestedArray("networks");
    for (int i = 0; i < state && i < 32; ++i) {
      String ssid = WiFi.SSID(i);
      if (!ssid.length()) continue;
      bool duplicate = false;
      for (JsonObject item : list) if (String((const char*)item["ssid"]) == ssid) duplicate = true;
      if (duplicate) continue;
      JsonObject item = list.createNestedObject();
      item["ssid"] = ssid;
      item["rssi"] = WiFi.RSSI(i);
      item["secure"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    }
    WiFi.scanDelete();
  }
  sendJson(200, doc);
}

void NativePortal::handleWifiConfig() {
  if (!authenticate()) return;
  StaticJsonDocument<512> req;
  if (deserializeJson(req, server_.arg("plain"))) {
    StaticJsonDocument<128> err; err["error"] = "invalid_json"; sendJson(400, err); return;
  }
  String ssid = req["ssid"] | "";
  String pass = req["password"] | "";
  String host = req["hostname"] | "DEYEHUB";
  ssid.trim(); host.trim();
  if (!ssid.length() || ssid.length() > 32 || pass.length() > 64) {
    StaticJsonDocument<128> err; err["error"] = "invalid_wifi_credentials"; sendJson(400, err); return;
  }
  config_.set("wifi_ssid", ssid);
  config_.set("wifi_pass", pass);
  config_.set("hostname", host);
  settings_.wifiSsid = ssid;
  settings_.wifiPass = pass;
  settings_.hostname = host;
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  if (host.length()) WiFi.setHostname(host.c_str());
  WiFi.begin(ssid.c_str(), pass.c_str());
  StaticJsonDocument<192> doc;
  doc["ok"] = true;
  doc["message"] = "Wi-Fi сохранён; выполняется подключение к " + ssid;
  sendJson(200, doc);
}

void NativePortal::handleInverterConfig() {
  if (!authenticate()) return;
  StaticJsonDocument<768> req;
  if (deserializeJson(req, server_.arg("plain"))) {
    StaticJsonDocument<128> err; err["error"] = "invalid_json"; sendJson(400, err); return;
  }
  const int mode = req["transport_mode"] | settings_.transportMode;
  const int slave = req["modbus_slave_id"] | settings_.modbusSlaveId;
  const int baud = req["rs485_baud"] | settings_.rs485Baud;
  const int poll = req["poll_interval_sec"] | settings_.pollIntervalSec;
  String model = req["inverter_model"] | settings_.inverterModel;
  String ip = req["inverter_ip"] | settings_.inverterIp;
  String sn = req["inverter_sn"] | String(settings_.inverterSn);
  if (mode < 0 || mode > 2 || slave < 1 || slave > 247 || baud < 1200 || baud > 115200 || poll < 2 || poll > 120) {
    StaticJsonDocument<128> err; err["error"] = "invalid_inverter_settings"; sendJson(400, err); return;
  }
  config_.set("transport_mode", String(mode));
  config_.set("modbus_slave_id", String(slave));
  config_.set("rs485_baud", String(baud));
  config_.set("poll_interval_sec", String(poll));
  config_.set("inverter_model", model);
  config_.set("inverter_ip", ip);
  config_.set("inverter_sn", sn);
  settings_.transportMode = mode;
  settings_.modbusSlaveId = slave;
  settings_.rs485Baud = baud;
  settings_.pollIntervalSec = poll;
  settings_.inverterModel = model;
  settings_.inverterIp = ip;
  settings_.inverterSn = sn.toInt();
  StaticJsonDocument<192> doc;
  doc["ok"] = true;
  doc["message"] = "Настройки сохранены. Транспорт и профиль применятся после перезапуска.";
  sendJson(200, doc);
}

void NativePortal::handleCloudConfig() {
  if (!authenticate()) return;
  StaticJsonDocument<768> req;
  if (deserializeJson(req, server_.arg("plain"))) {
    StaticJsonDocument<128> err; err["error"] = "invalid_json"; sendJson(400, err); return;
  }
  String host = req["host"] | "";
  String user = req["user"] | "";
  String pass = req["password"] | "";
  String prefix = req["prefix"] | "deye";
  String client = req["client_id"] | "";
  int port = req["port"] | 8883;
  int tls = req["tls_mode"] | 2;
  bool enabled = req["enabled"] | false;
  if (host.length() > 128 || user.length() > 128 || pass.length() > 128 || prefix.length() > 64 ||
      client.length() > 64 || port < 1 || port > 65535 || tls < 0 || tls > 2) {
    StaticJsonDocument<128> err; err["error"] = "invalid_cloud_settings"; sendJson(400, err); return;
  }
  config_.set("mqtt_en", enabled ? "1" : "0");
  config_.set("mqtt_host", host);
  config_.set("mqtt_port", String(port));
  config_.set("tls_mode", String(tls));
  config_.set("mqtt_user", user);
  config_.set("mqtt_pass", pass);
  config_.set("prefix", prefix);
  config_.set("client_id", client);
  settings_.mqttEn = enabled;
  settings_.mqttHost = host;
  settings_.mqttPort = port;
  settings_.tlsMode = tls;
  settings_.mqttUser = user;
  settings_.mqttPass = pass;
  settings_.prefix = prefix;
  settings_.clientId = client;
  cloud_.requestReconnect();
  StaticJsonDocument<256> doc;
  doc["ok"] = true;
  doc["message"] = "Настройки сохранены; MQTT-клиент перезапускает соединение.";
  sendJson(200, doc);
}

void NativePortal::handleCloudCa() {
  if (!authenticate()) return;
  String pem = server_.arg("plain");
  if (pem.length() < 64 || pem.length() > 8192 ||
      pem.indexOf("-----BEGIN CERTIFICATE-----") < 0 ||
      pem.indexOf("-----END CERTIFICATE-----") < 0) {
    StaticJsonDocument<128> err; err["error"] = "invalid_ca_pem"; sendJson(400, err); return;
  }
  LittleFS.remove("/ca.tmp");
  File file = LittleFS.open("/ca.tmp", "w");
  if (!file) {
    StaticJsonDocument<128> err; err["error"] = "ca_storage_open_failed"; sendJson(500, err); return;
  }
  const size_t written = file.print(pem);
  file.close();
  if (written != pem.length()) {
    LittleFS.remove("/ca.tmp");
    StaticJsonDocument<128> err; err["error"] = "ca_storage_write_failed"; sendJson(500, err); return;
  }
  LittleFS.remove("/ca.pem");
  if (!LittleFS.rename("/ca.tmp", "/ca.pem")) {
    LittleFS.remove("/ca.tmp");
    StaticJsonDocument<128> err; err["error"] = "ca_storage_commit_failed"; sendJson(500, err); return;
  }
  settings_.caUploaded = true;
  config_.set("ca_uploaded", "1");
  cloud_.requestReconnect();
  StaticJsonDocument<160> doc; doc["ok"] = true; doc["message"] = "CA сохранён в LittleFS; MQTT переподключается."; sendJson(200, doc);
}

void NativePortal::handleSecurityPin() {
  if (!authenticate()) return;
  StaticJsonDocument<192> req;
  if (deserializeJson(req, server_.arg("plain"))) {
    StaticJsonDocument<128> err; err["error"] = "invalid_json"; sendJson(400, err); return;
  }
  String pin = req["pin"] | "";
  if (pin.length() && (pin.length() < 4 || pin.length() > 10 || pin.toInt() <= 1000)) {
    StaticJsonDocument<128> err; err["error"] = "pin_must_be_4_to_10_digits_and_greater_than_1000"; sendJson(400, err); return;
  }
  for (size_t i = 0; i < pin.length(); ++i) if (!isDigit(pin[i])) {
    StaticJsonDocument<128> err; err["error"] = "pin_must_be_numeric"; sendJson(400, err); return;
  }
  config_.set("hub_pin", pin);
  settings_.pin = pin.toInt();
  StaticJsonDocument<128> doc; doc["ok"] = true; doc["message"] = "PIN сохранён"; sendJson(200, doc);
}

void NativePortal::handleLogs() {
  if (!authenticate()) return;
  DynamicJsonDocument doc(4096);
  doc["logs_json"] = RuntimeStats::getLogJson();
  sendJson(200, doc);
}

void NativePortal::handleNotFound() {
  if (!authenticate()) return;
  StaticJsonDocument<192> doc;
  doc["error"] = "not_found";
  doc["path"] = server_.uri();
  sendJson(404, doc);
}

void NativePortal::handleOptions() {
  server_.sendHeader("Access-Control-Allow-Origin", "*");
  server_.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  server_.sendHeader("Access-Control-Allow-Headers", "Content-Type,Authorization");
  server_.send(204);
}

void NativePortal::begin() {
  server_.on("/", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  server_.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
  server_.on("/api/wifi/scan", HTTP_POST, [this]() { handleWifiScan(); });
  server_.on("/api/wifi/config", HTTP_POST, [this]() { handleWifiConfig(); });
  server_.on("/api/inverter/config", HTTP_POST, [this]() { handleInverterConfig(); });
  server_.on("/api/cloud/config", HTTP_POST, [this]() { handleCloudConfig(); });
  server_.on("/api/cloud/ca", HTTP_POST, [this]() { handleCloudCa(); });
  server_.on("/api/security/pin", HTTP_POST, [this]() { handleSecurityPin(); });
  server_.on("/api/log", HTTP_GET, [this]() { handleLogs(); });
  server_.onNotFound([this]() { handleNotFound(); });
  server_.begin();
  Serial.println("Portal: native HTTP server started on port 80");
}

void NativePortal::loop() {
  server_.handleClient();
}
