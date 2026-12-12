#include "NetworkManager.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include "version.h"
#include "../diag/MemoryDiagnostics.h"
#include <esp_heap_caps.h>

NetworkManager::NetworkManager(ConfigManager& configManager) : config(configManager) {
  mqttClient.setClient(wifiClient);
  mqttClient.setCallback([this](char* topic, byte* payload, unsigned int length) {
    handleMQTTMessage(topic, payload, length);
  });
  mqttClient.setBufferSize(2048);
  tlsSessionMutex = xSemaphoreCreateRecursiveMutex();
}

void NetworkManager::begin() {
  Serial.println("Starting NetworkManager...");
  
  // WiFi is now managed by WebServer (AP_STA + STA connect).
  // Just wait for WiFi to be connected, then start MQTT.
  if (config.getWiFiSSIDSafe().isEmpty()) {
    wifiConnected = false;
    Serial.println("WiFi SSID not configured, MQTT will wait for WiFi setup");
    return;
  }
  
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
  if (WiFi.isConnected()) {
    startTimeSync();
    if (!timeSyncLogged && time(nullptr) > 1600000000) {
      timeSyncLogged = true;
      deyeLogMemoryStage("after_ntp");
    }
  }

  // Check WiFi status (managed by WebServer)
  if (!wifiConnected) {
    if (WiFi.isConnected()) {
      wifiConnected = true;
      deyeLogMemoryStage("after_wifi");
      startMDNS();
      loadCACert();
      connectMQTT();
      if (mqttEnabled) {
        const String server = config.getMqttServer();
        Serial.printf("WiFi ready, MQTT connecting to %s:%u\n", server.c_str(), config.getMqttPort());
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
  
  // MQTT reconnect (only if enabled)
  if (mqttEnabled) {
    if (!mqttConnected) {
      if (millis() - lastMqttReconnectAttempt > 5000) {
        lastMqttReconnectAttempt = millis();
        connectMQTT();
      }
    } else if (tlsSessionMutex && xSemaphoreTakeRecursive(tlsSessionMutex, 0) == pdTRUE) {
      // Prevent an exclusive HTTPS request from closing the TLS socket while
      // PubSubClient is processing a packet or invoking its callback.
      if (!tlsSessionActiveExclusive && mqttConnected) mqttClient.loop();
      xSemaphoreGiveRecursive(tlsSessionMutex);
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
  const String configuredHost = config.getHostname();
  String host = configuredHost.isEmpty() ? config.getMqttClientId() : configuredHost;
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
  const String ssid = config.getWiFiSSIDSafe();
  const String password = config.getWiFiPassword();
  const String clientId = config.getMqttClientId();
  
  if (ssid.isEmpty()) {
    wifiConnected = false;
    Serial.println("WiFi SSID not configured, skipping STA connect");
    return;
  }

  Serial.printf("Connecting to WiFi: %s\n", ssid.c_str());
  // Preserve AP mode if captive portal is active
  wifi_mode_t mode = WiFi.getMode();
  if (mode == WIFI_AP || mode == WIFI_AP_STA) {
    WiFi.mode(WIFI_AP_STA);
  } else {
    WiFi.mode(WIFI_STA);
  }
  WiFi.begin(ssid.c_str(), password.c_str());
  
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
    if (MDNS.begin(clientId.c_str())) {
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
  const bool useTls = config.getMqttUseTls();
  const bool allowInsecure = config.getMqttAllowInsecure();

  if (!useTls) {
    wifiClient.setInsecure();
    Serial.println("TLS: off, plain MQTT");
    return;
  }

  File caFile = LittleFS.open("/certs/ca.crt", "r");
  if (!caFile) {
    if (allowInsecure) {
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
    Serial.println("TLS: CA certificate loaded");
  } else if (allowInsecure) {
    wifiClient.setInsecure();
    Serial.println("TLS: CA load failed, unverified mode allowed by config");
  } else {
    Serial.println("TLS: CA load failed and unverified mode is off; MQTT stays off");
  }
  caFile.close();
}

void NetworkManager::connectMQTT() {
  if (!wifiConnected || tlsSessionActiveExclusive) return;
  
  const String mqttServer = config.getMqttServer();
  const uint16_t mqttPort = config.getMqttPort();
  const bool useTls = config.getMqttUseTls();
  const String clientId = config.getMqttClientId();
  const String username = config.getMqttUsername();
  const String password = config.getMqttPassword();
  
  // Check if MQTT is enabled (server configured)
  if (mqttServer.isEmpty()) {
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
  if (useTls && !tlsTrusted) {
    if (millis() - lastTlsLog >= 60000) {
      lastTlsLog = millis();
      Serial.println("MQTT: TLS requested but no trusted certificate; not connecting");
    }
    mqttEnabled = true;
    return;
  }

  bool tlsConnectLocked = false;
  if (useTls) {
    if (!tlsSessionMutex || xSemaphoreTakeRecursive(tlsSessionMutex, 0) != pdTRUE) return;
    if (tlsSessionActiveExclusive) {
      xSemaphoreGiveRecursive(tlsSessionMutex);
      return;
    }
    tlsConnectLocked = true;
  }

  mqttEnabled = true;
  mqttClient.setServer(mqttServer.c_str(), mqttPort);
  
  // Last Will Testament
  String lwtTopic = "deye/" + clientId + "/status";
  String lwtPayload = "{\"online\":false}";
  
  Serial.printf("Connecting to MQTT: %s:%d (client_id: %s)\n", 
                mqttServer.c_str(), mqttPort, clientId.c_str());
  
  bool connected = false;
  if (username.length() > 0) {
    connected = mqttClient.connect(
      clientId.c_str(),
      username.c_str(),
      password.c_str(),
      lwtTopic.c_str(), 1, true, lwtPayload.c_str()
    );
  } else {
    connected = mqttClient.connect(
      clientId.c_str(),
      lwtTopic.c_str(), 1, true, lwtPayload.c_str()
    );
  }
  
  // Publish the connection state before releasing the TLS gate so an
  // exclusive HTTPS request cannot miss a just-completed MQTT handshake.
  mqttConnected = connected;

  if (connected) {
    mqttConnected = true;
    Serial.println("MQTT connected");
    deyeLogMemoryStage("after_mqtt");
    
    // Subscribe to command topics
    String cmdTopic = "deye/" + clientId + "/cmd";
    String configTopic = "deye/" + clientId + "/config";
    mqttClient.subscribe(cmdTopic.c_str(), 1);
    mqttClient.subscribe(configTopic.c_str(), 1);
    Serial.printf("Subscribed to: %s, %s\n", cmdTopic.c_str(), configTopic.c_str());
    
    // Publish online status
    publishStatus("online");
  } else {
    mqttConnected = false;
    Serial.printf("MQTT connection failed, rc=%d\n", mqttClient.state());
  }
  if (tlsConnectLocked) xSemaphoreGiveRecursive(tlsSessionMutex);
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
  
  const String clientId = config.getMqttClientId();
  String cmdTopic = "deye/" + clientId + "/cmd";
  String configTopic = "deye/" + clientId + "/config";
  
  if (topicStr == cmdTopic && commandCallback) {
    commandCallback(payloadStr, doc);
  } else if (topicStr == configTopic) {
    // Handle remote config update
    // Could trigger config reload
  }
}

bool NetworkManager::publishTelemetry(JsonVariantConst telemetry) {
  if (!mqttEnabled || !mqttConnected) {
    return false; // Don't buffer if MQTT disabled
  }
  
  String topic = "deye/" + config.getMqttClientId() + "/telemetry";
  
  String payload;
  serializeJson(telemetry, payload);
  
  bool result = mqttClient.publish(topic.c_str(), payload.c_str(), false);
  if (!result) {
    // History is covered by the HTTP ingest spool; MQTT stays realtime-only.
    Serial.println("Failed to publish telemetry");
  }
  return result;
}

bool NetworkManager::publishSettings(JsonVariantConst settings) {
  if (!mqttEnabled || !mqttConnected) {
    return false; // Don't buffer if MQTT disabled
  }
  
  String topic = "deye/" + config.getMqttClientId() + "/settings";
  
  String payload;
  serializeJson(settings, payload);
  
  bool result = mqttClient.publish(topic.c_str(), payload.c_str(), true);
  if (!result) {
    Serial.println("Failed to publish settings");
  }
  return result;
}

bool NetworkManager::publishStatus(const String& status, JsonVariantConst extra) {
  if (!mqttConnected && status != "offline") {
    // Don't buffer status messages except final offline
    return false;
  }
  
  String topic = "deye/" + config.getMqttClientId() + "/status";
  
  StaticJsonDocument<512> doc;
  doc["online"] = (status == "online");
  doc["fw"] = DEYE_HUB_VERSION;
  doc["transport"] = config.getTransportMode();
  doc["poll_interval_sec"] = config.getPollIntervalSec();
  doc["ip"] = WiFi.localIP().toString();
  doc["rssi"] = WiFi.RSSI();
  doc["heap"] = ESP.getFreeHeap();
  doc["uptime"] = millis() / 1000;
  
  if (!extra.isNull()) {
    // JsonVariantConst doesn't support range-based for directly
    // Convert to JsonObjectConst if possible
    if (extra.is<JsonObjectConst>()) {
      JsonObjectConst obj = extra.as<JsonObjectConst>();
      for (JsonPairConst kv : obj) {
        doc[kv.key().c_str()] = kv.value();
      }
    }
  }
  
  String payload;
  serializeJson(doc, payload);
  
  bool retain = (status == "online");
  return mqttClient.publish(topic.c_str(), payload.c_str(), retain);
}


bool NetworkManager::publishAck(const String& cmdId, bool ok, const char* error,
                               JsonVariantConst extra) {
  if (!mqttConnected) return false;

  String topic = "deye/" + config.getMqttClientId() + "/cmd_ack";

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
  return mqttClient.publish(topic.c_str(), payload.c_str(), false);
}

void NetworkManager::onCommand(void (*callback)(const String&, const JsonDocument&)) {
  commandCallback = callback;
}

void NetworkManager::onTelemetryRequest(void (*callback)(const JsonDocument&)) {
  telemetryCallback = callback;
}

bool NetworkManager::beginExclusiveTlsSession(String& reason) {
  reason = "";
  if (!tlsSessionMutex || xSemaphoreTakeRecursive(tlsSessionMutex, 0) != pdTRUE) {
    reason = "TLS session already active";
    tlsAdmissionError = reason;
    return false;
  }
  tlsSessionActiveExclusive = true;
  // Close persistent MQTT TLS first so its socket and session memory are released.
  if (mqttConnected && config.getMqttUseTls()) {
    mqttClient.disconnect();
    wifiClient.stop();
    mqttConnected = false;
  }
  const size_t largest = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
  if (!tls_admission::canStart(largest)) {
    reason = "TLS refused: largest free heap block below 48 KB";
    tlsAdmissionError = reason;
    tlsSessionActiveExclusive = false;
    xSemaphoreGiveRecursive(tlsSessionMutex);
    return false;
  }
  tlsAdmissionError = "";
  return true;
}

void NetworkManager::endExclusiveTlsSession() {
  tlsSessionActiveExclusive = false;
  if (tlsSessionMutex) xSemaphoreGiveRecursive(tlsSessionMutex);
}

void NetworkManager::checkOTAUpdate() {
  // TODO: Implement OTA check
  // 1. HTTP GET to server /api/v1/ota/check?device_id=xxx&current_version=1.0.27
  // 2. If new version available, download .bin to flash
  // 3. Verify signature, then apply
}

