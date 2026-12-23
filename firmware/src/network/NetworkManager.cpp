#include "NetworkManager.h"
#include "../diag/RuntimeStats.h"

NetworkManager::NetworkManager(ConfigManager& configManager) : config(configManager) {}

void NetworkManager::begin() {
  Serial.println("Starting NetworkManager (local HTTP only)...");

  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
    switch (event) {
      case SYSTEM_EVENT_STA_CONNECTED:
        RuntimeStats::noteWifiReconnect("sta_connected");
        RuntimeStats::noteLog("WiFi: sta_connected");
        break;
      case SYSTEM_EVENT_STA_DISCONNECTED:
        RuntimeStats::noteWifiDisconnect("sta_disconnected");
        RuntimeStats::noteLog("WiFi: sta_disconnected");
        break;
      case SYSTEM_EVENT_STA_AUTHMODE_CHANGE:
        RuntimeStats::noteWifiDisconnect("authmode_change");
        RuntimeStats::noteLog("WiFi: authmode_change");
        break;
      case SYSTEM_EVENT_STA_LOST_IP:
        RuntimeStats::noteWifiDisconnect("lost_ip");
        RuntimeStats::noteLog("WiFi: lost_ip");
        break;
      default:
        break;
    }
  });

  WiFi.setSleep(false);

  if (WiFi.isConnected()) {
    wifiConnected = true;
    startMDNS();
  } else if (!config.get().wifi_ssid.isEmpty()) {
    Serial.println("Waiting for WiFi connection (managed by WebServer)...");
  } else {
    Serial.println("WiFi SSID not configured; waiting for local setup");
  }
}

void NetworkManager::loop() {
  if (WiFi.isConnected()) {
    startTimeSync();
    if (!wifiConnected) {
      wifiConnected = true;
      startMDNS();
      Serial.printf("WiFi ready: %s (RSSI %d dBm)\n",
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
    }
  } else if (wifiConnected) {
    wifiConnected = false;
    Serial.println("WiFi disconnected, waiting for reconnect...");
  } else if (millis() - lastWaitLog > 60000) {
    lastWaitLog = millis();
    Serial.println("Waiting for WiFi...");
  }
}

void NetworkManager::startMDNS() {
  if (mdnsStarted) return;
  const Config& cfg = config.get();
  String host = cfg.hostname.isEmpty() ? cfg.device_id : cfg.hostname;
  host.replace(" ", "-");
  if (host.isEmpty()) host = "deyehub";

  WiFi.setHostname(host.c_str());
  if (MDNS.begin(host.c_str())) {
    MDNS.addService("http", "tcp", 80);
    mdnsStarted = true;
    Serial.printf("mDNS: http://%s.local/\n", host.c_str());
  } else {
    Serial.println("mDNS: start failed");
  }
}

void NetworkManager::startTimeSync() {
  if (timeSyncStarted) return;
  timeSyncStarted = true;
  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.nist.gov");
  Serial.println("NTP: time sync started");
}
