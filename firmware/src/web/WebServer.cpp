#include "WebServer.h"
#include "PortalPage.h"
#include "QrCodeJs.h"
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include "../ota/OtaPolicy.h"
#include "version.h"
#include "../protocol/TelemetryCache.h"
#include "../protocol/SettingsCache.h"
#include "../network/LoggerDiscovery.h"
#include "../../include/LoggerDiscoveryPolicy.h"
#include "../network/DiscoveryGate.h"
#include "../diag/RuntimeStats.h"
#include "../diag/RegisterScanner.h"
#include "../diag/RegisterDecode.h"
#include "../protocol/WriteGuard.h"
#include "../protocol/RegisterMap.h"
#include "LiveFields.h"
#include "../protocol/HistoryBuffer.h"
#include "../transport/BleWibleTransport.h"
#include "../protocol/DeyeProtocol.h"
#include "../network/NetworkManager.h"
#include <esp_system.h>

// Implemented in main.cpp.
extern DeyeProtocol* deyeProtocol;
extern NetworkManager network;
extern bool startLoggerAutoConfig(bool manual, uint32_t requestSn = 0);
extern String loggerAutoConfigStatusJson();
extern void cancelLoggerAutoConfig();
extern String supervisorReason;
extern uint32_t rebootCount30min;
extern void setLoggerAutoConfigOtaBusy(bool busy);

// Implemented in main.cpp: queues a register write for the writer task.
bool enqueueWriteRegister(uint16_t addr, uint16_t value, String& err);
// Implemented in main.cpp: queues a settings read for the writer task.
bool enqueueReadSettings(String& err);
// Implemented in main.cpp: OTA check and apply for the local API.
bool otaCheckNow(String& message, String& error);
bool otaApplyUpdate(String& error);
// Implemented in main.cpp: backup access point.
String fallbackApStatusJson();
void fallbackApRecover();

namespace {

// Names for the two firmware slots. The user sees these instead of app0/app1.
const char* slotName(const esp_partition_t* part) {
  if (!part) return "Пусто";
  esp_app_desc_t desc;
  if (esp_ota_get_partition_description(part, &desc) != ESP_OK) return "Пусто";
  if (part->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_0) return "Основной";
  if (part->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1) return "Аварийный";
  return "Основной";
}

// "Основной (app0)": the short name plus the raw label for logs and support.
String slotText(const esp_partition_t* part) {
  if (!part) return String("Пусто");
  return String(slotName(part)) + " (" + part->label + ")";
}

}  // namespace

// Control page: shows the inverter settings that the whitelist allows to write.
// Values come from SettingsCache (read by the poller every 60 s); every write
// still goes through /api/write and the WriteGuard whitelist in DeyeProtocol.
WebServerManager::WebServerManager(ConfigManager& configManager) 
  : config(configManager), server(80), dnsServer() {
}

