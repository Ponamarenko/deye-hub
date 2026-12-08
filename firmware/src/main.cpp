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

#include "config/ConfigManager.h"
#include "network/NetworkManager.h"
#include "transport/TransportManager.h"
#include "transport/IModbusTransport.h"
#include "protocol/DeyeProtocol.h"
#include "protocol/TelemetryCache.h"
#include "network/LoggerDiscovery.h"
#include "net/IngestClient.h"
#include "diag/RuntimeStats.h"
#include "web/WebServer.h"
#include "version.h"

// Global instances
ConfigManager config;
NetworkManager network(config);
IngestClient ingest(config);
TransportManager transport(config);
DeyeProtocol* deyeProtocol = nullptr;
WebServerManager webServer(config);

// FreeRTOS task handles
TaskHandle_t pollerTaskHandle = nullptr;
TaskHandle_t networkTaskHandle = nullptr;
TaskHandle_t webTaskHandle = nullptr;
TaskHandle_t watchdogTaskHandle = nullptr;

// Queues
QueueHandle_t commandQueue = nullptr;
QueueHandle_t mqttOutboxQueue = nullptr;

// Command structure for inter-task communication
struct InverterCommand {
  enum Type { CMD_READ_SETTINGS, CMD_SET_WORK_MODE, CMD_SET_GRID_CHARGE,
              CMD_SET_MAX_CHARGE, CMD_SET_MAX_DISCHARGE, CMD_SET_GRID_CHARGE_A } type;
  uint16_t addr;
  uint16_t value;
  SemaphoreHandle_t doneSem;
  bool success;
  String error;
};

// Watchdog timeout in seconds. The poller may legitimately spend ~12 s on a
// full slow cycle (8 blocks x 1.5 s), so 8 s caused a reboot loop on a flaky
// logger. The transport resets the WDT while it waits for bytes.
const int WDT_TIMEOUT_SEC = 30;

// Forward declarations
void pollerTask(void* pvParameters);
void networkTask(void* pvParameters);
// Defined in net/IngestClient.cpp; declared here for the task above.
void webTask(void* pvParameters);
void watchdogTask(void* pvParameters);

bool executeCommand(IModbusTransport* transport, DeyeProtocol* protocol, const InverterCommand& cmd);
void handleMQTTCommand(const String& payload, const JsonDocument& doc);
void publishTelemetry();
void publishSettings();

void setup() {
  Serial.begin(115200);
  delay(500);
  
  Serial.printf("\n=== Deye Hub ESP32-S3 Firmware v%s ===\n", DEYE_HUB_VERSION);
  Serial.printf("Chip ID: %08X\n", (uint32_t)(ESP.getEfuseMac() >> 32));
  Serial.printf("Flash: %d MB, PSRAM: %d KB\n", 
                ESP.getFlashChipSize() / (1024*1024), ESP.getPsramSize() / 1024);
  Serial.printf("Free heap: %d KB\n", ESP.getFreeHeap() / 1024);
  
  const esp_partition_t* p = esp_ota_get_running_partition();
  Serial.printf("Running partition: %s addr=0x%x size=0x%x\n", p->label, p->address, p->size);

  // OTA rollback: a freshly flashed image stays "pending verify" until the
  // first successful inverter read. If it never gets there, the bootloader
  // falls back to the previous slot on the next reset.
  esp_ota_img_states_t otaState;
  if (p && esp_ota_get_state_partition(p, &otaState) == ESP_OK) {
    if (otaState == ESP_OTA_IMG_PENDING_VERIFY) {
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
    }
  }
  RuntimeStats::noteRebootReason("power_on");
  
  Serial.println("Step 1: LittleFS...");
  
  // Initialize LittleFS
  if (!LittleFS.begin(false)) {
    Serial.println("LittleFS mount failed, trying format...");
    if (!LittleFS.begin(true)) {
      Serial.println("ERROR: LittleFS format failed");
      while (1) delay(1000);
    }
  }
  Serial.println("LittleFS mounted");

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
  
  Serial.println("Step 5: Queues...");
  // Create command queue
  commandQueue = xQueueCreate(10, sizeof(InverterCommand*));
  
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
    Serial.println("OTA Start");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nOTA End");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("OTA Progress: %u%%\n", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](unsigned int error) {
    Serial.printf("OTA Error: %u\n", error);
  });
  ArduinoOTA.begin();
  Serial.println("ArduinoOTA ready");

  Serial.println("Step 7: Network...");
  // Initialize NetworkManager (may block briefly while trying STA)
  Serial.printf("setup: before network.begin, wifi_ssid='%s' len=%d\n", config.get().wifi_ssid.c_str(), config.get().wifi_ssid.length());
  network.begin();
  Serial.printf("setup: after network.begin, wifi_ssid='%s' len=%d\n", config.get().wifi_ssid.c_str(), config.get().wifi_ssid.length());
  network.onCommand(handleMQTTCommand);
  
  Serial.println("Step 8: Tasks...");
  // Create FreeRTOS tasks (WDT added later to avoid early panic)
  xTaskCreatePinnedToCore(
    pollerTask, "InverterPoller", 8192, NULL, 5, &pollerTaskHandle, 0
  );
  
  xTaskCreatePinnedToCore(
    networkTask, "NetworkManager", 8192, NULL, 6, &networkTaskHandle, 1
  );
  
  xTaskCreatePinnedToCore(
    webTask, "WebServer", 16384, NULL, 4, &webTaskHandle, 1
  );
  
  xTaskCreatePinnedToCore(
    watchdogTask, "Watchdog", 2048, NULL, 3, &watchdogTaskHandle, 0
  );
  
  // Initialize Task Watchdog AFTER tasks are created (no panic on first boot)
  esp_task_wdt_init(WDT_TIMEOUT_SEC, false);
  esp_task_wdt_add(NULL);
  if (pollerTaskHandle) esp_task_wdt_add(pollerTaskHandle);
  if (networkTaskHandle) esp_task_wdt_add(networkTaskHandle);
  if (webTaskHandle) esp_task_wdt_add(webTaskHandle);
  if (watchdogTaskHandle) esp_task_wdt_add(watchdogTaskHandle);
  
  Serial.println("All tasks started");
}

