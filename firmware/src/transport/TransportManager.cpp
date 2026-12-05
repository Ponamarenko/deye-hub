#include "TransportManager.h"

TransportManager::TransportManager(ConfigManager& configManager) 
  : config(configManager), rs485Serial(1) { // UART1 for RS-485
}

TransportManager::~TransportManager() {
  if (currentTransport) {
    currentTransport->disconnect();
  }
  delete bleTransport;
  delete solarmanTransport;
  delete rs485Transport;
}

bool TransportManager::initialize() {
  const Config& cfg = config.get();
  currentMode = cfg.transport_mode;
  return switchTransport(currentMode);
}

bool TransportManager::switchTransport(TransportMode mode) {
  Serial.printf("TransportManager: Switching to mode %d\n", mode);
  
  // Disconnect current transport
  if (currentTransport) {
    currentTransport->disconnect();
    currentTransport = nullptr;
  }
  
  currentMode = mode;
  
  switch (mode) {
    case TRANSPORT_BLE: {
      const Config& cfg = config.get();
      if (!bleTransport) {
        bleTransport = new BleWibleTransport(cfg.getBleMac(), cfg.getBleName(), cfg.getBleKeepConnected());
      }
      currentTransport = bleTransport;
      break;
    }
    case TRANSPORT_WIFI_SOLARMAN: {
      const Config& cfg = config.get();
      if (!solarmanTransport) {
        solarmanTransport = new SolarmanV5Transport(cfg.getInverterIP(), cfg.getInverterSN(), cfg.getModbusSlaveId());
      }
      currentTransport = solarmanTransport;
      break;
    }
    case TRANSPORT_RS485: {
      const Config& cfg = config.get();
      if (!rs485Transport) {
        // UART1 pins: GPIO12=TX, GPIO13=RX (configurable via menuconfig)
        rs485Serial.begin(cfg.getRs485Baud(), SERIAL_8N1, 13, 12);
        rs485Transport = new Rs485Transport(rs485Serial, -1); // -1 = auto DE/RE
        rs485Transport->setSlaveID(cfg.getModbusSlaveId());
        rs485Transport->setBaudRate(cfg.getRs485Baud());
      }
      currentTransport = rs485Transport;
      break;
    }
    default:
      lastError = "Unknown transport mode";
      return false;
  }
  
  if (currentTransport) {
    currentTransport->setTimeout(5000);
    bool connected = currentTransport->connect();
    if (!connected) {
      lastError = currentTransport->getLastError();
      Serial.printf("TransportManager: Failed to connect %s: %s\n", 
                    currentTransport->getTransportName(), lastError.c_str());
      return false;
    }
    Serial.printf("TransportManager: Connected via %s\n", currentTransport->getTransportName());
    return true;
  }
  
  return false;
}

bool TransportManager::reconnect() {
  if (currentTransport) {
    currentTransport->disconnect();
    delay(1000);
    return currentTransport->connect();
  }
  return false;
}

const char* TransportManager::getTransportName() const {
  if (currentTransport) {
    return currentTransport->getTransportName();
  }
  switch (currentMode) {
    case TRANSPORT_BLE: return "BLE WiBLE";
    case TRANSPORT_WIFI_SOLARMAN: return "WiFi Solarman V5";
    case TRANSPORT_RS485: return "RS-485 Modbus RTU";
    default: return "Unknown";
  }
}