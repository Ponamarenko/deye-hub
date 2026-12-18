/*
 * Deye Hub - ESP32-S3 Firmware
 * Main entry point with FreeRTOS tasks
 */

#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <esp_task_wdt.h>
#include <esp_ota_ops.h>
#include <esp_app_format.h>
#include <ArduinoOTA.h>
#include <algorithm>
#include <Preferences.h>

#include "config/ConfigManager.h"
#include "network/NetworkManager.h"
#include "transport/TransportManager.h"
#include "transport/IModbusTransport.h"
#include "protocol/DeyeProtocol.h"
#include "protocol/TelemetryCache.h"
#include "protocol/HistoryBuffer.h"
#include "protocol/SettingsCache.h"
#include "protocol/WriteGuard.h"
#include "network/LoggerDiscovery.h"
#include "network/DiscoveryGate.h"
#include "../include/RescanPolicy.h"
#include "../include/AutoConfigPolicy.h"
#include "../include/OtaBootPolicy.h"
#include "../include/LoggerIdentity.h"
#include "net/IngestClient.h"
#include "link/LinkAuth.h"
#include "ota/OtaClient.h"
#include "wifi/FallbackAp.h"
#include "diag/RuntimeStats.h"
#include "diag/RegisterScanner.h"
#include "web/WebServer.h"
#include "version.h"

// Global instances
ConfigManager config;
NetworkManager network(config);
IngestClient ingest(config);
// Admission control for MQTT commands: signature, time window, replay.
devlink::CommandGate linkGate;
OtaClient otaClient(config);
FallbackAp fallbackAp(config);
TransportManager transport(config);
DeyeProtocol* deyeProtocol = nullptr;
WebServerManager webServer(config);

// FreeRTOS task handles
TaskHandle_t pollerTaskHandle = nullptr;
TaskHandle_t writerTaskHandle = nullptr;
TaskHandle_t networkTaskHandle = nullptr;
TaskHandle_t webTaskHandle = nullptr;
TaskHandle_t watchdogTaskHandle = nullptr;

// Keep OTA pending until core firmware services start and remain responsive.
// Inverter/logger availability is intentionally not part of boot validation.
static bool otaPendingVerify = false;
static bool otaValidationAttempted = false;
static bool otaFilesystemReady = false;
static uint32_t otaBootValidationStartedAtMs = 0;
static volatile bool pollerTaskStarted = false;
static volatile bool networkTaskStarted = false;
static volatile bool webTaskStarted = false;
static volatile bool writerTaskStarted = false;
static volatile bool watchdogTaskStarted = false;

// Queues
QueueHandle_t commandQueue = nullptr;
QueueHandle_t ackQueue = nullptr;
QueueHandle_t forceReadQueue = nullptr;
// Serialises access to the single Modbus transport between poller and writer.
SemaphoreHandle_t transportMutex = nullptr;
static uint32_t lastAutoRescanMs = 0;  // last automatic logger rescan, see autoconfig::rescanAllowed
SemaphoreHandle_t autoConfigMutex = nullptr;
static autoconfig::AutoConfigPolicy autoConfigPolicy;
static std::vector<String> autoConfigCandidates;
static String autoConfigLastError;
static volatile bool autoConfigCancelRequested = false;
static volatile bool autoConfigOtaBusy = false;
static bool autoConfigTaskRunning = false;
static bool autoConfigManualRequest = false;
static uint32_t autoConfigRequestedSn = 0;
static uint32_t autoConfigStartedAtMs = 0;
static LoggerDiscovery::ScanDiagnostics autoConfigScanDiag;
struct AutoConfigCandidateDiag { String ip; String tcp="ok"; String v5="not_tried"; String error; uint32_t sn=0; String inverterSerial; String mac; uint16_t port=8899; bool port502=false; bool port80=false; };
static std::vector<AutoConfigCandidateDiag> autoConfigCandidateDiagnostics;
static TaskHandle_t autoConfigTaskHandle = nullptr;

// Command structure for inter-task communication (queued by value: no heap).
struct InverterCommand {
  enum Type { CMD_READ_SETTINGS, CMD_SET_WORK_MODE, CMD_SET_GRID_CHARGE,
              CMD_SET_MAX_CHARGE, CMD_SET_MAX_DISCHARGE, CMD_SET_GRID_CHARGE_A,
              CMD_WRITE_REGISTER } type;
  uint16_t addr;
  uint16_t value;
  char cmd_id[28];
};

// Result of a write, published on the network task as cmd_ack.
struct CommandAck {
  char cmd_id[28];
  bool ok;
  uint16_t addr;
  uint16_t value;
  char error[64];
};

// Watchdog timeout in seconds. The poller may legitimately spend ~12 s on a
// full slow cycle (8 blocks x 1.5 s), so 8 s caused a reboot loop on a flaky
// logger. The transport resets the WDT while it waits for bytes.
const int WDT_TIMEOUT_SEC = 60;  // Increased to 60s to accommodate slow operations

// Supervisor state
uint32_t lastSuccessfulPollMs = 0;
volatile bool supervisorReconnectRequested = false;  // set by Watchdog, served by the poller
uint8_t supervisorEscalation = 0;  // 0=none, 1=transport, 2=wifi, 3=mqtt, 4=reboot
uint32_t rebootCount30min = 0;
uint32_t firstRebootMs = 0;
String lastRebootReason = "";
String supervisorReason = "";
// Wi-Fi reconnection tracking
static uint32_t lastWifiReconnectMs = 0;
static uint8_t wifiReconnectAttempts = 0;

// Forward declarations (also for WebServer)
void pollerTask(void* pvParameters);
void writerTask(void* pvParameters);
void networkTask(void* pvParameters);
void drainAcks();
void webTask(void* pvParameters);
void watchdogTask(void* pvParameters);
void scannerTask(void* pvParameters);
void autoConfigTask(void* pvParameters);
bool startLoggerAutoConfig(bool manual, uint32_t requestSn = 0);
void cancelLoggerAutoConfig();
void setLoggerAutoConfigOtaBusy(bool busy);
String loggerAutoConfigStatusJson();

bool executeCommand(IModbusTransport* transport, DeyeProtocol* protocol, const InverterCommand& cmd);
void publishAckNow(const String& cmdId, bool ok, const char* error,
                   uint16_t addr = 0, uint16_t value = 0);
// Used by the web UI (/api/write); writes still pass the whitelist in DeyeProtocol.
bool enqueueWriteRegister(uint16_t addr, uint16_t value, String& err);
// Used by the web UI (/api/settings/refresh): queue one settings read.
bool enqueueReadSettings(String& err);
void handleMQTTCommand(const String& payload, const JsonDocument& doc);
void publishTelemetry();
void publishSettings();

// For diagnostic register scanner
IModbusTransport* getCurrentTransport();

static void rejectPendingOta(const char* reason) {
  Serial.printf("OTA: rejecting unverified image: %s\n", reason ? reason : "startup health check failed");
  if (!otaPendingVerify) return;
  const esp_err_t err = esp_ota_mark_app_invalid_rollback_and_reboot();
  Serial.printf("OTA: mark invalid/rollback returned %s\n", esp_err_to_name(err));
  delay(1000);
  ESP.restart();
  while (true) delay(1000);
}