void loop() {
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
  uint32_t lastSlowRead = 0;
  uint32_t lastDiscoveryAttempt = 0;
  bool identified = false;
  bool otaValidated = false;
  uint32_t pollIntervalMs = config.getPollIntervalSec() * 1000;
  uint8_t reconnectAttempt = 0;
  
  while (true) {
    esp_task_wdt_reset();
    
    // Check for high-priority commands
    InverterCommand* cmd;
    if (xQueueReceive(commandQueue, &cmd, 0) == pdPASS) {
      if (transport.isConnected() && deyeProtocol) {
        cmd->success = executeCommand(transport.getTransport(), deyeProtocol, *cmd);
        if (!cmd->success) {
          cmd->error = deyeProtocol->getLastError();
        }
      } else {
        cmd->success = false;
        cmd->error = "Transport not connected";
      }
      xSemaphoreGive(cmd->doneSem);
      continue; // Check queue again immediately
    }
    
    TickType_t now = xTaskGetTickCount();
    
    // Update poll interval if changed (read once per cycle, not every 100ms)
    uint32_t currentPollInterval = config.getPollIntervalSec() * 1000;
    if (currentPollInterval != pollIntervalMs) {
      pollIntervalMs = currentPollInterval;
      Serial.printf("Poller: poll interval updated to %u sec\n", pollIntervalMs / 1000);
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
      // No IP yet: ask the logger itself (UDP 48899) before giving up. This is
      // what makes "flash it and it works" possible on a fresh board.
      if (config.getTransportMode() == TRANSPORT_WIFI_SOLARMAN &&
          config.getInverterIP().isEmpty() &&
          (lastDiscoveryAttempt == 0 || millis() - lastDiscoveryAttempt >= 60000)) {
        lastDiscoveryAttempt = millis();
        Serial.println("Poller: no inverter IP, running logger discovery...");
        LoggerDiscovery::Result d = LoggerDiscovery::discover(3000);
        RuntimeStats::noteDiscovery(d.found, d.ip, d.sn, d.error);
        if (d.found) {
          Config c = config.get();
          c.inverter_ip = d.ip;
          if (c.inverter_sn == 0) c.inverter_sn = d.sn;
          config.save(c);
          Serial.printf("Poller: discovery saved %s / SN %u\n",
                        d.ip.c_str(), (unsigned)d.sn);
        }
      }

      Serial.println("Poller: initializing transport...");
      if (!transport.initialize()) {
        Serial.printf("Poller: transport init failed: %s\n", transport.getLastError());
        vTaskDelay(pdMS_TO_TICKS(5000));
        continue;
      }
      deyeProtocol->setTransport(transport.getTransport());
      Serial.printf("Poller: transport ready: %s\n", transport.getTransportName());
    }

    // Periodic telemetry polling
    if (now - lastPoll >= pollIntervalMs / portTICK_PERIOD_MS) {
      if (transport.isConnected() && deyeProtocol) {
        // Slow registers (counters, alarms, temperatures) once a minute; the
        // protocol fills them from cache on every other cycle.
        const bool slowCycle = (lastSlowRead == 0) ||
                               (millis() - lastSlowRead >= 60000);
        DynamicJsonDocument telemetry(4096);
        const uint32_t cycleStart = millis();
        bool ok = deyeProtocol->readTelemetry(telemetry, slowCycle);
        const uint32_t cycleMs = millis() - cycleStart;
        if (ok && slowCycle) lastSlowRead = millis();

        RuntimeStats::noteCycle(cycleMs, ok,
                                deyeProtocol->getLastBlocksOk(),
                                deyeProtocol->getLastBlocksTotal(),
                                deyeProtocol->getLastPartial(),
                                deyeProtocol->getLastError());
        RuntimeStats::setTransport(true, transport.getTransportName(),
                                   transport.getTransport() ? transport.getTransport()->getLastError() : "");

        if (ok) {
          // Print compact JSON to Serial
          String telemetryStr;
          serializeJson(telemetry, telemetryStr);
          Serial.println(telemetryStr);
          
          // Keep the latest snapshot for the web UI, then fan out to MQTT
          // and HTTP ingest (if configured).
          TelemetryCache::set(telemetryStr);
          network.publishTelemetry(telemetry.as<JsonVariantConst>());
          ingest.submit(telemetry);

          // First good read after an OTA proves the new image works.
          if (!otaValidated) {
            otaValidated = true;
            esp_ota_img_states_t st;
            const esp_partition_t* rp = esp_ota_get_running_partition();
            if (rp && esp_ota_get_state_partition(rp, &st) == ESP_OK &&
                st == ESP_OTA_IMG_PENDING_VERIFY) {
              if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
                RuntimeStats::noteOtaState("valid");
                Serial.println("OTA: image marked valid, rollback cancelled");
              }
            }
          }
          
          // Identify inverter on first successful read
          if (!identified) {
            if (deyeProtocol->identifyPublic()) {
              identified = true;
              Serial.printf("Poller: Identified inverter SN=%u, Type=0x%04X, coarseScale=%d\n", 
                            deyeProtocol->getInverterSN(),
                            deyeProtocol->getDeviceType(),
                            deyeProtocol->getCoarseDivisor()
                            );
              // TODO: Print raw register block for verification
              uint16_t regs[16];
              if (deyeProtocol->getTransport()->readHoldingRegisters(0x0000, 16, regs, 16)) {
                String rawStr = "Raw regs 0x0000-0x000F: ";
                for (int i = 0; i < 16; i++) {
                  rawStr += "0x" + String(regs[i], HEX) + " ";
                }
                Serial.println(rawStr);
              }
            }
          }
        } else {
          // Keep the last snapshot: /api/live reports its age and staleness.
          Serial.printf("Poller: Telemetry read failed: %s\n", deyeProtocol->getLastError());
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
            identified = false; // Re-identify on new connection
            deyeProtocol->setTransport(transport.getTransport());
          } else {
            TelemetryCache::clear();
          }
        }
      }
      lastPoll = now;
    }
    
    // Periodic settings read (every 60 seconds) - only if MQTT enabled
    if (now - lastSettingsRead >= 60000 / portTICK_PERIOD_MS) {
      if (transport.isConnected() && deyeProtocol && network.isMQTTConnected()) {
        DynamicJsonDocument settings(1536);
        if (deyeProtocol->readSettings(settings)) {
          network.publishSettings(settings.as<JsonVariantConst>());
        }
      }
      lastSettingsRead = now;
    }
    
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

