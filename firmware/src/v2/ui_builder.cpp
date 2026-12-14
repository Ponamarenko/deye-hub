/*
 * Deye Hub v2 — GyverHub UI builder (6 tabs).
 * build() only reads cached structs and pre-built strings: no delay(), no heavy
 * allocations. Scanner table is emitted page-by-page from the PSRAM buffer.
 */
#include <Arduino.h>
#include <GyverHub.h>
#include <PairsFile.h>
#include "../include/version.h"
#include "settings_v2.h"
#include "scanner_view.h"
#include "devlink.h"
#include "../transport/TransportManager.h"
#include "../diag/RegisterScanner.h"
#include "../protocol/DeyeProtocol.h"
#include <string.h>

extern GyverHub hub;
extern PairsFile cfg;
extern SettingsV2 settings;
extern gh::Log sysLog;
extern TransportManager transport;
extern RegisterScanner registerScanner;
extern String discStatus;
extern DeyeProtocol* deyeProtocol;
bool startLoggerDiscovery(uint32_t requestSn);

static uint8_t scanPage = 0;
static String logExportText;

static void applyInvSetting(const char* name, int value, bool sw) {
  if (settings.readOnly || !deyeProtocol) return;
  if (xSemaphoreTake(transportMutex, pdMS_TO_TICKS(2000)) != pdTRUE) return;
  bool ok = true;
  if (!strcmp(name, "max_charge_a")) ok = deyeProtocol->setMaxChargeCurrent((uint16_t)value);
  else if (!strcmp(name, "max_discharge_a")) ok = deyeProtocol->setMaxDischargeCurrent((uint16_t)value);
  else if (!strcmp(name, "grid_charge_a")) ok = deyeProtocol->setGridChargeCurrent((uint16_t)value);
  else if (!strcmp(name, "grid_charge")) ok = deyeProtocol->setGridCharge(sw);
  xSemaphoreGive(transportMutex);
  sysLog.print(name); sysLog.print(" -> "); sysLog.println(ok ? "ok" : "fail");
}

static void applyCloudPreset(int preset) {
  const char* host = "";
  uint16_t port = 1883;
  uint8_t tls = 0;
  switch (preset) {
    case 1: port = 8883; tls = 1; break;
    case 2: port = 8883; tls = 1; break;
    case 3: host = "mqtt.flespi.io"; port = 8883; tls = 1; break;
    case 4: host = "test.mosquitto.org"; port = 1883; tls = 0; break;
    default: return;
  }
  if (host[0]) { cfg.set("mqtt_host", String(host)); settings.mqttHost = host; }
  cfg.set("mqtt_port", String(port)); settings.mqttPort = port;
  cfg.set("tls_mode", String(tls)); settings.tlsMode = tls;
  if (preset == 4) {
    auto cur = cfg.get("hub_prefix");
    String curS = cur ? cur.toString() : String("deye");
    if (curS == "deye" || curS.isEmpty()) {
      String np = settingsV2RandomPrefix();
      cfg.set("hub_prefix", np);
      settings.hubPrefix = np;
      hub.config(np, "Deye Hub", "f6ad");
    }
  }
}

static void applyCloudConfig() {
  auto gs = [&](const char* k, const String& def) -> String {
    auto pr = cfg.get(k);
    return pr ? pr.toString() : def;
  };
  settings.mqttHost = gs("mqtt_host", "");
  settings.mqttPort = (uint16_t)gs("mqtt_port", "1883").toInt();
  settings.tlsMode = (uint8_t)gs("tls_mode", "0").toInt();
  settings.mqttUser = gs("mqtt_user", "");
  settings.mqttPass = gs("mqtt_pass", "");
  settings.clientId = gs("client_id", "");
  settings.prefix = gs("prefix", "deye");
  settings.hubPrefix = gs("hub_prefix", "deye");
  settings.mqttEn = gs("mqtt_en", "0") == "1";
  if (settings.mqttEn && settings.mqttHost.length()) {
    hub.mqtt.configSecure(settings.mqttHost, settings.mqttPort, settings.mqttUser,
                          settings.mqttPass, settings.tlsMode, settings.clientId);
    sysLog.println("Cloud applied: " + settings.mqttHost);
  } else {
    sysLog.println("Cloud disabled or host empty");
  }
}