void WebServerManager::begin(bool provisioningMode) {
  configMode = provisioningMode;
  // Use safe getter that doesn't clear the internal JSON document
  // (calling config.get() can reset WiFi SSID - see issue #47)
  bool wifiConfigured = !config.getWiFiSSIDSafe().isEmpty();
  
  Serial.printf("WebServer.begin: wifiConfigured=%d (SSID from safe getter)\n", wifiConfigured);
  
  if (provisioningMode || wifiConfigured) {
    // Generate unique AP name
    uint32_t chipId = (uint32_t)(ESP.getEfuseMac() & 0xFFFFFF);
    apSSID = "DeyeHub-" + String(chipId, HEX);
    apSSID.toUpperCase();
    
    // The setup AP is a fallback, not a permanent second network. Once the
    // board is on the LAN it is switched off unless the user asks to keep it.
    const bool apWanted = provisioningMode || !wifiConfigured || config.getApAlwaysOn();
    if (apWanted) {
      WiFi.mode(WIFI_AP_STA);
      WiFi.softAP(apSSID.c_str(), apPassword.c_str());
      Serial.printf("AP: %s (password: %s), IP %s\n",
                    apSSID.c_str(), apPassword.c_str(),
                    WiFi.softAPIP().toString().c_str());
    } else {
      WiFi.mode(WIFI_STA);
      Serial.println("AP: disabled (station-only mode)");
    }
    
    if (provisioningMode) {
      // Start captive portal DNS for first setup
      dnsServer.start(53, "*", WiFi.softAPIP());
      captivePortalActive = true;
      Serial.printf("Captive Portal started: %s (password: %s)\n", apSSID.c_str(), apPassword.c_str());
    } else {
      captivePortalActive = false;
    }
    
    // If WiFi configured, also connect to it
    if (wifiConfigured) {
      // Static lease has to be set before WiFi.begin(); DHCP stays the default.
      String staticIp = config.getStaticIp();
      staticIp.trim();
      if (!staticIp.isEmpty()) {
        IPAddress ip, gw, mask, dns;
        if (ip.fromString(staticIp)) {
          if (!gw.fromString(config.getGateway())) gw = IPAddress(0, 0, 0, 0);
          if (!mask.fromString(config.getSubnet())) mask = IPAddress(255, 255, 255, 0);
          if (!dns.fromString(config.getDns1())) dns = gw;
          WiFi.config(ip, gw, mask, dns);
          Serial.printf("WiFi: static IP %s, gw %s\n", ip.toString().c_str(), gw.toString().c_str());
        } else {
          Serial.printf("WiFi: invalid static_ip '%s', using DHCP\n", staticIp.c_str());
        }
      }
      String host = config.getHostname().isEmpty() ? config.getMqttClientId() : config.getHostname();
      host.replace(" ", "-");
      if (!host.isEmpty()) WiFi.setHostname(host.c_str());
      WiFi.begin(config.getWiFiSSIDSafe().c_str(), config.getWiFiPassword().c_str());
      Serial.printf("Connecting to WiFi: %s\n", config.getWiFiSSIDSafe().c_str());
    }
  } else {
    // No config at all - shouldn't happen as we'd be in provisioningMode
    WiFi.mode(WIFI_STA);
  }
  
  // Routes
  server.on("/", HTTP_GET, [this]() { handleRoot(); });
  server.on("/config", HTTP_GET, [this]() {
    if (configMode || captivePortalActive) {
      server.sendHeader("Location", "/");
    } else {
      if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
      server.sendHeader("Location", "/#wifi");
    }
    server.send(302, "text/plain", "");
  });
  server.on("/api/config", HTTP_GET, [this]() { handleApiConfig(); });

  server.on("/api/security/unlock", HTTP_POST, [this]() {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
    StaticJsonDocument<192> req;
    if (deserializeJson(req, server.arg("plain"))) {
      server.send(400, "application/json", R"JSON({"error":"invalid_json"})JSON"); return;
    }
    const String target = req["target"] | "";
    Config next = config.get();
    if (target == "read_only") next.read_only = false;
    else if (target == "local_lock") next.local_lock = false;
    else if (target == "all") { next.read_only = false; next.local_lock = false; }
    else { server.send(400, "application/json", R"JSON({"error":"invalid_target"})JSON"); return; }
    if (!config.save(next)) {
      server.send(500, "application/json", R"JSON({"error":"config_save_failed"})JSON"); return;
    }
    StaticJsonDocument<512> response;
    response["ok"] = true;
    response["read_only"] = next.read_only;
    response["local_lock"] = next.local_lock;
    response["writes_enabled"] = !next.read_only && !next.local_lock;
    response["profile_write_allowed"] = next.inverter_profile == "deye_single_phase_hybrid_legacy_candidate";
    JsonArray reasons = response.createNestedArray("blocked_reasons");
    if (next.read_only) reasons.add("read_only");
    if (next.local_lock) reasons.add("local_lock");
    if (next.inverter_profile != "deye_single_phase_hybrid_legacy_candidate") reasons.add("profile_not_verified");
    response["restarting"] = true;
    String out; serializeJson(response, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", out);
    server.client().flush(); delay(700); ESP.restart();
  });
  server.on("/api/system", HTTP_GET, [this]() {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
    DynamicJsonDocument d(8192);  // pretty output of board+storage+partitions overflows 3072
    JsonObject b=d.createNestedObject("board");
    b["chip_model"]=ESP.getChipModel(); b["chip_revision"]=ESP.getChipRevision();
    b["cpu_mhz"]=ESP.getCpuFreqMHz(); b["cores"]=ESP.getChipCores();
    b["flash_bytes"]=ESP.getFlashChipSize(); b["flash_speed_hz"]=ESP.getFlashChipSpeed();
    b["flash_mode"]="dio (configured)";
    b["sketch_bytes"]=ESP.getSketchSize(); b["free_sketch_bytes"]=ESP.getFreeSketchSpace();
    b["heap_bytes"]=ESP.getHeapSize(); b["free_heap_bytes"]=ESP.getFreeHeap();
    b["min_free_heap_bytes"]=ESP.getMinFreeHeap(); b["psram_bytes"]=ESP.getPsramSize();
    b["psram_found"]=ESP.getPsramSize()>0;
    b["psram_free_bytes"]=heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    b["heap_internal_bytes"]=heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    b["alloc_extmem_threshold_bytes"]=2048;
    b["uptime_sec"]=millis()/1000; b["clock_source"]="browser";
    JsonObject st=d.createNestedObject("storage");
    st["LittleFS_mounted"]=true;
    st["LittleFS_total_bytes"]=LittleFS.totalBytes(); st["LittleFS_used_bytes"]=LittleFS.usedBytes();
    st["LittleFS_free_bytes"]=LittleFS.totalBytes()-LittleFS.usedBytes();
    st["SPIFFS"]="not mounted / not used"; st["SD"]="no SD interface configured";
    const esp_partition_t* run=esp_ota_get_running_partition();
    const esp_partition_t* nxt=esp_ota_get_next_update_partition(nullptr);
    st["running_partition"]=run?run->label:"?"; st["next_partition"]=nxt?nxt->label:"?";
    JsonArray parts=d.createNestedArray("partitions");
    esp_partition_iterator_t it=esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, nullptr);
    const esp_partition_iterator_t originalIterator = it;
    while(it) {
      const esp_partition_t* part=esp_partition_get(it);
      if(part) { JsonObject item=parts.createNestedObject(); item["label"]=part->label; item["type"]=part->type; item["subtype"]=part->subtype; item["address"]=part->address; item["size_bytes"]=part->size; }
      it=esp_partition_next(it);
    }
    // esp_partition_next() invalidates the previous iterator and leaves it NULL
    // after the final entry; release the original handle to avoid leaking it.
    esp_partition_iterator_release(originalIterator);
    String out; serializeJson(d,out); server.sendHeader("Cache-Control","no-store");
    server.send(200,"application/json; charset=utf-8",out);
  });

  server.on("/cloud", HTTP_GET, [this]() {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
    server.sendHeader("Location", "/#cloud");
    server.send(302, "text/plain", "");
  });
  server.on("/qrcode.js", HTTP_GET, [this]() {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
    server.send_P(200, "application/javascript; charset=utf-8", QR_CODE_JS);
  });
  server.on("/api/cloud/config", HTTP_GET, [this]() {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
    const Config c = config.get();
    StaticJsonDocument<768> d;
    d["mqtt_server"] = c.mqtt_server; d["mqtt_port"] = c.mqtt_port;
    d["mqtt_use_tls"] = c.mqtt_use_tls ? 1 : 0; d["mqtt_client_id"] = c.mqtt_client_id;
    d["mqtt_username"] = c.mqtt_username; d["mqtt_allow_insecure"] = c.mqtt_allow_insecure;
    d["mqtt_password_set"] = !c.mqtt_password.isEmpty();
    d["mqtt_bridge_enabled"] = c.mqtt_bridge_enabled;
    d["mqtt_bridge_device_id"] = c.mqtt_bridge_device_id;
    d["ca_present"] = LittleFS.exists("/certs/ca.crt");
    String json; serializeJson(d, json);
    server.sendHeader("Cache-Control", "no-store, private");
    server.send(200, "application/json; charset=utf-8", json);
  });
  server.on("/api/cloud/status", HTTP_GET, [this]() {
    if (!configMode && !captivePortalActive && !authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return;
    }
    Config c = config.get();
    StaticJsonDocument<768> d;
    d["wifi_connected"] = WiFi.isConnected();
    d["mqtt_connected"] = network.isMQTTConnected();
    d["tls_enabled"] = c.mqtt_use_tls;
    d["ca_present"] = LittleFS.exists("/certs/ca.crt");
    d["server"] = c.mqtt_server;
    d["port"] = c.mqtt_port;
    d["pub_ok"] = network.getPubOk();
    d["pub_fail"] = network.getPubFail();
    d["pub_dropped"] = network.getPubDropped();
    d["last_publish_age_s"] = network.getLastPublishMs() ? (uint32_t)((millis() - network.getLastPublishMs()) / 1000) : 0;
    d["offline_queued"] = network.getOfflineQueued();
    d["remote_write_enabled"] = c.remote_write_enabled;
    String json; serializeJson(d, json);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
  });
  server.on("/api/cloud/qr-config", HTTP_GET, [this]() {
    if (!configMode && !captivePortalActive && !authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return;
    }
    if (!network.isMQTTConnected()) {
      server.sendHeader("Cache-Control", "no-store");
      server.send(409, "application/json", "{\"error\":\"MQTT broker is not connected\"}");
      return;
    }
    Config c = config.get();
    if (c.mqtt_server.isEmpty() || c.mqtt_client_id.isEmpty()) {
      server.sendHeader("Cache-Control", "no-store");
      server.send(409, "application/json", "{\"error\":\"MQTT settings are incomplete\"}");
      return;
    }
    StaticJsonDocument<2048> d;
    d["v"] = 1;
    d["h"] = c.mqtt_server;
    d["p"] = c.mqtt_port;
    d["tls"] = c.mqtt_use_tls;
    d["u"] = c.mqtt_username;
    d["pw"] = c.mqtt_password;
    d["d"] = c.mqtt_client_id;
    d["t"] = "deye";
    // CA certificate for TLS (if TLS enabled and CA is configured)
    if (c.mqtt_use_tls && c.mqtt_ca_cert.length() > 0) {
      d["ca"] = c.mqtt_ca_cert;
    }
    // Bridge config
    d["bridge_enabled"] = c.mqtt_bridge_enabled;
    d["bridge_device_id"] = c.mqtt_bridge_device_id.length() > 0 ? c.mqtt_bridge_device_id : c.mqtt_client_id;
    String json; serializeJson(d, json);
    server.sendHeader("Cache-Control", "no-store, private");
    server.send(200, "application/json", json);
  });
  server.on("/cloud/save", HTTP_POST, [this]() {
    if (!configMode && !captivePortalActive && !authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return;
    }
    Config next = config.get();
    String host = server.arg("mqtt_server"); host.trim();
    String clientId = server.arg("mqtt_client_id"); clientId.trim();
    const long port = server.arg("mqtt_port").toInt();
    if (host.isEmpty() || clientId.isEmpty() || port < 1 || port > 65535) {
      server.send(400, "text/plain; charset=utf-8", "Укажите адрес брокера, Client ID и корректный порт 1..65535."); return;
    }
    next.mqtt_server = host;
    next.mqtt_port = (uint16_t)port;
    next.mqtt_use_tls = server.arg("mqtt_use_tls") == "1";
    next.mqtt_client_id = clientId;
    next.mqtt_username = server.arg("mqtt_username");
    if (server.hasArg("clear_password")) next.mqtt_password = "";
    else if (server.hasArg("mqtt_password") && !server.arg("mqtt_password").isEmpty()) next.mqtt_password = server.arg("mqtt_password");
    next.mqtt_allow_insecure = server.hasArg("mqtt_allow_insecure");
    next.mqtt_bridge_enabled = server.arg("mqtt_bridge_enabled") == "1";
    next.mqtt_bridge_device_id = server.arg("mqtt_bridge_device_id");
    next.mqtt_ca_cert = server.arg("ca_pem");

    String pem = server.arg("ca_pem");
    pem.trim();
    const bool hadOldCa = LittleFS.exists("/certs/ca.crt");
    String oldCa;
    if (hadOldCa) {
      File oldFile = LittleFS.open("/certs/ca.crt", "r");
      if (oldFile) { oldCa = oldFile.readString(); oldFile.close(); }
      if (oldCa.isEmpty()) { server.send(500, "text/plain; charset=utf-8", "Не удалось прочитать текущий CA-сертификат."); return; }
    }
    const bool clearCa = server.hasArg("clear_ca");
    if (!clearCa && !pem.isEmpty() &&
        (!pem.startsWith("-----BEGIN CERTIFICATE-----") || pem.indexOf("-----END CERTIFICATE-----") < 0)) {
      server.send(400, "text/plain; charset=utf-8", "CA-сертификат должен быть в PEM-формате BEGIN/END CERTIFICATE."); return;
    }
    const bool caWillExist = clearCa ? false : (!pem.isEmpty() || hadOldCa);
    if (next.mqtt_use_tls && !next.mqtt_allow_insecure && !caWillExist) {
      server.send(400, "text/plain; charset=utf-8", "Для TLS нужен CA-сертификат EMQX. Вставьте PEM или включите небезопасный режим только для диагностики."); return;
    }
    auto restoreCa = [&]() {
      if (hadOldCa) {
        if (!LittleFS.exists("/certs")) LittleFS.mkdir("/certs");
        File restore = LittleFS.open("/certs/ca.crt", "w");
        if (restore) { restore.print(oldCa); restore.close(); }
      } else {
        LittleFS.remove("/certs/ca.crt");
      }
    };
    bool caChanged = false;
    if (clearCa) {
      LittleFS.remove("/certs/ca.crt");
      caChanged = true;
    } else if (!pem.isEmpty()) {
      if (!LittleFS.exists("/certs")) LittleFS.mkdir("/certs");
      File ca = LittleFS.open("/certs/ca.crt", "w");
      if (!ca) { server.send(500, "text/plain; charset=utf-8", "Не удалось открыть файл сертификата."); return; }
      size_t written = ca.print(pem);
      ca.close();
      if (written != pem.length()) {
        restoreCa();
        server.send(500, "text/plain; charset=utf-8", "Не удалось полностью сохранить CA-сертификат."); return;
      }
      caChanged = true;
    }
    if (!config.save(next)) {
      if (caChanged) restoreCa();
      server.send(400, "text/plain; charset=utf-8", "Не удалось сохранить конфигурацию. CA-сертификат восстановлен, остальные настройки не применены."); return;
    }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", R"JSON({"ok":true,"restarting":true})JSON");
    server.client().flush();
    delay(1200);
    ESP.restart();
  });

  server.on("/save", HTTP_POST, [this]() { handleSave(); });
  server.on("/finish", HTTP_POST, [this]() {
    server.send(200, "text/html; charset=utf-8", "<!doctype html><html lang='ru'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><meta name='theme-color' content='#080d18'><body style='margin:0;padding:32px;background:#080d18;color:#edf3ff;font:16px system-ui'><main style='max-width:640px;margin:auto;background:#111a2b;border:1px solid #263650;border-radius:16px;padding:24px'><h2>Перезагрузка</h2><p>Подключитесь к Wi-Fi и откройте устройство по IP-адресу.</p></main></body></html>");
    delay(800);
    ESP.restart();
  });
  server.on("/scan", HTTP_GET, [this]() { handleScan(); });
  server.on("/reboot", HTTP_GET, [this]() { handleReboot(); });
  server.on("/status", HTTP_GET, [this]() { handleStatus(); });
  server.on("/api/discover", HTTP_POST, [this]() { handleApiDiscover(); });
  server.on("/api/discover", HTTP_GET, [this]() { handleApiDiscoverAll(); });
  server.on("/api/discover/all", HTTP_GET, [this]() { handleApiDiscoverAll(); });
  server.on("/api/discover/cancel", HTTP_POST, [this]() {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
    cancelLoggerAutoConfig(); server.send(202, "application/json; charset=utf-8", "{\"cancelled\":true}");
  });
  server.on("/api/probe", HTTP_GET, [this]() { handleApiProbe(); });
  server.on("/api/ble/discover", HTTP_GET, [this]() { handleApiBleDiscover(); });
  server.on("/api/ble/scan", HTTP_GET, [this]() { handleApiBleScan(); });
  server.on("/api/rotate_token", HTTP_POST, [this]() { handleApiRotateToken(); });
  server.on("/api/live", HTTP_GET, [this]() { handleApiLive(); });
  server.on("/api/force-read", HTTP_POST, [this]() { handleApiForceRead(); });
  server.on("/api/writes", HTTP_GET, [this]() { handleApiWrites(); });
  server.on("/api/registers", HTTP_GET, [this]() { handleApiRegisters(); });
  server.on("/api/diagnostic/scan", HTTP_GET, [this]() { handleApiDiagnosticScan(); });
  server.on("/api/diagnostic/scan/start", HTTP_POST, [this]() { handleApiDiagnosticScanStart(); });
  server.on("/api/diagnostic/scan/stop", HTTP_POST, [this]() { handleApiDiagnosticScanStop(); });
  server.on("/api/diagnostic/scan/export", HTTP_GET, [this]() { handleApiDiagnosticScanExport(); });
  server.on("/api/diagnostic/scan/verify", HTTP_POST, [this]() { handleApiDiagnosticScanVerify(); });
  server.on("/api/diagnostic/report", HTTP_GET, [this]() { handleApiDiagnosticReport(); });
  server.on("/api/log", HTTP_GET, [this]() { handleApiLog(); });
  server.on("/api/history", HTTP_GET, [this]() { handleApiHistory(); });
  server.on("/api/settings", HTTP_GET, [this]() { handleApiSettings(); });
  server.on("/api/settings/refresh", HTTP_POST, [this]() { handleApiSettingsRefresh(); });
  server.on("/ota", HTTP_GET, [this]() { handleOTA(); });
  server.on("/ota", HTTP_POST, [this]() { handleOTAResult(); }, [this]() { handleOTAUpload(); });
  // /update is the same upload endpoint under the old name.
  server.on("/update", HTTP_POST, [this]() { handleOTAResult(); }, [this]() { handleOTAUpload(); });
  server.on("/ota/status", HTTP_GET, [this]() { handleOtaStatus(); });
  server.on("/ota/switch", HTTP_POST, [this]() { handleOtaSwitch(); });
  server.on("/api/ota/check", HTTP_GET, [this]() { handleApiOtaCheck(); });
  server.on("/api/ota/apply", HTTP_POST, [this]() { handleApiOtaApply(); });
  server.on("/api/ap", HTTP_GET, [this]() { handleApiApStatus(); });
  server.on("/api/ap/recover", HTTP_POST, [this]() { handleApiApRecover(); });
  server.onNotFound([this]() { handleNotFound(); });
  
  server.begin();
  Serial.println("Web server started");
}

