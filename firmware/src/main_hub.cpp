/*
 * Deye Hub - GyverHUB firmware (new core, v1)
 *
 * This file is a new firmware entry point that replaces the old multi-task
 * core with one cooperative loop and a GyverHUB control panel.
 *
 * Reused from the old firmware (same repository, proven blocks):
 *   - ConfigManager      /config.json in LittleFS, device id from MAC
 *   - TransportManager   BLE / Solarman V5 / RS-485
 *   - DeyeProtocol       register map, read-back verified writes, WriteGuard
 *   - NetworkManager     deye/{id}/telemetry for the mobile app and server
 *
 * New:
 *   - GyverHUB panel over MQTT (labels, control tab, device tab)
 *   - small setup page on port 80 (WiFi, transport, MQTT, hub net)
 *
 * Build: pio run -e esp32-s3-gyverhub
 * The old firmware (src/main.cpp) is unchanged and still builds.
 */

// GyverHUB over MQTT only: no HTTP/WS bridges, so port 80 stays free for the
// setup page.
#define GH_NO_STREAM
#define GH_NO_WS
#define GH_NO_HTTP

#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <GyverHub.h>

#include "config/ConfigManager.h"
#include "transport/TransportManager.h"
#include "diag/RegisterScanner.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
SemaphoreHandle_t transportMutex = nullptr;
#include "protocol/DeyeProtocol.h"
#include "network/NetworkManager.h"
#include "link/LinkAuth.h"
#include "web/LiveFields.h"
#include "version.h"

#define SETUP_AP_SSID "DeyeHub-setup"
#define SETUP_AP_PASS "deye1234"
#define UI_UPDATE_MS 2000

ConfigManager config;
TransportManager transport(config);
NetworkManager network(config);
DeyeProtocol* deye = nullptr;
GyverHub* hub = nullptr;
WebServer setupServer(80);
devlink::CommandGate linkGate;

// ---------------------------------------------------------------------------
// Live state
// ---------------------------------------------------------------------------
struct Live {
  float pv = NAN;
  float pvToday = NAN;
  float soc = NAN;
  float battery = NAN;
  float batteryV = NAN;
  float grid = NAN;
  float gridV = NAN;
  float load = NAN;
  float loadV = NAN;
  char state[24] = "немає даних";
  char alarm[24] = "--";
  char updated[24] = "--";
};
static Live live;

// Last snapshot for the phone app: GET /status and GET /api/live.
static String liveTelemetryJson;
static String liveFieldsJson = "null";
static uint32_t liveUpdatedMs = 0;
static bool lastPollOk = false;

static char t_pv[20] = "--";
static char t_soc[20] = "--";
static char t_bat[20] = "--";
static char t_grid[20] = "--";
static char t_load[20] = "--";
static char t_res[72] = "--";

// Control tab values, filled from /settings reads.
static uint8_t ctlWorkMode = 0;
static bool ctlGridCharge = false;
static uint16_t ctlChargeA = 0;
static uint16_t ctlDischargeA = 0;

// Work is queued by the panel and by MQTT commands, then executed in loop().
static bool pendingApply = false;
static bool pendingPoll = false;
static bool pendingSettings = false;
static bool servicesStarted = false;

struct QueuedCommand {
  uint8_t type;  // 0 none, 1 work mode, 2 grid charge, 3 charge A, 4 discharge A
  uint16_t value;
  char id[28];
};
static QueuedCommand queuedCommand = {};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static void fmtValue(char* dst, size_t len, float v, const char* unit) {
  if (isnan(v)) {
    snprintf(dst, len, "--");
  } else {
    snprintf(dst, len, "%.0f %s", v, unit);
  }
}

static void copyText(char* dst, size_t len, JsonVariantConst src, const char* fallback) {
  const char* s = src | fallback;
  strlcpy(dst, s ? s : fallback, len);
}

static void refreshTexts() {
  fmtValue(t_pv, sizeof(t_pv), live.pv, "Вт");
  fmtValue(t_soc, sizeof(t_soc), live.soc, "%");
  fmtValue(t_bat, sizeof(t_bat), live.battery, "Вт");
  fmtValue(t_grid, sizeof(t_grid), live.grid, "Вт");
  fmtValue(t_load, sizeof(t_load), live.load, "Вт");
}

