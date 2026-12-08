#pragma once

#include <WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include "../config/ConfigManager.h"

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
  bool mdnsStarted = false;

  void startMDNS();
  
  // Offline buffer
  struct OfflineRecord {
    uint32_t timestamp;
    char topic[64];
    char payload[512];
    bool retain;
  };
  
  static constexpr size_t MAX_OFFLINE_RECORDS = 240; // ~2 hours at 30s interval
  static constexpr size_t MAX_OFFLINE_FILE_SIZE = MAX_OFFLINE_RECORDS * sizeof(OfflineRecord);
  
  // Callbacks
  void (*telemetryCallback)(const JsonDocument&) = nullptr;
  void (*commandCallback)(const String&, const JsonDocument&) = nullptr;
  
  // Internal methods
  void connectWiFi();
  void connectMQTT();
  void loadCACert();
  void startTimeSync();
  void handleMQTTMessage(char* topic, byte* payload, unsigned int length);
  void drainOfflineBuffer();
  bool writeOfflineRecord(const char* type, JsonVariantConst data, bool retain);
  bool readOfflineRecord(OfflineRecord& record, size_t index);
  void removeOfflineRecord(size_t index);
  size_t getOfflineRecordCount();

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