void WebServerManager::loop() {
  if (captivePortalActive) {
    dnsServer.processNextRequest();
  }
  server.handleClient();
}

void WebServerManager::stop() {
  server.stop();
  if (captivePortalActive) {
    dnsServer.stop();
  }
}

void WebServerManager::handleRoot() {
  // Keep first-boot provisioning intact. The authenticated LAN root is the
  // modern portal; configuration and cloud credentials stay behind auth.
  if (configMode || captivePortalActive) {
    server.send(200, "text/html; charset=utf-8", renderConfigPage());
    return;
  }
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }
  server.send_P(200, "text/html; charset=utf-8", DEYE_HUB_PORTAL_HTML);
}

String WebServerManager::renderConfigPage() {
  /* cfg removed */
  bool connected = WiFi.isConnected();
  String ip = connected ? WiFi.localIP().toString() : "";
  String staSsid = connected ? WiFi.SSID() : "";

  // WiFi-only setup page (captive portal / first setup)
  if (captivePortalActive || configMode) {
    String html;
    html.reserve(7000);
    html += R"HTML(<!DOCTYPE html><html lang="ru"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Deye Hub Wi-Fi Setup</title>
<style>
:root{color-scheme:dark;--bg:#080d18;--panel:#111a2b;--line:#263650;--txt:#edf3ff;--muted:#91a2bd;--gold:#f5b942;--green:#25c58a}
*{box-sizing:border-box}body{font-family:system-ui,-apple-system,'Segoe UI',sans-serif;margin:0;padding:20px;background:radial-gradient(ellipse at 75% -15%,#1b3150 0,transparent 42%),var(--bg);color:var(--txt)}
.card{max-width:480px;margin:0 auto;background:var(--panel);border:1px solid var(--line);border-radius:16px;padding:24px;box-shadow:0 10px 30px #0004}
h1{margin:0 0 8px;font-size:1.4rem;color:var(--gold)}p{color:var(--muted);margin:0 0 16px}
label{display:block;font-weight:600;margin:12px 0 6px;color:var(--muted)}
input{width:100%;padding:12px;border:1px solid var(--line);border-radius:8px;font-size:1rem;background:#09111e;color:var(--txt);box-sizing:border-box}
.row{display:flex;gap:8px}.row input{flex:1}
button{width:100%;padding:12px;border:0;border-radius:8px;background:#c98b2c;color:#172033;font-size:1rem;font-weight:700;margin-top:16px;cursor:pointer}
button.secondary{background:#1b2a42;color:var(--txt);border:1px solid var(--line);margin-top:8px}
.status{padding:12px;border-radius:8px;margin-bottom:16px;font-size:.95rem;border:1px solid var(--line)}
.ok{background:#123b32;color:#6be0b2}.warn{background:#47371b;color:#f4c66b}
.small{font-size:.85rem;color:var(--muted);margin-top:14px;word-break:break-word}
code{background:#09111e;padding:2px 5px;border-radius:4px}
</style></head><body><div class="card">
<h1>Deye Hub</h1>
<p>Подключите устройство к вашей Wi‑Fi сети. После подключения здесь появится IP адрес для настройки с компьютера.</p>)HTML";

    if (connected) {
      html += "<div class='status ok'><b>Подключено к Wi‑Fi:</b> " + staSsid + "<br><b>IP адрес устройства:</b> <code>" + ip + "</code><br><br>Теперь подключите телефон/компьютер к этой же сети и откройте:<br><code>http://" + ip + "/</code> — современный Deye Hub Portal</div>";
    } else {
      html += "<div class='status warn'>Устройство ещё не подключено к домашней Wi‑Fi. Введите SSID и пароль ниже.</div>";
    }

    html += R"HTML(<form method="POST" action="/save">
<label>Wi‑Fi сеть (SSID)</label>
<div class="row"><input id="ssid" name="wifi_ssid" required placeholder="Имя вашей сети" value=")HTML";
    html += config.getWiFiSSIDSafe();
    html += R"HTML("><button type="button" class="secondary" style="width:auto;margin-top:0" onclick="scan()">Найти</button></div>
<label>Пароль Wi‑Fi</label>
<input name="wifi_password" type="password" placeholder="Пароль Wi‑Fi" value=")HTML";
    html += config.getWiFiPassword();
    html += R"HTML(">
<button type="submit">Сохранить и подключить</button>
</form>
<div class="small">После успешного подключения к Wi‑Fi точка доступа <code>DeyeHub-XXXXXX</code> больше не нужна. Дальнейшая настройка (инвертор/MQTT) выполняется с компьютера по IP адресу устройства.</div>
</div>
<script>
async function scan(){
  const btn=event.target; btn.textContent='...';
  try{const r=await fetch('/scan'); const list=await r.json(); if(list.length){const ssid=prompt('Выберите/введите SSID:\n'+list.slice(0,10).map(x=>x.ssid+' ('+x.rssi+'dBm)').join('\n'), list[0].ssid||''); if(ssid) document.getElementById('ssid').value=ssid;}}
  catch(e){alert('Сканирование недоступно. Введите SSID вручную.');}
  btn.textContent='Найти';
}
</script></body></html>)HTML";
    return html;
  }

  return String();
}

static bool parseU32(const String& s, uint32_t& out) {
  if (s.length() == 0 || s.length() > 10) return false;
  for (unsigned i = 0; i < s.length(); i++) {
    if (s[i] < '0' || s[i] > '9') return false;
  }
  uint64_t v = strtoull(s.c_str(), nullptr, 10);
  if (v == 0 || v > 4294967295ULL) return false;
  out = (uint32_t)v;
  return true;
}

void WebServerManager::handleSave() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }

  Config newCfg = config.get();
  const bool wifiOnly = server.hasArg("wifi_ssid") && !server.hasArg("full_config") && !server.hasArg("mqtt_server");

  // arg() возвращает String по значению: копируем в переменную, c_str() временного объекта не берём
  String snArg = server.arg("inverter_sn");
  snArg.trim();
  const bool snSent = snArg.length() > 0;
  const String ssidArg = server.arg("wifi_ssid");
  const int passLen = server.arg("wifi_password").length();
  Serial.printf("handleSave: wifiOnly=%d ssid='%s' pass_len=%d\n", wifiOnly ? 1 : 0, ssidArg.c_str(), passLen);

  if (server.hasArg("wifi_ssid")) newCfg.wifi_ssid = ssidArg;
  if (server.hasArg("wifi_password")) newCfg.wifi_password = server.arg("wifi_password");

  if (!wifiOnly) {
    if (server.hasArg("transport_mode")) {
      int tm = server.arg("transport_mode").toInt();
      if (tm >= 0 && tm <= 2) newCfg.transport_mode = (TransportMode)tm;
    }
    if (server.hasArg("protocol_version")) newCfg.protocol_version = server.arg("protocol_version").toInt();
    if (server.hasArg("inverter_model")) {
      const String model = server.arg("inverter_model");
      String profile = "identity_only";
      if (model == "legacy_map") profile = "deye_single_phase_hybrid_legacy_candidate";
      else if (model == "sg02lp1_am2" || model == "sg02lp1_am3" || model == "sg02lp1_family") profile = "deye_sg02lp1_family_candidate";
      else if (model == "sg04lp3_eu" || model == "sg05lp3_sm2") profile = "deye_sg04lp3_lv_readonly";
      else if (model != "unknown_model" && model != "sg01lp1_eu" && model != "sg03lp1_eu" &&
               model != "sg04lp1_sm1" && model != "sg04lp1_sm2" && model != "sg05lp1_eu" &&
               model != "sg06lp1_sm1" && model != "sg06lp1_sm2" && model != "sg01lp1_us" &&
               model != "sg04lp3_eu" && model != "sg05lp3_sm2" && model != "sg01hp3_am2" &&
               model != "sg02hp3_am3") {
        server.send(400, "text/plain; charset=utf-8", "Неизвестная модель инвертора"); return;
      }
      newCfg.inverter_model = model;
      newCfg.inverter_profile = profile;
    } else if (server.hasArg("inverter_profile")) {
      // Compatibility with clients posting the previous profile selector.
      String profile = server.arg("inverter_profile");
      if (profile == "deye_single_phase_hybrid_legacy_candidate" || profile == "deye_sg02lp1_family_candidate" || profile == "deye_sg04lp3_lv_readonly" || profile == "identity_only") {
        newCfg.inverter_profile = profile;
        newCfg.inverter_model = profile == "deye_sg02lp1_family_candidate" ? "sg02lp1_family"
                              : profile == "deye_sg04lp3_lv_readonly" ? "sg04lp3_eu"
                              : (profile == "identity_only" ? "unknown_model" : "legacy_map");
      } else { server.send(400, "text/plain; charset=utf-8", "Неизвестный профиль инвертора"); return; }
    }
    newCfg.inverter_auto = server.hasArg("inverter_auto");
    if (server.hasArg("inverter_ip")) {
      newCfg.inverter_ip = server.arg("inverter_ip");
      newCfg.inverter_ip.trim();
    }
    if (snSent) {
      uint32_t v = 0;
      if (!parseU32(snArg, v)) {
        Serial.printf("handleSave: bad sn '%s'\n", snArg.c_str());
        server.send(400, "text/plain; charset=utf-8", "Серийный номер: только цифры, от 1 до 4294967295");
        return;
      }
      newCfg.inverter_sn = v;
    }
    if (server.hasArg("logger_http_user")) newCfg.logger_http_user = server.arg("logger_http_user");
    if (server.hasArg("logger_http_pass") && server.arg("logger_http_pass").length() > 0) newCfg.logger_http_pass = server.arg("logger_http_pass");
    if (server.hasArg("modbus_slave_id")) newCfg.modbus_slave_id = server.arg("modbus_slave_id").toInt();
    if (server.hasArg("rs485_baud")) newCfg.rs485_baud = server.arg("rs485_baud").toInt();
    newCfg.ble_enabled = server.hasArg("ble_enabled");
    newCfg.ble_keep_connected = server.hasArg("ble_keep_connected");
    if (server.hasArg("ble_mac")) newCfg.ble_mac = server.arg("ble_mac");
    newCfg.read_only = server.hasArg("full_config") ? true : server.hasArg("read_only");
    if (!server.hasArg("full_config")) newCfg.local_lock = server.hasArg("local_lock");
    if (server.hasArg("power_scale")) {
      int ps = server.arg("power_scale").toInt();
      if (ps == 0 || ps == 1 || ps == 10) newCfg.power_scale = (uint8_t)ps;
    }

    if (server.hasArg("mqtt_server")) newCfg.mqtt_server = server.arg("mqtt_server");
    if (server.hasArg("mqtt_port")) newCfg.mqtt_port = server.arg("mqtt_port").toInt();
    if (server.hasArg("mqtt_use_tls")) newCfg.mqtt_use_tls = server.arg("mqtt_use_tls").toInt();
    if (server.hasArg("mqtt_client_id")) {
      String idArg = server.arg("mqtt_client_id");
      idArg.trim();
      // Пустое поле = сгенерировать заново из MAC-адреса
      newCfg.mqtt_client_id = idArg.isEmpty() ? config.generateDeviceId() : idArg;
    }
    if (server.hasArg("mqtt_username")) newCfg.mqtt_username = server.arg("mqtt_username");
    if (server.hasArg("mqtt_password")) newCfg.mqtt_password = server.arg("mqtt_password");
    if (server.hasArg("ingest_url")) {
      newCfg.ingest_url = server.arg("ingest_url");
      newCfg.ingest_url.trim();
    }
    if (server.hasArg("ingest_token")) {
      newCfg.ingest_token = server.arg("ingest_token");
      newCfg.ingest_token.trim();
    }
    if (!newCfg.ingest_url.isEmpty() &&
        !newCfg.ingest_url.startsWith("http://") &&
        !newCfg.ingest_url.startsWith("https://")) {
      server.send(400, "text/plain; charset=utf-8", "HTTP-приём: адрес должен начинаться с http:// или https://");
      return;
    }
    if (server.hasArg("ota_manifest_url")) {
      newCfg.ota_manifest_url = server.arg("ota_manifest_url");
      newCfg.ota_manifest_url.trim();
    }
    if (!newCfg.ota_manifest_url.isEmpty() &&
        !newCfg.ota_manifest_url.startsWith("http://") &&
        !newCfg.ota_manifest_url.startsWith("https://")) {
      server.send(400, "text/plain; charset=utf-8", "OTA: адрес манифеста должен начинаться с http:// или https://");
      return;
    }
    if (server.hasArg("poll_interval_sec")) newCfg.poll_interval_sec = server.arg("poll_interval_sec").toInt();
    if (server.hasArg("transport_timeout_ms")) newCfg.transport_timeout_ms = server.arg("transport_timeout_ms").toInt();
    if (server.hasArg("poll_cold_every")) newCfg.poll_cold_every = server.arg("poll_cold_every").toInt();
    if (server.hasArg("hostname")) {
      newCfg.hostname = server.arg("hostname");
      newCfg.hostname.trim();
    }
    if (server.hasArg("ap_always_on")) newCfg.ap_always_on = true;
    if (server.hasArg("fallback_ap")) newCfg.fallback_ap = true;
    if (server.hasArg("static_ip")) {
      newCfg.static_ip = server.arg("static_ip");
      newCfg.static_ip.trim();
    }
    if (server.hasArg("gateway")) {
      newCfg.gateway = server.arg("gateway");
      newCfg.gateway.trim();
    }
    if (server.hasArg("subnet")) {
      newCfg.subnet = server.arg("subnet");
      newCfg.subnet.trim();
    }
    if (server.hasArg("dns1")) {
      newCfg.dns1 = server.arg("dns1");
      newCfg.dns1.trim();
    }
    if (server.hasArg("web_username")) newCfg.web_username = server.arg("web_username");
    if (server.hasArg("web_password")) newCfg.web_password = server.arg("web_password");
    if (server.hasArg("link_secret")) {
      newCfg.link_secret = server.arg("link_secret");
      newCfg.link_secret.trim();
      if (newCfg.link_secret.length() > 64) {
        server.send(400, "text/plain; charset=utf-8", "Секрет подписи: не больше 64 символов");
        return;
      }
    }
    if (!server.hasArg("full_config")) newCfg.link_require_sig = server.hasArg("link_require_sig");
    if (!server.hasArg("full_config")) newCfg.mqtt_allow_insecure = server.hasArg("mqtt_allow_insecure");
    if (newCfg.link_require_sig && newCfg.link_secret.isEmpty()) {
      server.send(400, "text/plain; charset=utf-8", "Подпись включена, но секрет пуст: команды будут отклонены");
      return;
    }

    // Проверка по ИТОГОВЫМ значениям. SN может быть 0: прошивка возьмёт его
    // из ответа логгера (или из автопоиска), IP обязателен.
    if (newCfg.transport_mode == TRANSPORT_WIFI_SOLARMAN && newCfg.inverter_ip.isEmpty()) {
      Serial.println("handleSave: reject, solarman IP is empty");
      server.send(400, "text/plain; charset=utf-8", "Укажите IP логгера или найдите его кнопкой автопоиска");
      return;
    }
    if (newCfg.transport_timeout_ms < 500 || newCfg.transport_timeout_ms > 10000) {
      server.send(400, "text/plain; charset=utf-8", "Таймаут запроса: 500..10000 мс");
      return;
    }
    if (newCfg.poll_cold_every > 100) {
      server.send(400, "text/plain; charset=utf-8", "Холодный блок: 0 (авто) или 1..100 циклов");
      return;
    }
    if (!newCfg.static_ip.isEmpty()) {
      IPAddress ip, gw, mask;
      if (!ip.fromString(newCfg.static_ip) ||
          (!newCfg.gateway.isEmpty() && !gw.fromString(newCfg.gateway)) ||
          (!newCfg.subnet.isEmpty() && !mask.fromString(newCfg.subnet))) {
        server.send(400, "text/plain; charset=utf-8", "Проверьте статический IP, шлюз и маску");
        return;
      }
    }
  }

  Serial.printf("handleSave: transport_mode=%d ip='%s' sn=%u read_only=%d result=ok\n",
                (int)newCfg.transport_mode, newCfg.inverter_ip.c_str(), newCfg.inverter_sn, newCfg.read_only ? 1 : 0);

  if (config.save(newCfg)) {
    if (server.arg("format") == "json") {
      server.sendHeader("Cache-Control", "no-store");
      server.send(200, "application/json; charset=utf-8", "{\"ok\":true,\"restarting\":true}");
      server.client().flush();
      delay(900);
      ESP.restart();
      return;
    }
    server.send(200, "text/html; charset=utf-8",
      "<html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'></head>"
      "<body style='margin:0;padding:24px;background:#080d18;color:#edf3ff;font:16px system-ui'>"
      "<main style='max-width:520px;margin:0 auto;background:#111a2b;border:1px solid #263650;border-radius:16px;padding:24px'><h3>Сохранено. Перезагрузка через 2 секунды...</h3>"
      "<p>Через минуту откройте страницу устройства снова.</p></main></body></html>");
    server.client().flush();
    delay(1500);
    ESP.restart();
  } else {
    Serial.println("Config save failed!");
    server.send(400, "text/plain; charset=utf-8", "Ошибка сохранения конфига (проверьте SSID)");
  }
}
void WebServerManager::handleScan() {
  // Allow scan without auth during provisioning
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }
  
  int n = WiFi.scanNetworks(false, true);
  String json = "[";
  for (int i = 0; i < n; i++) {
    if (i > 0) json += ",";
    json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",";
    json += "\"rssi\":" + String(WiFi.RSSI(i)) + ",";
    json += "\"encryption\":" + String(WiFi.encryptionType(i)) + "}";
  }
  json += "]";
  server.send(200, "application/json", json);
}

void WebServerManager::handleReboot() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }
  
  server.send(200, "text/html; charset=utf-8", "<!doctype html><html lang='ru'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><meta name='theme-color' content='#080d18'><body style='margin:0;padding:32px;background:#080d18;color:#edf3ff;font:16px system-ui'><main style='max-width:640px;margin:auto;background:#111a2b;border:1px solid #263650;border-radius:16px;padding:24px'><h2>Перезагрузка…</h2><p>Плата перезапускается.</p></main></body></html>");
  delay(1000);
  ESP.restart();
}

void WebServerManager::handleApiConfig() {
  if (!configMode && !captivePortalActive && !authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }

  const Config c = config.get();
  StaticJsonDocument<1536> d;
  d["wifi_ssid"] = c.wifi_ssid;
  d["wifi_password_set"] = !c.wifi_password.isEmpty();
  d["hostname"] = c.hostname;
  d["transport_mode"] = (int)c.transport_mode;
  d["inverter_model"] = c.inverter_model;
  d["inverter_profile"] = c.inverter_profile;
  d["protocol_version"] = c.protocol_version;
  d["inverter_ip"] = c.inverter_ip;
  d["inverter_auto"] = c.inverter_auto;
  d["inverter_sn"] = c.inverter_sn;
  d["logger_http_user"] = c.logger_http_user;
  d["logger_http_pass_set"] = !c.logger_http_pass.isEmpty();  // password value is never exposed
  d["modbus_slave_id"] = c.modbus_slave_id;
  d["rs485_baud"] = c.rs485_baud;
  d["ble_enabled"] = c.ble_enabled;
  d["ble_stack_active"] = config.isBleStackActive();
  d["ble_mac"] = c.ble_mac;
  d["ble_keep_connected"] = c.ble_keep_connected;
  d["read_only"] = c.read_only;
  d["local_lock"] = c.local_lock;
  d["poll_interval_sec"] = c.poll_interval_sec;
  d["transport_timeout_ms"] = c.transport_timeout_ms;
  d["poll_cold_every"] = c.poll_cold_every;
  d["ingest_url"] = c.ingest_url;
  d["ota_manifest_url"] = c.ota_manifest_url;
  d["static_ip"] = c.static_ip;
  d["gateway"] = c.gateway;
  d["subnet"] = c.subnet;
  d["dns1"] = c.dns1;
  d["ap_always_on"] = c.ap_always_on;
  d["fallback_ap"] = c.fallback_ap;
  d["power_scale"] = c.power_scale;

  String json;
  serializeJson(d, json);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void WebServerManager::handleApiSettings() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }

  const String cached = SettingsCache::get();
  const uint32_t age = SettingsCache::ageMs();
  const bool available = (age != UINT32_MAX) && !cached.isEmpty();
  const Config c = config.get();

  String out;
  out.reserve(cached.length() + 192);
  out += "{\"available\":";
  out += available ? "true" : "false";
  out += ",\"age_sec\":";
  out += available ? String((long)(age / 1000)) : String(-1);
  out += ",\"read_only\":";
  out += c.read_only ? "true" : "false";
  out += ",\"local_lock\":";
  out += c.local_lock ? "true" : "false";
  out += ",\"writes_enabled\":";
  out += WriteGuard::writesEnabled(c.read_only, c.local_lock) ? "true" : "false";
  out += ",\"settings\":";
  out += available ? cached : String("null");
  out += "}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

void WebServerManager::handleApiSettingsRefresh() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }

  {
    extern IModbusTransport* getCurrentTransport();
    IModbusTransport* tr = getCurrentTransport();
    if (!tr || !tr->isConnected()) {
      server.send(503, "application/json", "{\"queued\":false,\"error\":\"Транспорт не подключён. Укажите IP и SN инвертора в разделе Инвертор / Транспорт / Опрос, сохраните и дождитесь подключения.\"}");
      return;
    }
  }
  String err;
  if (!enqueueReadSettings(err)) {
    server.send(409, "application/json", "{\"queued\":false,\"error\":\"" + err + "\"}");
    return;
  }
  server.send(202, "application/json", "{\"queued\":true}");
}