static void fillMqttStatus(JsonObject& doc) {
  doc["poll_ok"] = lastSuccessfulPollMs && (millis() - lastSuccessfulPollMs) < 30000;
  doc["last_ok_age_s"] = lastSuccessfulPollMs ? (uint32_t)((millis() - lastSuccessfulPollMs) / 1000) : 0;
  doc["logger_sn"] = config.getInverterSN();
  if (deyeProtocol) doc["inverter_sn"] = deyeProtocol->getInverterSN();
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  { Preferences supv; if (supv.begin("supervisor", true)) rebootCount30min = supv.getUInt("reboots", 0); supv.end(); }
  delay(500);
  
  Serial.printf("\n=== Deye Hub ESP32-S3 Firmware v%s ===\n", DEYE_HUB_VERSION);
  Serial.printf("Chip ID: %08X\n", (uint32_t)(ESP.getEfuseMac() >> 32));
  Serial.printf("Flash: %d MB, PSRAM: %d KB\n", 
                ESP.getFlashChipSize() / (1024*1024), ESP.getPsramSize() / 1024);
  Serial.printf("Free heap: %d KB\n", ESP.getFreeHeap() / 1024);
  
  const esp_partition_t* p = esp_ota_get_running_partition();
  if (p) {
    Serial.printf("Running partition: %s addr=0x%x size=0x%x\n", p->label, p->address, p->size);
  } else {
    Serial.println("ERROR: running OTA partition is unavailable");
  }

  // OTA rollback: keep a new image pending until the core firmware services
  // have started and passed the local startup grace period below. Inverter
  // connectivity is not a firmware-health prerequisite.
  esp_ota_img_states_t otaState;
  if (p && esp_ota_get_state_partition(p, &otaState) == ESP_OK) {
    if (otaState == ESP_OTA_IMG_PENDING_VERIFY) {
      otaPendingVerify = true;
      RuntimeStats::noteOtaState("pending_verify");
      Serial.println("OTA: image is pending verify (rollback armed)");
    } else if (otaState == ESP_OTA_IMG_VALID) {
      RuntimeStats::noteOtaState("valid");
    } else if (otaState == ESP_OTA_IMG_INVALID) {
      RuntimeStats::noteOtaState("invalid");
    } else if (otaState == ESP_OTA_IMG_ABORTED) {
      RuntimeStats::noteOtaState("aborted");
    } else {
      RuntimeStats::noteOtaState("new");
      Serial.println("OTA: image state is NEW (not pending verification); check bootloader rollback support if this followed an OTA update");
    }
  } else if (p) {
    Serial.println("OTA: image state unavailable; rollback support may be disabled in the bootloader");
  }
  RuntimeStats::noteRebootReason("power_on");
  
  Serial.println("Step 1: LittleFS...");
  
  // Initialize LittleFS
  if (!LittleFS.begin(false)) {
    Serial.println("LittleFS mount failed, trying format...");
    if (!LittleFS.begin(true)) {
      Serial.println("ERROR: LittleFS format failed");
      rejectPendingOta("LittleFS mount and format failed");
      while (1) delay(1000);
    }
  }
  otaFilesystemReady = true;
  Serial.println("LittleFS mounted");
  WriteGuard::loadJournal();

  // 1.1.1 dropped the MQTT offline buffer; remove the leftover file so an OTA
  // upgrade does not keep ~140 KB of stale records on the filesystem.
  if (LittleFS.exists("/offline")) {
    LittleFS.remove("/offline");
    Serial.println("LittleFS: removed legacy /offline buffer");
  }
  
  // The radio must be initialized before WiFi.macAddress() returns the real MAC,
  // otherwise the auto device ID is built from 00:00:00:00:00:00.
  WiFi.mode(WIFI_STA);
  delay(50);

  Serial.println("Step 2: Config load...");
  // Load configuration
  if (!config.load()) {
    Serial.println("No valid config found, starting provisioning mode...");
    config.startProvisioning();
  }
  
  // Repair an empty/legacy device ID ("deye-001", "deye-0000") now that the MAC is readable
  config.ensureDeviceId();

  // BLE is opt-in (ble_enabled=false by default): when off, NimBLE is never
  // initialized, leaving its RAM/flash/coexistence cost out of the normal path.
  BleWibleTransport::setEnabled(config.getBleEnabled());
  if (config.getBleEnabled()) {
    if (!NimBLEDevice::getInitialized()) NimBLEDevice::init("DeyeHub");
    config.setBleStackActive(NimBLEDevice::getInitialized());
  } else {
    config.setBleStackActive(false);
  }

  const Config& cfg = config.get();
  Serial.printf("Config loaded: transport=%d, mqtt_server=%s, device_id=%s\n",
                cfg.transport_mode, cfg.mqtt_server.c_str(), cfg.mqtt_client_id.c_str());
  Serial.printf("WiFi SSID configured: '%s' (len=%d)\n", cfg.wifi_ssid.c_str(), cfg.wifi_ssid.length());  // DEBUG: Log config state immediately after load
  Serial.printf("DEBUG: After config.load(), wifi_ssid='%s' len=%d\n", 
                config.getWiFiSSIDSafe().c_str(), 
                config.getWiFiSSIDSafe().length());
  Serial.printf("DEBUG: After config.load(), provisioningMode=%d\n", config.isProvisioningMode());



  Serial.println("Step 3: Transport stored for later init (after WiFi)");
  // Store transport config - DO NOT initialize/connect here.
  // Transport will be initialized in pollerTask after WiFi is connected.
  // Just verify config is valid:
  if (cfg.inverter_sn == 0) {
    Serial.println("WARNING: Inverter SN is 0, Solarman V5 may not work without SN");
  }
  
  Serial.println("Step 4: DeyeProtocol...");
  // Create DeyeProtocol with nullptr transport - will be set after WiFi connect
  deyeProtocol = new DeyeProtocol(nullptr);
  deyeProtocol->setRegisterProfile(config.getInverterProfile());
  
  Serial.println("Step 5: Queues...");
  // Create command queue
  commandQueue = xQueueCreate(8, sizeof(InverterCommand));
  ackQueue = xQueueCreate(8, sizeof(CommandAck));
  forceReadQueue = xQueueCreate(1, sizeof(bool));  // Signal for immediate poll
  transportMutex = xSemaphoreCreateMutex();
  autoConfigMutex = xSemaphoreCreateMutex();
  if (!commandQueue || !ackQueue || !forceReadQueue || !transportMutex || !autoConfigMutex) {
    Serial.println("ERROR: required queue/mutex allocation failed");
    rejectPendingOta("required queue/mutex allocation failed");
    while (1) delay(1000);
  }
  
  Serial.println("Step 6: WebServer...");
  // Start web server / captive portal first so user can configure WiFi
  bool provisioning = config.isProvisioningMode() || cfg.wifi_ssid.isEmpty();
  Serial.printf("setup: provisioning=%d wifi_ssid='%s' len=%d\n", provisioning ? 1 : 0, cfg.wifi_ssid.c_str(), cfg.wifi_ssid.length());
  webServer.begin(provisioning);
  Serial.printf("setup: after webServer.begin, wifi_ssid='%s' len=%d\n", config.get().wifi_ssid.c_str(), config.get().wifi_ssid.length());

  // ArduinoOTA setup for OTA updates
  String otaHostname = config.getMqttClientId().isEmpty() ? String("deyehub") : config.getMqttClientId();
  ArduinoOTA.setHostname(otaHostname.c_str());
  ArduinoOTA.setPassword(config.getWebPassword().c_str());
  ArduinoOTA.onStart([]() {
    setLoggerAutoConfigOtaBusy(true);
    Serial.println("OTA Start");
  });
  ArduinoOTA.onEnd([]() {
    setLoggerAutoConfigOtaBusy(false);
    Serial.println("\nOTA End");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("OTA Progress: %u%%\n", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](unsigned int error) {
    setLoggerAutoConfigOtaBusy(false);
    Serial.printf("OTA Error: %u\n", error);
  });
  ArduinoOTA.begin();
  Serial.println("ArduinoOTA ready");

  Serial.println("Step 7: Network...");
  // Initialize NetworkManager (may block briefly while trying STA)
  Serial.printf("setup: before network.begin, wifi_ssid='%s' len=%d\n", config.get().wifi_ssid.c_str(), config.get().wifi_ssid.length());
  network.begin();
  fallbackAp.begin();
  Serial.printf("setup: after network.begin, wifi_ssid='%s' len=%d\n", config.get().wifi_ssid.c_str(), config.get().wifi_ssid.length());
  network.onCommand(handleMQTTCommand);
  network.setStatusExtra(fillMqttStatus);
  
  Serial.println("Step 8: Tasks...");
  // Create FreeRTOS tasks (WDT added later to avoid early panic)
  const BaseType_t pollerCreate = xTaskCreatePinnedToCore(
    pollerTask, "InverterPoller", 16384, NULL, 5, &pollerTaskHandle, 0
  );
  const BaseType_t networkCreate = xTaskCreatePinnedToCore(
    networkTask, "NetworkManager", 8192, NULL, 6, &networkTaskHandle, 1
  );
  const BaseType_t webCreate = xTaskCreatePinnedToCore(
    webTask, "WebServer", 16384, NULL, 4, &webTaskHandle, 1
  );
  const BaseType_t writerCreate = xTaskCreatePinnedToCore(
    writerTask, "InverterWriter", 8192, NULL, 5, &writerTaskHandle, 0
  );
  const BaseType_t watchdogCreate = xTaskCreatePinnedToCore(
    watchdogTask, "Watchdog", 4096, NULL, 3, &watchdogTaskHandle, 0
  );
  if (xTaskCreatePinnedToCore(scannerTask, "RegScanner", 8192, NULL, 2, NULL, 1) != pdPASS)
    Serial.println("WARNING: register scanner task could not be created");

  if (pollerCreate != pdPASS || networkCreate != pdPASS || webCreate != pdPASS ||
      writerCreate != pdPASS || watchdogCreate != pdPASS || !pollerTaskHandle ||
      !networkTaskHandle || !webTaskHandle || !writerTaskHandle || !watchdogTaskHandle) {
    Serial.println("ERROR: one or more critical FreeRTOS tasks could not be created");
    rejectPendingOta("critical FreeRTOS task creation failed");
    while (1) delay(1000);
  }
  
  // Initialize Task Watchdog AFTER tasks are created (no panic on first boot)
  // DEYE_WDT_PANIC=1: a task that stops feeding the watchdog for WDT_TIMEOUT_SEC
  // reboots the board. With 0 (default, as before) the hang is only logged.
#ifndef DEYE_WDT_PANIC
#define DEYE_WDT_PANIC 0
#endif
  esp_task_wdt_init(WDT_TIMEOUT_SEC, DEYE_WDT_PANIC != 0);
  esp_task_wdt_add(NULL);
  if (pollerTaskHandle) esp_task_wdt_add(pollerTaskHandle);
  if (writerTaskHandle) esp_task_wdt_add(writerTaskHandle);
  if (networkTaskHandle) esp_task_wdt_add(networkTaskHandle);
  if (webTaskHandle) esp_task_wdt_add(webTaskHandle);
  if (watchdogTaskHandle) esp_task_wdt_add(watchdogTaskHandle);
  
  // Large transient allocations (JSON docs, HTTP bodies, telemetry strings)
  // go to PSRAM from now on; internal heap stays for stacks/WiFiClient
  // contexts. Task stacks above are already allocated from internal RAM.
  heap_caps_malloc_extmem_enable(2048);
  otaBootValidationStartedAtMs = millis();
  Serial.println("All tasks created; OTA boot validation grace period started");
}

void loop() {
  if (otaPendingVerify && !otaValidationAttempted &&
      ota::shouldConfirmBoot(otaPendingVerify, otaFilesystemReady,
                            pollerTaskStarted && networkTaskStarted && webTaskStarted &&
                            writerTaskStarted && watchdogTaskStarted,
                            millis() - otaBootValidationStartedAtMs)) {
    otaValidationAttempted = true;
    const esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
    if (err == ESP_OK) {
      otaPendingVerify = false;
      RuntimeStats::noteOtaState("valid");
      Serial.println("OTA: core services stable; image marked valid, rollback cancelled");
    } else {
      Serial.printf("OTA: failed to confirm image: %s\n", esp_err_to_name(err));
      rejectPendingOta("OTA image confirmation failed");
    }
  }

  // ArduinoOTA (espota) needs handle() from a loop; web OTA lives in WebServer
  ArduinoOTA.handle();
  // Main loop just feeds watchdog
  esp_task_wdt_reset();
  vTaskDelay(pdMS_TO_TICKS(100));
}

// ============================================================================
// Inverter Poller Task (Core 0)
// ============================================================================
void pollerTask(void* pvParameters) {
  Serial.println("Poller task started on core " + String(xPortGetCoreID()));
  
  TickType_t lastPoll = 0;
  TickType_t lastSettingsRead = 0;
  TickType_t lastReconnectCheck = 0;
  uint32_t pollCycle = 0;
  uint32_t lastScaleReview = 0;
  uint32_t lastDiscoveryAttempt = 0;
  uint32_t lastHeartbeatMs = 0;
  pollerTaskStarted = true;
  bool identified = false;
  bool pollWasOk = false;  // for one log line on fail->ok transitions
  uint32_t pollIntervalMs = config.getPollIntervalSec() * 1000;
  uint8_t reconnectAttempt = 0;
  
  while (true) {
    esp_task_wdt_reset();
    
    TickType_t now = xTaskGetTickCount();
    
    // Update poll interval if changed (read once per cycle, not every 100ms)
    uint32_t currentPollInterval = config.getPollIntervalSec() * 1000;
    if (currentPollInterval != pollIntervalMs) {
      pollIntervalMs = currentPollInterval;
      Serial.printf("Poller: poll interval updated to %u sec\n", pollIntervalMs / 1000);
    }

    // Requested by the Watchdog task: reconnect from the task that owns the socket.
    if (supervisorReconnectRequested) {
      supervisorReconnectRequested = false;
      if (xSemaphoreTake(transportMutex, pdMS_TO_TICKS(15000)) == pdTRUE) {
        transport.reconnect();
        xSemaphoreGive(transportMutex);
        identified = false;
      }
    }

    // The web UI is searching for loggers. Release our TCP connection: some
    // loggers accept only a few clients and refuse the probe while we hold one.
    if (DiscoveryGate::active()) {
      if (transport.isConnected()) {
        transport.getTransport()->disconnect();
        RuntimeStats::setTransport(false, transport.getTransportName(),
                                   "paused for logger search");
        Serial.println("Poller: paused for logger search");
        RuntimeStats::noteLog("Poller: paused for logger search");
      }
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    
    // Wait for WiFi before attempting transport connection
    if (WiFi.status() != WL_CONNECTED) {
      if (transport.isConnected()) {
        transport.getTransport()->disconnect();
        Serial.println("Poller: WiFi lost, disconnecting transport");
      }
      lastPoll = now;
      lastReconnectCheck = now;
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }
    
    // Create the configured transport once WiFi is up. Without this call the
    // TransportManager keeps currentTransport == nullptr and every read fails.
    if (!transport.getTransport()) {
      // No synchronous UDP discovery: launch bounded asynchronous TCP/8899 search.
      if (config.getTransportMode() == TRANSPORT_WIFI_SOLARMAN &&
          config.getInverterIP().isEmpty() &&
          (lastDiscoveryAttempt == 0 || millis() - lastDiscoveryAttempt >= 10000)) {
        lastDiscoveryAttempt = millis();
        startLoggerAutoConfig(false);
      }

      // BLE: if no target MAC configured, scan for a nearby logger.
      if (config.getTransportMode() == TRANSPORT_BLE &&
          config.getBleMac().isEmpty() &&
          (lastDiscoveryAttempt == 0 || millis() - lastDiscoveryAttempt >= 60000)) {
        lastDiscoveryAttempt = millis();
        Serial.println("Poller: no BLE MAC, scanning for logger...");
        String mac, name;
        if (BleWibleTransport::discover(mac, name, 5000)) {
          Config c = config.get();
          c.ble_mac = mac;
          c.ble_name = name;
          config.save(c);
          Serial.printf("Poller: BLE discovery saved %s (%s)\n", mac.c_str(), name.c_str());
        } else {
          Serial.println("Poller: BLE discovery found nothing");
        }
      }

      Serial.println("Poller: initializing transport...");
      if (!transport.initialize()) {
        Serial.printf("Poller: transport init failed: %s\n", transport.getLastError());
        { String _l = "Transport init failed: " + String(transport.getLastError()); RuntimeStats::noteLog(_l.c_str()); }
        vTaskDelay(pdMS_TO_TICKS(5000));
        continue;
      }
      deyeProtocol->setTransport(transport.getTransport());
      Serial.printf("Poller: transport ready: %s\n", transport.getTransportName());
    }

    // Check for force-read request
    bool forceRead = false;
    if (forceReadQueue && uxQueueMessagesWaiting(forceReadQueue) > 0) {
      bool dummy;
      xQueueReceive(forceReadQueue, &dummy, 0);
      forceRead = true;
    }

    // Periodic telemetry polling or forced read
    if (forceRead || (now - lastPoll >= pollIntervalMs / portTICK_PERIOD_MS)) {
      if (transport.isConnected() && deyeProtocol) {
        // FMDHET-style block schedule: HOT blocks every cycle, COLD/COLD2 every
        // N cycles. poll_cold_every=0 keeps the old behaviour (once per 60 s);
        // a value 1..100 selects the cycle count explicitly.
        const uint16_t coldCfg = config.getPollColdEvery();
        uint32_t autoCycles = 60000UL / (pollIntervalMs ? pollIntervalMs : 5000UL);
        if (autoCycles == 0) autoCycles = 1;
        const uint32_t coldEvery = coldCfg ? (uint32_t)coldCfg : autoCycles;
        const bool slowCycle = (pollCycle % coldEvery) == 0;
        static DynamicJsonDocument telemetry(4096);
        telemetry.clear();
        const uint32_t cycleStartMs = millis();
        const uint32_t maxCycleMs = 60000;  // hard 60 s poll-cycle limit
        bool ok = false;
        if (deyeProtocol) deyeProtocol->setPowerScaleSetting(config.getPowerScale());
        if (xSemaphoreTake(transportMutex, pdMS_TO_TICKS(15000)) == pdTRUE) {
          if (deyeProtocol) deyeProtocol->setCycleDeadlineMs(cycleStartMs + maxCycleMs);
          ok = deyeProtocol->readTelemetry(telemetry, slowCycle);
          if (deyeProtocol) deyeProtocol->setCycleDeadlineMs(0);
          xSemaphoreGive(transportMutex);
        }
        // Hard cycle limit: when a cycle hits 60 s the mutex is already released;
        // log and reconnect the transport under the same mutex so the next cycle
        // starts on a fresh socket.
        const uint32_t cycleMs = millis() - cycleStartMs;
        if (cycleMs > maxCycleMs || (!ok && String(deyeProtocol ? deyeProtocol->getLastError() : "").indexOf("Poll cycle") >= 0)) {
          String _l = "Poller: cycle limit 60s hit (" + String(cycleMs) + "ms), reconnecting transport";
          RuntimeStats::noteLog(_l.c_str());
          Serial.println(_l);
          if (xSemaphoreTake(transportMutex, pdMS_TO_TICKS(15000)) == pdTRUE) {
            transport.reconnect();
            if (transport.getTransport()) transport.getTransport()->setCycleDeadlineMs(0);
            deyeProtocol->setTransport(transport.getTransport());
            xSemaphoreGive(transportMutex);
          }
          identified = false;
        }
        // Re-review power scale once an hour.

        RuntimeStats::noteCycle(cycleMs, ok,
                                deyeProtocol->getLastBlocksOk(),
                                deyeProtocol->getLastBlocksTotal(),
                                deyeProtocol->getLastPartial(),
                                deyeProtocol->getLastError());
        RuntimeStats::setTransport(true, transport.getTransportName(),
                                   transport.getTransport() ? transport.getTransport()->getLastError() : "");
        RuntimeStats::noteTransportSerial(
            transport.getTransport() ? transport.getTransport()->getSerial() : 0);
        if (ok && millis() - lastHeartbeatMs >= 60000) {
          lastHeartbeatMs = millis();
          String _l = "Poller heartbeat OK cycle=" + String(pollCycle) + " dt=" + String(cycleMs) + "ms blocks=" + String(deyeProtocol->getLastBlocksOk()) + "/" + String(deyeProtocol->getLastBlocksTotal()) + " partial=" + String(deyeProtocol->getLastPartial() ? 1 : 0) + " heap=" + String(ESP.getFreeHeap()) + " " + String(transport.getTransportName());
          RuntimeStats::noteLog(_l.c_str());
        }

        if (ok) {
          // A valid telemetry cycle proves the logger path is healthy; reset
          // the consecutive failure counter even if TCP stayed open.
          if (autoConfigMutex) xSemaphoreTake(autoConfigMutex, portMAX_DELAY);
          autoConfigPolicy.noteConnectionResult(true);
          if (autoConfigMutex) xSemaphoreGive(autoConfigMutex);
          lastSuccessfulPollMs = millis();
          supervisorEscalation = 0;
          if (!pollWasOk) { RuntimeStats::noteLog("Poller: telemetry OK, link healthy"); }
          pollWasOk = true;

          // Print compact JSON to Serial
          String telemetryStr;
          serializeJson(telemetry, telemetryStr);
#ifdef DEYE_DEBUG_TELEMETRY
          Serial.println(telemetryStr);
#endif
          
          // Keep the latest snapshot for the web UI, then fan out to MQTT
          // and HTTP ingest (if configured).
          TelemetryCache::set(telemetryStr);
          // One history point per minute for the mobile chart.
          HistoryBuffer::noteTelemetry(telemetry.as<JsonVariantConst>());
          network.publishTelemetry(telemetry.as<JsonVariantConst>());
          ingest.submit(telemetry);

          // Identify inverter on first successful read. This talks to the
          // logger, so it must hold transportMutex like every other reader.
          if (!identified && xSemaphoreTake(transportMutex, pdMS_TO_TICKS(15000)) == pdTRUE) {
            const bool idOk = deyeProtocol->identifyPublic();
            xSemaphoreGive(transportMutex);
            if (idOk) {
              identified = true;
              Serial.printf("Poller: Identified inverter SN=%u, Type=0x%04X, coarseScale=%d\n",
                            deyeProtocol->getInverterSN(),
                            deyeProtocol->getDeviceType(),
                            deyeProtocol->getCoarseDivisor());
            }
          }
        } else {
          // TCP may remain connected while Solarman V5/Modbus reads time out.
          // Count failed reads too, so automatic logger rescan covers this case.
          if (autoConfigMutex) xSemaphoreTake(autoConfigMutex, portMAX_DELAY);
          const bool shouldSearch = autoConfigPolicy.noteConnectionResult(false);
          if (autoConfigMutex) xSemaphoreGive(autoConfigMutex);

          // Keep the last snapshot: /api/live reports its age and staleness.
          const char* pollError = deyeProtocol->getLastError();
          Serial.printf("Poller: Telemetry read failed: %s\n", pollError);
          { String _l = "Poller fail: " + String(pollError); RuntimeStats::noteLog(_l.c_str()); }
          pollWasOk = false;
          // TCP is up and IP/SN are configured, so a network sweep cannot help:
          // read failures mean a busy logger, a competing client or a weak
          // signal. A sweep would only pause the poller for minutes and load
          // the radio. Automatic rescan is for connection failures (below).
          if (shouldSearch && config.getTransportMode() == TRANSPORT_WIFI_SOLARMAN) {
            Serial.println("Poller: repeated read failures with TCP up; not rescanning (IP/SN configured)");
          }
        }
      } else if (!transport.isConnected()) {
        // Exponential backoff reconnect: 5s, 10s, 20s, 40s, 60s max
        uint32_t backoffMs = 5000 * (1 << min(reconnectAttempt, (uint8_t)3));
        backoffMs = min(backoffMs, (uint32_t)60000);
        
        if (now - lastReconnectCheck >= backoffMs / portTICK_PERIOD_MS) {
          lastReconnectCheck = now;
          reconnectAttempt++;
          Serial.printf("Poller: Reconnect attempt %u (backoff %ums)\n", reconnectAttempt, backoffMs);
          transport.reconnect();
          RuntimeStats::setTransport(transport.isConnected(), transport.getTransportName(),
                                     transport.isConnected() ? "" : transport.getLastError());
          if (transport.isConnected()) {
            reconnectAttempt = 0;
            if(autoConfigMutex)xSemaphoreTake(autoConfigMutex,portMAX_DELAY);
            autoConfigPolicy.noteConnectionResult(true);
            if(autoConfigMutex)xSemaphoreGive(autoConfigMutex);
            identified = false; // Re-identify on new connection
            { String _l = "Transport reconnected: " + String(transport.getTransportName()); RuntimeStats::noteLog(_l.c_str()); }
            deyeProtocol->setTransport(transport.getTransport());
          } else {
            if(autoConfigMutex)xSemaphoreTake(autoConfigMutex,portMAX_DELAY);
            const bool shouldSearch = autoConfigPolicy.noteConnectionResult(false);
            if(autoConfigMutex)xSemaphoreGive(autoConfigMutex);
            TelemetryCache::clear();
            if (shouldSearch && config.getTransportMode() == TRANSPORT_WIFI_SOLARMAN &&
                autoconfig::rescanAllowed(WiFi.status() == WL_CONNECTED, WiFi.RSSI(), millis(), lastAutoRescanMs)) {
              Serial.println("AutoConfig: three consecutive connection failures; scheduling scan");
              lastAutoRescanMs = millis();
              startLoggerAutoConfig(false);
            }
          }
        }
      }
      pollCycle++;
      lastPoll = now;
    }
    
    // Periodic settings read (every 60 seconds). The control page shows these
    // values, so they are read even when MQTT is not configured.
    if (now - lastSettingsRead >= 60000 / portTICK_PERIOD_MS) {
      if (transport.isConnected() && deyeProtocol) {
        DynamicJsonDocument settings(1536);
        bool settingsOk = false;
        if (xSemaphoreTake(transportMutex, pdMS_TO_TICKS(15000)) == pdTRUE) {
          settingsOk = deyeProtocol->readSettings(settings);
          xSemaphoreGive(transportMutex);
        }
        if (settingsOk) {
          String settingsStr;
          serializeJson(settings["settings"], settingsStr);
          SettingsCache::set(settingsStr);
          if (network.isMQTTConnected()) {
            network.publishSettings(settings.as<JsonVariantConst>());
          }
        }
      }
      lastSettingsRead = now;
    }
    
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}


bool startLoggerAutoConfig(bool manual, uint32_t requestSn) {
  if(!autoConfigMutex)return false;
  xSemaphoreTake(autoConfigMutex,portMAX_DELAY);
  const Config cfg=config.get();
  autoConfigPolicy.inverterAuto=cfg.inverter_auto;
  if(autoConfigTaskRunning && autoConfigStartedAtMs && millis()-autoConfigStartedAtMs>180000UL){
    autoConfigCancelRequested=true; autoConfigTaskRunning=false; autoConfigPolicy.failed();
    autoConfigLastError="Предыдущий поиск не завершился за 3 минуты и отменён. Нажмите «Начать» ещё раз.";
    xSemaphoreGive(autoConfigMutex); return false;
  }
  const bool accepted=autoConfigPolicy.start(millis(),WiFi.status()==WL_CONNECTED,
      autoConfigOtaBusy,manual,cfg.inverter_ip.isEmpty(),cfg.inverter_sn,autoConfigTaskRunning);
  if(!accepted){
    if(autoConfigTaskRunning || autoConfigPolicy.state==autoconfig::State::scanning || autoConfigPolicy.state==autoconfig::State::verifying)
      autoConfigLastError="Поиск уже выполняется, дождитесь результата";
    else if(autoConfigOtaBusy) autoConfigLastError="Активна OTA, поиск временно недоступен";
    else if(WiFi.status()!=WL_CONNECTED) autoConfigLastError="Нет подключения Wi-Fi";
    else autoConfigLastError="Поиск временно недоступен (лимит автопоиска)";
    xSemaphoreGive(autoConfigMutex);return false;}
  autoConfigCancelRequested=false; autoConfigTaskRunning=true; autoConfigManualRequest=manual; autoConfigRequestedSn=requestSn; autoConfigStartedAtMs=millis(); autoConfigLastError="";
  autoConfigCandidateDiagnostics.clear(); autoConfigScanDiag=LoggerDiscovery::ScanDiagnostics(); autoConfigScanDiag.result="started";
  BaseType_t created=pdFAIL;
  const uint32_t stackDepths[3]={16384u,8192u,6144u};
  for(int i=0;i<3 && created!=pdPASS;i++){
    created=xTaskCreatePinnedToCore(autoConfigTask,"LoggerAutoConfig",stackDepths[i],nullptr,1,&autoConfigTaskHandle,1);
    if(created!=pdPASS) Serial.printf("AutoConfig: task create failed stack=%u free_heap=%u\n",(unsigned)stackDepths[i],(unsigned)ESP.getFreeHeap());
  }
  if(created!=pdPASS){
    autoConfigTaskRunning=false;autoConfigTaskHandle=nullptr;autoConfigPolicy.failed();
    autoConfigLastError="Не удалось запустить задачу поиска (heap "+String(ESP.getFreeHeap())+")";
    { String _l="AutoConfig: task create failed free_heap="+String(ESP.getFreeHeap()); RuntimeStats::noteLog(_l.c_str()); }
    xSemaphoreGive(autoConfigMutex);return false;
  }
  xSemaphoreGive(autoConfigMutex);return true;
}
void cancelLoggerAutoConfig(){autoConfigCancelRequested=true;}
void setLoggerAutoConfigOtaBusy(bool busy){autoConfigOtaBusy=busy;if(busy)cancelLoggerAutoConfig();}
String loggerAutoConfigStatusJson(){
  DynamicJsonDocument doc(12288);
  if(autoConfigMutex)xSemaphoreTake(autoConfigMutex,portMAX_DELAY);
  doc["state"]=autoconfig::stateName(autoConfigPolicy.state);
  JsonArray list=doc.createNestedArray("candidates");
  JsonArray ips=doc.createNestedArray("candidate_ips");
  JsonArray open=doc.createNestedArray("open_ports");
  for(const auto& item:autoConfigCandidateDiagnostics){
    JsonObject o=list.createNestedObject();o["ip"]=item.ip;o["tcp"]=item.tcp;o["port"]=item.port;o["port502"]=item.port502;o["port80"]=item.port80;o["v5"]=item.v5;o["error"]=item.error;o["sn"]=item.sn;o["inverter_serial"]=item.inverterSerial;o["mac"]=item.mac;
    ips.add(item.ip);
  }
  if(autoConfigPolicy.hasScanned())doc["last_scan_s_ago"]=(uint32_t)((millis()-autoConfigPolicy.lastScan())/1000);else doc["last_scan_s_ago"]=nullptr;
  doc["started_s_ago"]=autoConfigTaskRunning?(uint32_t)((millis()-autoConfigPolicy.lastScan())/1000):0;
  doc["subnet"]=autoConfigScanDiag.subnet;doc["batch_size"]=autoConfigScanDiag.batchSize;
  doc["scanned"]=autoConfigScanDiag.scanned;doc["total"]=autoConfigScanDiag.total;
  doc["socket_errors"]=autoConfigScanDiag.socketErrors;doc["result"]=autoConfigScanDiag.result;
  doc["duration_ms"]=autoConfigTaskRunning?(uint32_t)(millis()-autoConfigStartedAtMs):autoConfigScanDiag.durationMs;doc["ip_changes"]=autoConfigPolicy.ipChanges;doc["last_error"]=autoConfigLastError;
  if(autoConfigMutex)xSemaphoreGive(autoConfigMutex);
  String out;serializeJson(doc,out);return out;
}
void autoConfigTask(void* pvParameters){
  (void)pvParameters;DiscoveryGate::begin(300000);vTaskDelay(pdMS_TO_TICKS(250));
  const bool locked=transportMutex&&xSemaphoreTake(transportMutex,pdMS_TO_TICKS(20000))==pdTRUE;
  if(!locked){
    if(autoConfigMutex)xSemaphoreTake(autoConfigMutex,portMAX_DELAY);
    autoConfigLastError="Транспорт занят; поиск отменён";autoConfigPolicy.failed();autoConfigScanDiag.result="cancelled";autoConfigScanDiag.durationMs=millis()-autoConfigStartedAtMs;
    autoConfigTaskRunning=false;autoConfigTaskHandle=nullptr;
    if(autoConfigMutex)xSemaphoreGive(autoConfigMutex);
    DiscoveryGate::end();vTaskDelete(nullptr);return;
  }
  esp_task_wdt_add(NULL);  // a stuck search reboots the board instead of hanging it forever
  const IPAddress local=WiFi.localIP(),mask=WiFi.subnetMask();
  const Config initialConfig=config.get();
  const String savedIp=initialConfig.inverter_ip;
  const uint32_t configuredSn=config.getInverterSN();
  const uint32_t loggerSn=autoConfigRequestedSn?autoConfigRequestedSn:configuredSn;
  LoggerDiscovery::UdpStats udpStats;
  std::vector<LoggerDiscovery::Result> udpFound=LoggerDiscovery::discoverUdp(2500,savedIp,&udpStats);
  for(const auto& u:udpFound){
    Serial.printf("AutoConfig: UDP/48899 found %s SN=%u\n",u.ip.c_str(),(unsigned)u.sn);
    { String _l="AutoConfig: UDP/48899 found "+u.ip+" SN="+String(u.sn); RuntimeStats::noteLog(_l.c_str()); }
    if(loggerSn!=0 && u.sn!=loggerSn){
      { String _l="AutoConfig: SN mismatch config="+String(loggerSn)+" udp="+String(u.sn)+" ip="+u.ip+" (config SN unchanged)"; RuntimeStats::noteLog(_l.c_str()); }
    }
  }
  { String _l="AutoConfig: UDP probe sent="+String(udpStats.sent)+" replies="+String(udpStats.received)+" rejected="+String(udpStats.rejected)+(udpStats.lastReject.length()?" last="+udpStats.lastReject:String()); RuntimeStats::noteLog(_l.c_str()); }
  std::vector<String> candidates=LoggerDiscovery::scanTcpCandidates(
      local.toString(),mask.toString(),WiFi.gatewayIP().toString(),&autoConfigCancelRequested,savedIp,&autoConfigScanDiag);
  if(autoConfigMutex)xSemaphoreTake(autoConfigMutex,portMAX_DELAY);
  autoConfigCandidates=candidates;
  autoConfigCandidateDiagnostics.clear();
  for(const auto& u:udpFound){
    bool dup=false; for(const String& c:candidates) if(c==u.ip) dup=true;
    if(!dup) candidates.insert(candidates.begin(),u.ip);
  }
  { const String ownIp=local.toString(); candidates.erase(std::remove(candidates.begin(),candidates.end(),ownIp),candidates.end()); }
  for(const auto& ip:candidates){
    AutoConfigCandidateDiag d; d.ip=ip;
    bool tcp8899=false;
    for(const auto& o8:autoConfigScanDiag.openPorts) if(o8==ip) tcp8899=true;
    for(const auto& o5:autoConfigScanDiag.open502) if(o5==ip) d.port502=true;
    for(const auto& o8:autoConfigScanDiag.open80) if(o8==ip) d.port80=true;
    d.port=tcp8899?8899:(d.port502?502:(d.port80?80:8899));
    if(!tcp8899 && d.port502) d.tcp="tcp502";
    else if(!tcp8899 && !d.port502 && d.port80) d.tcp="tcp80";
    for(const auto& u:udpFound) if(u.ip==ip){ d.tcp="udp48899"; d.sn=u.sn; d.mac=u.mac; }
    if(d.sn==0 && ip==savedIp && loggerSn!=0) d.sn=loggerSn;
    autoConfigCandidateDiagnostics.push_back(d);
  }
  if(autoConfigCancelRequested||autoConfigOtaBusy){
    autoConfigLastError="Поиск отменён (OTA или запрос отмены)";autoConfigPolicy.failed();
  }else if(candidates.empty()){
    autoConfigLastError="Кандидаты TCP/8899 не найдены";autoConfigPolicy.markNotFound(millis());
  }else{
    autoConfigPolicy.candidatesFound(candidates.size(),loggerSn);
    xSemaphoreGive(autoConfigMutex);
    bool configured=false;bool verifiedNoChange=false;String lastReason="V5/Modbus identity check failed";
    const uint32_t verifyStartMs=millis();
    int httpAttempts=0;
    for(const String& ip:candidates){
      if(millis()-verifyStartMs>90000UL){ lastReason="Верификация кандидатов превысила 90 секунд"; break; }
      DiscoveryGate::begin(120000);
      if(autoConfigCancelRequested||autoConfigOtaBusy)break;
      esp_task_wdt_reset();
      vTaskDelay(pdMS_TO_TICKS(150));
      Serial.printf("AutoConfig stage=v5_verify ip=%s sn=%u free_heap=%u\n",ip.c_str(),(unsigned)loggerSn,(unsigned)ESP.getFreeHeap());
      uint32_t probeSn=loggerSn;
      if(probeSn==0){for(const auto& d:autoConfigCandidateDiagnostics)if(d.ip==ip&&d.sn)probeSn=d.sn;}
      String httpInverterSerial;
      bool candPort80=false; bool candTcp8899=false; String candTcp; uint32_t candSn=0;
      for(const auto& d:autoConfigCandidateDiagnostics) if(d.ip==ip){ candPort80=d.port80; candTcp8899=(d.port==8899); candTcp=d.tcp; candSn=d.sn; }
      const bool wantHttp = (probeSn==0 || candTcp=="tcp80" || candSn==0) && httpAttempts<6 && ESP.getFreeHeap()>25000;
      if(wantHttp){
        httpAttempts++;
        LoggerDiscovery::Result hr;
        const Config cfgNow=config.get();
        if(LoggerDiscovery::fetchHttpIdentity(ip,hr,cfgNow.logger_http_user,cfgNow.logger_http_pass,8000)){
          if(probeSn==0) probeSn=hr.sn;
          httpInverterSerial=hr.inverterSerial;
          for(auto& d:autoConfigCandidateDiagnostics)if(d.ip==ip){d.sn=hr.sn;d.mac=hr.mac;d.inverterSerial=hr.inverterSerial;}
        }else if(hr.error=="http_401"){
          { String _l="AutoConfig: logger web auth failed ip="+ip+" (введите логин/пароль логгера или SN вручную)"; RuntimeStats::noteLog(_l.c_str()); }
        }else{
          { String _l="AutoConfig: logger web page unavailable ip="+ip+" ("+hr.error+") (введите SN вручную)"; RuntimeStats::noteLog(_l.c_str()); }
        }
      }
      SolarmanV5Transport candidate(ip,probeSn,config.getModbusSlaveId());
      candidate.setTimeout(5000);candidate.setReadOnly(true);
      uint16_t regs[8]={0};
      uint16_t sregs[5]={0};
      bool v5ok=false;
      const bool tryV5 = candTcp8899 || candTcp=="udp48899";
      if(tryV5) for(int round=0;round<3&&!v5ok;round++){
        if(millis()-verifyStartMs>90000UL) break;
        v5ok=candidate.readHoldingRegisters(0x0003,5,sregs,5);
      }
      if(v5ok) for(int i=0;i<5;i++) regs[3+i]=sregs[i];
      uint32_t effectiveSn=0; String inverterSerial; bool verified=false;
      if(v5ok){
        for(auto& d:autoConfigCandidateDiagnostics)if(d.ip==ip){d.v5="ok";d.error="";}
        effectiveSn=candidate.getSerial();
        inverterSerial=autoconfig::inverterSerialFromRegisters(regs).c_str();
        if(inverterSerial.isEmpty()) inverterSerial=httpInverterSerial;
        verified = effectiveSn!=0 && (probeSn==0 || effectiveSn==probeSn) && !inverterSerial.isEmpty();
        if(!verified) lastReason="V5 identity failed (logger SN mismatch or no inverter serial)";
        for(auto& d:autoConfigCandidateDiagnostics)if(d.ip==ip){d.sn=effectiveSn;d.inverterSerial=inverterSerial;}
        if(!verified){
          Serial.printf("AutoConfig: candidate %s rejected: %s learned_sn=%u inverter_serial=%s\n",ip.c_str(),lastReason.c_str(),(unsigned)effectiveSn,inverterSerial.c_str());
          continue;
        }
      }else{
        lastReason = tryV5 ? candidate.getLastError() : String("TCP 8899 закрыт");
        bool port502=false;
        for(const auto& d:autoConfigCandidateDiagnostics)if(d.ip==ip) port502=d.port502;
        String rawSerial, rawError;
        const bool rawOk = port502 && LoggerDiscovery::verifyRawModbusTcp(ip,502,rawSerial,rawError);
        if(rawOk){
          // Open port alone proves nothing: FC03 regs 3..7 answered with a
          // plausible inverter serial, so the candidate is verified.
          verified=true; effectiveSn=probeSn;
          inverterSerial=rawSerial.isEmpty()?httpInverterSerial:rawSerial;
          for(auto& d:autoConfigCandidateDiagnostics)if(d.ip==ip){d.v5="raw502_ok";d.error="";d.inverterSerial=inverterSerial;if(probeSn)d.sn=probeSn;}
          { String _l="AutoConfig: FC03/502 verified "+ip+" inverter_sn="+inverterSerial; RuntimeStats::noteLog(_l.c_str()); }
          Serial.printf("AutoConfig: candidate %s verified via FC03/502 inverter_serial=%s\n",ip.c_str(),inverterSerial.c_str());
        }else{
          for(auto& d:autoConfigCandidateDiagnostics)if(d.ip==ip){
            if(probeSn) d.sn=probeSn;
            d.v5=!tryV5 ? "not_tried" : ((lastReason.indexOf("Serial mismatch")>=0)?"bad_sn":
                 ((lastReason.indexOf("CRC")>=0)?"bad_crc":
                 ((lastReason.indexOf("timeout")>=0)?"timeout":"bad_frame")));
            d.error=port502 ? (lastReason+"; FC03/502: "+rawError) : lastReason;
          }
          if(probeSn==0){ String _l="AutoConfig: V5 silent for "+ip+", SN unknown — enter logger web login/password or SN manually"; RuntimeStats::noteLog(_l.c_str()); }
          Serial.printf("AutoConfig: candidate %s rejected: %s\n",ip.c_str(),lastReason.c_str());continue;
        }
      }
      if(!autoConfigPolicy.mayChangeIp(autoConfigManualRequest)){
        autoConfigScanDiag.result="found";
        lastReason="Кандидат подтверждён, но inverter_auto=false; IP не изменён";
        Serial.printf("AutoConfig: verified candidate %s SN=%u inverter_serial=%s; automatic IP change disabled\n",ip.c_str(),(unsigned)loggerSn,inverterSerial.c_str());
        verifiedNoChange=true;break;
      }
      Config updated=config.get();const bool changed=updated.inverter_ip!=ip;updated.inverter_ip=ip;
      updated.inverter_sn=effectiveSn;
      if(!config.save(updated)){
        lastReason="config save failed";
        Serial.printf("AutoConfig: candidate %s rejected: %s\n",ip.c_str(),lastReason.c_str());continue;
      }
      const bool applied=transport.setInverterIP(ip);
      if(deyeProtocol)deyeProtocol->setTransport(transport.getTransport());
      RuntimeStats::noteDiscovery(true,ip,effectiveSn,"verified Solarman V5 + Modbus CRC");
      { String _l = "AutoConfig: logger verified " + ip + " SN=" + String(effectiveSn); RuntimeStats::noteLog(_l.c_str()); }
      Serial.printf("AutoConfig: VERIFIED logger %s SN=%u inverter_serial=%s applied=%u\n",
          ip.c_str(),(unsigned)effectiveSn,inverterSerial.c_str(),applied?1:0);
      xSemaphoreTake(autoConfigMutex,portMAX_DELAY);
      autoConfigPolicy.configured(changed);
      autoConfigLastError=applied?"":"IP verified and saved; transport reconnect pending";
      autoConfigScanDiag.result="found";
      configured=true;xSemaphoreGive(autoConfigMutex);break;
    }
    if(!configured){
      xSemaphoreTake(autoConfigMutex,portMAX_DELAY);
      autoConfigLastError=autoConfigCancelRequested?"Поиск отменён":lastReason;
      autoConfigScanDiag.result=autoConfigCancelRequested?"cancelled":"not_found";
      if(verifiedNoChange)autoConfigPolicy.verifiedButUnchanged();else autoConfigPolicy.failed();
      xSemaphoreGive(autoConfigMutex);
    }
    xSemaphoreTake(autoConfigMutex,portMAX_DELAY);
  }
  if(autoConfigCancelRequested||autoConfigOtaBusy)autoConfigScanDiag.result="cancelled";
  autoConfigTaskRunning=false;autoConfigTaskHandle=nullptr;
  if(autoConfigMutex)xSemaphoreGive(autoConfigMutex);
  xSemaphoreGive(transportMutex);DiscoveryGate::end();esp_task_wdt_delete(NULL);vTaskDelete(nullptr);
}

// ============================================================================
// Inverter Writer Task (Core 0)
// ============================================================================
void writerTask(void* pvParameters) {
  writerTaskStarted = true;
  Serial.println("Writer task started on core " + String(xPortGetCoreID()));
  InverterCommand cmd;

  while (true) {
    esp_task_wdt_reset();
    if (xQueueReceive(commandQueue, &cmd, pdMS_TO_TICKS(200)) != pdPASS) continue;

    CommandAck ack = {};
    strncpy(ack.cmd_id, cmd.cmd_id, sizeof(ack.cmd_id) - 1);
    ack.addr = cmd.addr;
    ack.value = cmd.value;

    if (!transport.isConnected() || !deyeProtocol) {
      ack.ok = false;
      strncpy(ack.error, "Transport not connected", sizeof(ack.error) - 1);
    } else if (xSemaphoreTake(transportMutex, pdMS_TO_TICKS(20000)) != pdTRUE) {
      ack.ok = false;
      strncpy(ack.error, "Transport busy", sizeof(ack.error) - 1);
    } else {
      ack.ok = executeCommand(transport.getTransport(), deyeProtocol, cmd);
      if (!ack.ok) {
        const char* e = deyeProtocol->getLastError();
        strncpy(ack.error, e ? e : "command failed", sizeof(ack.error) - 1);
      }
      xSemaphoreGive(transportMutex);
    }

    // Publish from the network task; queueing here keeps MQTT single-threaded.
    if (xQueueSend(ackQueue, &ack, pdMS_TO_TICKS(100)) != pdPASS) {
      Serial.println("Ack queue full, result dropped");
    }
  }
}

// ============================================================================
// Network Task (Core 1)
// ============================================================================
void networkTask(void* pvParameters) {
  networkTaskStarted = true;
  Serial.println("Network task started on core " + String(xPortGetCoreID()));
  
  uint32_t lastIngestStats = 0;
  while (true) {
    esp_task_wdt_reset();
    network.loop();
    ingest.loop();
    otaClient.loop();
    fallbackAp.loop();
    drainAcks();

    // Reading the spool size touches LittleFS, so publish it rarely.
    if (millis() - lastIngestStats >= 5000) {
      lastIngestStats = millis();
      RuntimeStats::noteIngest(ingest.getSentCount(), ingest.getFailedCount(),
                               ingest.getSpoolCount(), ingest.getLastError());
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// ============================================================================
// Web Server Task (Core 1)
// ============================================================================
void webTask(void* pvParameters) {
  webTaskStarted = true;
  Serial.println("Web task started on core " + String(xPortGetCoreID()));
  
  while (true) {
    esp_task_wdt_reset();
    webServer.loop();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void scannerTask(void* pvParameters) {
  (void)pvParameters;
  extern RegisterScanner registerScanner;
  while (true) {
    registerScanner.loop();
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// ============================================================================
// Watchdog Task (Core 0)
// ============================================================================
void watchdogTask(void* pvParameters) {
  watchdogTaskStarted = true;
  Serial.println("Watchdog task started on core " + String(xPortGetCoreID()));
  
  while (true) {
    esp_task_wdt_reset();
    // Monitor task health
    UBaseType_t pollerStack = uxTaskGetStackHighWaterMark(pollerTaskHandle);
    UBaseType_t networkStack = uxTaskGetStackHighWaterMark(networkTaskHandle);
    UBaseType_t webStack = uxTaskGetStackHighWaterMark(webTaskHandle);
    
    if (pollerStack < 512 || networkStack < 512 || webStack < 512) {
      Serial.printf("WARNING: Low stack - Poller:%d Network:%d Web:%d\n",
                    pollerStack, networkStack, webStack);
    }
    
    // Supervisor escalation when no successful poll for >10 min.
    {
      const uint32_t nowMs = millis();
      const uint32_t heapInternal = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
      if (heapInternal < 15000) supervisorReason = "low_heap_internal";
      // Healthy for 30 min: forget earlier supervisor reboots, otherwise after the
      // 3rd one in the device's lifetime it would never recover by itself again.
      if (lastSuccessfulPollMs && nowMs - lastSuccessfulPollMs < 60000UL && nowMs > 1800000UL && rebootCount30min > 0) {
        Preferences supv;
        if (supv.begin("supervisor", false)) { supv.putUInt("reboots", 0); supv.end(); }
        rebootCount30min = 0;
      }
      // Also covers "never polled successfully since boot" (lastSuccessfulPollMs == 0),
      // which previously disabled the supervisor completely. Not while a search runs.
      const bool noPollTooLong = (nowMs - lastSuccessfulPollMs > 600000UL);
      const bool haveTarget = !config.getInverterIP().isEmpty();
      if (noPollTooLong && haveTarget && !DiscoveryGate::active() &&
          WiFi.status() == WL_CONNECTED && supervisorEscalation < 4) {
        supervisorEscalation++;
        esp_task_wdt_reset();
        if (supervisorEscalation == 1) {
          supervisorReason = "transport_reconnect";
          Serial.println("Supervisor: no poll 10min, reconnecting transport");
          RuntimeStats::noteLog("Supervisor: transport reconnect");
          supervisorReconnectRequested = true;  // poller does it under transportMutex
        } else if (supervisorEscalation == 2) {
          supervisorReason = "wifi_reconnect";
          Serial.println("Supervisor: reconnecting Wi-Fi");
          RuntimeStats::noteLog("Supervisor: wifi reconnect");
          WiFi.reconnect();
        } else if (supervisorEscalation == 3) {
          supervisorReason = "mqtt_reconnect";
          Serial.println("Supervisor: MQTT reconnect is handled by the NetworkManager task");
        } else {
          if (rebootCount30min < 3) {
            supervisorReason = "no_poll_10min_reboot";
            rebootCount30min++;
            Preferences supv;
            if (supv.begin("supervisor", false)) { supv.putUInt("reboots", rebootCount30min); supv.end(); }
            Serial.printf("Supervisor: rebooting (count30min=%u)\n", (unsigned)rebootCount30min);
            delay(500);
            ESP.restart();
          } else {
            supervisorReason = "degraded_no_reboot_loop";
            Serial.println("Supervisor: reboot limit reached, staying degraded");
          }
        }
        esp_task_wdt_reset();
      }
    }
    // Monitor heap
    if (ESP.getFreeHeap() < 20000) {
      Serial.printf("WARNING: Low heap: %d bytes\n", ESP.getFreeHeap());
    }
    
    // Sleep in chunks so we can feed WDT
    for (int i = 0; i < 30; i++) {
      vTaskDelay(pdMS_TO_TICKS(1000));
      esp_task_wdt_reset();
    }
  }
}

// ============================================================================
// Command Execution
// ============================================================================
bool executeCommand(IModbusTransport* transport, DeyeProtocol* protocol, const InverterCommand& cmd) {
  switch (cmd.type) {
    case InverterCommand::CMD_READ_SETTINGS: {
      StaticJsonDocument<1024> settings;
      if (!protocol->readSettings(settings)) return false;
      String settingsStr;
      serializeJson(settings["settings"], settingsStr);
      SettingsCache::set(settingsStr);
      return true;
    }
      
    case InverterCommand::CMD_SET_WORK_MODE:
      return protocol->setWorkMode(cmd.value);
      
    case InverterCommand::CMD_SET_GRID_CHARGE:
      return protocol->setGridCharge(cmd.value != 0);
      
    case InverterCommand::CMD_SET_MAX_CHARGE:
      return protocol->setMaxChargeCurrent(cmd.value);
      
    case InverterCommand::CMD_SET_MAX_DISCHARGE:
      return protocol->setMaxDischargeCurrent(cmd.value);
      
    case InverterCommand::CMD_SET_GRID_CHARGE_A:
      return protocol->setGridChargeCurrent(cmd.value);

    case InverterCommand::CMD_WRITE_REGISTER:
      return protocol->writeRegisterWithVerify(cmd.addr, cmd.value);
      
    default:
      return false;
  }
}

void publishAckNow(const String& cmdId, bool ok, const char* error,
                   uint16_t addr, uint16_t value) {
  StaticJsonDocument<192> extra;
  if (addr != 0) {
    extra["addr"] = addr;
    extra["value"] = value;
  }
  network.publishAck(cmdId, ok, error, extra.as<JsonVariantConst>());
}

void drainAcks() {
  CommandAck ack;
  for (int i = 0; i < 4; i++) {
    if (xQueueReceive(ackQueue, &ack, 0) != pdPASS) break;
    network.publishAck(String(ack.cmd_id), ack.ok, ack.error);
    Serial.printf("Ack %s: %s%s%s\n", ack.cmd_id, ack.ok ? "ok" : "failed",
                  ack.error[0] ? " - " : "", ack.error);
  }
}

String fallbackApStatusJson() {
  return fallbackAp.statusJson();
}

void fallbackApRecover() {
  fallbackAp.recover();
}

// Called by the web API. Reads the manifest; the caller decides to apply.
bool otaCheckNow(String& message, String& error) {
  message = "";
  error = "";
  if (!otaClient.checkNow(message)) {
    error = message;
    return false;
  }
  return true;
}

// Called by the web API and by the MQTT ota_update command. Writes the image
// but does not restart; the caller sends its answer first.
bool otaApplyUpdate(String& error) {
  error = "";
  if (!otaClient.checkNow(error)) return false;
  const ota::Manifest& m = otaClient.getManifest();
  return otaClient.applyFromUrl(m.url, m.sha256, m.version, error);
}

bool enqueueReadSettings(String& err) {
  InverterCommand cmd = {};
  cmd.type = InverterCommand::CMD_READ_SETTINGS;
  if (xQueueSend(commandQueue, &cmd, pdMS_TO_TICKS(200)) != pdPASS) {
    err = "command queue full";
    return false;
  }
  return true;
}

bool enqueueWriteRegister(uint16_t addr, uint16_t value, String& err) {
  // Production firmware is absolutely read-only - no writes allowed
  err = "production read-only - all writes disabled";
  Serial.printf("enqueueWriteRegister(0x%04X, %u) blocked - production read-only\n", addr, value);
  return false;
}

// Signal the poller task to do an immediate read cycle
bool requestImmediatePoll() {
  if (!forceReadQueue) return false;
  bool trigger = true;
  // Non-blocking send - if queue is full, poll is already requested
  return xQueueSend(forceReadQueue, &trigger, 0) == pdPASS;
}

void handleMQTTCommand(const String& payload, const JsonDocument& doc) {
  (void)payload;

  // The contract allows both names: older notes use "action", firmware uses "command".
  String command = doc["command"] | "";
  if (command.isEmpty()) command = doc["action"] | "";
  const String cmdId = doc["cmd_id"] | "";
  JsonObjectConst params = doc["params"] | JsonObjectConst();

  if (command.isEmpty()) return;
  Serial.printf("MQTT Command: %s (id=%s)\n", command.c_str(), cmdId.c_str());

  // Signed commands (v1.3.0). The secret comes from the config, so it may change
  // at runtime; the gate is cheap to reconfigure.
  const Config& linkCfg = config.get();
  linkGate.configure(linkCfg.link_secret.c_str(), linkCfg.link_require_sig);
  const devlink::Verdict verdict = devlink::checkCommand(
      linkGate, linkCfg.mqtt_client_id.c_str(), doc, cmdId.c_str(), command.c_str(),
      (uint32_t)time(nullptr), millis());
  if (verdict != devlink::Verdict::Ok && verdict != devlink::Verdict::NotRequired) {
    Serial.printf("Link: command refused: %s\n", devlink::verdictReason(verdict));
    if (verdict == devlink::Verdict::BadSignature) {
      devlink::logCanonical(linkCfg.mqtt_client_id.c_str(), cmdId.c_str(),
                         doc["ts"] | (uint32_t)0, command.c_str(),
                         doc["params"].as<JsonObjectConst>());
    }
    publishAckNow(cmdId, false, devlink::verdictReason(verdict));
    return;
  }

  if (command == "ping") {
    StaticJsonDocument<128> resp;
    resp["cmd_id"] = cmdId;
    resp["status"] = "pong";
    resp["timestamp"] = time(nullptr);
    network.publishStatus("online", resp);
    return;
  }

  // Remote OTA command is disabled (OTA via web/portal only).
  if (command == "ota_update") { publishAckNow(cmdId, false, "ota_update disabled"); return; }

  if (!deyeProtocol || !transport.isConnected()) {
    publishAckNow(cmdId, false, "Transport not connected");
    return;
  }

  const bool isWrite = (command != "read_settings");
  // Production firmware is absolutely read-only - no writes allowed
  if (isWrite) {
    publishAckNow(cmdId, false, "production read-only - all writes disabled");
    Serial.printf("MQTT: write command '%s' blocked - production read-only\n", command.c_str());
    return;
  }

  // A retried MQTT delivery must not write twice.
  if (WriteGuard::seenCommand(cmdId)) {
    publishAckNow(cmdId, false, "duplicate cmd_id");
    return;
  }

  InverterCommand cmd = {};
  strncpy(cmd.cmd_id, cmdId.c_str(), sizeof(cmd.cmd_id) - 1);

  if (command == "set_work_mode") {
    cmd.type = InverterCommand::CMD_SET_WORK_MODE;
    cmd.addr = 0x00F4;
    cmd.value = params["mode"] | 0;
  } else if (command == "set_grid_charge") {
    cmd.type = InverterCommand::CMD_SET_GRID_CHARGE;
    cmd.addr = 0x00E8;
    cmd.value = params["enable"] | false;
  } else if (command == "set_max_charge_current") {
    cmd.type = InverterCommand::CMD_SET_MAX_CHARGE;
    cmd.addr = 0x00D2;
    cmd.value = params["amps"] | 0;
  } else if (command == "set_max_discharge_current") {
    cmd.type = InverterCommand::CMD_SET_MAX_DISCHARGE;
    cmd.addr = 0x00D3;
    cmd.value = params["amps"] | 0;
  } else if (command == "set_grid_charge_current") {
    cmd.type = InverterCommand::CMD_SET_GRID_CHARGE_A;
    cmd.addr = 0x00E6;
    cmd.value = params["amps"] | 0;
  } else if (command == "write_register") {
    publishAckNow(cmdId, false, "write_register disabled - production read-only");
    Serial.printf("MQTT: write_register blocked - production read-only\n");
    return;
  } else if (command == "read_settings") {
    cmd.type = InverterCommand::CMD_READ_SETTINGS;
  } else {
    publishAckNow(cmdId, false, "unknown command");
    return;
  }

  // The network task never waits for the inverter: the writer task does the
  // Modbus round-trip and reports back through ackQueue.
  if (xQueueSend(commandQueue, &cmd, pdMS_TO_TICKS(200)) != pdPASS) {
    publishAckNow(cmdId, false, "command queue full");
    return;
  }
  // Mark only after the command is queued: a rejected command must be retryable.
  WriteGuard::markCommand(cmdId);
}

void publishTelemetry() {
  // Called from poller task
}

void publishSettings() {
  // Called from poller task
}

// For diagnostic register scanner
IModbusTransport* getCurrentTransport() {
  return transport.getTransport();
}

// Need to add getMqttClient to NetworkManager
// Adding friend or public accessor