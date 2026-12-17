#include "NetworkManager.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include "version.h"
#include "../diag/RuntimeStats.h"

NetworkManager::NetworkManager(ConfigManager& configManager) : config(configManager) {
  mqttClient.setClient(wifiClient);
  mqttClient.setCallback([this](char* topic, byte* payload, unsigned int length) {
    handleMQTTMessage(topic, payload, length);
  });
  mqttClient.setBufferSize(2048);
  outQueue = xQueueCreate(8, sizeof(MqttOutMsg));
  if (!outQueue) Serial.println("MQTT: outQueue allocation failed");
}

void NetworkManager::begin() {
  Serial.println("Starting NetworkManager...");
  
  // WiFi event handlers for tracking reconnects and disconnections
  WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t info) {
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
      case SYSTEM_EVENT_STA_GOT_IP:
        // IP received, connection is healthy
        break;
      default:
        break;
    }
  });

  // WiFi is now managed by WebServer (AP_STA + STA connect).
  // Just wait for WiFi to be connected, then start MQTT.
  const Config& cfg = config.get();
  if (cfg.wifi_ssid.isEmpty()) {
    wifiConnected = false;
    Serial.println("WiFi SSID not configured, MQTT will wait for WiFi setup");
    return;
  }
  
  // Disable WiFi power save for Solarman V5 stability
  WiFi.setSleep(false);
  
  // WiFi should already be connecting/connected via WebServer
  if (WiFi.isConnected()) {
    wifiConnected = true;
    startMDNS();
    loadCACert();
    connectMQTT();
  } else {
    wifiConnected = false;
    Serial.println("Waiting for WiFi connection (managed by WebServer)...");
  }
}

void NetworkManager::loop() {
  // Telemetry timestamps are only useful with real time.
  if (WiFi.isConnected()) startTimeSync();

  // Check WiFi status (managed by WebServer)
  if (!wifiConnected) {
    if (WiFi.isConnected()) {
      wifiConnected = true;
      startMDNS();
      const Config& cfg = config.get();
      loadCACert();
      connectMQTT();
      if (mqttEnabled) {
        Serial.printf("WiFi ready, MQTT connecting to %s:%d\n", cfg.mqtt_server.c_str(), cfg.mqtt_port);
      }
    } else {
      // Wait for WebServer to connect
      if (millis() - lastReconnectAttempt > 10000) {
        lastReconnectAttempt = millis();
        Serial.println("Waiting for WiFi...");
      }
    }
    return;
  }
  
  // WiFi lost?
  if (!WiFi.isConnected()) {
    wifiConnected = false;
    mqttConnected = false;
    mqttClient.disconnect();
    Serial.println("WiFi disconnected, waiting for reconnect...");
    return;
  }
  
  drainOutQueue();

  // MQTT reconnect (only if enabled)
  if (mqttEnabled) {
    if (!mqttConnected) {
      if (millis() - lastMqttReconnectAttempt > 5000) {
        lastMqttReconnectAttempt = millis();
        connectMQTT();
      }
    } else {
      mqttClient.loop();
    }
  } else {
    // MQTT disabled - log once per minute
    if (millis() - lastMqttDisabledLog >= 60000) {
      lastMqttDisabledLog = millis();
      Serial.println("MQTT disabled (no server configured)");
    }
  }
  
  // Check OTA
  checkOTAUpdate();
}