void WebServerManager::handleStatus() {
  // Pretty-printed diagnostics: keep enough room, a truncated body is invalid JSON.
  DynamicJsonDocument doc(12288);
  RuntimeStats::Snapshot st = RuntimeStats::get();
  const esp_partition_t* running = esp_ota_get_running_partition();

  doc["device_id"] = config.getMqttClientId();
  doc["fw_version"] = DEYE_HUB_VERSION;
  doc["build_sha"] = DEYE_BUILD_SHA;
  doc["free_sketch_kb"] = ESP.getFreeSketchSpace() / 1024;
  doc["wifi_connected"] = WiFi.isConnected();
  doc["ip"] = WiFi.localIP().toString();
  doc["hostname"] = config.getHostname().isEmpty() ? config.getMqttClientId() : config.getHostname();
  doc["rssi"] = WiFi.RSSI();
  doc["transport"] = (TransportMode)config.getTransportMode();
  doc["transport_name"] = st.transportName;
  doc["transport_connected"] = st.transportConnected;
  doc["transport_error"] = st.transportError;
  doc["inverter_ip"] = config.getInverterIP();
  DynamicJsonDocument autoDoc(6144);
  deserializeJson(autoDoc, loggerAutoConfigStatusJson());
  doc["autoconfig"].set(autoDoc.as<JsonObjectConst>());
  // Keep the two serial namespaces separate: the V5 header uses the logger SN,
  // while the inverter SN is read from the inverter's Modbus identity registers.
  const uint32_t loggerSn = st.transportSn ? st.transportSn : config.getInverterSN();
  doc["logger_sn"] = loggerSn ? loggerSn : 0;
  doc["configured_logger_sn"] = config.getInverterSN();
  const uint32_t inverterSn = deyeProtocol ? deyeProtocol->getInverterSN() : 0;
  if (inverterSn) doc["inverter_sn"] = inverterSn;
  else doc["inverter_sn"] = nullptr;
  if (deyeProtocol && !deyeProtocol->getSerial().isEmpty())
    doc["inverter_serial"] = deyeProtocol->getSerial();
  else
    doc["inverter_serial"] = nullptr;
  doc["poll_interval_sec"] = config.getPollIntervalSec();
  doc["transport_timeout_ms"] = config.getTransportTimeoutMs();
  doc["poll_cold_every"] = config.getPollColdEvery();
  doc["read_only"] = config.getReadOnly();
  doc["local_lock"] = config.getLocalLock();
  doc["writes_enabled"] = config.writesEnabled();
  doc["heap"] = ESP.getFreeHeap();
  doc["heap_internal"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  doc["heap_psram"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  doc["heap_min_internal"] = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
  doc["heap_largest_internal"] = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  doc["heap_psram_largest"] = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
  doc["psram_size"] = ESP.getPsramSize();
  doc["psram_found"] = ESP.getPsramSize() > 0;
  doc["alloc_extmem_threshold_bytes"] = 2048;
  doc["ble_enabled"] = config.getBleEnabled();
  doc["ble_stack_active"] = config.isBleStackActive();
  doc["uptime"] = millis() / 1000;
  doc["partition"] = running ? running->label : "?";
  doc["partition_name"] = slotName(running);
  doc["ota_state"] = st.otaState;
  doc["reboot_reason"] = st.rebootReason;
  doc["supervisor_reason"] = supervisorReason;
  doc["reboot_count_30min"] = rebootCount30min;

  uint32_t age = TelemetryCache::ageMs();
  doc["telemetry_available"] = age != UINT32_MAX;
  doc["telemetry_age_sec"] = (age == UINT32_MAX) ? -1 : (int)(age / 1000);

  // Wi-Fi quality
  int32_t rssi = WiFi.RSSI();
  const char* wifiQuality = "unknown";
  if (rssi >= -50) wifiQuality = "excellent";
  else if (rssi >= -60) wifiQuality = "good";
  else if (rssi >= -70) wifiQuality = "fair";
  else if (rssi >= -80) wifiQuality = "weak";
  else wifiQuality = "critical";
  doc["wifi_quality"] = wifiQuality;
  doc["wifi_reconnects"] = st.wifiReconnects;
  doc["wifi_last_disconnect_reason"] = st.wifiLastDisconnectReason;
  {
    extern IModbusTransport* getCurrentTransport();
    IModbusTransport* tr = getCurrentTransport();
    if (tr) {
      JsonObject sol = doc.createNestedObject("solarman");
      sol["timeouts"] = tr->getStatTimeouts();
      sol["late_dropped"] = tr->getStatLateDropped();
      sol["bad_replies"] = tr->getStatBadReplies();
      sol["reconnects"] = tr->getStatReconnects();
      sol["rtt_avg_ms"] = tr->getStatRttAvgMs();
      sol["rtt_max_ms"] = tr->getStatRttMaxMs();
      sol["stale_replies"] = tr->getStatStaleReplies();
      sol["wrong_serial"] = tr->getStatWrongSerial();
      sol["stale_distance_last"] = tr->getStatStaleDistanceLast();
      sol["late_reply_max_ms"] = tr->getStatLateReplyMaxMs();
      sol["contention_suspected"] = (tr->getStatLateDropped() > 5 || tr->getStatTimeouts() > 10 || tr->getStatRttMaxMs() > 2000);
    }
  }
  if (deyeProtocol) {
    doc["coarse_scale"] = deyeProtocol->getCoarseDivisor();
    doc["scale_confidence"] = deyeProtocol->getScaleConfidence();
  }

  JsonObject poll = doc.createNestedObject("poll");
  poll["cycles"] = st.cycleCount;
  poll["failures"] = st.failCount;
  poll["last_ok"] = st.lastOk;
  poll["last_partial"] = st.lastPartial;
  poll["blocks_ok"] = st.blocksOk;
  poll["blocks_total"] = st.blocksTotal;
  poll["last_cycle_ms"] = st.lastCycleMs;
  poll["max_cycle_ms"] = st.cycleMs;
  poll["last_error"] = st.lastError;

  JsonObject disc = doc.createNestedObject("discovery");
  disc["found"] = st.discoveryFound;
  disc["ip"] = st.discoveryIp;
  disc["sn"] = st.discoverySn;
  disc["error"] = st.discoveryError;

  JsonObject ing = doc.createNestedObject("ingest");
  ing["enabled"] = !config.getIngestUrl().isEmpty();
  ing["sent"] = st.ingestSent;
  ing["failed"] = st.ingestFailed;
  ing["spool"] = st.ingestSpool;
  ing["error"] = st.ingestError;

  String output;
  serializeJsonPretty(doc, output);
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", output);
}

void WebServerManager::handleApiDiscover() {
  if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
  uint32_t requestSn=0;
  String body=server.arg("plain");
  if(!body.isEmpty()) {
    StaticJsonDocument<192> request;
    if(deserializeJson(request,body)) {
      server.send(400,"application/json; charset=utf-8","{\"accepted\":false,\"message\":\"Некорректный JSON\"}"); return;
    }
    JsonVariantConst value=request["logger_sn"];
    if(!value.isNull()) {
      if(!value.is<const char*>()) {
        server.send(400,"application/json; charset=utf-8","{\"accepted\":false,\"message\":\"logger_sn должен быть строкой из цифр\"}"); return;
      }
      const char* raw=value.as<const char*>(); uint32_t parsed=0;
      if(raw && raw[0]=='\0') { requestSn=0; }
      else if(!raw || !autoconfig::validLoggerSn(raw,parsed)) {
        server.send(400,"application/json; charset=utf-8","{\"accepted\":false,\"message\":\"SN: только цифры, от 1 до 4294967295\"}"); return;
      }
      if(raw && raw[0]!='\0') requestSn=parsed;
    }
  }
  if (startLoggerAutoConfig(true,requestSn)) {
    server.send(202,"application/json; charset=utf-8","{\"accepted\":true,\"message\":\"Поиск TCP/8899 запущен.\"}"); return;
  }
  {
    String reason = "Поиск уже выполняется или временно недоступен";
    DynamicJsonDocument stDoc(4096);
    if (!deserializeJson(stDoc, loggerAutoConfigStatusJson())) {
      const char* le = stDoc["last_error"] | "";
      if (le && le[0]) reason = String(le);
    }
    String body = "{\"accepted\":false,\"message\":\"" + reason + "\"}";
    server.send(409, "application/json; charset=utf-8", body);
  }
}

void WebServerManager::handleApiDiscoverAll() {
  if (!configMode && !captivePortalActive && !authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", loggerAutoConfigStatusJson());
}

void WebServerManager::handleApiBleDiscover() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }

  if (!config.getBleEnabled() || !config.isBleStackActive()) {
    server.send(409, "application/json; charset=utf-8", "{\"error\":\"BLE отключён в настройках (ble_enabled=false)\",\"ble_enabled\":false}");
    return;
  }
  String mac, name;
  bool found = BleWibleTransport::discover(mac, name, 5000);

  StaticJsonDocument<256> doc;
  doc["found"] = found;
  doc["mac"] = mac;
  doc["name"] = name;
  doc["error"] = found ? "" : "no BLE logger found";

  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

void WebServerManager::handleApiBleScan() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }

  if (!config.getBleEnabled() || !config.isBleStackActive()) {
    server.send(409, "application/json; charset=utf-8", "{\"error\":\"BLE отключён в настройках (ble_enabled=false)\",\"ble_enabled\":false}");
    return;
  }
  std::vector<BleWibleTransport::BleDevice> devices;
  BleWibleTransport::scanDevices(devices, 5000);

  DynamicJsonDocument doc(4096);
  JsonArray arr = doc.to<JsonArray>();
  for (auto& d : devices) {
    JsonObject o = arr.createNestedObject();
    o["mac"] = d.mac;
    o["name"] = d.name;
    o["rssi"] = d.rssi;
  }
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

// GET /api/probe?ip=192.168.25.14[&port=8899] — one TCP connect, for diagnostics.
void WebServerManager::handleApiProbe() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }

  String ip = server.hasArg("ip") ? server.arg("ip") : config.getInverterIP();
  ip.trim();
  uint16_t port = 8899;
  if (server.hasArg("port")) {
    long p = server.arg("port").toInt();
    if (p > 0 && p <= 65535) port = (uint16_t)p;
  }
  LoggerDiscovery::ProbeResult r = LoggerDiscovery::probe(ip, port, 3000);

  StaticJsonDocument<256> doc;
  doc["ip"] = ip;
  doc["port"] = port;
  doc["ok"] = r.ok;
  doc["errno"] = r.err;
  doc["ms"] = r.ms;

  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