static void applyTelemetry(JsonDocument& telemetry) {
  // Keep the nested snapshot and the flat card fields (pv_power, battery_soc,
  // ...) for the phone app; no second register read.
  liveTelemetryJson = "";
  serializeJson(telemetry, liveTelemetryJson);
  liveFieldsJson = buildLiveFields(liveTelemetryJson);

  DynamicJsonDocument doc(2048);
  if (deserializeJson(doc, liveFieldsJson)) return;

  live.pv = doc["pv_power"] | NAN;
  live.pvToday = doc["pv_energy_today"] | NAN;
  live.soc = doc["battery_soc"] | NAN;
  live.battery = doc["battery_power"] | NAN;
  live.batteryV = doc["battery_voltage"] | NAN;
  live.grid = doc["grid_power"] | NAN;
  live.gridV = doc["grid_voltage"] | NAN;
  live.load = doc["load_power"] | NAN;
  live.loadV = doc["load_voltage"] | NAN;
  copyText(live.state, sizeof(live.state), doc["inverter_status"], "немає даних");

  // Alarm is not part of the flat card fields; read it from the snapshot.
  copyText(live.alarm, sizeof(live.alarm), telemetry["alarm"], "--");

  liveUpdatedMs = millis();
  lastPollOk = true;
  refreshTexts();
}

static void pollTelemetry(bool slowCycle) {
  if (!deye || !transport.isConnected()) return;

  static DynamicJsonDocument telemetry(4096);
  telemetry.clear();
  deye->setPowerScaleSetting(config.getPowerScale());
  if (!deye->readTelemetry(telemetry, slowCycle)) {
    lastPollOk = false;
    Serial.printf("Poll failed: %s\n", deye->getLastError());
    return;
  }

  applyTelemetry(telemetry);
  network.publishTelemetry(telemetry.as<JsonVariantConst>());
}

static void readSettings() {
  if (!deye || !transport.isConnected()) return;

  static DynamicJsonDocument doc(1536);
  doc.clear();
  if (!deye->readSettings(doc)) {
    Serial.printf("Settings read failed: %s\n", deye->getLastError());
    return;
  }
  JsonObjectConst s = doc["settings"].as<JsonObjectConst>();
  if (s.isNull()) return;

  ctlWorkMode = s["work_mode_code"] | 0;
  ctlGridCharge = s["grid_charge"] | false;
  ctlChargeA = s["max_charge_a"] | 0;
  ctlDischargeA = s["max_discharge_a"] | 0;
  network.publishSettings(doc.as<JsonVariantConst>());
}

static void applyControl() {
  if (!deye || !transport.isConnected()) {
    strlcpy(t_res, "Немає зв'язку з логером", sizeof(t_res));
    return;
  }
  if (!config.writesEnabled()) {
    strlcpy(t_res, "Запис вимкнено (read_only / local_lock)", sizeof(t_res));
    return;
  }

  bool ok = true;
  ok = deye->setWorkMode(ctlWorkMode) && ok;
  ok = deye->setGridCharge(ctlGridCharge) && ok;
  ok = deye->setMaxChargeCurrent(ctlChargeA) && ok;
  ok = deye->setMaxDischargeCurrent(ctlDischargeA) && ok;

  if (ok) {
    strlcpy(t_res, "Застосовано і перевірено", sizeof(t_res));
  } else {
    snprintf(t_res, sizeof(t_res), "Помилка: %s", deye->getLastError());
  }
  Serial.printf("Apply: %s\n", t_res);

  network.publishAck("panel", ok, ok ? "" : deye->getLastError());
  readSettings();
}

