/*
 * Deye Hub v2 skeleton — Stage 1.
 * GyverHub instance, PairsFile storage and the six-tab UI shell.
 * The old v1 main.cpp is still the active firmware; this module is staged
 * here so PlatformIO compiles the patched vendored GyverHub (incl. TLS).
 */
#include <Arduino.h>
#include <GyverHub.h>
#include <LittleFS.h>
#include <PairsFile.h>
#include "../include/version.h"

// GyverHub: network prefix, device name, FontAwesome icon.
// Prefix is the "password" for discovery — in v2 it is generated/stored in PairsFile.
static GyverHub v2hub("deye", "Deye Hub", "f6ad");

// Settings live in LittleFS, bound directly to widgets.
static PairsFile v2cfg(&LittleFS, "/deye_v2.cfg", 3000);

// Cached telemetry for build() — no allocations / no delay() there.
struct V2Cache {
  float pvW = 0, battW = 0, gridW = 0, loadW = 0;
  float battV = 0, battTempC = 0;
  int soc = 0;
  uint32_t inverterSn = 0;
  bool transportConnected = false;
  String scannerStatus;
};
static V2Cache v2cache;

// Cloud settings (PairsFile keys are widget names).
static String cloudHost, cloudLogin, cloudPass, cloudPrefix = "deye", cloudClientId;
static uint16_t cloudPort = 1883;
static uint8_t cloudTlsMode = 0;   // 0 plain, 1 insecure TLS, 2 CA from /ca.pem
static bool cloudEnabled = false;

void v2Build(gh::Builder& b) {
  // Six tabs; all widgets are named so PairsFile/GyverHub keep stable state.
  b.Menu("Мониторинг;Управление;Сканер;Подключение к облаку;Система");

  switch (b.menu()) {
    case 0:  // Мониторинг
      b.Display_("pv", (String(v2cache.pvW, 0) + " W")).label("PV").size(4);
      b.Display_("battery", (String(v2cache.soc) + "%  " + String(v2cache.battV, 1) + " V")).label("Батарея").size(4);
      b.Display_("grid", (String(v2cache.gridW, 0) + " W")).label("Сеть").size(4);
      b.Display_("load", (String(v2cache.loadW, 0) + " W")).label("Нагрузка").size(4);
      break;

    case 1:  // Управление (read_only gate is enforced in onRequest)
      b.Input_("inverter_ip", &v2cfg).label("IP логгера").regex("[0-9\\.]+");
      b.Input_("inverter_sn", &v2cfg).label("SN логгера").regex("[0-9]+");
      b.Switch_("read_only", &v2cfg).label("Только чтение");
      break;

    case 2:  // Сканер
      b.Button_("scan_start").label("Начать сканирование");
      b.Button_("scan_stop").label("Остановить");
      b.Display_("scan_status", v2cache.scannerStatus).label("Статус").rows(4);
      break;

    case 3:  // Подключение к облаку
      b.Switch_("mqtt_en", &cloudEnabled).label("Облачный клиент").attach([](){});
      b.Select_("cloud_preset", &v2cfg).text("Свой сервер;EMQX Cloud;HiveMQ Cloud;Flespi;Публичный").label("Пресет");
      b.Input_("mqtt_host", &cloudHost).label("Host");
      b.Spinner_("mqtt_port", &cloudPort).range(1883, 8883, 1).label("Port");
      b.Input_("mqtt_user", &cloudLogin).label("User");
      b.Pass_("mqtt_pass", &cloudPass).label("Password");
      b.Input_("prefix", &cloudPrefix).label("Prefix");
      b.Input_("client_id", &cloudClientId).label("ClientID");
      b.Select_("tls_mode", &cloudTlsMode).text("TCP 1883;TLS Insecure 8883;TLS CA 8883").label("TLS");
      b.Display_("mqtt_state", v2hub.mqtt.online() ? String(ghc::HubMQTT::decodeMqttState(v2hub.mqtt.state())) : v2hub.mqtt.lastError()).label("Статус MQTT");
      break;

    case 4:  // Система
      b.Display_("fw", DEYE_HUB_VERSION).label("Прошивка");
      b.Display_("transport", v2cache.transportConnected ? "подключён" : "нет связи").label("Транспорт");
      break;
  }
}

// Request gate: with read_only enabled, only local board settings may change.
static bool v2Request(gh::Request& r) {
  if (r.cmd == gh::CMD::Set && (r.name == "inverter_ip" || r.name == "inverter_sn")) {
    // Inverter-side changes are blocked while read_only is active.
    // Board settings (mqtt_*, prefix, tls_mode) are allowed.
    auto ro = v2cfg.get("read_only");
    if (!ro || ro.toString() == "1") return false;
  }
  return true;
}

void v2Setup() {
  v2cfg.begin();
  auto pfx = v2cfg.get("prefix");
  String prefix = pfx ? pfx.toString() : String("deye");
  if (prefix.length()) v2hub.config(prefix, "Deye Hub", "f6ad");
  v2hub.setBufferSize(4096);
  v2hub.setVersion(DEYE_HUB_VERSION);
  v2hub.onBuild(v2Build);
  v2hub.onRequest(v2Request);
  v2hub.begin();

  // Stage 1 TLS check: exercise all three modes from settings.
  // Mode 0 -> plain WiFiClient; 1 -> setInsecure; 2 -> loadCACert("/ca.pem").
  v2hub.mqtt.configSecure(cloudHost, cloudPort, cloudLogin, cloudPass,
                          cloudTlsMode, cloudClientId);
}

void v2Loop() {
  v2hub.tick();
}
