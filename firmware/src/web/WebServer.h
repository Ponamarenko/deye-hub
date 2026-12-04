#pragma once

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include "../config/ConfigManager.h"

class WebServer {
private:
  WebServer server;
  DNSServer dnsServer;
  ConfigManager& config;
  
  CaptivePortal captivePortal;
  
  // Веб-страницы
  String getProvisioningPage();
  String getStatusPage();
  String getSettingsPage();
  
  // Обработчики
  void handleRoot();
  void handleProvisioning();
  void handleSaveConfig();
  void handleScanWiFi();
  void handleStatus();
  void handleNotFound();
  
public:
  WebServer(ConfigManager& config);
  void start(const ConfigManager& config);
  void loop();
  
private:
  struct CaptivePortal {
    bool active;
    String apSSID;
    String apPassword;
    
    CaptivePortal() : active(false), apSSID(""), apPassword("") {}
  };
  
  CaptivePortal captivePortal;
};