void WebServerManager::handleApiLive() {
  String cached = TelemetryCache::get();
  uint32_t age = TelemetryCache::ageMs();

  String out;
  out.reserve(cached.length() + 1600);
  out += "{\"age_ms\":";
  out += (age == UINT32_MAX) ? String(-1) : String((long)age);
  out += ",\"stale\":";
  out += (age == UINT32_MAX || age > 30000) ? "true" : "false";
  out += ",\"telemetry\":";
  out += cached.isEmpty() ? String("null") : cached;
  // Flat field names for the map card and the mobile shell. Missing values
  // stay null: a card field never becomes a made-up zero.
  out += ",\"fields\":";
  out += buildLiveFields(cached);
  out += "}";

  // Read-only telemetry for the local phone app (WebView origin differs).
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

// POST /api/force-read — trigger an immediate telemetry read cycle
void WebServerManager::handleApiForceRead() {
  if (!authenticate()) return;
  
  // Signal the poller task to do an immediate read
  extern bool requestImmediatePoll();
  bool ok = requestImmediatePoll();
  
  String out = "{\"success\":";
  out += ok ? "true" : "false";
  out += ",\"message\":\"";
  out += ok ? "Poll requested" : "Could not request poll";
  out += "\"}";
  
  server.sendHeader("Cache-Control", "no-store");
  server.send(ok ? 200 : 503, "application/json", out);
}

// GET /api/history[?points=240] — in-RAM chart data, one point per minute.
void WebServerManager::handleApiHistory() {
  uint16_t maxPoints = 240;
  if (server.hasArg("points")) {
    const long p = server.arg("points").toInt();
    if (p >= 2 && p <= HistoryBuffer::CAPACITY) maxPoints = (uint16_t)p;
  }

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", HistoryBuffer::json(maxPoints));
}

void WebServerManager::handleApiWrites() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", WriteGuard::journalJson());
}

