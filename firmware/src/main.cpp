/*
 * Deye Hub - ESP32-S3 Firmware
 * Основной файл прошивки для мониторинга и управления инверторами Deye
 */

#include <Arduino.h>
#include <WiFi.h>
#include <NimBLEDevice.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <esp_task_wdt.h>
#include <driver/gpio.h>

#include "config/ConfigManager.h"
#include "network/NetworkManager.h"
#include "transport/TransportManager.h"
#include "protocol/DeyeProtocol.h"
#include "web/WebServer.h"

// Глобальные объекты
ConfigManager config;
NetworkManager network;
TransportManager transport;
DeyeProtocol deyeProtocol;
WebServer webServer;

// Watchdog timer
const wdt_timeout_t wdt_timeout = WDT_TIMEOUT_8S;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Инициализация watchdog
  esp_task_wdt_init(wdt_timeout, true);
  esp_task_wdt_add(NULL);
  
  Serial.println("Deye Hub ESP32-S3 Firmware starting...");
  
  // Инициализация файловой системы
  if (!LittleFS.begin(true)) {
    Serial.println("Failed to mount LittleFS");
    while (1) delay(1000);
  }
  
  // Загрузка конфигурации
  if (!config.load()) {
    Serial.println("No config found, starting provisioning mode...");
    config.startProvisioning();
    return;
  }
  
  // Инициализация сети
  if (!network.connect(config.getWiFiSSID(), config.getWiFiPassword())) {
    Serial.println("Network connection failed");
    return;
  }
  
  // Инициализация транспорта
  transport.initialize(config.getTransportMode(), config.getBleMac(), config.getSolarmanIp(), config.getModbusSlaveId());
  
  // Инициализация MQTT
  network.setupMQTT(config.getMqttServer(), config.getMqttPort(), config.getMqttUsername(), config.getMqttPassword());
  
  // Инициализация веб-сервера
  webServer.start(config);
  
  Serial.println("Setup completed");
}

void loop() {
  esp_task_wdt_reset();
  
  // Обработка сети
  network.loop();
  
  // Обработка MQTT
  if (network.isMQTTConnected()) {
    transport.processMQTTCommands(network.getMqttClient());
  }
  
  // Опрос инвертора
  transport.pollInverter();
  
  // Обработка веб-запросов
  webServer.loop();
  
  delay(100);
}