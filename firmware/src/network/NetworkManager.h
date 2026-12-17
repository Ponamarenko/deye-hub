#pragma once

#include <WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include "../config/ConfigManager.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

// Message queued from another task and published on the network task.
// kind: 0 = telemetry, 1 = settings. payload is malloc'ed, freed by the consumer.
struct MqttOutMsg { uint8_t kind; char* payload; };

class NetworkManager {
private:
  ConfigManager& config;
  WiFiClientSecure wifiClient;
  PubSubClient mqttClient;
  
  // Connection state
  bool wifiConnected = false;
  bool mqttConnected = false;
  bool mqttEnabled = false;  // true if mqtt_server is configured
  unsigned long lastReconnectAttempt = 0;
  unsigned long lastMqttReconnectAttempt = 0;
  unsigned long lastMqttDisabledLog = 0;
  bool timeSyncStarted = false;
  bool tlsTrusted = false;  // CA loaded; false means TLS must not start
  unsigned long lastTlsLog = 0;
  bool mdnsStarted = false;

  // Single-threaded MQTT output: other tasks only enqueue payloads.
  QueueHandle_t outQueue = nullptr;
  static const uint8_t OFFLINE_RING = 8;
  char* offlineRing[OFFLINE_RING] = {nullptr};
  uint8_t offlineHead = 0;
  uint8_t offlineCount = 0;
  uint32_t pubOkCount = 0, pubFailCount = 0, pubDroppedCount = 0;
  uint32_t lastPublishMs = 0;
  void (*statusExtraCallback)(JsonObject&) = nullptr;
  void drainOutQueue();
  bool enqueuePayload(uint8_t kind, const String& json);
  bool publishTelemetryNow(const char* payload);
  bool publishSettingsNow(const char* payload);
  void storeOffline(char* payload);
  void flushOffline();

  void startMDNS();
  
  // Callbacks
  void (*telemetryCallback)(const JsonDocument&) = nullptr;
  void (*commandCallback)(const String&, const JsonDocument&) = nullptr;
  
  // Internal methods
  void connectWiFi();
  void connectMQTT();
  void loadCACert();
  void startTimeSync();
  void handleMQTTMessage(char* topic, byte* payload, unsigned int length);

public:
  NetworkManager(ConfigManager& configManager);
  
  void begin();
  void loop();
  
  bool isWiFiConnected() const { return wifiConnected; }
  bool isMQTTConnected() const { return mqttConnected; }
  bool isFullyConnected() const { return wifiConnected && mqttConnected; }
  
  // Publishing
  bool publishTelemetry(JsonVariantConst telemetry);
  bool publishSettings(JsonVariantConst settings);
  bool publishStatus(const String& status, JsonVariantConst extra = JsonVariantConst());

  // Command acknowledgement on deye/{device_id}/cmd_ack.
  bool publishAck(const String& cmdId, bool ok, const char* error,
                  JsonVariantConst extra = JsonVariantConst());
  
  // Status extra fields (called on the network task before publishing status).
  void setStatusExtra(void (*callback)(JsonObject&)) { statusExtraCallback = callback; }

  // MQTT publish counters (single-threaded, read by web/status).
  uint32_t getPubOk() const { return pubOkCount; }
  uint32_t getPubFail() const { return pubFailCount; }
  uint32_t getPubDropped() const { return pubDroppedCount; }
  uint32_t getLastPublishMs() const { return lastPublishMs; }
  uint8_t getOfflineQueued() const { return offlineCount; }

  // Command handling
  void onCommand(void (*callback)(const String&, const JsonDocument&));
  void onTelemetryRequest(void (*callback)(const JsonDocument&));
  
  // OTA
  void checkOTAUpdate();
  
  // Getters
  String getLocalIP() const { return WiFi.localIP().toString(); }
  int getRSSI() const { return WiFi.RSSI(); }
  PubSubClient& getMqttClient() { return mqttClient; }
};