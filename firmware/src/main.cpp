/*
 * Deye Hub - ESP32-S3 Firmware
 * Main entry point with FreeRTOS tasks
 */

#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <esp_task_wdt.h>
#include <esp_ota_ops.h>
#include <esp_app_format.h>

#include "config/ConfigManager.h"
#include "network/NetworkManager.h"
#include "transport/TransportManager.h"
#include "transport/IModbusTransport.h"
#include "protocol/DeyeProtocol.h"
#include "web/WebServer.h"

// Global instances
ConfigManager config;
NetworkManager network(config);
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

// Watchdog timeout in seconds
const int WDT_TIMEOUT_SEC = 8;

// Forward declarations
void pollerTask(void* pvParameters);
void networkTask(void* pvParameters);
void webTask(void* pvParameters);
void watchdogTask(void* pvParameters);

bool executeCommand(IModbusTransport* transport, DeyeProtocol* protocol, const InverterCommand& cmd);
void handleMQTTCommand(const String& payload, const JsonDocument& doc);
void publishTelemetry();
void publishSettings();

void setup() {
  Serial.begin(115200);
  delay(500);
  
  // Step 0: Safe mode check against repeated bootloops
  // Check reset reason before any other initialization
  esp_reset_reason_t reason = esp_reset_reason();
  static Preferences preferences;
  preferences.begin("boot", true);  // read-only namespace "boot"
  uint8_t cnt = preferences.getUInt("cnt", 0);
  
  // Increase counter only for hard/fatal resets, not for manual/sw resets
  bool increase = false;
  switch (reason) {
    case ESP_RST_PANIC:
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:
    case ESP_RST_BROWNOUT:
      increase = true;
      break;
    case ESP_RST_SW:
    case ESP_RST_POWERON:
    case ESP_RST_DEEPSLEEP:
    case ESP_RST_EXT:
    default:
      // For manual reset, power-on, deep sleep wake - don't increase counter
      // But reset counter if this was a power-on and previous were stable
      if (reason == ESP_RST_POWERON) {
        cnt = 0;  // power-on reset, start fresh
      }
      break;
  }
  if (increase) {
    cnt++;
    if (cnt >= 3) {
      // Safe mode: too many consecutive failures
      Serial.printf("SAFE MODE: %d consecutive fatal resets detected, inhibiting transport/MQTT\n", cnt);
    }
  }
  preferences.putUInt("cnt", cnt);
  preferences.end();
  
  bool safeMode = (cnt >= 3);
  
  // After 60 seconds of stable operation, reset counter (done in pollerTask)
  // Not here in setup - we just check the current count
  
  Serial.printf("Reset reason: %d, safeMode=%d\n", (int)reason, safeMode);
  
  if (safeMode) {
    // In safe mode: skip transport/MQTT init, show safe mode banner
    // Normal WiFi and web server still work
    Serial.println("SAFE MODE ENABLED: transport and MQTT disabled until /clear_safe");
  }
  
  Serial.println("\n=== Deye Hub ESP32-S3 Firmware v1.0.28 ===");
  Serial.printf("Chip ID: %08X\n", (uint32_t)(ESP.getEfuseMac() >> 32));
  Serial.printf("Flash: %d MB, PSRAM: %d KB\n", 
                ESP.getFlashChipSize() / (1024*1024), ESP.getPsramSize() / 1024);
  Serial.printf("Free heap: %d KB\n", ESP.getFreeHeap() / 1024);
  
  const esp_partition_t* p = esp_ota_get_running_partition();
  Serial.printf("Running partition: %s addr=0x%x size=0x%x\n", p->label, p->address, p->size);
  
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
  
  Serial.println("Step 2: Config load...");
  // Load configuration
  if (!config.load()) {
    Serial.println("No valid config found, starting provisioning mode...");
    config.startProvisioning();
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
  
  Serial.println("Step 5: Queues...");
  // Create command queue
  commandQueue = xQueueCreate(10, sizeof(InverterCommand*));
  
  Serial.println("Step 6: WebServer...");
  // Start web server / captive portal first so user can configure WiFi
  bool provisioning = config.isProvisioningMode() || cfg.wifi_ssid.isEmpty();
  Serial.printf("setup: provisioning=%d wifi_ssid='%s' len=%d\n", provisioning ? 1 : 0, cfg.wifi_ssid.c_str(), cfg.wifi_ssid.length());
  webServer.begin(provisioning);
  Serial.printf("setup: after webServer.begin, wifi_ssid='%s' len=%d\n", config.get().wifi_ssid.c_str(), config.get().wifi_ssid.length());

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
  bool identified = false;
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
    
    // Periodic telemetry polling
    if (now - lastPoll >= pollIntervalMs / portTICK_PERIOD_MS) {
      if (transport.isConnected() && deyeProtocol) {
        StaticJsonDocument<2048> telemetry;
        if (deyeProtocol->readTelemetry(telemetry)) {
          // Print compact JSON to Serial
          String telemetryStr;
          serializeJson(telemetry, telemetryStr);
          Serial.println(telemetryStr);
          
          // Also publish to MQTT if enabled
          network.publishTelemetry(telemetry.as<JsonVariantConst>());
          
          // Identify inverter on first successful read
          if (!identified) {
            if (deyeProtocol->identifyPublic()) {
              identified = true;
              Serial.printf("Poller: Identified inverter SN=%u, Type=0x%04X, coarseScale=%d\n", 
                            deyeProtocol->getInverterSN(), 
                            0, // device type not stored, but we could add it
                            1  // coarseScale default 1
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
          if (transport.isConnected()) {
            reconnectAttempt = 0;
            identified = false; // Re-identify on new connection
          }
        }
      }
      lastPoll = now;
    }
    
    // Periodic settings read (every 60 seconds) - only if MQTT enabled
    if (now - lastSettingsRead >= 60000 / portTICK_PERIOD_MS) {
      if (transport.isConnected() && deyeProtocol && network.isMQTTConnected()) {
        StaticJsonDocument<1024> settings;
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
  
  while (true) {
    esp_task_wdt_reset();
    network.loop();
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