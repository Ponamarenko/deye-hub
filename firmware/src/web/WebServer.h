#pragma once

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include "../config/ConfigManager.h"

class WebServerManager {
private:
  ConfigManager& config;
  WebServer server;
  DNSServer dnsServer;
  
  bool captivePortalActive = false;
  bool configMode = false;
  String apSSID;
  String apPassword = "admin123";
  
  // HTML template stored in flash
  static const char CONFIG_HTML[];
  
  // Handlers
  void handleRoot();
  void handleConfig();
  void handleSave();
  void handleScan();
  void handleReboot();
  void handleBootloader();
  void handleFactoryReset();
  void handleClearSafe();
  void handleNotFound();
  void handleStatus();
  
  String renderConfigPage();
  bool authenticate();

public:
  WebServerManager(ConfigManager& configManager);
  
  void begin(bool provisioningMode = false);
  void loop();
  
  void stop();
  bool isConfigMode() const { return configMode; }
  void setConfigMode(bool mode) { configMode = mode; }
};