// ---------------------------------------------------------------------------
// GyverHUB panel
// ---------------------------------------------------------------------------
void buildUI(gh::Builder& b) {
  static uint8_t tab = 0;
  if (b.Tabs_("tab", &tab).text("Огляд;Керування;Пристрій").click()) b.refresh();

  const Config& cfg = config.get();
  const bool writesOk = !cfg.read_only && !cfg.local_lock;

  b.show(tab == 0);
  if (b.beginRow()) {
    b.Label_("pv", t_pv).label("Сонце").size(1);
    b.Label_("soc", t_soc).label("Заряд батареї").size(1);
    b.Label_("bat", t_bat).label("Батарея").size(1);
    b.endRow();
  }
  if (b.beginRow()) {
    b.Label_("grid", t_grid).label("Мережа").size(1);
    b.Label_("load", t_load).label("Навантаження").size(1);
    b.endRow();
  }
  b.Label_("state", live.state).label("Стан інвертора");
  b.Label_("alarm", live.alarm).label("Аварії");

  b.show(tab == 1);
  if (!writesOk) {
    b.Label("Керування вимкнено: read_only або local_lock у налаштуваннях");
  }
  b.Select_("mode", &ctlWorkMode)
      .text("selling_first;zero_export_to_load;zero_export_to_ct")
      .label("Режим роботи")
      .disabled(!writesOk);
  b.Switch_("gchg", &ctlGridCharge).label("Заряд від мережі").disabled(!writesOk);
  b.Slider_("chg", &ctlChargeA).range(0, 100, 1).unit("А").label("Макс. заряд").disabled(!writesOk);
  b.Slider_("dis", &ctlDischargeA).range(0, 100, 1).unit("А").label("Макс. розряд").disabled(!writesOk);
  if (b.beginRow()) {
    if (b.Button().label("Застосувати").icon("f00c").disabled(!writesOk).click()) pendingApply = true;
    if (b.Button().label("Перечитати").icon("f021").click()) pendingSettings = true;
    b.endRow();
  }
  b.Label_("res", t_res).label("Результат");

  b.show(tab == 2);
  b.Label_("dev", cfg.mqtt_client_id.c_str()).label("ID плати");
  b.Label_("fw", String(DEYE_HUB_VERSION) + " gyverhub").label("Прошивка");
  b.Label_("ip", WiFi.localIP().toString().c_str()).label("IP");
  {
    static char rssi[24] = "--";
    snprintf(rssi, sizeof(rssi), "%d dBm", WiFi.RSSI());
    b.Label_("rssi", rssi).label("Сигнал");
  }
  {
    static char up[24] = "--";
    snprintf(up, sizeof(up), "%lu хв", (unsigned long)(millis() / 60000UL));
    b.Label_("up", up).label("Працює");
  }
  b.Label_("tr", transport.getTransportName()).label("Транспорт");
  b.Label_("mqtt", network.isMQTTConnected() ? "сервер: є" : "сервер: немає").label("MQTT до застосунку");
  if (b.Button().label("Перечитати телеметрію").icon("f021").click()) pendingPoll = true;
  b.show();
}

// ---------------------------------------------------------------------------
// MQTT commands from the app / server
// ---------------------------------------------------------------------------
void publishPong(const String& cmdId) {
  StaticJsonDocument<128> extra;
  extra["cmd_id"] = cmdId;
  extra["status"] = "pong";
  network.publishStatus("online", extra.as<JsonVariantConst>());
}

void onServerCommand(const String& payload, const JsonDocument& doc) {
  (void)payload;
  String command = doc["command"] | "";
  if (command.isEmpty()) command = doc["action"] | "";
  if (command.isEmpty()) return;

  const String cmdId = doc["cmd_id"] | "";
  const Config& cfg = config.get();

  linkGate.configure(cfg.link_secret.c_str(), cfg.link_require_sig);
  const devlink::Verdict verdict = devlink::checkCommand(
      linkGate, cfg.mqtt_client_id.c_str(), doc, cmdId.c_str(), command.c_str(),
      (uint32_t)time(nullptr), millis());
  if (verdict != devlink::Verdict::Ok && verdict != devlink::Verdict::NotRequired) {
    Serial.printf("Link: command refused: %s\n", devlink::verdictReason(verdict));
    network.publishAck(cmdId, false, devlink::verdictReason(verdict));
    return;
  }

  if (command == "ping") {
    publishPong(cmdId);
    return;
  }
  if (command == "read_settings") {
    pendingSettings = true;
    network.publishAck(cmdId, true, "");
    return;
  }

  if (!config.writesEnabled()) {
    network.publishAck(cmdId, false, "read_only or local_lock enabled");
    return;
  }

  JsonObjectConst params = doc["params"].as<JsonObjectConst>();
  QueuedCommand cmd = {};
  if (command == "set_work_mode") {
    cmd.type = 1;
    cmd.value = params["mode"] | 0;
  } else if (command == "set_grid_charge") {
    cmd.type = 2;
    cmd.value = (params["enable"] | false) ? 1 : 0;
  } else if (command == "set_max_charge_current") {
    cmd.type = 3;
    cmd.value = params["amps"] | 0;
  } else if (command == "set_max_discharge_current") {
    cmd.type = 4;
    cmd.value = params["amps"] | 0;
  } else {
    network.publishAck(cmdId, false, "unknown command");
    return;
  }
  strlcpy(cmd.id, cmdId.c_str(), sizeof(cmd.id));
  queuedCommand = cmd;
}

