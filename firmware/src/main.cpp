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
  enum Type { CMD_WRITE_REG, CMD_READ_SETTINGS, CMD_SET_WORK_MODE, CMD_SET_GRID_CHARGE,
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
  
  Serial.println("\n=== Deye Hub ESP32-S3 Firmware v1.0.25 ===");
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



  Serial.println("Step 3: Transport init...");
  // Initialize transport
  if (!transport.initialize()) {
    Serial.printf("Transport init failed: %s\n", transport.getLastError());
  } else {
    Serial.printf("Transport connected: %s\n", transport.getTransportName());
  }
  
  Serial.println("Step 4: DeyeProtocol...");
  // Create DeyeProtocol with current transport
  deyeProtocol = new DeyeProtocol(transport.getTransport());
  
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
    
    const Config& cfg = config.get();
    TickType_t now = xTaskGetTickCount();
    TickType_t pollInterval = cfg.poll_interval_sec * 1000 / portTICK_PERIOD_MS;
    
    // Periodic telemetry polling
    if (now - lastPoll >= pollInterval) {
      if (transport.isConnected() && deyeProtocol) {
        StaticJsonDocument<2048> telemetry;
        if (deyeProtocol->readTelemetry(telemetry)) {
          network.publishTelemetry(telemetry.as<JsonVariantConst>());
        } else {
          Serial.printf("Telemetry read failed: %s\n", deyeProtocol->getLastError());
        }
      } else if (!transport.isConnected()) {
        // Try to reconnect transport
        if (now - lastReconnectCheck >= 30000 / portTICK_PERIOD_MS) {
          lastReconnectCheck = now;
          transport.reconnect();
        }
      }
      lastPoll = now;
    }
    
    // Periodic settings read (every 60 seconds)
    if (now - lastSettingsRead >= 60000 / portTICK_PERIOD_MS) {
      if (transport.isConnected() && deyeProtocol) {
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
    case InverterCommand::CMD_WRITE_REG:
      return protocol->writeRegisterWithVerify(cmd.addr, cmd.value);
      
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
  } else if (command == "write_register") {
    cmd->type = InverterCommand::CMD_WRITE_REG;
    cmd->addr = params["addr"] | 0;
    cmd->value = params["value"] | 0;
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