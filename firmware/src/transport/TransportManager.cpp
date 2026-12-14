#include "TransportManager.h"

TransportManager::TransportManager(SettingsV2& s)
  : settings(s), rs485Serial(1) { // UART1 for RS-485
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
  currentMode = (TransportMode)settings.transportMode;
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
      if (!bleTransport) {
        bleTransport = new BleWibleTransport(settings.bleMac, settings.bleName, settings.bleKeepConnected);
      }
      currentTransport = bleTransport;
      break;
    }
    case TRANSPORT_WIFI_SOLARMAN: {
      if (!solarmanTransport) {
        solarmanTransport = new SolarmanV5Transport(settings.inverterIp, settings.inverterSn, settings.modbusSlaveId);
      }
      currentTransport = solarmanTransport;
      break;
    }
    case TRANSPORT_RS485: {
      if (!rs485Transport) {
        // UART1 pins: GPIO12=TX, GPIO13=RX (configurable via menuconfig)
        rs485Serial.begin(settings.rs485Baud, SERIAL_8N1, 13, 12);
        rs485Transport = new Rs485Transport(rs485Serial, -1); // -1 = auto DE/RE
        rs485Transport->setSlaveID(settings.modbusSlaveId);
        rs485Transport->setBaudRate(settings.rs485Baud);
      }
      currentTransport = rs485Transport;
      break;
    }
    default:
      lastError = "Unknown transport mode";
      return false;
  }
  
  if (currentTransport) {
    // Short per-request budget: one slow block must not eat the whole poll
    // interval (previously 5 s per block, 8 blocks, 8 s watchdog).
    currentTransport->setTimeout(settings.transportTimeoutMs);
    // Mirror both local safety flags into the transport: either one blocks writes.
    currentTransport->setReadOnly(settings.readOnly || settings.localLock);
    bool connected = currentTransport->connect();
    if (!connected) {
      lastError = currentTransport->getLastError();
      Serial.printf("TransportManager: Failed to connect %s: %s\n", 
                    currentTransport->getTransportName(), lastError.c_str());
      // Keep the transport object alive so the poller can retry connect()
      // on subsequent cycles (Solarman V5 may need SN learning from reply).
      // Do NOT null out currentTransport here.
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
    currentTransport->setTimeout(settings.transportTimeoutMs);
    currentTransport->setReadOnly(settings.readOnly || settings.localLock);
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
bool TransportManager::setInverterIP(const String& ip) {
  if (currentMode != TRANSPORT_WIFI_SOLARMAN) return false;
  if (!solarmanTransport) {
    solarmanTransport = new SolarmanV5Transport(ip, settings.inverterSn, settings.modbusSlaveId);
  } else {
    solarmanTransport->setIP(ip);
  }
  if (currentTransport && currentTransport != solarmanTransport) currentTransport->disconnect();
  currentTransport = solarmanTransport;
  currentTransport->setTimeout(settings.transportTimeoutMs);
  currentTransport->setReadOnly(settings.readOnly || settings.localLock);
  const bool ok = currentTransport->connect();
  if (!ok) lastError = currentTransport->getLastError();
  else lastError = "";
  return ok;
}
