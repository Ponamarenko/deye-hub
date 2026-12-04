#pragma once

#include <WiFi.h>
#include <PubSubClient.h>
#include <esp_wifi.h>
#include <esp_task_wdt.h>

class NetworkManager {
private:
  WiFiClientSecure wifiClient;
  PubSubClient mqttClient;
  String ssid;
  String password;
  String mqttServer;
  uint16_t mqttPort;
  String mqttUsername;
  String mqttPassword;
  bool connected;
  unsigned long lastReconnectAttempt;
  
  void setupWiFi();
  void setupMQTTInternal();
  bool reconnectMQTT();
  
public:
  NetworkManager();
  
  bool connect(const String& ssid, const String& password);
  void loop();
  void disconnect();
  
  bool isConnected() const { return connected && WiFi.isConnected(); }
  bool isMQTTConnected() const { return mqttClient.connected(); }
  
  WiFiClientSecure& getWiFiClient() { return wifiClient; }
  PubSubClient& getMqttClient() { return mqttClient; }
  
  void setMQTTConfig(const String& server, uint16_t port, const String& username, const String& password);
  
  // MQTT callbacks
  void setMQTTCallback(MQTT_CALLBACK_SIGNATURE);
  
  // OTA
  void checkOTAUpdate();
};