void WebServerManager::handleApiWrite() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }
  if (!server.hasArg("addr") || !server.hasArg("value")) {
    server.send(400, "application/json", "{\"error\":\"addr and value are required\"}");
    return;
  }

  const uint16_t addr = (uint16_t)strtoul(server.arg("addr").c_str(), nullptr, 0);
  const uint16_t value = (uint16_t)strtoul(server.arg("value").c_str(), nullptr, 0);

  String err;
  if (!enqueueWriteRegister(addr, value, err)) {
    StaticJsonDocument<192> doc;
    doc["queued"] = false;
    doc["error"] = err;
    String out;
    serializeJson(doc, out);
    server.send(409, "application/json", out);
    return;
  }

  StaticJsonDocument<128> doc;
  doc["queued"] = true;
  doc["addr"] = addr;
  doc["value"] = value;
  String out;
  serializeJson(doc, out);
  server.send(202, "application/json", out);
}

void WebServerManager::handleApiRotateToken() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }

  char token[33];
  snprintf(token, sizeof(token), "%08lX%08lX%08lX%08lX",
           (unsigned long)esp_random(), (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random());

  Config c = config.get();
  c.ingest_token = token;
  if (!config.save(c)) {
    server.send(500, "application/json", "{\"error\":\"config save failed\"}");
    return;
  }

  StaticJsonDocument<128> doc;
  doc["token"] = token;
  doc["note"] = "обновите токен на сервере: старый перестанет приниматься после перезагрузки";
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

void WebServerManager::handleOtaStatus() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }

  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
  bool canSwitch = false;
  String runningVersion = DEYE_HUB_VERSION;  // Running partition always has our firmware version
  String nextVersion = "—";
  
  // Read version from the other partition
  if (next && next->address != (running ? running->address : 0)) {
    esp_app_desc_t desc;
    if (esp_ota_get_partition_description(next, &desc) == ESP_OK) {
      nextVersion = String(desc.version);
      canSwitch = true;
    }
  }

  StaticJsonDocument<512> doc;
  doc["running_label"] = running ? running->label : "?";
  doc["running_name"] = slotName(running);
  doc["running_address"] = running ? running->address : 0;
  doc["running_version"] = runningVersion;
  doc["next_label"] = next ? next->label : "?";
  doc["next_name"] = slotName(next);
  doc["next_address"] = next ? next->address : 0;
  doc["next_version"] = nextVersion;
  doc["can_switch"] = canSwitch;
  doc["fw_version"] = DEYE_HUB_VERSION;
  doc["free_sketch_kb"] = ESP.getFreeSketchSpace() / 1024;
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

// Boot from the other OTA slot. Used to roll back an image that still boots
// but behaves badly. The slot must hold a readable image.
void WebServerManager::handleOtaSwitch() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }

  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
  if (!next || (running && next->address == running->address)) {
    server.send(400, "application/json; charset=utf-8", "{\"error\":\"нет другого раздела\"}");
    return;
  }

  esp_app_desc_t desc;
  if (esp_ota_get_partition_description(next, &desc) != ESP_OK) {
    server.send(409, "application/json; charset=utf-8", "{\"error\":\"в другом разделе нет прошивки\"}");
    return;
  }

  esp_err_t err = esp_ota_set_boot_partition(next);
  if (err != ESP_OK) {
    server.send(500, "application/json; charset=utf-8", "{\"error\":\"не удалось переключить раздел\"}");
    return;
  }

  Serial.printf("OTA: boot partition switched to %s (%s)\n", slotName(next), next->label);
  server.send(200, "application/json; charset=utf-8",
              String("{\"ok\":true,\"switched_to\":\"") + next->label +
                  "\",\"switched_to_name\":\"" + slotName(next) + "\"}");
  delay(500);
  ESP.restart();
}

void WebServerManager::handleOTA() {
  if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
  server.sendHeader("Location", "/#firmware");
  server.send(302, "text/plain", "");
}