void NetworkManager::startMDNS() {
  if (mdnsStarted) return;
  const Config& cfg = config.get();
  String host = cfg.hostname.isEmpty() ? cfg.mqtt_client_id : cfg.hostname;
  host.replace(" ", "-");
  if (host.isEmpty()) host = "deyehub";

  // The .local name must survive a DHCP lease change; that is the point of it.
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

void NetworkManager::connectWiFi() {
  const Config& cfg = config.get();
  
  if (cfg.wifi_ssid.isEmpty()) {
    wifiConnected = false;
    Serial.println("WiFi SSID not configured, skipping STA connect");
    return;
  }

  Serial.printf("Connecting to WiFi: %s\n", cfg.wifi_ssid.c_str());
  // Preserve AP mode if captive portal is active
  wifi_mode_t mode = WiFi.getMode();
  if (mode == WIFI_AP || mode == WIFI_AP_STA) {
    WiFi.mode(WIFI_AP_STA);
  } else {
    WiFi.mode(WIFI_STA);
  }
  WiFi.begin(cfg.wifi_ssid.c_str(), cfg.wifi_password.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.printf("WiFi connected. IP: %s, RSSI: %d dBm\n", 
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
    
    // Setup mDNS
    if (MDNS.begin(cfg.mqtt_client_id.c_str())) {
      MDNS.addService("http", "tcp", 80);
      Serial.println("mDNS started");
    }
  } else {
    wifiConnected = false;
    Serial.println("WiFi connection failed");
  }
}

// TLS trust is all-or-nothing: without a CA the connection is refused unless
// the user explicitly allowed an unverified connection in the config.
void NetworkManager::loadCACert() {
  tlsTrusted = false;
  const Config& cfg = config.get();

  if (!cfg.mqtt_use_tls) {
    wifiClient.setInsecure();
    Serial.println("TLS: off, plain MQTT");
    return;
  }

  // Try to load CA from config first (for QR config)
  if (cfg.mqtt_ca_cert.length() > 0) {
    if (wifiClient.loadCACert((uint8_t*)cfg.mqtt_ca_cert.c_str(), cfg.mqtt_ca_cert.length())) {
      tlsTrusted = true;
      Serial.println("TLS: CA certificate loaded from config");
      return;
    }
    Serial.println("TLS: CA from config load failed, trying file");
  }

  File caFile = LittleFS.open("/certs/ca.crt", "r");
  if (!caFile) {
    if (cfg.mqtt_allow_insecure) {
      wifiClient.setInsecure();
      Serial.println("TLS: no /certs/ca.crt, unverified mode allowed by config");
    } else {
      Serial.println("TLS: no /certs/ca.crt and unverified mode is off; MQTT stays off");
    }
    return;
  }

  const size_t caSize = caFile.size();
  if (caSize > 0 && wifiClient.loadCACert(caFile, caSize)) {
    tlsTrusted = true;
    Serial.println("TLS: CA certificate loaded from file");
  } else if (cfg.mqtt_allow_insecure) {
    wifiClient.setInsecure();
    Serial.println("TLS: CA load failed, unverified mode allowed by config");
  } else {
    Serial.println("TLS: CA load failed and unverified mode is off; MQTT stays off");
  }
  caFile.close();
}

void NetworkManager::connectMQTT() {
  if (!wifiConnected) return;
  
  const Config& cfg = config.get();
  
  // Check if MQTT is enabled (server configured)
  if (cfg.mqtt_server.isEmpty()) {
    if (!mqttEnabled) {
      mqttEnabled = false;
      // Log once per minute
      if (millis() - lastMqttDisabledLog >= 60000) {
        lastMqttDisabledLog = millis();
        Serial.println("MQTT disabled (no server configured)");
      }
    }
    return;
  }
  
  // No silent downgrade: a TLS connection without a trusted certificate is
  // only possible when the user enabled it explicitly.
  if (cfg.mqtt_use_tls && !tlsTrusted) {
    if (millis() - lastTlsLog >= 60000) {
      lastTlsLog = millis();
      Serial.println("MQTT: TLS requested but no trusted certificate; not connecting");
    }
    mqttEnabled = true;
    return;
  }

  mqttEnabled = true;
  mqttClient.setServer(cfg.mqtt_server.c_str(), cfg.mqtt_port);
  
  // Last Will Testament - legacy topic
  String lwtTopic = "deye/" + cfg.mqtt_client_id + "/status";
  String lwtPayload = "{\"online\":false}";
  
  // Also set LWT for bridge topic
  String bridgeDeviceId = cfg.mqtt_bridge_device_id.length() > 0 ? cfg.mqtt_bridge_device_id : cfg.mqtt_client_id;
  String lwtBridgeTopic = "deyehub/v1/" + bridgeDeviceId + "/status";
  bool bridgeEnabled = cfg.mqtt_bridge_enabled;
  
  Serial.printf("Connecting to MQTT: %s:%d (client_id: %s)\n", 
                cfg.mqtt_server.c_str(), cfg.mqtt_port, cfg.mqtt_client_id.c_str());
  
  bool connected = false;
  if (cfg.mqtt_username.length() > 0) {
    connected = mqttClient.connect(
      cfg.mqtt_client_id.c_str(),
      cfg.mqtt_username.c_str(),
      cfg.mqtt_password.c_str(),
      lwtTopic.c_str(), 1, true, lwtPayload.c_str()
    );
  } else {
    connected = mqttClient.connect(
      cfg.mqtt_client_id.c_str(),
      lwtTopic.c_str(), 1, true, lwtPayload.c_str()
    );
  }
  
  if (connected) {
    mqttConnected = true;
    Serial.println("MQTT connected");
    RuntimeStats::noteLog("MQTT connected");
    
    // Subscribe to legacy command topics
    String cmdTopic = "deye/" + cfg.mqtt_client_id + "/cmd";
    String configTopic = "deye/" + cfg.mqtt_client_id + "/config";
    mqttClient.subscribe(cmdTopic.c_str(), 1);
    mqttClient.subscribe(configTopic.c_str(), 1);
    
    // Subscribe to bridge command topics (dual-topic support)
    if (bridgeEnabled) {
      String bridgeCmdTopic = "deyehub/v1/" + bridgeDeviceId + "/cmd";
      String bridgeConfigTopic = "deyehub/v1/" + bridgeDeviceId + "/config";
      mqttClient.subscribe(bridgeCmdTopic.c_str(), 1);
      mqttClient.subscribe(bridgeConfigTopic.c_str(), 1);
      Serial.printf("Subscribed to: %s, %s, %s, %s\n", 
                    cmdTopic.c_str(), configTopic.c_str(), 
                    bridgeCmdTopic.c_str(), bridgeConfigTopic.c_str());
    } else {
      Serial.printf("Subscribed to: %s, %s\n", cmdTopic.c_str(), configTopic.c_str());
    }
    
    // Publish online status (dual-topic)
    publishStatus("online");
    flushOffline();
    
    // Also publish LWT for bridge topic
    if (bridgeEnabled) {
      mqttClient.publish(lwtBridgeTopic.c_str(), lwtPayload.c_str(), true);
    }
  } else {
    mqttConnected = false;
    Serial.printf("MQTT connection failed, rc=%d\n", mqttClient.state());
    { String _l = "MQTT connect failed rc=" + String(mqttClient.state()); RuntimeStats::noteLog(_l.c_str()); }
  }
}

void NetworkManager::handleMQTTMessage(char* topic, byte* payload, unsigned int length) {
  String topicStr = String(topic);
  String payloadStr;
  payloadStr.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    payloadStr += (char)payload[i];
  }
  
  Serial.printf("MQTT message received: %s -> %s\n", topicStr.c_str(), payloadStr.c_str());
  
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, payloadStr);
  if (error) {
    Serial.print("Failed to parse MQTT payload: ");
    Serial.println(error.c_str());
    return;
  }
  
  const Config& cfg = config.get();
  String deviceId = cfg.mqtt_client_id;
  String bridgeDeviceId = cfg.mqtt_bridge_device_id.length() > 0 ? cfg.mqtt_bridge_device_id : deviceId;
  bool bridgeEnabled = cfg.mqtt_bridge_enabled;
  
  String legacyCmdTopic = "deye/" + deviceId + "/cmd";
  String legacyConfigTopic = "deye/" + deviceId + "/config";
  String bridgeCmdTopic = "deyehub/v1/" + bridgeDeviceId + "/cmd";
  String bridgeConfigTopic = "deyehub/v1/" + bridgeDeviceId + "/config";
  
  if ((topicStr == legacyCmdTopic || (bridgeEnabled && topicStr == bridgeCmdTopic)) && commandCallback) {
    commandCallback(payloadStr, doc);
  } else if (topicStr == legacyConfigTopic || (bridgeEnabled && topicStr == bridgeConfigTopic)) {
    // Handle remote config update
    // Could trigger config reload
  }
}

