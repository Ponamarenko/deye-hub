#include "FallbackAp.h"

#include <ArduinoJson.h>

FallbackAp::FallbackAp(ConfigManager& config) : config(config) {}

void FallbackAp::begin() {
  const uint32_t chipId = (uint32_t)(ESP.getEfuseMac() & 0xFFFFFF);
  ssid = "DeyeHub-" + String(chipId, HEX);
  ssid.toUpperCase();

  applySettings();
  lastStaUp = WiFi.isConnected();
  if (lastStaUp) policy.noteLinkUp(millis());
  lastTickMs = millis();
  Serial.printf("FallbackAP: armed, ssid %s (password %s)\n", ssid.c_str(), kPassword);
}

void FallbackAp::applySettings() {
  wifi::Settings s;
  // ap_always_on owns the AP through the web server; the fallback stays out.
  s.enabled = config.getFallbackAp() && !config.getApAlwaysOn();
  policy.configure(s);
}

void FallbackAp::recover() {
  policy.requestRecovery(millis());
  Serial.println("FallbackAP: recovery window requested");
}

void FallbackAp::loop() {
  const uint32_t now = millis();
  if (now - lastTickMs < kTickMs) return;
  lastTickMs = now;

  applySettings();
  if (config.getApAlwaysOn()) return;  // the AP belongs to the web server now

  const bool staUp = WiFi.isConnected();
  if (staUp != lastStaUp) {
    lastStaUp = staUp;
    if (staUp) {
      policy.noteAttempt(true, now);
      policy.noteLinkUp(now);
      Serial.println("FallbackAP: station link is back");
    } else {
      policy.noteAttempt(false, now);
      policy.noteLinkLost(now);
      Serial.printf("FallbackAP: station link lost (failures %u)\n", policy.failures());
    }
  }

  const wifi::Action action = policy.decide(now, staUp, active);
  if (action == wifi::Action::Start) {
    start();
  } else if (action == wifi::Action::Stop) {
    stop();
  }
}

void FallbackAp::start() {
  if (active) return;
  WiFi.mode(WIFI_AP_STA);
  if (!WiFi.softAP(ssid.c_str(), kPassword)) {
    Serial.println("FallbackAP: softAP failed");
    return;
  }
  active = true;
  Serial.printf("FallbackAP: on, %s -> http://%s/\n", ssid.c_str(),
                WiFi.softAPIP().toString().c_str());
}

void FallbackAp::stop() {
  if (!active) return;
  WiFi.softAPdisconnect(true);
  if (!WiFi.isConnected()) {
    // No station link: stay in AP_STA so the radio keeps retrying the station.
    WiFi.mode(WIFI_AP_STA);
  } else {
    WiFi.mode(WIFI_STA);
  }
  active = false;
  Serial.println("FallbackAP: off");
}

String FallbackAp::statusJson() const {
  StaticJsonDocument<192> doc;
  doc["active"] = active;
  doc["ssid"] = ssid;
  doc["failures"] = policy.failures();
  doc["allowed"] = config.getFallbackAp();
  doc["sta_connected"] = WiFi.isConnected();
  if (active) doc["ip"] = WiFi.softAPIP().toString();

  String out;
  serializeJson(doc, out);
  return out;
}
