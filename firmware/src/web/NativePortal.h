#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "../v2/settings_v2.h"
#include <PairsFile.h>
#include "../wifi/FallbackAp.h"
#include "../network/CloudMqtt.h"

class NativePortal {
 public:
  NativePortal(SettingsV2& settings, PairsFile& config, FallbackAp& fallback, CloudMqtt& cloud);
  void begin();
  void loop();

 private:
  SettingsV2& settings_;
  PairsFile& config_;
  FallbackAp& fallback_;
  CloudMqtt& cloud_;
  WebServer server_;

  bool authenticate();
  void sendJson(int code, JsonDocument& doc);
  void handleRoot();
  void handleStatus();
  void handleWifiScan();
  void handleWifiConfig();
  void handleInverterConfig();
  void handleCloudConfig();
  void handleCloudCa();
  void handleSecurityPin();
  void handleLogs();
  void handleNotFound();
  void handleOptions();
};
