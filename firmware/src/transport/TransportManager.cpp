#include "TransportManager.h"

TransportManager::TransportManager(ConfigManager& config) 
  : config(config), currentMode(TRANSPORT_BLE), bleClient(nullptr), 
    bleConnected(false), solarmanConnected(false), rs485Connected(false),
    lastPollTime(0), lastSettingsTime(0) {
}

TransportManager::~TransportManager() {
  disconnectBLE();
  disconnectSolarman();
  disconnectRS485();
}

void TransportManager::initialize(TransportMode mode, const String& bleMac, const String& solarmanIp, uint8_t modbusSlaveId) {
  currentMode = mode;
  
  switch (mode) {
    case TRANSPORT_BLE:
      if (!bleMac.isEmpty()) {
        connectBLE(bleMac);
      }
      break;
      
    case TRANSPORT_WIFI_SOLARMAN:
      if (!solarmanIp.isEmpty()) {
        connectSolarman(solarmanIp);
      }
      break;
      
    case TRANSPORT_RS485:
      connectRS485(modbusSlaveId, config.getRs485Baud());
      break;
  }
}

bool TransportManager::connectBLE(const String& mac) {
  if (bleClient) {
    disconnectBLE();
  }
  
  NimBLEDevice::init("DeyeHub");
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);
  
  bleClient = NimBLEDevice::createClient();
  bleClient->setConnectTimeout(10000);
  
  if (bleClient->connect(mac.c_str())) {
    bleConnected = true;
    Serial.println("BLE connected to Deye inverter");
    
    // Настройка сервисов
    NimBLEUUID serviceUuid("00000922-0000-1000-8000-00805f9b34fb");
    NimBLEUUID writeUuid("0000fec7-0000-1000-8000-00805f9b34fb");
    NimBLEUUID notifyUuid("0000fed8-0000-1000-8000-00805f9b34fb");
    
    if (bleClient->getService(serviceUuid) &&
        bleClient->getService(serviceUuid)->getCharacteristic(writeUuid) &&
        bleClient->getService(serviceUuid)->getCharacteristic(notifyUuid)) {
        
      bleClient->getService(serviceUuid)->getCharacteristic(notifyUuid)->subscribe();
      Serial.println("BLE services configured");
    }
    
    return true;
  } else {
    Serial.println("Failed to connect BLE");
    return false;
  }
}

bool TransportManager::connectSolarman(const String& ip) {
  if (solarmanClient.connected()) {
    solarmanClient.stop();
  }
  
  if (solarmanClient.connect(ip.c_str(), 8899)) {
    solarmanConnected = true;
    Serial.println("Solarman V5 connected to Deye inverter");
    return true;
  } else {
    Serial.println("Failed to connect Solarman V5");
    return false;
  }
}

bool TransportManager::connectRS485(uint8_t slaveId, uint16_t baud) {
  rs485Serial.begin(baud, SERIAL_8N1, 12, 13); // GPIO12 TX, GPIO13 RX
  
  delay(100);
  rs485Connected = true;
  Serial.printf("RS-485 connected at %d baud\n", baud);
  return true;
}

void TransportManager::disconnectBLE() {
  if (bleClient && bleClient->isConnected()) {
    bleClient->disconnect();
  }
  if (bleClient) {
    NimBLEDevice::deleteClient(bleClient);
    bleClient = nullptr;
  }
  bleConnected = false;
}

void TransportManager::disconnectSolarman() {
  if (solarmanClient.connected()) {
    solarmanClient.stop();
  }
  solarmanConnected = false;
}

void TransportManager::disconnectRS485() {
  rs485Serial.end();
  rs485Connected = false;
}

bool TransportManager::isConnected() const {
  switch (currentMode) {
    case TRANSPORT_BLE: return bleConnected;
    case TRANSPORT_WIFI_SOLARMAN: return solarmanConnected;
    case TRANSPORT_RS485: return rs485Connected;
  }
  return false;
}

void TransportManager::pollInverter() {
  unsigned long now = millis();
  uint16_t pollInterval = config.getPollIntervalSec() * 1000;
  
  // Опрос телеметрии
  if (now - lastPollTime >= pollInterval) {
    if (isConnected()) {
      protocol.readTelemetry();
      lastPollTime = now;
    }
  }
  
  // Опрос настроек
  if (now - lastSettingsTime >= 60000) { // Каждые 60 секунд
    if (isConnected()) {
      protocol.readSettings();
      lastSettingsTime = now;
    }
  }
}

void TransportManager::processMQTTCommands(PubSubClient& mqtt) {
  // Обработка команд из MQTT
  // TODO: Реализация обработки команд
}