bool NetworkManager::enqueuePayload(uint8_t kind, const String& json) {
  if (!mqttEnabled || !outQueue) return false;
  char* copy = (char*)malloc(json.length() + 1);
  if (!copy) { pubDroppedCount++; return false; }
  memcpy(copy, json.c_str(), json.length() + 1);
  MqttOutMsg msg{kind, copy};
  if (xQueueSend(outQueue, &msg, 0) != pdTRUE) {
    free(copy); pubDroppedCount++; return false;
  }
  return true;
}

bool NetworkManager::publishTelemetry(JsonVariantConst telemetry) {
  if (!mqttEnabled) return false;
  String payload; serializeJson(telemetry, payload);
  return enqueuePayload(0, payload);
}

bool NetworkManager::publishSettings(JsonVariantConst settings) {
  if (!mqttEnabled) return false;
  String payload; serializeJson(settings, payload);
  return enqueuePayload(1, payload);
}

bool NetworkManager::publishTelemetryNow(const char* payload) {
  if (!mqttConnected || !payload) return false;
  const Config& cfg = config.get();
  String deviceId = cfg.mqtt_client_id;
  String bridgeId = cfg.mqtt_bridge_device_id.length() > 0 ? cfg.mqtt_bridge_device_id : deviceId;
  bool ok = mqttClient.publish(("deye/" + deviceId + "/telemetry").c_str(), payload, true);
  if (cfg.mqtt_bridge_enabled)
    ok = mqttClient.publish(("deyehub/v1/" + bridgeId + "/telemetry").c_str(), payload, true) && ok;
  if (ok) { pubOkCount++; lastPublishMs = millis(); } else pubFailCount++;
  return ok;
}

