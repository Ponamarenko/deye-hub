/*
 * Deye Hub v2 — GyverHub UI builder (6 tabs).
 * build() only reads cached structs and pre-built strings: no delay(), no heavy
 * allocations. Scanner table is emitted page-by-page from the PSRAM buffer.
 */
#include <Arduino.h>
#include <GyverHub.h>
#include <WiFi.h>
#include <PairsFile.h>
#include "../include/version.h"
#include "settings_v2.h"
#include "scanner_view.h"
#include "devlink.h"
#include "../transport/TransportManager.h"
#include "../diag/RegisterScanner.h"
#include "../protocol/DeyeProtocol.h"
#include "../protocol/TelemetryCache.h"
#include "Stage2Policy.h"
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
static String cloudHint;
static String logExportText;

// Wi-Fi provisioning state. The list is rebuilt only after an explicit scan.
static String wifiScanOptions = "Нажмите «Сканировать сети»";
static String wifiScanSsid[24];
static uint8_t wifiScanCount = 0;
static String wifiStatusText = "Ожидание настройки Wi-Fi";

static void scanWifiNetworks() {
  WiFi.mode(WIFI_AP_STA);  // keep the setup AP alive while scanning
  wifiScanCount = 0;
  wifiScanOptions = "";
  const int found = WiFi.scanNetworks(false, true);
  for (int i = 0; i < found && wifiScanCount < 24; ++i) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    bool duplicate = false;
    for (uint8_t j = 0; j < wifiScanCount; ++j) {
      if (wifiScanSsid[j] == ssid) { duplicate = true; break; }
    }
    if (duplicate) continue;
    wifiScanSsid[wifiScanCount] = ssid;
    if (wifiScanCount) wifiScanOptions += ';';
    wifiScanOptions += ssid + " (" + String(WiFi.RSSI(i)) + " dBm)";
    ++wifiScanCount;
  }
  WiFi.scanDelete();
  if (!wifiScanCount) wifiScanOptions = "Сети не найдены";
}

static void applyWifiConfig() {
  auto ssidPair = cfg.get("wifi_ssid");
  auto passPair = cfg.get("wifi_pass");
  String ssid = ssidPair ? ssidPair.toString() : String();
  String pass = passPair ? passPair.toString() : String();
  if (ssid.isEmpty()) {
    wifiStatusText = "Ошибка: сначала выберите или введите SSID";
    hub.sendNotice(wifiStatusText, gh::Colors::Red);
    hub.sendRefresh();
    return;
  }
  settings.wifiSsid = ssid;
  settings.wifiPass = pass;
  settings.hostname = "DEYEHUB";
  cfg.set("wifi_ssid", ssid);
  cfg.set("wifi_pass", pass);
  WiFi.mode(WIFI_AP_STA);  // preserve access to the setup page during connection
  WiFi.setSleep(false);
  WiFi.begin(ssid.c_str(), pass.c_str());
  wifiStatusText = "Подключение к " + ssid + "...";
  hub.sendNotice(wifiStatusText, gh::Colors::Yellow);
  hub.sendRefresh();
}

static void refreshWifiStatus() {
  if (WiFi.isConnected()) {
    wifiStatusText = "Подключено: " + WiFi.SSID() + " | IP: " + WiFi.localIP().toString() +
                     " | RSSI: " + String(WiFi.RSSI()) + " dBm";
  } else if (settings.wifiSsid.length()) {
    wifiStatusText = "Подключение к " + settings.wifiSsid + " не установлено";
  } else {
    wifiStatusText = "Не подключено. Точка настройки доступна на 192.168.4.1";
  }
}

static void applyCloudPreset(int preset) {
  const char* host = "";
  uint16_t port = 1883;
  uint8_t tls = 0;
  switch (preset) {
    case 1: port = 8883; tls = 1; cloudHint = "EMQX Cloud: укажите host вашего деплоя (*.emqxsl.com), порт 8883, TLS."; break;
    case 2: port = 8883; tls = 1; cloudHint = "HiveMQ Cloud: укажите host кластера (*.s1.p1.hivemq.cloud), порт 8883, TLS."; break;
    case 3: host = "mqtt.flespi.io"; port = 8883; tls = 1; cloudHint = "Flespi: User = токен FlespiToken/xxxxxxxx, порт 8883, TLS."; break;
    case 4: host = "test.mosquitto.org"; port = 1883; tls = 0; cloudHint = "Публичный брокер: виден всем, кто знает prefix. Случайный prefix уже сгенерирован."; break;
    default: cloudHint = "Свой сервер: укажите host/port вручную."; return;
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
    sysLog.println("Cloud config saved, connecting to " + settings.mqttHost + " (state in widget below)");
  } else {
    sysLog.println("Cloud disabled or host empty");
  }
}

static String fmtW(bool valid, float v) { return valid ? String(v, 0) + " W" : String("Нет данных"); }
static String fmtV(bool valid, float v) { return valid ? String(v, 1) + " V" : String("Нет данных"); }