void uiBuild(gh::Builder& b) {
  hub.setBufferSize(16384);  // enough for one scanner page (20 rows)

  // Menu: 6 tabs approved in v2 architecture
  b.Menu("Обзор;Диагностика;Инвертор;Подключение;Серверы;Безопасность");

  switch (b.menu()) {
    case 0: {  // Обзор — live values via sendUpdate()
      b.Display_("pv", String(settings.pvW, 0) + " W").label("PV").size(3);
      b.Display_("battery", String(settings.soc) + "%  " + String(settings.battV, 1) + " V").label("Батарея").size(3);
      b.Display_("grid", String(settings.gridW, 0) + " W").label("Сеть").size(3);
      b.Display_("load", String(settings.loadW, 0) + " W").label("Нагрузка").size(3);
      b.Display_("grid_l1", String(settings.gridL1V, 1) + " V").label("Сеть L1").size(4);
      b.Display_("grid_l2", String(settings.gridL2V, 1) + " V").label("Сеть L2").size(4);
      b.Display_("grid_l3", String(settings.gridL3V, 1) + " V").label("Сеть L3").size(4);
      b.Display_("serial", settings.inverterSerial.length() ? settings.inverterSerial : String("—")).label("SN инвертора").size(12);
      b.Gauge_("soc", &settings.soc).label("SOC").range(0, 100, 1).unit("%");
      b.Text_("status", String(settings.transportConnected ? "Транспорт подключён" : "Нет связи")).rows(2);
      break;
    }
    case 1: {  // Диагностика — scanner + log
      b.Button_("scan_start").label("▶ Начать сканирование").attach([](){
        registerScanner.begin(transport.getTransport());
        registerScanner.start();
      });
      b.Button_("scan_stop").label("■ Остановить").attach([](){
        registerScanner.stop();
      });
      b.Button_("scan_verify").label("✓ Verify").attach([](){
        registerScanner.startVerify();
      });
      b.Display_("scan_progress", scannerViewProgress()).label("Прогресс");
      // Page-by-page table from PSRAM (never copies whole scan into String)
      b.Table_("scan_table", scannerViewPage(scanPage), "15;25;20;20;20", "left;left;right;right;center").rows(20);
      b.Button_("scan_prev").label("←").attach([](){ if (scanPage > 0) scanPage--; hub.sendUpdate("scan_table"); });
      b.Button_("scan_next").label("→").attach([](){
        const auto& st = registerScanner.getState();
        size_t maxp = st.currentIndex ? (st.currentIndex - 1) / 20 : 0;
        if (scanPage < maxp) scanPage++;
        hub.sendUpdate("scan_table");
      });
      b.Button_("log_export").label("Экспорт лога (JSON)").attach([](){ logExportText = sysLog.read(); });
      b.Display_("log_export_text", logExportText).label("Лог").rows(6);
      break;
    }
    case 2: {  // Инвертор — settings, bound to PairsFile (read_only is ONLY on tab 5)
      b.Select_("inverter_profile", &cfg).text("LP1;LP3");
      b.Input_("inverter_ip", &cfg).regex("[0-9\\.]+");
      b.Input_("inverter_sn", &cfg).regex("[0-9]+");
      b.Slider_("poll_interval_sec", &cfg).range(5, 300, 1).unit("s");
      b.Spinner_("transport_timeout_ms", &cfg).range(500, 10000, 100).unit("ms");
      b.Switch_("inverter_auto", &cfg).label("Авто IP логгера");
      b.Button_("find_logger").label("Найти логгер автоматически").attach([](){
        if (!startLoggerDiscovery(settings.inverterSn)) discStatus = "Поиск уже выполняется";
      });
      b.Display_("disc_status", discStatus).label("Поиск").rows(3);
      b.Spinner_("max_charge_a", &settings.invMaxChargeA).range(0, 100, 1).unit("A").label("Ток заряда АКБ").attach([](gh::Build& bb){
        applyInvSetting("max_charge_a", bb.value.toInt(), false);
      });
      b.Spinner_("max_discharge_a", &settings.invMaxDischargeA).range(0, 100, 1).unit("A").label("Ток разряда АКБ").attach([](gh::Build& bb){
        applyInvSetting("max_discharge_a", bb.value.toInt(), false);
      });
      b.Spinner_("grid_charge_a", &settings.invGridChargeA).range(0, 100, 1).unit("A").label("Ток заряда от сети").attach([](gh::Build& bb){
        applyInvSetting("grid_charge_a", bb.value.toInt(), false);
      });
      b.Switch_("grid_charge", &settings.invGridCharge).label("Заряд от сети").attach([](gh::Build& bb){
        applyInvSetting("grid_charge", 0, settings.invGridCharge);
      });
      break;
    }
    case 3: {  // Подключение — cloud + QR + import/export
      b.Switch_("mqtt_en", &cfg).label("Облачный клиент");
      b.Select_("cloud_preset", &cfg).text("Свой сервер;EMQX Cloud;HiveMQ Cloud;Flespi;Публичный").attach([](gh::Build& bb){
        applyCloudPreset(bb.value.toInt());
      });
      b.Label_("flespi_hint", "Flespi: в поле User — токен вида FlespiToken/xxxxxxxx").rows(1);
      b.Input_("mqtt_host", &cfg).label("Host");
      b.Spinner_("mqtt_port", &cfg).range(1883, 8883, 1).label("Port");
      b.Select_("tls_mode", &cfg).text("TCP 1883;TLS Insecure 8883;TLS CA 8883").label("TLS");
      b.Input_("mqtt_user", &cfg).label("User");
      b.Pass_("mqtt_pass", &cfg).label("Password");
      b.Input_("hub_prefix", &cfg).label("Prefix (имя сети)");  // ← единый ключ со спецификацией
      b.Input_("client_id", &cfg).label("ClientID");
      b.Display_("mqtt_state", hub.mqtt.lastError()).label("Статус MQTT");
      // Native QR widget (patched GyverHub): QR of devLink(), rendered in client
      b.QR_("devlink_qr", devLink()).label("QR для приложения");
      b.Button_("cloud_apply").label("Применить подключение").attach([](){ applyCloudConfig(); });
      b.Button_("cfg_export").label("Экспорт настроек (GyverHub-config-export.json)");
      b.Button_("cfg_import").label("Импорт настроек");
      break;
    }
    case 4: {  // Серверы — system status + OTA
      b.Display_("fw", DEYE_HUB_VERSION).label("Прошивка");
      b.Display_("heap", String(ESP.getFreeHeap())).label("Heap");
      b.Display_("rssi", String(WiFi.RSSI())).label("RSSI");
      b.Log_("syslog", &sysLog).label("Журнал").rows(8);
      break;
    }
    case 5: {  // Безопасность — PIN + единственный read_only
      b.Pass_("hub_pin", &cfg).label("PIN локального портала");
      b.Switch_("read_only", &cfg).label("Только чтение");  // ← только здесь
      b.Switch_("local_lock", &cfg).label("Локальная блокировка");
      b.Text_("gate", "WriteGuard + whitelist + readback активны всегда").rows(3);
      break;
    }
  }
}

// onRequest(): единая проверка read_only для всех set-запросов к регистрам инвертора.
bool uiRequest(gh::Request& r) {
  if (r.cmd == gh::CMD::Set) {
    const String n = r.name.toString();
    if (n == "inverter_ip" || n == "inverter_sn" || n == "inverter_profile" ||
        n == "poll_interval_sec" || n == "transport_timeout_ms" || n == "inverter_auto" ||
        n == "max_charge_a" || n == "max_discharge_a" || n == "grid_charge_a" || n == "grid_charge") {
      return !settings.readOnly;  // локальные настройки платы (mqtt_*, hub_*) разрешены
    }
  }
  return true;
}
