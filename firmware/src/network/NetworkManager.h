#pragma once

#include <WiFi.h>
#include <ESPmDNS.h>
#include "../config/ConfigManager.h"

// Local-only networking: Wi-Fi state tracking, mDNS and time sync.
// All telemetry is served over HTTP/JSON by WebServer; no MQTT/TLS stack.
class NetworkManager {
private:
  ConfigManager& config;
  bool wifiConnected = false;
  bool timeSyncStarted = false;
  bool mdnsStarted = false;
  unsigned long lastWaitLog = 0;

  void startMDNS();
  void startTimeSync();

public:
  explicit NetworkManager(ConfigManager& configManager);

  void begin();
  void loop();

  bool isWiFiConnected() const { return wifiConnected; }
  bool isFullyConnected() const { return wifiConnected; }

  String getLocalIP() const { return WiFi.localIP().toString(); }
  int getRSSI() const { return WiFi.RSSI(); }
};