static void runQueuedCommand() {
  if (queuedCommand.type == 0 || !deye || !transport.isConnected()) return;
  QueuedCommand cmd = queuedCommand;
  queuedCommand.type = 0;

  bool ok = false;
  switch (cmd.type) {
    case 1: ok = deye->setWorkMode(cmd.value); break;
    case 2: ok = deye->setGridCharge(cmd.value != 0); break;
    case 3: ok = deye->setMaxChargeCurrent(cmd.value); break;
    case 4: ok = deye->setMaxDischargeCurrent(cmd.value); break;
    default: break;
  }
  network.publishAck(String(cmd.id), ok, ok ? "" : deye->getLastError());
  Serial.printf("MQTT command %u -> %s\n", cmd.type, ok ? "ok" : deye->getLastError());
  if (ok) readSettings();
}

// ---------------------------------------------------------------------------
// Setup page
// ---------------------------------------------------------------------------
static String setupPage() {
  const Config& cfg = config.get();
  String html =
      F("<!doctype html><meta charset='utf-8'><title>Deye Hub setup</title>"
        "<style>body{font:15px sans-serif;max-width:520px;margin:20px auto}"
        "label{display:block;margin:10px 0 2px}input,select{width:100%;padding:6px}"
        "button{margin-top:16px;padding:10px 18px}</style>"
        "<h2>Deye Hub - GyverHUB</h2><form method='post' action='/save'>");
  auto field = [&html](const char* name, const char* label, const String& value) {
    html += F("<label>");
    html += label;
    html += F("</label><input name='");
    html += name;
    html += F("' value='");
    html += value;
    html += F("'>");
  };
  field("ssid", "WiFi SSID", cfg.wifi_ssid);
  field("pass", "WiFi пароль", cfg.wifi_password);
  html += F("<label>Транспорт</label><select name='tr'>");
  html += F("<option value='0'");
  if (cfg.transport_mode == TRANSPORT_BLE) html += F(" selected");
  html += F(">BLE (WiBLE)</option><option value='1'");
  if (cfg.transport_mode == TRANSPORT_WIFI_SOLARMAN) html += F(" selected");
  html += F(">Solarman V5 (порт 8899)</option><option value='2'");
  if (cfg.transport_mode == TRANSPORT_RS485) html += F(" selected");
  html += F(">RS-485</option></select>");
  field("ip", "IP логера (порожньо = автопошук)", cfg.inverter_ip);
  field("sn", "SN логера", String(cfg.inverter_sn));
  field("msrv", "MQTT сервер (застосунок)", cfg.mqtt_server);
  field("mport", "MQTT порт (TLS 8883)", String(cfg.mqtt_port));
  field("muser", "MQTT логін", cfg.mqtt_username);
  field("mpass", "MQTT пароль", cfg.mqtt_password);
  field("hnet", "GyverHUB мережа", cfg.hub_net);
  field("hport", "GyverHUB MQTT порт", String(cfg.hub_port));
  html += F("<label><input type='checkbox' name='htls' style='width:auto'");
  if (cfg.hub_tls) html += F(" checked");
  html += F("> GyverHUB через TLS (порт 8883)</label>");
  field("poll", "Інтервал опитування, с (5..300)", String(cfg.poll_interval_sec));
  html += F("<label><input type='checkbox' name='ro' style='width:auto'");
  if (cfg.read_only) html += F(" checked");
  html += F("> Тільки читання (заборонити запис у інвертор)</label>");
  html += F("<button type='submit'>Зберегти і перезавантажити</button></form>");
  return html;
}