// ============================================================================
// Network Task (Core 1)
// ============================================================================
void networkTask(void* pvParameters) {
  Serial.println("Network task started on core " + String(xPortGetCoreID()));
  
  uint32_t lastIngestStats = 0;
  while (true) {
    esp_task_wdt_reset();
    network.loop();
    ingest.loop();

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
  Serial.println("Web task started on core " + String(xPortGetCoreID()));
  
  while (true) {
    esp_task_wdt_reset();
    webServer.loop();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ============================================================================
// Watchdog Task (Core 0)
// ============================================================================
void watchdogTask(void* pvParameters) {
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
      return protocol->readSettings(settings);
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
      
    default:
      return false;
  }
}

void handleMQTTCommand(const String& payload, const JsonDocument& doc) {
  if (!deyeProtocol || !transport.isConnected()) {
    Serial.println("Command received but transport not ready");
    return;
  }
  
  // Check read_only mode from config
  if (config.get().read_only) {
    String command = doc["command"] | "";
    if (command != "ping") {
      Serial.printf("MQTT Command '%s' rejected: read_only mode enabled\n", command.c_str());
      
      // Send error response
      StaticJsonDocument<256> resp;
      resp["cmd_id"] = doc["cmd_id"] | "";
      resp["command"] = command;
      resp["status"] = "error";
      resp["error"] = "read_only mode enabled - writes blocked";
      resp["timestamp"] = time(nullptr);
      
      String respStr;
      serializeJson(resp, respStr);
      const Config& cfg = config.get();
      String topic = "deye/" + cfg.mqtt_client_id + "/cmd/response";
      network.getMqttClient().publish(topic.c_str(), respStr.c_str());
      return;
    }
  }
  
  String command = doc["command"] | "";
  JsonObjectConst params = doc["params"] | JsonObjectConst();
  
  Serial.printf("MQTT Command: %s\n", command.c_str());
  
  InverterCommand* cmd = new InverterCommand();
  cmd->doneSem = xSemaphoreCreateBinary();
  
  if (command == "set_work_mode") {
    cmd->type = InverterCommand::CMD_SET_WORK_MODE;
    cmd->value = params["mode"] | 0;
  } else if (command == "set_grid_charge") {
    cmd->type = InverterCommand::CMD_SET_GRID_CHARGE;
    cmd->value = params["enable"] | false;
  } else if (command == "set_max_charge_current") {
    cmd->type = InverterCommand::CMD_SET_MAX_CHARGE;
    cmd->value = params["amps"] | 0;
  } else if (command == "set_max_discharge_current") {
    cmd->type = InverterCommand::CMD_SET_MAX_DISCHARGE;
    cmd->value = params["amps"] | 0;
  } else if (command == "set_grid_charge_current") {
    cmd->type = InverterCommand::CMD_SET_GRID_CHARGE_A;
    cmd->value = params["amps"] | 0;
  } else if (command == "read_settings") {
    cmd->type = InverterCommand::CMD_READ_SETTINGS;
  } else if (command == "ping") {
    // Respond with pong
    StaticJsonDocument<128> resp;
    resp["cmd_id"] = doc["cmd_id"] | "";
    resp["status"] = "pong";
    resp["timestamp"] = time(nullptr);
    network.publishStatus("online", resp);
    return;
  } else {
    Serial.printf("Unknown command: %s\n", command.c_str());
    delete cmd;
    return;
  }
  
  // Send to poller task (high priority - front of queue)
  if (xQueueSendToFront(commandQueue, &cmd, pdMS_TO_TICKS(100)) != pdPASS) {
    Serial.println("Command queue full");
    vSemaphoreDelete(cmd->doneSem);
    delete cmd;
    return;
  }
  
  // Wait for completion (max 30 seconds)
  if (xSemaphoreTake(cmd->doneSem, pdMS_TO_TICKS(30000)) == pdTRUE) {
    StaticJsonDocument<256> resp;
    resp["cmd_id"] = doc["cmd_id"] | "";
    resp["command"] = command;
    resp["status"] = cmd->success ? "ok" : "error";
    if (!cmd->success) {
      resp["error"] = cmd->error;
    }
    resp["timestamp"] = time(nullptr);
    
    String respStr;
    serializeJson(resp, respStr);
    
    // Publish response
    const Config& cfg = config.get();
    String topic = "deye/" + cfg.mqtt_client_id + "/cmd/response";
    network.getMqttClient().publish(topic.c_str(), respStr.c_str());
  } else {
    Serial.println("Command timeout");
    StaticJsonDocument<128> resp;
    resp["cmd_id"] = doc["cmd_id"] | "";
    resp["command"] = command;
    resp["status"] = "timeout";
    resp["timestamp"] = time(nullptr);
    
    String respStr;
    serializeJson(resp, respStr);
    const Config& cfg = config.get();
    String topic = "deye/" + cfg.mqtt_client_id + "/cmd/response";
    network.getMqttClient().publish(topic.c_str(), respStr.c_str());
  }
  
  vSemaphoreDelete(cmd->doneSem);
  delete cmd;
}

void publishTelemetry() {
  // Called from poller task
}

void publishSettings() {
  // Called from poller task
}

// Need to add getMqttClient to NetworkManager
// Adding friend or public accessor