bool NetworkManager::publishSettingsNow(const char* payload) {
  if (!mqttConnected || !payload) return false;
  const Config& cfg = config.get();
  String deviceId = cfg.mqtt_client_id;
  String bridgeId = cfg.mqtt_bridge_device_id.length() > 0 ? cfg.mqtt_bridge_device_id : deviceId;
  bool ok = mqttClient.publish(("deye/" + deviceId + "/settings").c_str(), payload, true);
  if (cfg.mqtt_bridge_enabled)
    ok = mqttClient.publish(("deyehub/v1/" + bridgeId + "/settings").c_str(), payload, true) && ok;
  if (ok) { pubOkCount++; lastPublishMs = millis(); } else pubFailCount++;
  return ok;
}

void NetworkManager::storeOffline(char* payload) {
  if (!payload) return;
  if (offlineCount == OFFLINE_RING) {
    free(offlineRing[offlineHead]);
    offlineRing[offlineHead] = payload;
    offlineHead = (offlineHead + 1) % OFFLINE_RING;
    pubDroppedCount++;
  } else {
    offlineRing[(offlineHead + offlineCount) % OFFLINE_RING] = payload;
    offlineCount++;
  }
}

void NetworkManager::flushOffline() {
  while (offlineCount > 0 && mqttConnected) {
    char* payload = offlineRing[offlineHead];
    offlineRing[offlineHead] = nullptr;
    offlineHead = (offlineHead + 1) % OFFLINE_RING;
    offlineCount--;
    if (payload) { publishTelemetryNow(payload); free(payload); }
  }
}

void NetworkManager::drainOutQueue() {
  if (!outQueue) return;
  MqttOutMsg msg;
  while (xQueueReceive(outQueue, &msg, 0) == pdTRUE) {
    if (!msg.payload) continue;
    if (msg.kind == 0) {
      if (mqttConnected) { publishTelemetryNow(msg.payload); free(msg.payload); }
      else storeOffline(msg.payload);
    } else {
      if (mqttConnected) publishSettingsNow(msg.payload);
      else pubDroppedCount++;
      free(msg.payload);
    }
  }
}

