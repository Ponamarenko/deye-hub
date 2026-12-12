#pragma once

// Self-update over HTTPS (firmware 1.3.1).
//
// The device reads a small JSON manifest, checks it with ota::OtaPolicy, then
// streams the image into the inactive OTA slot. The SHA-256 of the received
// bytes must match the manifest, otherwise the image is aborted and the running
// firmware stays untouched.
//
// Manifest:
//   {"version":"1.3.1","url":"https://host/fw/firmware.bin",
//    "sha256":"<64 hex>","size":1400000}

#include <Arduino.h>
#include <ArduinoJson.h>

#include "../config/ConfigManager.h"
#include "OtaPolicy.h"

class OtaClient {
 public:
  explicit OtaClient(ConfigManager& config);

  // Called from the network task: checks the configured manifest at most once
  // per 6 hours. Does nothing when ota_manifest_url is empty.
  void loop();

  // Reads the manifest, validates it for the running version and this slot.
  bool checkNow(String& message);

  // Downloads url and installs it when sha256 and version are acceptable.
  // On success the device restarts and this call does not return.
  bool applyFromUrl(const String& url, const String& sha256Hex, const String& version,
                    String& error);

  const char* getLastError() const { return lastError.c_str(); }
  const char* getState() const { return state; }
  const ota::Manifest& getManifest() const { return manifest; }
  uint8_t getAttempts() const { return retry.attempts(); }
  bool isTlsSessionActive() const { return tlsSessionActive; }

 private:
  ConfigManager& config;
  ota::Manifest manifest = {};
  ota::RetryPolicy retry;
  uint32_t lastCheckMs = 0;
  String lastError;
  const char* state = "idle";
  volatile bool tlsSessionActive = false;

  bool fetchManifest(const String& url, ota::Manifest& out, String& error);
  bool install(const String& url, uint32_t expectedSize, const char* sha256Hex, String& error);
  void beginHttp(class HTTPClient& http, class WiFiClientSecure& secure, const String& url);
};
