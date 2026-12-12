#pragma once

#include <WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>
#include <ESPmDNS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <ArduinoJson.h>
#include "../config/ConfigManager.h"
#include "../net/TlsAdmissionPolicy.h"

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
  bool timeSyncLogged = false;
  bool tlsTrusted = false;  // CA loaded; false means TLS must not start
  unsigned long lastTlsLog = 0;
  bool mdnsStarted = false;
  SemaphoreHandle_t tlsSessionMutex = nullptr;
  volatile bool tlsSessionActiveExclusive = false;
  String tlsAdmissionError;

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
  bool isTlsSessionActive() const { return mqttConnected && config.getMqttUseTls(); }
  bool beginExclusiveTlsSession(String& reason);
  void endExclusiveTlsSession();
  const char* getTlsAdmissionError() const { return tlsAdmissionError.c_str(); }
  
  // Publishing
  bool publishTelemetry(JsonVariantConst telemetry);
  bool publishSettings(JsonVariantConst settings);
  bool publishStatus(const String& status, JsonVariantConst extra = JsonVariantConst());

  // Command acknowledgement on deye/{device_id}/cmd_ack.
  bool publishAck(const String& cmdId, bool ok, const char* error,
                  JsonVariantConst extra = JsonVariantConst());
  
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