void WebServerManager::handleOTAUpload() {
  HTTPUpload& upload = server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    setLoggerAutoConfigOtaBusy(true);
    otaSuccess = false;
    otaFailed = false;
    otaError = "";
    otaWritten = 0;
    otaTargetAddress = 0;
    otaSlotSize = 0;

    // Auth is checked here too: the upload callback runs before handleOTAResult().
    if (!server.authenticate(config.get().web_username.c_str(), config.get().web_password.c_str())) {
      otaFailed = true;
      otaError = "Требуется авторизация";
      Serial.println("OTA: rejected, no auth");
      return;
    }

    Serial.printf("OTA: start '%s', %u bytes\n", upload.filename.c_str(), (unsigned)upload.totalSize);
    if (!upload.filename.endsWith(".bin")) {
      otaFailed = true;
      otaError = "Нужен файл прошивки .bin";
      return;
    }
    const esp_partition_t* target = esp_ota_get_next_update_partition(nullptr);
    if (!target) {
      otaFailed = true;
      otaError = "В таблице разделов нет свободного OTA-слота";
      return;
    }

    otaSlotSize = ESP.getFreeSketchSpace();
    if (otaSlotSize == 0) {
      otaFailed = true;
      otaError = "Не удалось определить размер OTA-слота";
      return;
    }
    otaTargetAddress = target->address;
    Serial.printf("OTA: target=%s address=0x%x slot=%u; waiting for multipart file length\n",
                  target->label, (unsigned)target->address, (unsigned)otaSlotSize);
    // ESP32 WebServer reports upload.totalSize == 0 at UPLOAD_FILE_START.
    // The final file size is only known in UPLOAD_FILE_END, so reserve the
    // inactive slot here and independently verify the final byte count below.
    if (!Update.begin(otaSlotSize, U_FLASH)) {
      otaFailed = true;
      otaError = String("Не удалось начать обновление: ") + Update.errorString();
      Serial.printf("OTA: Update.begin(%u) failed: %s\n", (unsigned)otaSlotSize, Update.errorString());
      return;
    }
    return;
  }

  if (upload.status == UPLOAD_FILE_WRITE) {
    if (otaFailed) return;
    size_t written = Update.write(upload.buf, upload.currentSize);
    if (written != upload.currentSize) {
      otaFailed = true;
      otaError = String("Ошибка записи во флеш: ") + Update.errorString();
      Update.abort();
      Serial.printf("OTA: write failed at %u: %s\n", (unsigned)otaWritten, Update.errorString());
      return;
    }
    otaWritten += written;
    if (otaWritten % (64 * 1024) < upload.currentSize) {
      Serial.printf("OTA: %u KB\n", (unsigned)(otaWritten / 1024));
    }
    return;
  }

  if (upload.status == UPLOAD_FILE_END) {
    if (otaFailed) return;
    // The multipart parser updates totalSize before issuing UPLOAD_FILE_END.
    const uint32_t receivedSize = static_cast<uint32_t>(upload.totalSize);
    if (otaWritten != receivedSize) {
      otaFailed = true;
      otaError = "Размер принятого файла не совпадает: " +
                 String((unsigned)otaWritten) + " / " + String((unsigned)receivedSize) + " байт";
      Update.abort();
      Serial.printf("OTA: incomplete upload: written=%u multipart=%u bytes\n",
                    (unsigned)otaWritten, (unsigned)receivedSize);
      return;
    }
    const ota::UploadSizeReject sizeCheck = ota::validateUploadSize(receivedSize, otaSlotSize);
    if (sizeCheck != ota::UploadSizeReject::None) {
      otaFailed = true;
      otaError = sizeCheck == ota::UploadSizeReject::TooLarge
                     ? "Файл больше OTA-слота"
                     : "Некорректный размер OTA-файла или слота";
      Update.abort();
      Serial.printf("OTA: final size rejected: image=%u slot=%u\n",
                    (unsigned)receivedSize, (unsigned)otaSlotSize);
      return;
    }
    // Update.begin() had to reserve the slot because WebServer only exposes
    // the real multipart file size at END. evenIfRemaining is safe only after
    // the independent exact byte-count check above.
    if (!Update.end(true)) {
      otaFailed = true;
      otaError = String("Не удалось завершить проверку OTA-образа: ") + Update.errorString();
      Serial.printf("OTA: Update.end failed after exact byte check: %s\n", Update.errorString());
      return;
    }
    const esp_partition_t* boot = esp_ota_get_boot_partition();
    if (!boot || boot->address != otaTargetAddress) {
      otaFailed = true;
      otaError = "Загрузочный раздел не совпал с разделом записанной прошивки";
      esp_ota_set_boot_partition(esp_ota_get_running_partition());
      Serial.printf("OTA: boot target mismatch, expected=0x%x actual=0x%x; restored running slot\n",
                    (unsigned)otaTargetAddress, (unsigned)(boot ? boot->address : 0));
      return;
    }
    otaSuccess = true;
    Serial.printf("OTA: verified image %u bytes; next boot=%s address=0x%x\n",
                  (unsigned)receivedSize, boot->label, (unsigned)boot->address);
    return;
  }

  if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    otaFailed = true;
    otaError = "Загрузка прервана";
    Serial.println("OTA: upload aborted; running partition left unchanged");
  }
}

void WebServerManager::handleOTAResult() {
  if (!server.authenticate(config.get().web_username.c_str(), config.get().web_password.c_str())) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }

  if (otaSuccess && !otaFailed) {
    server.send(200, "text/html; charset=utf-8",
      "<html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'></head>"
      "<body style='margin:0;padding:24px;background:#080d18;color:#edf3ff;font:16px system-ui'><main style='max-width:520px;margin:auto;background:#111a2b;border:1px solid #263650;border-radius:16px;padding:24px'>"
      "<h3>Прошивка проверена и записана</h3><p>Устройство перезагружается и загрузится с нового слота. Через 20–30 секунд откройте Portal снова.</p></main></body></html>");
    server.client().flush();
    delay(1200);
    ESP.restart();
    return;
  }

  setLoggerAutoConfigOtaBusy(false);
  String msg = otaError.isEmpty() ? String("Обновление не удалось") : otaError;
  server.send(400, "text/plain; charset=utf-8", msg);
}

// Reads the configured manifest and reports what the device would install.
void WebServerManager::handleApiOtaCheck() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }

  String message;
  String error;
  const bool ok = otaCheckNow(message, error);

  StaticJsonDocument<512> doc;
  doc["ok"] = ok;
  doc["current_version"] = DEYE_HUB_VERSION;
  doc["message"] = message;
  if (!error.isEmpty()) doc["error"] = error;

  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(ok ? 200 : 409, "application/json; charset=utf-8", out);
}

// Check, download and install in one step. The response is sent before the
// restart so the caller sees the result.
void WebServerManager::handleApiOtaApply() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }

  String error;
  setLoggerAutoConfigOtaBusy(true);
  const bool ok = otaApplyUpdate(error);
  if (!ok) {
    setLoggerAutoConfigOtaBusy(false);
    StaticJsonDocument<192> doc;
    doc["ok"] = false;
    doc["error"] = error.isEmpty() ? String("update failed") : error;
    String out;
    serializeJson(doc, out);
    server.send(400, "application/json; charset=utf-8", out);
    return;
  }

  server.send(200, "application/json; charset=utf-8",
              "{\"ok\":true,\"message\":\"installed, restarting\"}");
  server.client().flush();
  delay(1200);
  ESP.restart();
}

// Backup access point state: active, SSID, failure streak.
void WebServerManager::handleApiApStatus() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", fallbackApStatusJson());
}

// Keeps the AP up for one 10-minute window even when Wi-Fi is fine.
void WebServerManager::handleApiApRecover() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }
  fallbackApRecover();
  server.send(202, "application/json; charset=utf-8",
              "{\"ok\":true,\"message\":\"access point stays on for 10 minutes\"}");
}

void WebServerManager::handleNotFound() {
  if (captivePortalActive) {
    // Redirect all requests to root for captive portal
    server.sendHeader("Location", "/");
    server.send(302);
  } else {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
    server.send(404, "text/html; charset=utf-8",
      "<!doctype html><html lang='ru'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><meta name='theme-color' content='#080d18'>"
      "<body style='margin:0;padding:28px;background:#080d18;color:#edf3ff;font:15px system-ui'><main style='max-width:760px;margin:auto;background:#111a2b;border:1px solid #263650;border-radius:16px;padding:24px'>"
      "<h2>Страница не найдена</h2><p style='color:#91a2bd'>Запрошенный адрес отсутствует. Перейдите в нужный раздел Deye Hub.</p>"
      "<nav style='display:flex;gap:12px;flex-wrap:wrap'><a style='color:#f5b942' href='/'>Обзор</a><a style='color:#f5b942' href='/#wifi'>Wi-Fi</a><a style='color:#f5b942' href='/#cloud'>Облако</a><a style='color:#f5b942' href='/#firmware'>Прошивка</a><a style='color:#f5b942' href='/#security'>Безопасность</a><a style='color:#f5b942' href='/#diagnostics'>Диагностика</a></nav></main></body></html>");
  }
}

bool WebServerManager::authenticate() {
  if (!server.authenticate(config.get().web_username.c_str(), config.get().web_password.c_str())) {
    return false;
  }
  return true;
}
void WebServerManager::handleApiRegisters() {
  DynamicJsonDocument doc(32768);
  JsonArray arr = doc.to<JsonArray>();
  for (size_t i = 0; i < RegisterMap::REGISTER_COUNT; i++) {
    const RegDescriptor* d = &RegisterMap::REGISTERS[i];
    JsonObject o = arr.createNestedObject();
    o["addr"] = d->addr;
    o["name"] = d->name;
    if (d->appField) o["app_field"] = d->appField;
    o["type"] = d->type;
    o["scale"] = d->scale;
    if (d->unit && d->unit[0]) o["unit"] = d->unit;
    o["access"] = d->access;
    if (d->access != REG_READ) {
      o["min"] = d->minVal;
      o["max"] = d->maxVal;
    }
    o["category"] = d->category;
  }
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

// Diagnostic register scanner API handlers
void WebServerManager::handleApiDiagnosticScan() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }
  
  extern RegisterScanner registerScanner;
  const auto& state = registerScanner.getState();
  
  DynamicJsonDocument doc(16384);
  doc["running"] = state.running;
  doc["stop_requested"] = state.stopRequested;
  doc["current_index"] = state.currentIndex;
  doc["total_registers"] = state.totalRegisters;
  doc["success_count"] = state.successCount;
  doc["fail_count"] = state.failCount;
  doc["link_unhealthy"] = state.linkUnhealthy;
  doc["verify_pass"] = state.verifyPass;
  doc["stable_count"] = state.stableCount;
  doc["unstable_count"] = state.unstableCount;
  doc["skipped_count"] = state.skippedCount;
  
  JsonArray results = doc.createNestedArray("results");
  for (size_t i = 0; state.results && i < state.currentIndex; i++) {
    const auto& r = state.results[i];
    JsonObject o = results.createNestedObject();
    o["addr"] = String(r.addr, HEX);
    o["addr_dec"] = r.addr;
    o["name"] = r.name;
    o["success"] = r.success;
    if (r.skipped) {
      o["skipped"] = true;
      o["error"] = r.error;
    } else if (r.success) {
      o["raw"] = r.rawValue[0];
      if (r.count > 1) {
        JsonArray rawArr = o.createNestedArray("raw_values");
        for (uint8_t j = 0; j < r.count; j++) {
          rawArr.add(r.rawValue[j]);
        }
      }
      if (!isnan(r.scaledValue)) {
        o["value"] = r.scaledValue;
      }
      if (!isnan(r.calculatedValue)) {
        o["calculated"] = r.calculatedValue;
      }
      if (r.unit && r.unit[0]) o["unit"] = r.unit;
      if (r.formula && r.formula[0]) o["formula"] = r.formula;
      if (r.category && r.category[0]) o["category"] = r.category;
      if (r.unstable) o["unstable"] = true;
      if (r.suspect) o["suspect"] = true;
      if (r.addr == 0x0003) {
        char asciiBuf[32];
        RegisterDecode::asciiU16(r.rawValue, r.count, asciiBuf, sizeof(asciiBuf));
        o["ascii"] = asciiBuf;
      }
    } else {
      o["error"] = r.error;
    }
    o["timestamp"] = r.timestamp;
  }
  
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", out);
}

