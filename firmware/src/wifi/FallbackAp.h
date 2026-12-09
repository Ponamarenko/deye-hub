#pragma once

// Backup access point (firmware 1.3.2).
//
// Opens DeyeHub-XXXXXX when the station link is gone for 5 minutes or five
// connects in a row failed, and closes it 10 minutes after the station link
// comes back. The same web server answers on the AP address (192.168.4.1).
//
// The rules live in FallbackApPolicy.h so they can be tested on a PC.

#include <Arduino.h>
#include <WiFi.h>

#include "../config/ConfigManager.h"
#include "FallbackApPolicy.h"

class FallbackAp {
 public:
  explicit FallbackAp(ConfigManager& config);

  void begin();
  // Called from the network task; cheap, throttled internally to 2 s.
  void loop();

  // Keep the AP up for one hold window even when the station link is fine.
  void recover();

  bool isActive() const { return active; }
  String getSsid() const { return ssid; }
  String statusJson() const;

 private:
  static constexpr uint32_t kTickMs = 2000;
  static constexpr const char* kPassword = "admin123";

  ConfigManager& config;
  wifi::FallbackPolicy policy;
  String ssid;
  bool active = false;
  bool lastStaUp = false;
  uint32_t lastTickMs = 0;

  void start();
  void stop();
  void applySettings();
};
