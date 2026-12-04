#include "NetworkManager.h"

NetworkManager::NetworkManager() 
  : connected(false), lastReconnectAttempt(0) {
  
  // Настройка SSL для MQTT
  wifiClient.setInsecure();
  mqttClient.setClient(wifiClient);
}

bool NetworkManager::connect(const String& ssid, const String& password) {
  this->ssid = ssid;
  this->password = password;
  
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid.c_str(), password.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    
    connected = true;
    setupMQTTInternal();
    return true;
  } else {
    Serial.println("\nFailed to connect to WiFi");
    return false;
  }
}

void NetworkManager::setupMQTTInternal() {
  if (mqttServer.isEmpty()) return;
  
  mqttClient.setServer(mqttServer.c_str(), mqttPort);
  
  if (!mqttUsername.isEmpty()) {
    mqttClient.setCredentials(mqttUsername.c_str(), mqttPassword.c_str());
  }
  
  Serial.println("MQTT client configured");
}

bool NetworkManager::reconnectMQTT() {
  if (!isConnected()) return false;
  
  if (mqttClient.connect("deye-hub", "online", 1, true, "offline")) {
    Serial.println("MQTT connected");
    
    // Подписка на топики управления
    mqttClient.subscribe("deye/+/cmd");
    mqttClient.subscribe("deye/+/config");
    
    // Публикация статуса
    publishStatus();
    
    return true;
  } else {
    Serial.print("MQTT connection failed, rc=");
    Serial.println(mqttClient.state());
    return false;
  }
}

void NetworkManager::loop() {
  if (!isConnected()) {
    setupWiFi();
    return;
  }
  
  // Обработка MQTT
  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > 5000) {
      lastReconnectAttempt = now;
      if (reconnectMQTT()) {
        lastReconnectAttempt = 0;
      }
    }
  } else {
    mqttClient.loop();
  }
  
  // Проверка OTA
  checkOTAUpdate();
}

void NetworkManager::disconnect() {
  if (mqttClient.connected()) {
    mqttClient.disconnect();
  }
  WiFi.disconnect();
  connected = false;
}

void NetworkManager::setMQTTConfig(const String& server, uint16_t port, const String& username, const String& password) {
  mqttServer = server;
  mqttPort = port;
  mqttUsername = username;
  mqttPassword = password;
  
  if (isConnected()) {
    setupMQTTInternal();
  }
}

void NetworkManager::setMQTTCallback(MQTT_CALLBACK_SIGNATURE) {
  mqttClient.setCallback(callback);
}

void NetworkManager::checkOTAUpdate() {
  // TODO: Реализация OTA обновлений
}

void NetworkManager::publishStatus() {
  if (!mqttClient.connected()) return;
  
  StaticJsonDocument<200> status;
  status["online"] = true;
  status["fw"] = "0.1.0";
  status["ip"] = WiFi.localIP().toString();
  status["rssi"] = WiFi.RSSI();
  
  String payload;
  serializeJson(status, payload);
  mqttClient.publish("deye/device_id/status", payload.c_str(), true);
}