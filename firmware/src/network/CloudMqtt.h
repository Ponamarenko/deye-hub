#pragma once
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include "../v2/settings_v2.h"

class CloudMqtt {
 public:
  explicit CloudMqtt(SettingsV2& settings);
  void begin();
  void loop();
  void requestReconnect();
  bool connected() const;
  String lastError() const;
  String deviceId() const;

 private:
  SettingsV2& settings_;
  WiFiClient plainClient_;
  WiFiClientSecure tlsClient_;
  PubSubClient mqtt_;
  String configKey_;
  String lastError_;
  String deviceId_;
  uint32_t lastConnectAttemptMs_ = 0;
  uint32_t lastPublishMs_ = 0;
  uint8_t activeTlsMode_ = 255;

  String makeConfigKey() const;
  bool configureTransport();
  bool connectBroker();
  void publishStatus(const char* status);
};
