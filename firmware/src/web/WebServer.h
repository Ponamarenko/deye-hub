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

  // Web OTA state (written by the upload callback, read by the result handler)
  bool otaSuccess = false;
  bool otaFailed = false;
  String otaError;
  size_t otaWritten = 0;
  size_t otaExpectedSize = 0;
  uint32_t otaTargetAddress = 0;
  
  // HTML template stored in flash
  static const char CONFIG_HTML[];
  static const char CONTROL_HTML[];
  static const char CLOUD_HTML[];
  
  // Handlers
  void handleRoot();
  void handleConfig();
  void handleSave();
  void handleScan();
  void handleReboot();
  void handleNotFound();
  void handleStatus();
  void handleControl();
  void handleApiSettings();
  void handleApiSettingsRefresh();
  void handleApiDiscover();
  void handleApiDiscoverAll();
  void handleApiProbe();
  void handleApiBleDiscover();
  void handleApiBleScan();
  void handleApiLive();
  void handleApiHistory();
  void handleApiRegisters();
  void handleApiWrites();
  void handleApiWrite();
  void handleApiRotateToken();
  void handleOTA();
  void handleOTAUpload();
  void handleOTAResult();
  void handleOtaStatus();
  void handleOtaSwitch();
  void handleApiOtaCheck();
  void handleApiOtaApply();
  void handleApiApStatus();
  void handleApiApRecover();
  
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