void uiBuild(gh::Builder& b) {
  hub.setBufferSize(16384);  // enough for one scanner page (20 rows)

  // Menu: 6 tabs approved in v2 architecture
  b.Menu("Обзор;Диагностика;Инвертор;Подключение;Серверы;Безопасность");

  switch (b.menu()) {
    case 0: {  // Обзор — live values via sendUpdate()
      b.Display_("pv", fmtW(settings.pvValid, settings.pvW)).label("PV").size(3);
      {
        String battStr = "Нет данных";
        if (settings.socValid || settings.battValid) {
          battStr = "";
          if (settings.socValid) battStr += String(settings.soc) + "%  ";
          if (settings.battValid) battStr += String(settings.battV, 1) + " V";
        }
        b.Display_("battery", battStr).label("Батарея").size(3);
      }
      b.Display_("grid", fmtW(settings.gridValid, settings.gridW)).label("Сеть").size(3);
      b.Display_("load", fmtW(settings.loadValid, settings.loadW)).label("Нагрузка").size(3);
      b.Display_("grid_l1", fmtV(settings.gridL1Valid, settings.gridL1V)).label("Сеть L1").size(4);
      b.Display_("grid_l2", fmtV(settings.gridL2Valid, settings.gridL2V)).label("Сеть L2").size(4);
      b.Display_("grid_l3", fmtV(settings.gridL3Valid, settings.gridL3V)).label("Сеть L3").size(4);
      b.Display_("serial", settings.serialValid ? settings.inverterSerial : String("Нет данных")).label("SN инвертора").size(12);
      b.Gauge_("soc", &settings.soc).label("SOC").range(0, 100, 1).unit("%").disabled(!settings.socValid);
      {
        uint32_t age = TelemetryCache::ageMs();
        bool hasVal = settings.pvValid || settings.battValid || settings.gridValid || settings.loadValid || settings.socValid;
        auto ls = stage2::deriveLinkState(settings.transportConnected, hasVal,
                                          age == UINT32_MAX ? 0xFFFFFFFFUL : age,
                                          (uint32_t)settings.pollIntervalSec * 1000UL);
        b.Text_("status", String(stage2::linkStateText(ls))).rows(2);
      }
      // Wi-Fi provisioning is deliberately on the first screen: no hidden tab or menu navigation.
      refreshWifiStatus();
      b.Title_("wifi_title", "Подключение к домашнему Wi-Fi").size(12);
      b.Text_("wifi_help", "Нажмите «Сканировать сети», выберите сеть или введите её имя вручную, затем введите пароль и сохраните. Поддерживается Wi-Fi 2.4 GHz.").rows(3);
      b.Button_("wifi_scan").label("Сканировать сети").attach([](){
        scanWifiNetworks();
        hub.sendRefresh();
      });
      b.Select_("wifi_network", &cfg).text(wifiScanOptions).label("Найденные сети").attach([](gh::Build& bb){
        const int index = bb.value.toInt();
        if (index >= 0 && index < wifiScanCount) {
          cfg.set("wifi_ssid", wifiScanSsid[index]);
          settings.wifiSsid = wifiScanSsid[index];
          hub.sendUpdate("wifi_ssid");
        }
      });
      b.Input_("wifi_ssid", &cfg).label("Имя сети (SSID)").maxLen(32);
      b.Pass_("wifi_pass", &cfg).label("Пароль Wi-Fi").maxLen(64);
      b.Button_("wifi_connect").label("Сохранить и подключиться").attach([](){ applyWifiConfig(); });
      b.Display_("wifi_status", wifiStatusText).label("Состояние Wi-Fi").rows(3);
      b.Display_("wifi_ap_ip", WiFi.softAPIP().toString()).label("IP точки настройки");
      b.Display_("wifi_sta_ip", WiFi.isConnected() ? WiFi.localIP().toString() : String("Ожидание DHCP")).label("IP домашней сети");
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
      b.Text_("ro_note", "Только чтение: запись уставок заблокирована (карта AM3 не подтверждена)").rows(2);
      b.Spinner_("max_charge_a", &settings.invMaxChargeA).range(0, 100, 1).unit("A").label("Ток заряда АКБ").disabled(true);
      b.Spinner_("max_discharge_a", &settings.invMaxDischargeA).range(0, 100, 1).unit("A").label("Ток разряда АКБ").disabled(true);
      b.Spinner_("grid_charge_a", &settings.invGridChargeA).range(0, 100, 1).unit("A").label("Ток заряда от сети").disabled(true);
      b.Switch_("grid_charge", &settings.invGridCharge).label("Заряд от сети").disabled(true);
      break;
    }
    case 3: {  // Подключение — cloud + QR + import/export
      b.Switch_("mqtt_en", &cfg).label("Облачный клиент");
      b.Select_("cloud_preset", &cfg).text("Свой сервер;EMQX Cloud;HiveMQ Cloud;Flespi;Публичный").attach([](gh::Build& bb){
        applyCloudPreset(bb.value.toInt());
      });
      b.Display_("cloud_hint", cloudHint).label("Пресет").rows(2);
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