static void handleSetupSave() {
  Config cfg = config.get();
  cfg.wifi_ssid = setupServer.arg("ssid");
  cfg.wifi_password = setupServer.arg("pass");
  cfg.transport_mode = (TransportMode)setupServer.arg("tr").toInt();
  cfg.inverter_ip = setupServer.arg("ip");
  cfg.inverter_sn = (uint32_t)strtoul(setupServer.arg("sn").c_str(), nullptr, 10);
  cfg.mqtt_server = setupServer.arg("msrv");
  cfg.mqtt_port = (uint16_t)setupServer.arg("mport").toInt();
  cfg.mqtt_username = setupServer.arg("muser");
  cfg.mqtt_password = setupServer.arg("mpass");
  cfg.hub_net = setupServer.arg("hnet");
  cfg.hub_port = (uint16_t)setupServer.arg("hport").toInt();
  cfg.hub_tls = setupServer.hasArg("htls");
  cfg.poll_interval_sec = (uint16_t)setupServer.arg("poll").toInt();
  cfg.read_only = setupServer.hasArg("ro");

  if (cfg.hub_net.isEmpty()) cfg.hub_net = "DeyeHub";
  if (cfg.hub_port == 0) cfg.hub_port = cfg.hub_tls ? 8883 : 1883;
  if (cfg.poll_interval_sec < 5) cfg.poll_interval_sec = 5;
  if (cfg.poll_interval_sec > 300) cfg.poll_interval_sec = 300;

  const bool ok = config.save(cfg);
  setupServer.send(200, "text/html",
                   ok ? F("<meta charset='utf-8'>Збережено. Плата перезавантажується.")
                      : F("<meta charset='utf-8'>Не збережено. Перевірте SSID і порти."));
  if (ok) {
    delay(600);
    ESP.restart();
  }
}

// GET /status — the same few fields the phone app reads from firmware v1.
static void handleStatusJson() {
  const Config& cfg = config.get();
  DynamicJsonDocument doc(1536);
  doc["device_id"] = cfg.mqtt_client_id;
  doc["fw_version"] = DEYE_HUB_VERSION;
  doc["fw_build"] = "gyverhub";
  doc["wifi_connected"] = (WiFi.status() == WL_CONNECTED);
  doc["ip"] = WiFi.localIP().toString();
  doc["rssi"] = WiFi.RSSI();
  doc["transport_name"] = transport.getTransportName();
  doc["transport_connected"] = transport.isConnected();
  doc["transport_error"] = transport.getLastError();
  doc["inverter_ip"] = cfg.inverter_ip;
  doc["logger_sn"] = (uint32_t)cfg.inverter_sn;
  doc["poll_interval_sec"] = cfg.poll_interval_sec;
  doc["read_only"] = cfg.read_only;
  doc["local_lock"] = cfg.local_lock;
  doc["writes_enabled"] = !cfg.read_only && !cfg.local_lock;
  doc["uptime"] = millis() / 1000;
  doc["telemetry_age_sec"] =
      liveUpdatedMs ? (long)((millis() - liveUpdatedMs) / 1000UL) : -1L;

  JsonObject poll = doc.createNestedObject("poll");
  poll["last_ok"] = lastPollOk;
  poll["last_error"] = transport.getLastError();

  String out;
  serializeJson(doc, out);
  setupServer.sendHeader("Cache-Control", "no-store");
  setupServer.send(200, "application/json; charset=utf-8", out);
}

