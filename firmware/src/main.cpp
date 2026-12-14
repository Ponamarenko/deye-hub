#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <esp_task_wdt.h>
#include <ArduinoOTA.h>
#include <PairsFile.h>

#include "version.h"
#include "v2/settings_v2.h"
#include "transport/TransportManager.h"
#include "transport/IModbusTransport.h"
#include "protocol/DeyeProtocol.h"
#include "protocol/RegisterMap.h"
#include "protocol/WriteGuard.h"
#include "network/LoggerDiscovery.h"
#include "network/DiscoveryGate.h"
#include "wifi/FallbackAp.h"
#include "diag/RegisterScanner.h"
#include "diag/RuntimeStats.h"
#include "web/NativePortal.h"
#include "network/CloudMqtt.h"

PairsFile cfg(&LittleFS, "/deye_v2.cfg", 3000);
SettingsV2 settings;
TransportManager transport(settings);
DeyeProtocol* deyeProtocol = nullptr;
extern RegisterScanner registerScanner;
FallbackAp fallbackAp(settings);
CloudMqtt cloudMqtt(settings);
NativePortal portal(settings, cfg, fallbackAp, cloudMqtt);

SemaphoreHandle_t transportMutex = nullptr;
TaskHandle_t pollerTaskHandle = nullptr;
TaskHandle_t scannerTaskHandle = nullptr;
TaskHandle_t watchdogTaskHandle = nullptr;

static const int WDT_TIMEOUT_SEC = 60;
uint32_t lastSuccessfulPollMs = 0;
uint8_t supervisorEscalation = 0;
uint32_t rebootCount30min = 0;
volatile bool telemetryDirty = false;
String supervisorReason;

void pollerTask(void*);
void scannerTask(void*);
void watchdogTask(void*);
bool startLoggerDiscovery(uint32_t requestSn = 0);
void cancelLoggerDiscovery();
extern String discStatus;

IModbusTransport* getCurrentTransport() { return transport.getTransport(); }

static void connectWiFi() {
  if (settings.wifiSsid.isEmpty()) {
    Serial.println("setup: Wi-Fi SSID empty; starting setup AP");
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);
    Serial.printf("WiFi: setup AP %s\n", settings.apSSID.c_str());
    WiFi.softAP(settings.apSSID.c_str(), settings.apPass.c_str());
    Serial.printf("WiFi: AP IP %s\n", WiFi.softAPIP().toString().c_str());
    return;
  }
  if (!settings.hostname.isEmpty()) WiFi.setHostname(settings.hostname.c_str());
  WiFi.setSleep(false);
  WiFi.begin(settings.wifiSsid.c_str(), settings.wifiPass.c_str());
  Serial.printf("WiFi: connecting to %s\n", settings.wifiSsid.c_str());
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  delay(100);
  Serial.printf("\n=== Deye Hub Portal v2 %s ===\n", DEYE_HUB_VERSION);
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  Serial.println("setup[1]: WiFi and lwIP ready");

  if (!LittleFS.begin(false) && !LittleFS.begin(true)) {
    Serial.println("LittleFS init failed");
  }
  cfg.begin();
  settingsV2Load(cfg, settings);
  Serial.printf("Settings loaded: transport=%u ip=%s logger_sn=%lu\n",
                settings.transportMode, settings.inverterIp.c_str(),
                (unsigned long)settings.inverterSn);

  WriteGuard::loadJournal();
  transportMutex = xSemaphoreCreateMutex();

  Serial.println("setup[2]: starting Wi-Fi");
  connectWiFi();
  fallbackAp.begin();
  fallbackAp.start();

  cloudMqtt.begin();
  Serial.println("setup[3]: starting native Portal");
  portal.begin();

  Serial.println("setup[4]: creating inverter protocol and scanner");
  deyeProtocol = new DeyeProtocol(transport.getTransport());
  deyeProtocol->setRegisterProfile(settings.inverterProfile);
  deyeProtocol->setPowerScaleSetting(settings.powerScale);
  registerScanner.begin(transport.getTransport());

  Serial.println("setup[5]: creating FreeRTOS tasks");
  xTaskCreatePinnedToCore(pollerTask, "Poller", 24576, nullptr, 5, &pollerTaskHandle, 0);
  xTaskCreatePinnedToCore(scannerTask, "Scanner", 8192, nullptr, 2, &scannerTaskHandle, 1);
  xTaskCreatePinnedToCore(watchdogTask, "Watchdog", 2048, nullptr, 3, &watchdogTaskHandle, 0);

  esp_task_wdt_init(WDT_TIMEOUT_SEC, false);
  esp_task_wdt_add(NULL);
  if (pollerTaskHandle) esp_task_wdt_add(pollerTaskHandle);
  if (watchdogTaskHandle) esp_task_wdt_add(watchdogTaskHandle);
  Serial.println("Portal v2 ready");
}

void loop() {
  esp_task_wdt_reset();
  portal.loop();
  cloudMqtt.loop();
  cfg.tick();
  fallbackAp.loop();
  vTaskDelay(pdMS_TO_TICKS(5));
}