void WebServerManager::handleApiDiagnosticScanStart() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }
  
  extern RegisterScanner registerScanner;
  extern IModbusTransport* getCurrentTransport();
  
  IModbusTransport* transport = getCurrentTransport();
  // Start gates are reported back (values included) and logged: a rejected
  // start must never look like "nothing happened" in the portal.
  if (!transport || !transport->isConnected()) {
    RuntimeStats::noteLog("RegisterScanner start rejected: transport not connected");
    server.send(409, "application/json", "{\"error\":\"Транспорт не подключён — дождитесь связи с инвертором и повторите\",\"transport_connected\":false}");
    return;
  }
  const int rssi = WiFi.RSSI();
  if (rssi < -85) {
    { String _l = "RegisterScanner start rejected: Wi-Fi RSSI " + String(rssi) + " dBm (< -85)"; RuntimeStats::noteLog(_l.c_str()); }
    server.send(503, "application/json", "{\"error\":\"Wi-Fi сигнал слишком слабый для сканирования (RSSI " + String(rssi) + " dBm)\",\"rssi\":" + String(rssi) + "}");
    return;
  }
  // Results buffer lives in PSRAM (ps_malloc in start()); internal heap only
  // carries result Strings and JSON docs, so the floor is a critical-low
  // guard, not the old 30 KB pre-check that blocked scans on healthy boards.
  const uint32_t freeHeap = ESP.getFreeHeap();
  if (freeHeap < 10000) {
    { String _l = "RegisterScanner start rejected: internal heap " + String(freeHeap) + " B (< 10000)"; RuntimeStats::noteLog(_l.c_str()); }
    server.send(503, "application/json", "{\"error\":\"Мало внутренней памяти для сканирования (heap " + String(freeHeap) + ")\",\"free_heap\":" + String(freeHeap) + "}");
    return;
  }
  String scanModel = server.hasArg("model") ? server.arg("model") : String("auto");
  if (scanModel == "auto") {
    const String m = config.getInverterModel();
    scanModel = (m == "sg04lp3_eu" || m == "sg05lp3_sm2") ? "lp3" : "lp1";
  }
  registerScanner.setScanModel(scanModel);
  registerScanner.begin(transport);
  if (!registerScanner.start()) {
    RuntimeStats::noteLog("RegisterScanner start rejected: no memory for results buffer");
    server.send(503, "application/json", "{\"error\":\"Нет памяти под результаты сканирования\",\"free_heap\":" + String(freeHeap) + "}");
    return;
  }
  server.send(200, "application/json", "{\"started\":true,\"free_heap\":" + String(freeHeap) + ",\"rssi\":" + String(rssi) + "}");
}

void WebServerManager::handleApiDiagnosticScanStop() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }
  
  extern RegisterScanner registerScanner;
  registerScanner.stop();
  
  server.send(200, "application/json", "{\"stopped\":true}");
}

void WebServerManager::handleApiDiagnosticScanExport() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }
  
  extern RegisterScanner registerScanner;
  const auto& state = registerScanner.getState();
  
  String format = server.arg("format");
  if (format != "csv" && format != "json") format = "csv";
  
  if (format == "json") {
    DynamicJsonDocument doc(32768);
    JsonArray arr = doc.to<JsonArray>();
    for (size_t i = 0; state.results && i < state.currentIndex; i++) {
      const auto& r = state.results[i];
      JsonObject o = arr.createNestedObject();
      o["addr"] = String(r.addr, HEX);
      o["addr_dec"] = r.addr;
      o["name"] = r.name;
      o["raw"] = r.rawValue[0];
      if (r.count > 1) {
        JsonArray rawArr = o.createNestedArray("raw_values");
        for (uint8_t j = 0; j < r.count; j++) {
          rawArr.add(r.rawValue[j]);
        }
      }
      o["scaled"] = r.scaledValue;
      o["calculated"] = r.calculatedValue;
      o["unit"] = r.unit ? r.unit : "";
      o["formula"] = r.formula ? r.formula : "";
      o["category"] = r.category ? r.category : "";
      o["timestamp"] = r.timestamp;
      o["status"] = r.skipped ? "skipped" : (r.success ? "ok" : "fail");
      o["suspect"] = r.suspect;
      o["skipped"] = r.skipped;
      if (!r.success) o["error"] = r.error;
      if (r.addr == 0x0003 && r.success) {
        char asciiBuf[32];
        RegisterDecode::asciiU16(r.rawValue, r.count, asciiBuf, sizeof(asciiBuf));
        o["ascii"] = asciiBuf;
      }
    }
    String out;
    serializeJson(doc, out);
    server.sendHeader("Content-Disposition", "attachment; filename=register_scan.json");
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", out);
  } else {
    // CSV format
    String csv = "addr_hex,addr_dec,name,raw,raw_values,scaled,calculated,unit,formula,category,timestamp,status,suspect,error\n";
    for (size_t i = 0; state.results && i < state.currentIndex; i++) {
      const auto& r = state.results[i];
      String rawVals = String(r.rawValue[0]);
      for (uint8_t j = 1; j < r.count; j++) {
        rawVals += ";" + String(r.rawValue[j]);
      }
      csv += "0x" + String(r.addr, HEX) + ",";
      csv += String(r.addr) + ",";
      csv += String(r.name) + ",";
      csv += String(r.rawValue[0]) + ",";
      csv += "\"" + rawVals + "\",";
      csv += String(r.scaledValue, 3) + ",";
      csv += String(r.calculatedValue, 3) + ",";
      csv += String(r.unit ? r.unit : "") + ",";
      csv += "\"" + String(r.formula ? r.formula : "") + "\",";
      csv += String(r.category ? r.category : "") + ",";
      csv += String(r.timestamp) + "," + (r.skipped ? "skipped" : (r.success ? "ok" : "fail")) + "," + (r.suspect ? "1" : "0") + "," + r.error + "\n";
    }
    server.sendHeader("Content-Disposition", "attachment; filename=register_scan.csv");
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/csv; charset=utf-8", csv);
  }
}

void WebServerManager::handleApiDiagnosticScanVerify() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
  }
  extern RegisterScanner registerScanner;
  extern IModbusTransport* getCurrentTransport();
  IModbusTransport* transport = getCurrentTransport();
  if (!transport || !transport->isConnected()) {
    server.send(409, "application/json", "{\"error\":\"Transport not connected\"}");
    return;
  }
  registerScanner.begin(transport);
  registerScanner.startVerify();
  if (!registerScanner.isRunning()) {
    RuntimeStats::noteLog("RegisterScanner verify rejected: scan not running (no memory?)");
    server.send(503, "application/json", "{\"error\":\"Не удалось запустить проверку: нет памяти под результаты\"}");
    return;
  }
  server.send(200, "application/json", "{\"verify_started\":true}");
}

void WebServerManager::handleApiDiagnosticReport() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
  }
  extern RegisterScanner registerScanner;
  const auto& state = registerScanner.getState();
  DynamicJsonDocument doc(8192);
  doc["fw_version"] = DEYE_HUB_VERSION;
  doc["rssi"] = WiFi.RSSI();
  doc["heap_internal"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  doc["note"] = "candidate only; profile is never auto-switched (read-only)";
  doc["scanned"] = state.currentIndex;
  doc["success"] = state.successCount;
  auto findVal = [&](uint16_t addr, float& out) -> bool {
    if (!state.results) return false;
    for (size_t i = 0; i < state.currentIndex; i++) {
      const auto& r = state.results[i];
      if (r.addr == addr && r.success) {
        out = isnan(r.calculatedValue) ? r.scaledValue : r.calculatedValue;
        return !isnan(out);
      }
    }
    return false;
  };
  struct Anchor { uint16_t addr; const char* name; float lo, hi; };
  const Anchor lp1[] = {{0x0096,"grid_voltage_v",150,280},{0x004F,"grid_freq_hz",45,65},{0x00B8,"battery_soc",0,100},{0x00B7,"battery_voltage_v",40,65},{0x006D,"pv1_v",10,600},{0x006F,"pv2_v",10,600}};
  const Anchor lp3[] = {{0x0256,"grid_l1_v",150,280},{0x0257,"grid_l2_v",150,280},{0x0258,"grid_l3_v",150,280},{0x024B,"battery_voltage_v",40,65},{0x024C,"battery_soc",0,100}};
  JsonArray cands = doc.createNestedArray("candidates");
  auto scoreIn = [&](const char* profile, const Anchor* anchors, size_t n) {
    JsonObject o = cands.createNestedObject();
    o["profile"] = profile;
    JsonArray ev = o.createNestedArray("evidence");
    size_t okc = 0;
    for (size_t i = 0; i < n; i++) {
      float v = NAN;
      bool has = findVal(anchors[i].addr, v);
      bool plausible = has && v >= anchors[i].lo && v <= anchors[i].hi;
      if (plausible) okc++;
      JsonObject e = ev.createNestedObject();
      e["reg"] = anchors[i].name;
      e["addr"] = String(anchors[i].addr, HEX);
      e["status"] = !has ? "absent" : (plausible ? "plausible" : "implausible");
      if (has) e["value"] = v;
    }
    o["anchors_ok"] = okc;
    o["anchors_total"] = n;
    o["score"] = n ? (float)okc / (float)n : 0.0f;
  };
  scoreIn("LP1", lp1, sizeof(lp1)/sizeof(lp1[0]));
  scoreIn("LP3", lp3, sizeof(lp3)/sizeof(lp3[0]));
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", out);
}

void WebServerManager::handleApiLog() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) { server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return; }
  }
  String out = "{\"lines\":" + RuntimeStats::getLogJson() + "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", out);
}
