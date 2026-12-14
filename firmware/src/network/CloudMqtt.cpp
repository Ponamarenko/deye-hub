#include "CloudMqtt.h"
#include <LittleFS.h>
#include <WiFi.h>
#include "../protocol/TelemetryCache.h"

CloudMqtt::CloudMqtt(SettingsV2& settings)
    : settings_(settings), mqtt_(plainClient_) {
  const uint64_t mac = ESP.getEfuseMac();
  char id[20];
  snprintf(id, sizeof(id), "deyehub-%06lx", (unsigned long)(mac & 0xFFFFFF));
  deviceId_ = id;
}

void CloudMqtt::begin() {
  mqtt_.setBufferSize(4096);
  mqtt_.setKeepAlive(60);
  configKey_.clear();
  lastError_ = "MQTT не настроен";
}

String CloudMqtt::deviceId() const { return deviceId_; }
bool CloudMqtt::connected() const { return mqtt_.connected(); }
String CloudMqtt::lastError() const { return lastError_; }

String CloudMqtt::makeConfigKey() const {
  return settings_.mqttHost + "|" + String(settings_.mqttPort) + "|" +
         String(settings_.tlsMode) + "|" + settings_.mqttUser + "|" +
         settings_.mqttPass + "|" + settings_.clientId + "|" + settings_.prefix;
}

void CloudMqtt::requestReconnect() {
  if (mqtt_.connected()) mqtt_.disconnect();
  configKey_.clear();
  lastConnectAttemptMs_ = 0;
}

bool CloudMqtt::configureTransport() {
  activeTlsMode_ = settings_.tlsMode;
  if (activeTlsMode_ == 0) {
    tlsClient_.stop();
    mqtt_.setClient(plainClient_);
  } else if (activeTlsMode_ == 1) {
    tlsClient_.stop();
    tlsClient_.setInsecure();
    mqtt_.setClient(tlsClient_);
  } else if (activeTlsMode_ == 2) {
    tlsClient_.stop();
    File ca = LittleFS.open("/ca.pem", "r");
    if (!ca) {
      lastError_ = "TLS: отсутствует /ca.pem; загрузите CA сертификат";
      return false;
    }
    const size_t size = ca.size();
    const bool loaded = size > 0 && size <= 8192 && tlsClient_.loadCACert(ca, size);
    ca.close();
    if (!loaded) {
      lastError_ = "TLS: CA сертификат пустой, слишком большой или некорректный";
      return false;
    }
    mqtt_.setClient(tlsClient_);
  } else {
    lastError_ = "TLS: неизвестный режим";
    return false;
  }
  mqtt_.setServer(settings_.mqttHost.c_str(), settings_.mqttPort);
  return true;
}

bool CloudMqtt::connectBroker() {
  if (!configureTransport()) return false;
  String clientId = settings_.clientId.length() ? settings_.clientId : deviceId_;
  String prefix = settings_.prefix.length() ? settings_.prefix : String("deye");
  while (prefix.endsWith("/")) prefix.remove(prefix.length() - 1);
  const String statusTopic = prefix + "/" + deviceId_ + "/status";
  const char* user = settings_.mqttUser.length() ? settings_.mqttUser.c_str() : nullptr;
  const char* pass = settings_.mqttUser.length() ? settings_.mqttPass.c_str() : nullptr;
  const bool ok = user
      ? mqtt_.connect(clientId.c_str(), user, pass, statusTopic.c_str(), 1, true, "offline")
      : mqtt_.connect(clientId.c_str(), statusTopic.c_str(), 1, true, "offline");
  if (!ok) {
    const int state = mqtt_.state();
    switch (state) {
      case -4: lastError_ = "MQTT: тайм-аут ожидания брокера"; break;
      case -3: lastError_ = "MQTT: соединение потеряно"; break;
      case -2: lastError_ = "MQTT: ошибка TCP/TLS или адреса брокера"; break;
      case 1: lastError_ = "MQTT: неподдерживаемая версия протокола"; break;
      case 2: lastError_ = "MQTT: брокер отклонил Client ID"; break;
      case 3: lastError_ = "MQTT: брокер недоступен"; break;
      case 4: lastError_ = "MQTT: неверный логин или пароль"; break;
      case 5: lastError_ = "MQTT: брокер запретил подключение (ACL)"; break;
      default: lastError_ = "MQTT: подключение не выполнено, state=" + String(state); break;
    }
    return false;
  }
  lastError_ = "Подключено к " + settings_.mqttHost + ":" + String(settings_.mqttPort);
  publishStatus("online");
  return true;
}

void CloudMqtt::publishStatus(const char* status) {
  String prefix = settings_.prefix.length() ? settings_.prefix : String("deye");
  while (prefix.endsWith("/")) prefix.remove(prefix.length() - 1);
  const String topic = prefix + "/" + deviceId_ + "/status";
  mqtt_.publish(topic.c_str(), status, true);
}

void CloudMqtt::loop() {
  if (!settings_.mqttEn || settings_.mqttHost.isEmpty()) {
    if (mqtt_.connected()) {
      publishStatus("offline");
      mqtt_.disconnect();
    }
    lastError_ = "MQTT выключен или не задан host";
    configKey_ = makeConfigKey();
    return;
  }
  if (!WiFi.isConnected()) {
    lastError_ = "MQTT ожидает подключения Wi-Fi";
    return;
  }
  const String currentKey = makeConfigKey();
  if (currentKey != configKey_) {
    if (mqtt_.connected()) {
      publishStatus("offline");
      mqtt_.disconnect();
    }
    configKey_ = currentKey;
    lastConnectAttemptMs_ = 0;
  }
  if (!mqtt_.connected()) {
    if (millis() - lastConnectAttemptMs_ >= 10000UL || lastConnectAttemptMs_ == 0) {
      lastConnectAttemptMs_ = millis();
      connectBroker();
    }
    return;
  }
  mqtt_.loop();
  if (millis() - lastPublishMs_ >= 5000UL) {
    lastPublishMs_ = millis();
    const uint32_t age = TelemetryCache::ageMs();
    if (age == UINT32_MAX || age > 30000UL) return;
    const String payload = TelemetryCache::get();
    if (!payload.length()) return;
    String prefix = settings_.prefix.length() ? settings_.prefix : String("deye");
    while (prefix.endsWith("/")) prefix.remove(prefix.length() - 1);
    const String topic = prefix + "/" + deviceId_ + "/telemetry";
    if (!mqtt_.publish(topic.c_str(), payload.c_str(), false)) {
      lastError_ = "MQTT: ошибка публикации телеметрии";
    } else {
      lastError_ = "Подключено; телеметрия отправляется";
    }
  }
}