// GET /api/live — flat fields for the card, missing values stay null.
static void handleLiveJson() {
  const bool has = liveUpdatedMs != 0 && !liveTelemetryJson.isEmpty();
  const long ageMs = has ? (long)(millis() - liveUpdatedMs) : -1L;

  // Auto-start extended register scan (background) when stale/never done.
  IModbusTransport* trHub = transport.getTransport();
  const auto& rsHub = registerScanner.getState();
  const uint32_t nowHub = millis();
  if (!rsHub.running && trHub && trHub->isConnected() &&
      (rsHub.lastFinishedMs == 0 || nowHub - rsHub.lastFinishedMs > 300000UL)) {
    registerScanner.begin(trHub);
    registerScanner.start();
  }

  // Build cached registers JSON.
  String regsJson = "null";
  if (rsHub.results && rsHub.currentIndex > 0) {
    String buf;
    buf.reserve(rsHub.currentIndex * 96);
    buf += "[";
    bool firstReg = true;
    for (size_t i = 0; i < rsHub.currentIndex; i++) {
      const auto& r = rsHub.results[i];
      if (!firstReg) buf += ",";
      firstReg = false;
      buf += "{\"addr\":";
      buf += r.addr;
      buf += ",\"name\":\"";
      buf += (r.name ? r.name : "");
      buf += "\",\"success\":";
      buf += (r.success ? "true" : "false");
      if (r.success) {
        buf += ",\"raw\":";
        buf += r.rawValue[0];
        if (r.count > 1) {
          buf += ",\"raw_values\":[";
          for (uint8_t j = 0; j < r.count; j++) {
            if (j) buf += ",";
            buf += r.rawValue[j];
          }
          buf += "]";
        }
        if (!isnan(r.scaledValue)) { buf += ",\"scaled\":"; buf += r.scaledValue; }
        if (!isnan(r.calculatedValue)) { buf += ",\"calculated\":"; buf += r.calculatedValue; }
        if (r.unit && r.unit[0]) { buf += ",\"unit\":\""; buf += r.unit; buf += "\""; }
      } else if (!r.error.isEmpty()) {
        buf += ",\"error\":\""; buf += r.error; buf += "\"";
      }
      if (r.category && r.category[0]) { buf += ",\"category\":\""; buf += r.category; buf += "\""; }
      buf += "}";
    }
    buf += "]";
    regsJson = buf;
  }

  String out;
  out.reserve(liveFieldsJson.length() + liveTelemetryJson.length() + regsJson.length() + 160);
  out += "{\"age_ms\":";
  out += ageMs;
  out += ",\"stale\":";
  out += (!has || ageMs > 30000L) ? "true" : "false";
  out += ",\"telemetry\":";
  out += has ? liveTelemetryJson : String("null");
  out += ",\"fields\":";
  out += liveFieldsJson;
  out += ",\"registers\":";
  out += regsJson;
  out += ",\"registers_age_ms\":";
  out += (rsHub.lastFinishedMs ? (long)(nowHub - rsHub.lastFinishedMs) : -1);
  out += "}";

  setupServer.sendHeader("Cache-Control", "no-store");
  setupServer.send(200, "application/json; charset=utf-8", out);
}

static void startSetupServer() {
  setupServer.on("/", HTTP_GET, []() { setupServer.send(200, "text/html", setupPage()); });
  setupServer.on("/save", HTTP_POST, handleSetupSave);
  setupServer.on("/status", HTTP_GET, []() { handleStatusJson(); });
  setupServer.on("/api/live", HTTP_GET, []() { handleLiveJson(); });
  setupServer.begin();
}

// ---------------------------------------------------------------------------
// WiFi + services
// ---------------------------------------------------------------------------
static bool connectWifi(uint32_t timeoutMs) {
  const Config& cfg = config.get();
  if (cfg.wifi_ssid.isEmpty()) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(cfg.wifi_ssid.c_str(), cfg.wifi_password.c_str());
  Serial.printf("WiFi: connecting to '%s'\n", cfg.wifi_ssid.c_str());
  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) delay(200);
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("WiFi: OK, IP %s\n", WiFi.localIP().toString().c_str());
    return true;
  }
  Serial.println("WiFi: not connected");
  return false;
}

static void startServices() {
  if (servicesStarted) return;
  const Config& cfg = config.get();

  network.begin();
  network.onCommand(onServerCommand);

  if (transport.initialize() && transport.getTransport()) {
    Serial.printf("Transport ready: %s\n", transport.getTransportName());
  } else {
    Serial.printf("Transport not ready: %s\n", transport.getLastError());
  }
  if (!deye) deye = new DeyeProtocol(transport.getTransport());
  deye->setTransport(transport.getTransport());
  deye->setRegisterProfile(cfg.inverter_profile);
  registerScanner.begin(transport.getTransport());

  // GyverHUB keeps the strings, so they must outlive this function.
  static char hubNet[32];
  static char hubName[32];
  static String hubHost;
  static String hubUser;
  static String hubPass;
  strlcpy(hubNet, cfg.hub_net.c_str(), sizeof(hubNet));
  strlcpy(hubName, cfg.mqtt_client_id.c_str(), sizeof(hubName));
  hubHost = cfg.mqtt_server;
  hubUser = cfg.mqtt_username;
  hubPass = cfg.mqtt_password;

  // TLS: the local GyverHub copy (lib/GyverHub) can use WiFiClientSecure.
  // /certs/ca.crt is the same CA as for NetworkManager; without it the
  // certificate is not checked (GyverHUB follows the mqtt_allow_insecure rule).
  static String hubCa;
  hubCa = "";
  File caFile = LittleFS.open("/certs/ca.crt", "r");
  if (caFile) {
    hubCa = caFile.readString();
    caFile.close();
  }
  if (cfg.hub_tls && hubCa.isEmpty() && !cfg.mqtt_allow_insecure) {
    Serial.println("GyverHUB TLS: no /certs/ca.crt, certificate will not be checked");
  }

  hub = new GyverHub(hubNet, hubName, "f2e7");
  hub->onBuild(buildUI);
  if (!hubHost.isEmpty()) {
    hub->mqtt.tls(cfg.hub_tls, hubCa.length() ? hubCa.c_str() : nullptr);
    hub->mqtt.config(hubHost.c_str(), cfg.hub_port, hubUser, hubPass);
    Serial.printf("GyverHUB: %s/%s over %s:%u (%s)\n", hubNet, hubName, hubHost.c_str(),
                  cfg.hub_port, cfg.hub_tls ? (hubCa.length() ? "TLS + CA" : "TLS, no CA check") : "plain");
  } else {
    Serial.println("GyverHUB: no MQTT server, panel waits for setup");
  }
  hub->begin();

  servicesStarted = true;
  pendingPoll = true;
  pendingSettings = true;
}

