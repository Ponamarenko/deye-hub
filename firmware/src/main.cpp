/*
 * Deye Hub v2 — GyverHub-based firmware.
 * Clean break: no WebServer, no /api/*, no deye/<id>/* topics, no HA Discovery.
 * Engine (Solarman/DeyeProtocol/scanner/supervisor) lives unchanged; this file
 * only wires it to GyverHub via cached settings and sendUpdate().
 */
#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <esp_task_wdt.h>
#include <ArduinoOTA.h>

#include <GyverHub.h>
#include <PairsFile.h>

#include "version.h"
#include "v2/settings_v2.h"
#include "v2/devlink.h"
#include "v2/scanner_view.h"
#include "transport/TransportManager.h"
#include "transport/IModbusTransport.h"
#include "protocol/DeyeProtocol.h"
#include "protocol/RegisterMap.h"
#include "protocol/WriteGuard.h"
#include "protocol/TelemetryCache.h"
#include "protocol/HistoryBuffer.h"
#include "network/LoggerDiscovery.h"
#include "network/DiscoveryGate.h"
#include "wifi/FallbackAp.h"
#include "diag/RegisterScanner.h"
#include "diag/RuntimeStats.h"

// ---- globals -------------------------------------------------------------
GyverHub hub("deye", "Deye Hub", "f6ad");
PairsFile cfg(&LittleFS, "/deye_v2.cfg", 3000);
SettingsV2 settings;
gh::Log sysLog;

TransportManager transport(settings);
DeyeProtocol* deyeProtocol = nullptr;
extern RegisterScanner registerScanner;  // defined in diag/RegisterScanner.cpp
FallbackAp fallbackAp(settings);

SemaphoreHandle_t transportMutex = nullptr;
TaskHandle_t pollerTaskHandle = nullptr;
TaskHandle_t scannerTaskHandle = nullptr;
TaskHandle_t watchdogTaskHandle = nullptr;

static const int WDT_TIMEOUT_SEC = 60;
uint32_t lastSuccessfulPollMs = 0;
uint8_t supervisorEscalation = 0;
uint32_t rebootCount30min = 0;
volatile bool telemetryDirty = false;
String supervisorReason;  // legacy extern used by not-yet-deleted old WebServer.cpp

// forward decls from ui_builder.cpp / v2 glue
void uiBuild(gh::Builder& b);
void pollerTask(void*);
void scannerTask(void*);
void watchdogTask(void*);
bool uiRequest(gh::Request& r);

// ---- helpers --------------------------------------------------------------
IModbusTransport* getCurrentTransport() { return transport.getTransport(); }

static void connectWiFi() {
  if (settings.wifiSsid.isEmpty()) {
    Serial.println("setup: WiFi SSID empty, starting AP");
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);
    Serial.printf("WiFi: starting AP %s\n", settings.apSSID.c_str());
    WiFi.softAP(settings.apSSID.c_str(), settings.apPass.c_str());
    Serial.printf("WiFi: AP started at %s\n", WiFi.softAPIP().toString().c_str());
    return;
  }
  if (!settings.hostname.isEmpty()) WiFi.setHostname(settings.hostname.c_str());
  WiFi.setSleep(false);  // Solarman V5 stability
  WiFi.begin(settings.wifiSsid.c_str(), settings.wifiPass.c_str());
  Serial.printf("WiFi: connecting to %s\n", settings.wifiSsid.c_str());
}

// ---- setup ----------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  delay(100);
  Serial.printf("\n=== Deye Hub v2 (GyverHub) %s ===\n", DEYE_HUB_VERSION);
  // CRITICAL (v2 boot crash fix): initialise esp_netif + lwIP tcpip thread
  // unconditionally, before FallbackAp/GyverHub HTTP/MQTT sockets. In v1,
  // WiFi.mode() was called unconditionally in setup(); the v2 rewrite made it
  // conditional on a configured SSID, so with an empty PairsFile hub.begin()
  // created a socket on an uninitialised tcpip -> "Invalid mbox" assert loop.
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  Serial.println("setup[1]: WiFi.mode(WIFI_AP_STA) done, lwIP up");

  if (!LittleFS.begin(false) && !LittleFS.begin(true)) {
    Serial.println("LittleFS init failed");
  }
  cfg.begin();
  settingsV2Load(cfg, settings);
  Serial.printf("Settings loaded: transport=%d ip=%s sn=%u\n",
                settings.transportMode, settings.inverterIp.c_str(), settings.inverterSn);

  WriteGuard::loadJournal();
  transportMutex = xSemaphoreCreateMutex();

  Serial.println("setup[2]: settings loaded, connecting WiFi STA");
  connectWiFi();
  Serial.println("setup[3]: connectWiFi done, FallbackAp begin");
  fallbackAp.begin();
  fallbackAp.start();
  Serial.println("setup[4]: FallbackAp begun, GyverHub begin");

  // GyverHub setup
  hub.config(settings.hubPrefix, "Deye Hub", "f6ad");
  hub.setBufferSize(16384);
  hub.setVersion(DEYE_HUB_VERSION);
  if (settings.pin > 1000) hub.setPIN(settings.pin);
  hub.onBuild(uiBuild);
  hub.onRequest(uiRequest);
  sysLog.begin(64);
  hub.begin();
  Serial.println("setup[5]: GyverHub begun (HTTP/WS servers up)");

  // Cloud: configSecure() sets WiFiClient or WiFiClientSecure (TLS 0/1/2)
  if (settings.mqttEn && settings.mqttHost.length()) {
    hub.mqtt.configSecure(settings.mqttHost, settings.mqttPort,
                          settings.mqttUser, settings.mqttPass,
                          settings.tlsMode, settings.clientId);
  }

  Serial.println("setup[6]: cloud configured, creating protocol/scanner");
  deyeProtocol = new DeyeProtocol(transport.getTransport());
  deyeProtocol->setRegisterProfile(settings.inverterProfile);
  deyeProtocol->setPowerScaleSetting(settings.powerScale);
  registerScanner.begin(transport.getTransport());

  Serial.println("setup[7]: creating FreeRTOS tasks");
  // FreeRTOS tasks
  xTaskCreatePinnedToCore(pollerTask, "Poller", 24576, nullptr, 5, &pollerTaskHandle, 0);
  xTaskCreatePinnedToCore(scannerTask, "Scanner", 8192, nullptr, 2, &scannerTaskHandle, 1);
  xTaskCreatePinnedToCore(watchdogTask, "Watchdog", 2048, nullptr, 3, &watchdogTaskHandle, 0);

  esp_task_wdt_init(WDT_TIMEOUT_SEC, false);
  esp_task_wdt_add(NULL);
  if (pollerTaskHandle) esp_task_wdt_add(pollerTaskHandle);
  if (watchdogTaskHandle) esp_task_wdt_add(watchdogTaskHandle);

  Serial.println("v2 ready");
}

void loop() {
  esp_task_wdt_reset();
  hub.tick();          // GyverHub: HTTP/WS/MQTT, build(), OTA, PIN
  if (telemetryDirty) {
    telemetryDirty = false;
    hub.sendUpdate("pv;battery;grid;load;soc;grid_l1;grid_l2;grid_l3;serial;status");
  }
  cfg.tick();          // PairsFile: debounced LittleFS writes
  fallbackAp.loop();
  vTaskDelay(pdMS_TO_TICKS(10));
}
