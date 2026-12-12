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
#if DEYE_ENABLE_BLE
      if (!bleTransport) {
        bleTransport = new BleWibleTransport(config.getBleMac(), config.getBleName(), config.getBleKeepConnected());
      }
      currentTransport = bleTransport;
#else
      lastError = "BLE не входит в эту сборку";
      return false;
#endif
      break;
    }
    case TRANSPORT_WIFI_SOLARMAN: {
      if (!solarmanTransport) {
        solarmanTransport = new SolarmanV5Transport(config.getInverterIP(), config.getInverterSN(), config.getModbusSlaveId());
      }
      currentTransport = solarmanTransport;
      break;
    }
    case TRANSPORT_RS485: {
#if DEYE_ENABLE_RS485
      if (!rs485Transport) {
        // UART1 pins: GPIO12=TX, GPIO13=RX (configurable via menuconfig)
        rs485Serial.begin(config.getRs485Baud(), SERIAL_8N1, 13, 12);
        rs485Transport = new Rs485Transport(rs485Serial, -1); // -1 = auto DE/RE
        rs485Transport->setSlaveID(config.getModbusSlaveId());
        rs485Transport->setBaudRate(config.getRs485Baud());
      }
      currentTransport = rs485Transport;
#else
      lastError = "RS-485 не входит в эту сборку";
      return false;
#endif
      break;
    }
    default:
      lastError = "Unknown transport mode";
      return false;
  }
  
  if (currentTransport) {
    // Short per-request budget: one slow block must not eat the whole poll
    // interval (previously 5 s per block, 8 blocks, 8 s watchdog).
    currentTransport->setTimeout(config.getTransportTimeoutMs());
    // Mirror both local safety flags into the transport: either one blocks writes.
    currentTransport->setReadOnly(config.getReadOnly() || config.getLocalLock());
    bool connected = currentTransport->connect();
    if (!connected) {
      lastError = currentTransport->getLastError();
      Serial.printf("TransportManager: Failed to connect %s: %s\n", 
                    currentTransport->getTransportName(), lastError.c_str());
      // Keep the object for reconnect(), but report "not initialised" so the
      // poller retries initialize() (and, with no IP, discovery) next cycle.
      currentTransport = nullptr;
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
    currentTransport->setTimeout(config.getTransportTimeoutMs());
    currentTransport->setReadOnly(config.getReadOnly() || config.getLocalLock());
    return currentTransport->connect();
  }
  return false;
}

const char* TransportManager::getTransportName() const {
  if (currentTransport) {
    return currentTransport->getTransportName();
  }
  switch (currentMode) {
    case TRANSPORT_BLE: return DEYE_ENABLE_BLE ? "BLE WiBLE" : "BLE (не входит в эту сборку)";
    case TRANSPORT_WIFI_SOLARMAN: return "WiFi Solarman V5";
    case TRANSPORT_RS485: return DEYE_ENABLE_RS485 ? "RS-485 Modbus RTU" : "RS-485 (не входит в эту сборку)";
    default: return "Unknown";
  }
}
bool TransportManager::setInverterIP(const String& ip) {
  if (currentMode != TRANSPORT_WIFI_SOLARMAN) return false;
  if (!solarmanTransport) {
    solarmanTransport = new SolarmanV5Transport(ip, config.getInverterSN(), config.getModbusSlaveId());
  } else {
    solarmanTransport->setIP(ip);
  }
  if (currentTransport && currentTransport != solarmanTransport) currentTransport->disconnect();
  currentTransport = solarmanTransport;
  currentTransport->setTimeout(config.getTransportTimeoutMs());
  currentTransport->setReadOnly(config.getReadOnly() || config.getLocalLock());
  const bool ok = currentTransport->connect();
  if (!ok) lastError = currentTransport->getLastError();
  else lastError = "";
  return ok;
}
