#include "NetworkManager.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include "version.h"

NetworkManager::NetworkManager(ConfigManager& configManager) : config(configManager) {
  mqttClient.setClient(wifiClient);
  mqttClient.setCallback([this](char* topic, byte* payload, unsigned int length) {
    handleMQTTMessage(topic, payload, length);
  });
  mqttClient.setBufferSize(2048);
}

void NetworkManager::begin() {
  Serial.println("Starting NetworkManager...");
  
  // Initialize LittleFS for offline buffer
  if (!LittleFS.exists("/offline")) {
    File f = LittleFS.open("/offline", "w");
    if (f) f.close();
  }
  
  // WiFi is now managed by WebServer (AP_STA + STA connect).
  // Just wait for WiFi to be connected, then start MQTT.
  const Config& cfg = config.get();
  if (cfg.wifi_ssid.isEmpty()) {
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
  // Telemetry timestamps and the offline buffer are only useful with real time.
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
    
    // Drain offline buffer when MQTT reconnects
    if (mqttConnected && getOfflineRecordCount() > 0) {
      drainOfflineBuffer();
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

void NetworkManager::loadCACert() {
  if (!config.get().mqtt_use_tls) {
    wifiClient.setInsecure();
    Serial.println("TLS disabled, using insecure connection");
    return;
  }
  
  File caFile = LittleFS.open("/certs/ca.crt", "r");
  if (!caFile) {
    Serial.println("CA certificate not found at /certs/ca.crt, using insecure");
    wifiClient.setInsecure();
    return;
  }
  
  // WiFiClientSecure in Arduino ESP32 3.x uses Stream-based API
  size_t caSize = caFile.size();
  if (wifiClient.loadCACert(caFile, caSize)) {
    Serial.println("CA certificate loaded successfully");
  } else {
    Serial.println("Failed to load CA certificate");
    wifiClient.setInsecure();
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
  
  mqttEnabled = true;
  mqttClient.setServer(cfg.mqtt_server.c_str(), cfg.mqtt_port);
  
  // Last Will Testament
  String lwtTopic = "deye/" + cfg.mqtt_client_id + "/status";
  String lwtPayload = "{\"online\":false}";
  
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
    
    // Subscribe to command topics
    String cmdTopic = "deye/" + cfg.mqtt_client_id + "/cmd";
    String configTopic = "deye/" + cfg.mqtt_client_id + "/config";
    mqttClient.subscribe(cmdTopic.c_str(), 1);
    mqttClient.subscribe(configTopic.c_str(), 1);
    Serial.printf("Subscribed to: %s, %s\n", cmdTopic.c_str(), configTopic.c_str());
    
    // Publish online status
    publishStatus("online");
    
    // Drain offline buffer
    drainOfflineBuffer();
  } else {
    mqttConnected = false;
    Serial.printf("MQTT connection failed, rc=%d\n", mqttClient.state());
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
  String cmdTopic = "deye/" + cfg.mqtt_client_id + "/cmd";
  String configTopic = "deye/" + cfg.mqtt_client_id + "/config";
  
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
  
  const Config& cfg = config.get();
  String topic = "deye/" + cfg.mqtt_client_id + "/telemetry";
  
  String payload;
  serializeJson(telemetry, payload);
  
  bool result = mqttClient.publish(topic.c_str(), payload.c_str(), false);
  if (!result) {
    Serial.println("Failed to publish telemetry, buffering offline");
    return writeOfflineRecord("telemetry", telemetry, false);
  }
  return true;
}

bool NetworkManager::publishSettings(JsonVariantConst settings) {
  if (!mqttEnabled || !mqttConnected) {
    return false; // Don't buffer if MQTT disabled
  }
  
  const Config& cfg = config.get();
  String topic = "deye/" + cfg.mqtt_client_id + "/settings";
  
  String payload;
  serializeJson(settings, payload);
  
  bool result = mqttClient.publish(topic.c_str(), payload.c_str(), true);
  if (!result) {
    Serial.println("Failed to publish settings, buffering offline");
    return writeOfflineRecord("settings", settings, true);
  }
  return true;
}

bool NetworkManager::publishStatus(const String& status, JsonVariantConst extra) {
  if (!mqttConnected && status != "offline") {
    // Don't buffer status messages except final offline
    return false;
  }
  
  const Config& cfg = config.get();
  String topic = "deye/" + cfg.mqtt_client_id + "/status";
  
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

bool NetworkManager::writeOfflineRecord(const char* type, JsonVariantConst data, bool retain) {
  if (!mqttEnabled) {
    return false; // Don't buffer if MQTT disabled
  }
  if (getOfflineRecordCount() >= MAX_OFFLINE_RECORDS) {
    // Remove oldest record (FIFO)
    removeOfflineRecord(0);
  }
  
  const Config& cfg = config.get();
  String topic = "deye/" + cfg.mqtt_client_id + "/" + String(type);
  
  String payload;
  serializeJson(data, payload);
  
  OfflineRecord record;
  if (payload.length() >= sizeof(record.payload)) {
    // Truncating would store invalid JSON, so drop the record instead.
    Serial.printf("Offline record too large (%u bytes), dropped\n", (unsigned)payload.length());
    return false;
  }
  record.timestamp = time(nullptr);
  strncpy(record.topic, topic.c_str(), sizeof(record.topic) - 1);
  strncpy(record.payload, payload.c_str(), sizeof(record.payload) - 1);
  record.retain = retain;
  
  File f = LittleFS.open("/offline", "a");
  if (!f) {
    Serial.println("Failed to open offline buffer for writing");
    return false;
  }
  
  f.write((uint8_t*)&record, sizeof(OfflineRecord));
  f.close();
  
  Serial.printf("Buffered offline %s record (total: %d)\n", type, getOfflineRecordCount());
  return true;
}

bool NetworkManager::readOfflineRecord(OfflineRecord& record, size_t index) {
  File f = LittleFS.open("/offline", "r");
  if (!f) return false;
  
  size_t count = getOfflineRecordCount();
  if (index >= count) {
    f.close();
    return false;
  }
  
  f.seek(index * sizeof(OfflineRecord));
  size_t read = f.read((uint8_t*)&record, sizeof(OfflineRecord));
  f.close();
  
  return read == sizeof(OfflineRecord);
}

void NetworkManager::removeOfflineRecord(size_t index) {
  File f = LittleFS.open("/offline", "r");
  if (!f) return;
  
  size_t count = getOfflineRecordCount();
  if (index >= count) {
    f.close();
    return;
  }
  
  // Create temp file without the record
  File tmp = LittleFS.open("/offline.tmp", "w");
  if (!tmp) {
    f.close();
    return;
  }
  
  OfflineRecord record;
  for (size_t i = 0; i < count; i++) {
    f.read((uint8_t*)&record, sizeof(OfflineRecord));
    if (i != index) {
      tmp.write((uint8_t*)&record, sizeof(OfflineRecord));
    }
  }
  
  f.close();
  tmp.close();
  
  LittleFS.remove("/offline");
  LittleFS.rename("/offline.tmp", "/offline");
}

size_t NetworkManager::getOfflineRecordCount() {
  File f = LittleFS.open("/offline", "r");
  if (!f) return 0;
  
  size_t size = f.size();
  f.close();
  
  return size / sizeof(OfflineRecord);
}

void NetworkManager::drainOfflineBuffer() {
  size_t count = getOfflineRecordCount();
  if (count == 0) return;
  
  Serial.printf("Draining offline buffer (%d records)\n", count);
  
  OfflineRecord record;
  size_t sent = 0;
  
  for (size_t i = 0; i < count; i++) {
    if (!readOfflineRecord(record, i)) continue;
    
    bool result = mqttClient.publish(record.topic, record.payload, record.retain);
    if (result) {
      sent++;
      // Small delay to avoid flooding
      delay(50);
    } else {
      Serial.println("Failed to send buffered record, stopping drain");
      break;
    }
  }
  
  if (sent > 0) {
    // Remove sent records by recreating file
    File f = LittleFS.open("/offline", "r");
    File tmp = LittleFS.open("/offline.tmp", "w");
    
    if (f && tmp) {
      for (size_t i = sent; i < count; i++) {
        f.read((uint8_t*)&record, sizeof(OfflineRecord));
        tmp.write((uint8_t*)&record, sizeof(OfflineRecord));
      }
      f.close();
      tmp.close();
      LittleFS.remove("/offline");
      LittleFS.rename("/offline.tmp", "/offline");
    } else if (f) {
      f.close();
    } else if (tmp) {
      tmp.close();
    }
    
    Serial.printf("Drained %d records, %d remaining\n", sent, count - sent);
  }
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

