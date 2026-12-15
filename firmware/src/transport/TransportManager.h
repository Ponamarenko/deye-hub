#pragma once

#include "IModbusTransport.h"
#include "BleWibleTransport.h"
#include "SolarmanV5Transport.h"
#include "Rs485Transport.h"
#include "../v2/settings_v2.h"
#include <HardwareSerial.h>

class TransportManager {
private:
  SettingsV2& settings;
  IModbusTransport* currentTransport = nullptr;
  TransportMode currentMode = TRANSPORT_BLE;
  
  // Transport instances (created on demand)
  BleWibleTransport* bleTransport = nullptr;
  SolarmanV5Transport* solarmanTransport = nullptr;
  Rs485Transport* rs485Transport = nullptr;
  
  // HardwareSerial for RS-485
  HardwareSerial rs485Serial;
  
  // Last error
  String lastError;
  
public:
  TransportManager(SettingsV2& s);
  ~TransportManager();
  
  bool initialize();
  bool switchTransport(TransportMode mode);
  
  IModbusTransport* getTransport() { return currentTransport; }
  TransportMode getCurrentMode() const { return currentMode; }
  bool isConnected() const { return currentTransport && currentTransport->isConnected(); }
  const char* getLastError() const { return lastError.c_str(); }
  
  // Reconnect current transport
  bool reconnect();
  bool setInverterIP(const String& ip);
  
  // Get transport name for status
  const char* getTransportName() const;
};
