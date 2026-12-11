#include "WebServer.h"
#include "PortalPage.h"
#include "QrCodeJs.h"
#include <Update.h>
#include <esp_ota_ops.h>
#include "../ota/OtaPolicy.h"
#include "version.h"
#include "../protocol/TelemetryCache.h"
#include "../protocol/SettingsCache.h"
#include "../network/LoggerDiscovery.h"
#include "../../include/LoggerDiscoveryPolicy.h"
#include "../network/DiscoveryGate.h"
#include "../diag/RuntimeStats.h"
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
const char WebServerManager::CLOUD_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html><html lang="ru"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Deye Hub — Облачные сервисы</title>
<style>
*{box-sizing:border-box}body{margin:0;padding:22px;background:#070b14;color:#f8fafc;font-family:Inter,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif}
.wrap{max-width:760px;margin:auto}.top,.card{background:#0f1726;border:1px solid #24324d;border-radius:16px;padding:20px;margin-bottom:14px}
h1{font-size:1.45rem;margin:0 0 7px}.muted,.help{color:#94a3b8;font-size:.9rem;line-height:1.5}.head{display:flex;justify-content:space-between;gap:12px;align-items:center}
a{color:#7dd3fc;text-decoration:none}.pill{border:1px solid #334155;border-radius:99px;padding:6px 10px;font-size:.8rem;color:#cbd5e1}
h2{font-size:1rem;margin:0 0 15px;color:#e2e8f0}.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.field{margin-bottom:13px}label{display:block;font-size:.88rem;font-weight:650;margin-bottom:6px;color:#dbeafe}
input,select,textarea{width:100%;background:#070d19;color:#f8fafc;border:1px solid #334155;border-radius:9px;padding:11px;font:inherit;min-width:0}
textarea{min-height:150px;font-family:ui-monospace,monospace;font-size:.82rem;resize:vertical}
input:focus,select:focus,textarea:focus{outline:2px solid #3b82f6;border-color:transparent}
button{border:0;border-radius:10px;background:#2563eb;color:white;padding:12px 16px;font-weight:700;font-size:.92rem;cursor:pointer}
button.secondary{background:#1e293b;border:1px solid #334155;color:#e2e8f0}button:disabled{opacity:.5;cursor:wait}
.actions{display:flex;gap:10px;flex-wrap:wrap}.status{padding:12px;border-radius:10px;background:#111c2e;border:1px solid #334155;margin-top:12px;line-height:1.5}
.status.good{border-color:#166534;color:#bbf7d0}.status.bad{border-color:#991b1b;color:#fecaca}
.topics{display:grid;grid-template-columns:1fr 1fr;gap:8px}.topic{background:#091321;border:1px solid #1e293b;padding:10px;border-radius:9px;font: .8rem ui-monospace,monospace;overflow-wrap:anywhere}
.warn{color:#fbbf24}.foot{font-size:.82rem;color:#94a3b8;line-height:1.5}
@media(max-width:560px){body{padding:12px}.grid,.topics{grid-template-columns:1fr}.head{align-items:flex-start;flex-direction:column}}
</style></head><body><main class="wrap">
<header class="top"><div class="head"><div><h1>Облачные сервисы</h1><div class="muted">MQTT · EMQX Cloud · защищённое подключение Deye Hub</div></div><span class="pill">Deye Hub</span></div>
<p class="muted">Устройство публикует телеметрию в MQTT-брокер и принимает команды по отдельным топикам. Настройки сохраняются во внутренней памяти устройства.</p>
<div class="actions"><a href="/">← Главная</a><a href="/config">Все настройки</a></div></header>

<form id="cloudForm" class="card">
<h2>1. Параметры MQTT-брокера</h2>
<div class="field"><label for="mqtt_server">Адрес брокера (Host)</label><input id="mqtt_server" name="mqtt_server" required placeholder="xxxxxxxx.emqxsl.com" autocomplete="url"></div>
<div class="grid">
<div class="field"><label for="mqtt_port">Порт</label><input id="mqtt_port" name="mqtt_port" type="number" min="1" max="65535" value="8883" required></div>
<div class="field"><label for="mqtt_use_tls">Шифрование соединения</label><select id="mqtt_use_tls" name="mqtt_use_tls"><option value="1">TLS/SSL — рекомендуется</option><option value="0">Обычный TCP — без шифрования</option></select></div>
</div>
<div class="field"><label for="mqtt_client_id">Client ID</label><input id="mqtt_client_id" name="mqtt_client_id" required placeholder="deye-XXXXXX"><div class="help">Должен быть уникальным в рамках брокера. По умолчанию используется ID устройства.</div></div>
<div class="grid">
<div class="field"><label for="mqtt_username">Username</label><input id="mqtt_username" name="mqtt_username" autocomplete="username"></div>
<div class="field"><label for="mqtt_password">Password</label><input id="mqtt_password" name="mqtt_password" type="password" autocomplete="new-password" placeholder="Оставьте пустым, чтобы сохранить текущий"><div class="help">Пароль не возвращается в браузер. Пустое поле не меняет сохранённый пароль.</div></div>
</div>
<div class="field"><label><input style="width:auto" type="checkbox" name="clear_password" value="1"> Очистить сохранённый пароль</label></div>
<div class="field"><label><input style="width:auto" type="checkbox" name="mqtt_allow_insecure" value="1"> Разрешить TLS без проверки сертификата (небезопасно, только диагностика)</label></div>
<div class="help">Для EMQX Serverless используйте TLS-порт 8883 и CA-сертификат из Overview вашей deployment. Для Dedicated Flex/BYOC укажите TLS-порт из Overview.</div>

<h2 style="margin-top:24px">2. Сертификат CA для TLS</h2>
<div class="field"><label for="ca_pem">PEM-сертификат центра сертификации</label><textarea id="ca_pem" name="ca_pem" spellcheck="false" placeholder="-----BEGIN CERTIFICATE-----&#10;...&#10;-----END CERTIFICATE-----"></textarea><div class="help" id="caState">Если сертификат уже загружен, пустое поле оставит его без изменений. Вставьте CA PEM, скачанный из EMQX Cloud.</div></div>
<div class="field"><label><input style="width:auto" type="checkbox" name="clear_ca" value="1"> Удалить сохранённый CA-сертификат</label></div>

<div class="actions"><button id="saveBtn" type="submit">Сохранить и перезагрузить</button><button class="secondary" id="refreshBtn" type="button">Обновить состояние</button></div>
<div id="result" class="status" role="status">Загрузка состояния...</div>
</form>

<section class="card" id="qrCard"><h2>3. Подключение телефона по QR</h2>
<p class="muted">После подключения Deye Hub к MQTT-брокеру можно безопасно передать параметры в мобильное приложение. QR содержит логин и пароль брокера — показывайте его только доверенному телефону.</p>
<button id="qrBtn" type="button" disabled>Сформировать QR-код для телефона</button>
<div id="qrBox" hidden style="margin-top:16px;text-align:center"><div id="qrCanvas" style="display:inline-block;background:#fff;padding:12px;border-radius:12px"></div><p class="help">Откройте в приложении Deye Hub режим «Сервер MQTT» и нажмите «Сканировать QR».</p><button id="qrHide" type="button" class="secondary">Скрыть QR-код</button></div>
<p id="qrStatus" class="help" role="status">QR станет доступен после успешного подключения MQTT.</p></section>

<section class="card"><h2>4. MQTT-топики Deye Hub</h2>
<p class="muted">Топики формируются автоматически от Client ID. Их имена фиксированы текущей прошивкой.</p>
<div class="topics">
<div class="topic" id="t-telemetry">deye/{client_id}/telemetry</div><div class="topic" id="t-status">deye/{client_id}/status</div>
<div class="topic" id="t-settings">deye/{client_id}/settings</div><div class="topic" id="t-ack">deye/{client_id}/cmd_ack</div>
<div class="topic" id="t-cmd">Подписка: deye/{client_id}/cmd</div><div class="topic" id="t-config">Подписка: deye/{client_id}/config</div>
</div>
</section>
<section class="card"><h2>4. Состояние соединения</h2><div id="connection" class="status">Проверка...</div><p class="foot">После сохранения устройство перезагрузится и подключится к брокеру. Успешное подключение подтверждается статусом MQTT Connected. Если TLS включён, но CA отсутствует или не загружен, соединение не запускается, если отдельно не разрешён небезопасный режим.</p></section>
<p class="foot">Справка EMQX: <a href="https://docs.emqx.com/en/cloud/latest/connect_to_deployments/esp8266.html" target="_blank" rel="noopener">Connect with ESP8266 / MQTT TLS</a>. Для Serverless EMQX Cloud обязательны TLS и CA-сертификат.</p>
</main>
<!-- QR_LIBRARY -->
<script>
(function(){
const C=window.CLOUD_CONFIG||{};
const $=id=>document.getElementById(id);
['mqtt_server','mqtt_port','mqtt_use_tls','mqtt_client_id','mqtt_username'].forEach(k=>{if($(k)&&C[k]!==undefined)$(k).value=C[k];});
if(C.mqtt_allow_insecure!==undefined)document.querySelector('[name=mqtt_allow_insecure]').checked=!!C.mqtt_allow_insecure;
function topics(){const id=$('mqtt_client_id').value.trim()||'DEVICE_ID';['telemetry','status','settings','ack','cmd','config'].forEach(k=>{const suffix=k==='ack'?'cmd_ack':k;const prefix=(k==='cmd'||k==='config')?'Подписка: ':'';$('t-'+k).textContent=prefix+'deye/'+id+'/'+suffix;});}
$('mqtt_client_id').addEventListener('input',topics);topics();
function show(el,good,msg){el.className='status '+(good?'good':'bad');el.textContent=msg;}
async function refresh(){
try{const r=await fetch('/api/cloud/status',{cache:'no-store'});const d=await r.json();
$('caState').textContent=d.ca_present?'CA-сертификат установлен на устройстве.':'CA-сертификат не установлен.';
const msg='Wi-Fi: '+(d.wifi_connected?'подключено':'нет связи')+' · MQTT: '+(d.mqtt_connected?'подключено':'не подключено')+' · TLS: '+(d.tls_enabled?'включён':'выключен')+' · CA: '+(d.ca_present?'установлен':'нет')+(d.server?' · '+d.server+':'+d.port:'');
window.__mqttConnected=!!d.mqtt_connected;
show($('connection'),!!d.mqtt_connected,msg);
const qrBtn=$('qrBtn');
if(qrBtn){qrBtn.disabled=!d.mqtt_connected;if(!d.mqtt_connected){$('qrBox').hidden=true;$('qrCanvas').replaceChildren();$('qrStatus').textContent='QR станет доступен после успешного подключения MQTT.';}}
if(d.error) $('connection').textContent+=' · '+d.error;
}catch(e){show($('connection'),false,'Не удалось получить состояние: '+e.message);}
}
$('refreshBtn').onclick=refresh;
function hideQr(){$('qrBox').hidden=true;$('qrCanvas').replaceChildren();}
$('qrBtn').onclick=async function(){
  if(this.disabled)return;
  this.disabled=true;$('qrStatus').textContent='Получение параметров...';
  try{
    const r=await fetch('/api/cloud/qr-config',{cache:'no-store',credentials:'same-origin'});
    const d=await r.json();
    if(!r.ok)throw new Error(d.error||('HTTP '+r.status));
    if(typeof QRCode==='undefined')throw new Error('Библиотека QR недоступна');
    $('qrCanvas').replaceChildren();
    new QRCode($('qrCanvas'),{text:JSON.stringify(d),width:280,height:280,colorDark:'#000000',colorLight:'#ffffff',correctLevel:QRCode.CorrectLevel.M});
    $('qrBox').hidden=false;$('qrStatus').textContent='QR-код создан. Он содержит секретные данные доступа к MQTT.';
  }catch(err){$('qrStatus').textContent='Не удалось создать QR: '+err.message;}
  finally{this.disabled=!window.__mqttConnected;}
};
$('qrHide').onclick=hideQr;
$('cloudForm').addEventListener('submit',async function(e){
e.preventDefault();const btn=$('saveBtn');btn.disabled=true;btn.textContent='Сохранение...';
try{const r=await fetch('/cloud/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams(new FormData(this)).toString()});const t=await r.text();if(!r.ok)throw new Error(t||('HTTP '+r.status));document.open();document.write(t);document.close();}
catch(err){show($('result'),false,'Ошибка сохранения: '+err.message);btn.disabled=false;btn.textContent='Сохранить и перезагрузить';}
});
refresh();setInterval(refresh,10000);
})();
</script></body></html>
)HTML";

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
      server.sendHeader("Location", "/#settings");
    }
    server.send(302, "text/plain", "");
  });
  server.on("/api/config", HTTP_GET, [this]() { handleApiConfig(); });
  server.on("/cloud", HTTP_GET, [this]() {
    if (!configMode && !captivePortalActive && !authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return;
    }
    Config c = config.get();
    StaticJsonDocument<768> d;
    d["mqtt_server"] = c.mqtt_server;
    d["mqtt_port"] = c.mqtt_port;
    d["mqtt_use_tls"] = c.mqtt_use_tls ? 1 : 0;
    d["mqtt_client_id"] = c.mqtt_client_id;
    d["mqtt_username"] = c.mqtt_username;
    d["mqtt_allow_insecure"] = c.mqtt_allow_insecure;
    d["ca_present"] = LittleFS.exists("/certs/ca.crt");
    String json; serializeJson(d, json); json.replace("</", "<\\/");
    String html = CLOUD_HTML;
    html.replace("<!-- QR_LIBRARY -->", String("<script>") + String(QR_CODE_JS) + "</script>");
    html.replace("<script>\n(function(){", ("<script>window.CLOUD_CONFIG=" + json + ";\n(function(){"));
    server.send(200, "text/html; charset=utf-8", html);
  });
  server.on("/api/cloud/status", HTTP_GET, [this]() {
    if (!configMode && !captivePortalActive && !authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub"); return;
    }
    Config c = config.get();
    StaticJsonDocument<512> d;
    d["wifi_connected"] = WiFi.isConnected();
    d["mqtt_connected"] = network.isMQTTConnected();
    d["tls_enabled"] = c.mqtt_use_tls;
    d["ca_present"] = LittleFS.exists("/certs/ca.crt");
    d["server"] = c.mqtt_server;
    d["port"] = c.mqtt_port;
    String json; serializeJson(d, json);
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
    StaticJsonDocument<1536> d;
    d["v"] = 1;
    d["h"] = c.mqtt_server;
    d["p"] = c.mqtt_port;
    d["tls"] = c.mqtt_use_tls;
    d["u"] = c.mqtt_username;
    d["pw"] = c.mqtt_password;
    d["d"] = c.mqtt_client_id;
    d["t"] = "deye";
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

    String pem = server.arg("ca_pem");
    pem.trim();
    if (server.hasArg("clear_ca")) {
      LittleFS.remove("/certs/ca.crt");
    } else if (!pem.isEmpty()) {
      if (!pem.startsWith("-----BEGIN CERTIFICATE-----") || pem.indexOf("-----END CERTIFICATE-----") < 0) {
        server.send(400, "text/plain; charset=utf-8", "CA-сертификат должен быть в PEM-формате BEGIN/END CERTIFICATE."); return;
      }
      if (!LittleFS.exists("/certs")) LittleFS.mkdir("/certs");
      File ca = LittleFS.open("/certs/ca.crt", "w");
      if (!ca) { server.send(500, "text/plain; charset=utf-8", "Не удалось открыть файл сертификата."); return; }
      size_t written = ca.print(pem);
      ca.close();
      if (written != pem.length()) { server.send(500, "text/plain; charset=utf-8", "Не удалось полностью сохранить CA-сертификат."); return; }
    }
    if (next.mqtt_use_tls && !next.mqtt_allow_insecure && !LittleFS.exists("/certs/ca.crt")) {
      server.send(400, "text/plain; charset=utf-8", "Для TLS нужен CA-сертификат EMQX. Вставьте PEM или включите небезопасный режим только для диагностики."); return;
    }
    if (!config.save(next)) {
      server.send(400, "text/plain; charset=utf-8", "Не удалось сохранить конфигурацию. Проверьте Wi-Fi и Client ID."); return;
    }
    server.send(200, "text/html; charset=utf-8",
      "<!doctype html><html lang='ru'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<body style='font:16px sans-serif;background:#070b14;color:#f8fafc;padding:24px;max-width:600px;margin:auto'>"
      "<h2>Настройки облачного подключения сохранены</h2><p>Устройство перезагрузится и подключится к MQTT-брокеру.</p>"
      "<p>Через 30–60 секунд откройте страницу <a style='color:#7dd3fc' href='/cloud'>Облачные сервисы</a> и проверьте состояние.</p></body></html>");
    server.client().flush();
    delay(1200);
    ESP.restart();
  });

  server.on("/save", HTTP_POST, [this]() { handleSave(); });
  server.on("/finish", HTTP_POST, [this]() {
    server.send(200, "text/html; charset=utf-8", "<html><body style='font-family:sans-serif;padding:20px'><h3>Перезагрузка... Подключайтесь к вашей Wi-Fi сети и откройте устройство по IP.</h3></body></html>");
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
  server.on("/api/writes", HTTP_GET, [this]() { handleApiWrites(); });
  server.on("/api/registers", HTTP_GET, [this]() { handleApiRegisters(); });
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
body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;margin:0;padding:20px;background:#f5f5f5;color:#222}
.card{max-width:480px;margin:0 auto;background:#fff;border-radius:12px;padding:24px;box-shadow:0 2px 8px rgba(0,0,0,.1)}
h1{margin:0 0 8px;font-size:1.4rem;color:#007cba} p{color:#555;margin:0 0 16px}
label{display:block;font-weight:600;margin:12px 0 6px}
input{width:100%;padding:12px;border:1px solid #ddd;border-radius:8px;font-size:1rem;box-sizing:border-box}
.row{display:flex;gap:8px}.row input{flex:1}
button{width:100%;padding:12px;border:0;border-radius:8px;background:#007cba;color:#fff;font-size:1rem;font-weight:600;margin-top:16px;cursor:pointer}
button.secondary{background:#eef6fb;color:#007cba;border:1px solid #cfe6f5;margin-top:8px}
.status{padding:12px;border-radius:8px;margin-bottom:16px;font-size:.95rem}
.ok{background:#e8f7ee;color:#1a7a42}.warn{background:#fff6e5;color:#8a5a00}
.small{font-size:.85rem;color:#666;margin-top:14px;word-break:break-word}
code{background:#f3f3f3;padding:2px 5px;border-radius:4px}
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
      if (profile == "deye_single_phase_hybrid_legacy_candidate" || profile == "deye_sg02lp1_family_candidate" || profile == "identity_only") {
        newCfg.inverter_profile = profile;
        newCfg.inverter_model = profile == "deye_sg02lp1_family_candidate" ? "sg02lp1_family" : (profile == "identity_only" ? "unknown_model" : "legacy_map");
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
    if (server.hasArg("modbus_slave_id")) newCfg.modbus_slave_id = server.arg("modbus_slave_id").toInt();
    if (server.hasArg("rs485_baud")) newCfg.rs485_baud = server.arg("rs485_baud").toInt();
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
      "<body style='font-family:sans-serif;padding:20px;max-width:520px;margin:0 auto'>"
      "<h3>Сохранено. Перезагрузка через 2 секунды...</h3>"
      "<p>Через минуту откройте страницу устройства снова.</p></body></html>");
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
  
  server.send(200, "text/html; charset=utf-8", "<h3>Перезагрузка...</h3>");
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
  d["modbus_slave_id"] = c.modbus_slave_id;
  d["rs485_baud"] = c.rs485_baud;
  d["ble_mac"] = c.ble_mac;
  d["ble_keep_connected"] = c.ble_keep_connected;
  d["read_only"] = c.read_only;
  d["local_lock"] = c.local_lock;
  d["poll_interval_sec"] = c.poll_interval_sec;
  d["transport_timeout_ms"] = c.transport_timeout_ms;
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

  String err;
  if (!enqueueReadSettings(err)) {
    server.send(409, "application/json", "{\"queued\":false,\"error\":\"" + err + "\"}");
    return;
  }
  server.send(202, "application/json", "{\"queued\":true}");
}

void WebServerManager::handleStatus() {
  // Pretty-printed diagnostics: keep enough room, a truncated body is invalid JSON.
  DynamicJsonDocument doc(8192);
  RuntimeStats::Snapshot st = RuntimeStats::get();
  const esp_partition_t* running = esp_ota_get_running_partition();

  doc["device_id"] = config.getMqttClientId();
  doc["fw_version"] = DEYE_HUB_VERSION;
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
  doc["read_only"] = config.getReadOnly();
  doc["local_lock"] = config.getLocalLock();
  doc["writes_enabled"] = config.writesEnabled();
  doc["heap"] = ESP.getFreeHeap();
  doc["uptime"] = millis() / 1000;
  doc["partition"] = running ? running->label : "?";
  doc["partition_name"] = slotName(running);
  doc["ota_state"] = st.otaState;
  doc["reboot_reason"] = st.rebootReason;

  uint32_t age = TelemetryCache::ageMs();
  doc["telemetry_available"] = age != UINT32_MAX;
  doc["telemetry_age_sec"] = (age == UINT32_MAX) ? -1 : (int)(age / 1000);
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
  server.send(409,"application/json; charset=utf-8","{\"accepted\":false,\"message\":\"Поиск уже выполняется, нет Wi-Fi, действует ограничение частоты или активна OTA.\"}");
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

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

// GET /api/history[?points=240] — in-RAM chart data, one point per minute.
void WebServerManager::handleApiHistory() {
  uint16_t maxPoints = 240;
  if (server.hasArg("points")) {
    const long p = server.arg("points").toInt();
    if (p >= 2 && p <= HistoryBuffer::CAPACITY) maxPoints = (uint16_t)p;
  }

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
  if (next && next->address != (running ? running->address : 0)) {
    esp_app_desc_t desc;
    canSwitch = (esp_ota_get_partition_description(next, &desc) == ESP_OK);
  }

  StaticJsonDocument<512> doc;
  doc["running_label"] = running ? running->label : "?";
  doc["running_name"] = slotName(running);
  doc["running_address"] = running ? running->address : 0;
  doc["next_label"] = next ? next->label : "?";
  doc["next_name"] = slotName(next);
  doc["next_address"] = next ? next->address : 0;
  doc["can_switch"] = canSwitch;
  doc["fw_version"] = DEYE_HUB_VERSION;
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
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }

  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);

  String html;
  html.reserve(4600);
  html += F("<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'>"
            "<meta name='viewport' content='width=device-width,initial-scale=1'>"
            "<title>Deye Hub OTA</title><style>"
            "body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;margin:0;padding:20px;background:#f5f5f5;color:#222}"
            ".card{max-width:520px;margin:0 auto;background:#fff;border-radius:12px;padding:24px;box-shadow:0 2px 8px rgba(0,0,0,.1)}"
            "h1{margin:0 0 8px;font-size:1.4rem;color:#007cba}"
            "code{background:#f3f3f3;padding:2px 5px;border-radius:4px}"
            ".muted{color:#666;font-size:.9rem;line-height:1.5}"
            "input[type=file]{width:100%;padding:10px;border:1px dashed #007cba;border-radius:8px;background:#fafcff;box-sizing:border-box;margin-top:14px}"
            "button{width:100%;padding:12px;border:0;border-radius:8px;background:#007cba;color:#fff;font-size:1rem;font-weight:600;margin-top:14px;cursor:pointer}"
            "button:disabled{background:#ccc;cursor:not-allowed}"
            "progress{width:100%;height:22px;margin-top:14px;display:none}"
            ".note{background:#fff6e5;color:#8a5a00;padding:10px;border-radius:8px;font-size:.88rem;margin-top:14px}"
            ".err{color:#b00020;font-weight:600;margin-top:12px}"
            "a{color:#007cba}</style></head><body><div class='card'>"
            "<h1>Обновление прошивки</h1><p class='muted'>");
  html += "Текущая версия: <b>" DEYE_HUB_VERSION "</b><br>";
  html += "Активный раздел: <b>";
  html += slotText(running);
  html += "</b> &rarr; запись в <b>";
  html += next ? slotText(next) : String("нет свободного слота");
  html += "</b><br>Свободно во флеше: ";
  html += String(ESP.getFreeSketchSpace() / 1024);
  html += " KB<br><a href='/config'>&larr; Настройки</a></p>";
  html += F("<div class='note'><b>Откат на другой раздел.</b> Если новая прошивка загружается, но работает плохо, "
            "вернитесь на прежний слот: <b>Основной</b> (<code>app0</code>) или <b>Аварийный</b> (<code>app1</code>). "
            "Слот без прошивки показан как <b>Пусто</b>. Настройки в LittleFS сохраняются.</div>"
            "<div class='muted' id='slots'>Проверка разделов...</div>"
            "<button type='button' id='sw' style='background:#8a5a00' disabled>Переключить раздел</button>");
  html += F("<script>"
            "var sw=document.getElementById('sw'),sl=document.getElementById('slots');"
            "function st(){fetch('/ota/status').then(function(r){return r.json();}).then(function(d){"
            "sl.textContent='Активный: '+d.running_name+' (0x'+d.running_address.toString(16)+'), другой: '+d.next_name+' (0x'+d.next_address.toString(16)+')';"
            "sw.disabled=!d.can_switch;}).catch(function(){sl.textContent='Не удалось прочитать разделы';});}"
            "st();sw.addEventListener('click',function(){if(!confirm('Перезагрузиться с другого раздела?'))return;"
            "sw.disabled=true;fetch('/ota/switch',{method:'POST'}).then(function(r){return r.json();}).then(function(d){"
            "sl.textContent=d.ok?('Переключено на '+d.switched_to+'. Перезагрузка...'):('Ошибка: '+d.error);"
            "if(!d.ok)sw.disabled=false;}).catch(function(){sl.textContent='Перезагрузка...';});});"
            "</script>");
  html += F(R"HTML(<form id='f'><input type='file' id='bin' accept='.bin,application/octet-stream' required>
            <progress id='p' value='0' max='100'></progress>
            <button type='submit' id='btn'>Загрузить и прошить</button></form>
            <div id='st' class='muted'>Файл прошивки: firmware.bin из сборки PlatformIO (.pio/build/&lt;env&gt;/firmware.bin).</div>
            <div class='note'>Не выключайте питание во время прошивки. После записи устройство перезагрузится само; Wi-Fi и настройки сохранятся.</div>
            </div><script>
            var f=document.getElementById('f'),file=document.getElementById('bin'),btn=document.getElementById('btn'),p=document.getElementById('p'),st=document.getElementById('st');
            f.addEventListener('submit',function(e){e.preventDefault();
            if(!file.files.length){st.className='err';st.textContent='Выберите .bin файл';return;}
            var fd=new FormData();fd.append('firmware',file.files[0],file.files[0].name);
            var xhr=new XMLHttpRequest();xhr.open('POST','/ota');
            btn.disabled=true;btn.textContent='Прошивка...';p.style.display='block';st.className='muted';st.textContent='Загрузка...';
            xhr.upload.onprogress=function(ev){if(ev.lengthComputable){var pct=Math.round(ev.loaded*100/ev.total);p.value=pct;st.textContent='Передано '+pct+'% ('+Math.round(ev.loaded/1024)+' KB)';}};
            xhr.upload.onload=function(){st.textContent='Передача завершена. Проверка целостности и фиксация OTA-образа...';};
            xhr.onload=function(){if(xhr.status===200){st.className='muted';st.textContent='Прошивка применена, устройство перезагружается...';}
            else{btn.disabled=false;btn.textContent='Загрузить и прошить';st.className='err';st.textContent='Ошибка: '+(xhr.responseText||xhr.status);}};
            xhr.onerror=function(){btn.disabled=false;btn.textContent='Загрузить и прошить';st.className='err';st.textContent='Соединение прервалось. Проверьте устройство.';};
            xhr.send(fd);});
            </script></body></html>)HTML");
  server.send(200, "text/html; charset=utf-8", html);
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
      "<body style='font-family:sans-serif;padding:20px;max-width:520px;margin:0 auto'>"
      "<h3>Прошивка применена</h3><p>Устройство перезагружается и загрузится с нового слота. "
      "Через 20-30 секунд откройте страницу снова.</p></body></html>");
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
    server.send(404, "text/plain", "Not found");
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