bool NetworkManager::publishStatus(const String& status, JsonVariantConst extra) {
  if (!mqttConnected && status != "offline") {
    // Don't buffer status messages except final offline
    return false;
  }
  
  const Config& cfg = config.get();
  String deviceId = cfg.mqtt_client_id;
  String bridgeDeviceId = cfg.mqtt_bridge_device_id.length() > 0 ? cfg.mqtt_bridge_device_id : deviceId;
  bool bridgeEnabled = cfg.mqtt_bridge_enabled;
  
  StaticJsonDocument<512> doc;
  doc["online"] = (status == "online");
  doc["fw"] = DEYE_HUB_VERSION;
  doc["transport"] = cfg.transport_mode;
  doc["poll_interval_sec"] = cfg.poll_interval_sec;
  doc["ip"] = WiFi.localIP().toString();
  doc["rssi"] = WiFi.RSSI();
  doc["heap"] = ESP.getFreeHeap();
  doc["uptime"] = millis() / 1000;
  
  if (!extra.isNull()) {
    if (extra.is<JsonObjectConst>()) {
      JsonObjectConst obj = extra.as<JsonObjectConst>();
      for (JsonPairConst kv : obj) {
        doc[kv.key().c_str()] = kv.value();
      }
    }
  }
  
  if (statusExtraCallback) { JsonObject obj = doc.as<JsonObject>(); statusExtraCallback(obj); }

  String payload;
  serializeJson(doc, payload);
  
  bool retain = (status == "online");
  bool result = true;
  
  // Legacy topic: deye/{device_id}/status
  String legacyTopic = "deye/" + deviceId + "/status";
  result = mqttClient.publish(legacyTopic.c_str(), payload.c_str(), retain) && result;
  
  // New bridge topic: deyehub/v1/{deviceId}/status
  if (bridgeEnabled) {
    String bridgeTopic = "deyehub/v1/" + bridgeDeviceId + "/status";
    result = mqttClient.publish(bridgeTopic.c_str(), payload.c_str(), retain) && result;
  }
  
  return result;
}


bool NetworkManager::publishAck(const String& cmdId, bool ok, const char* error,
                               JsonVariantConst extra) {
  if (!mqttConnected) return false;

  const Config& cfg = config.get();
  String deviceId = cfg.mqtt_client_id;
  String bridgeDeviceId = cfg.mqtt_bridge_device_id.length() > 0 ? cfg.mqtt_bridge_device_id : deviceId;
  bool bridgeEnabled = cfg.mqtt_bridge_enabled;

  StaticJsonDocument<384> doc;
  doc["cmd_id"] = cmdId;
  doc["status"] = ok ? "applied" : "failed";
  if (!ok && error && *error) doc["error"] = error;
  doc["ts"] = (uint32_t)time(nullptr);

  if (!extra.isNull() && extra.is<JsonObjectConst>()) {
    JsonObjectConst obj = extra.as<JsonObjectConst>();
    for (JsonPairConst kv : obj) {
      doc[kv.key().c_str()] = kv.value();
    }
  }

  String payload;
  serializeJson(doc, payload);
  
  bool result = true;
  
  // Legacy topic: deye/{device_id}/cmd_ack
  String legacyTopic = "deye/" + deviceId + "/cmd_ack";
  result = mqttClient.publish(legacyTopic.c_str(), payload.c_str(), false) && result;
  
  // New bridge topic: deyehub/v1/{deviceId}/cmd_ack
  if (bridgeEnabled) {
    String bridgeTopic = "deyehub/v1/" + bridgeDeviceId + "/cmd_ack";
    result = mqttClient.publish(bridgeTopic.c_str(), payload.c_str(), false) && result;
  }
  
  return result;
}

void NetworkManager::onCommand(void (*callback)(const String&, const JsonDocument&)) {
  commandCallback = callback;
}

void NetworkManager::onTelemetryRequest(void (*callback)(const JsonDocument&)) {
  telemetryCallback = callback;
}

void NetworkManager::checkOTAUpdate() {
  // TODO: Implement OTA check
  // 1. HTTP GET to server /api/v1/ota/check?device_id=xxx&current_version=1.0.27
  // 2. If new version available, download .bin to flash
  // 3. Verify signature, then apply
}

