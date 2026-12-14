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

extern GyverHub hub;
extern PairsFile cfg;
extern SettingsV2 settings;
extern gh::Log sysLog;
extern TransportManager transport;
extern RegisterScanner registerScanner;

static uint8_t scanPage = 0;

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
      b.Button_("scan_prev").label("←");
      b.Button_("scan_next").label("→");
      b.Button_("log_export").label("Экспорт лога (JSON)");
      break;
    }
    case 2: {  // Инвертор — settings, bound to PairsFile (read_only is ONLY on tab 5)
      b.Select_("inverter_profile", &cfg).text("LP1;LP3");
      b.Input_("inverter_ip", &cfg).regex("[0-9\\.]+");
      b.Input_("inverter_sn", &cfg).regex("[0-9]+");
      b.Slider_("poll_interval_sec", &cfg).range(5, 300, 1).unit("s");
      b.Spinner_("transport_timeout_ms", &cfg).range(500, 10000, 100).unit("ms");
      b.Switch_("inverter_auto", &cfg).label("Авто IP логгера");
      break;
    }
    case 3: {  // Подключение — cloud + QR + import/export
      b.Switch_("mqtt_en", &cfg).label("Облачный клиент");
      b.Select_("cloud_preset", &cfg).text("Свой сервер;EMQX Cloud;HiveMQ Cloud;Flespi;Публичный");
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
        n == "poll_interval_sec" || n == "transport_timeout_ms" || n == "inverter_auto") {
      return !settings.readOnly;  // локальные настройки платы (mqtt_*, hub_*) разрешены
    }
  }
  return true;
}