// ---------------------------------------------------------------------------
// Arduino entry points
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\n=== Deye Hub GyverHUB v%s ===\n", DEYE_HUB_VERSION);

  if (!LittleFS.begin(false) && !LittleFS.begin(true)) {
    Serial.println("LittleFS: mount failed");
  }
  config.load();
  config.ensureDeviceId();

  startSetupServer();

  if (!connectWifi(20000)) {
    Serial.println("No WiFi: starting setup access point");
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(SETUP_AP_SSID, SETUP_AP_PASS);
    Serial.printf("Setup AP: %s / %s, page http://%s/\n", SETUP_AP_SSID, SETUP_AP_PASS,
                  WiFi.softAPIP().toString().c_str());
  } else {
    startServices();
  }
}

void loop() {
  setupServer.handleClient();

  if (!servicesStarted) {
    static uint32_t lastWifiTry = 0;
    if (connectWifi(15000)) {
      WiFi.softAPdisconnect(true);
      startServices();
    } else {
      lastWifiTry = millis();
      (void)lastWifiTry;
      delay(5000);
      return;
    }
  }

  network.loop();

  // Background extended register scan (non-blocking, cooperative).
  registerScanner.loop();

  // Transport is created only after WiFi is up; retry it here if it failed.
  if (!transport.getTransport()) {
    static uint32_t lastInit = 0;
    if (millis() - lastInit > 10000) {
      lastInit = millis();
      if (transport.initialize() && transport.getTransport()) {
        deye->setTransport(transport.getTransport());
        registerScanner.begin(transport.getTransport());
        pendingPoll = true;
      }
    }
  }

  if (pendingApply) {
    pendingApply = false;
    applyControl();
  }
  runQueuedCommand();

  const uint32_t now = millis();
  static uint32_t lastPoll = 0;
  static uint32_t lastSlow = 0;
  static uint32_t lastSettings = 0;
  const uint32_t intervalMs = (uint32_t)config.getPollIntervalSec() * 1000UL;

  const bool forced = pendingPoll;
  if (forced || (intervalMs && now - lastPoll >= intervalMs)) {
    pendingPoll = false;
    lastPoll = now;
    const bool slow = (lastSlow == 0) || (now - lastSlow >= 60000UL);
    if (slow) lastSlow = now;
    pollTelemetry(slow);
  }

  if (pendingSettings || lastSettings == 0 || now - lastSettings >= 60000UL) {
    pendingSettings = false;
    lastSettings = now;
    readSettings();
  }

  if (hub) {
    hub->tick();

    static gh::Timer uiTimer(UI_UPDATE_MS);
    if (uiTimer) {
      refreshTexts();
      gh::Update upd(hub);
      upd.update("pv").value(t_pv);
      upd.update("soc").value(t_soc);
      upd.update("bat").value(t_bat);
      upd.update("grid").value(t_grid);
      upd.update("load").value(t_load);
      upd.update("state").value(live.state);
      upd.update("alarm").value(live.alarm);
      upd.update("res").value(t_res);
      upd.send();
    }
  }

  delay(2);
}
