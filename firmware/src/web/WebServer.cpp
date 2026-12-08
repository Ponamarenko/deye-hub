#include "WebServer.h"
#include <Update.h>
#include <esp_ota_ops.h>
#include "version.h"
#include "../protocol/TelemetryCache.h"
#include "../network/LoggerDiscovery.h"
#include "../diag/RuntimeStats.h"

const char WebServerManager::CONFIG_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Deye Hub Configuration</title>
<style>
  * { box-sizing: border-box; }
  body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; 
         margin: 0; padding: 20px; background: #f5f5f5; color: #333; }
  .container { max-width: 480px; margin: 0 auto; }
  .card { background: white; border-radius: 12px; padding: 24px; 
          box-shadow: 0 2px 8px rgba(0,0,0,0.1); margin-bottom: 16px; }
  h1 { font-size: 1.5rem; margin: 0 0 8px; color: #007cba; }
  h2 { font-size: 1.1rem; margin: 0 0 16px; padding-bottom: 8px; border-bottom: 1px solid #eee; }
  .subtitle { color: #666; font-size: 0.9rem; margin-bottom: 24px; }
  .section { margin-bottom: 20px; }
  .section:last-child { margin-bottom: 0; }
  label { display: block; font-weight: 600; margin-bottom: 6px; font-size: 0.9rem; }
  input, select { width: 100%; padding: 12px; border: 1px solid #ddd; border-radius: 8px; 
                  font-size: 1rem; background: #fafafa; }
  input:focus, select:focus { outline: none; border-color: #007cba; background: white; }
  .row { display: flex; gap: 12px; }
  .row > * { flex: 1; }
  .help { font-size: 0.8rem; color: #888; margin-top: 4px; }
  button { width: 100%; padding: 14px; background: #007cba; color: white; 
           border: none; border-radius: 8px; font-size: 1rem; font-weight: 600; cursor: pointer; }
  button:active { background: #005a9e; }
  button:disabled { background: #ccc; cursor: not-allowed; }
  .btn-secondary { background: #6c757d; margin-top: 12px; }
  .checkbox { display: flex; align-items: center; gap: 8px; }
  .checkbox input { width: auto; }
  .hidden { display: none; }
  .status { padding: 12px; border-radius: 8px; margin-bottom: 16px; font-size: 0.9rem; }
  .status.success { background: #d4edda; color: #155724; border: 1px solid #c3e6cb; }
  .status.error { background: #f8d7da; color: #721c24; border: 1px solid #f5c6cb; }
  fieldset { border: 1px solid #ddd; border-radius: 8px; padding: 16px; margin: 16px 0; }
  legend { font-weight: 600; padding: 0 8px; }
</style>
</head>
<body>
<div class="container">
  <div class="card">
    <h1>Deye Hub</h1>
    <p class="subtitle">Настройка подключения к инвертору и серверу</p>
    
    <div id="status"></div>
    
    <form id="configForm" method="POST" action="/save">
      <!-- WiFi Section -->
      <fieldset class="section">
        <legend>WiFi (ESP32 подключается к этой сети)</legend>
        <div>
          <label for="wifi_ssid">SSID *</label>
          <input type="text" id="wifi_ssid" name="wifi_ssid" required autocomplete="off">
        </div>
        <div>
          <label for="wifi_password">Пароль</label>
          <input type="password" id="wifi_password" name="wifi_password" autocomplete="current-password">
        </div>
      </fieldset>

      <!-- Inverter Section -->
      <fieldset class="section">
        <legend>Инвертор</legend>
        <div>
          <label for="transport_mode">Протокол опроса *</label>
          <select id="transport_mode" name="transport_mode" required>
            <option value="0">BLE (WiBLE) — новые логгеры DYDA_WiBLE_* / AP_*</option>
            <option value="1">WiFi Solarman V5 — старые логгеры (порт 8899)</option>
            <option value="2">RS-485 (Modbus RTU) — проводное подключение</option>
          </select>
        </div>

        <div id="solarman_fields" class="hidden">
          <div>
            <label for="inverter_ip">IP адрес инвертора *</label>
            <input type="text" id="inverter_ip" name="inverter_ip" placeholder="192.168.1.100">
          </div>
          <div>
            <label for="inverter_sn">Серийный номер (SN)</label>
            <input type="number" id="inverter_sn" name="inverter_sn" placeholder="12345678" min="0">
            <div class="help">С наклейки логгера. Пусто — прошивка возьмёт SN из ответа логгера.</div>
          </div>
          <button type="button" class="btn-secondary" id="discoverBtn" onclick="discoverLogger()">Найти логгер в сети (UDP 48899)</button>
          <div class="help" id="discoverMsg">Ищет логгеры по широковещательному запросу UDP 48899 и подставляет IP и SN.</div>
        </div>

        <div id="ble_fields" class="hidden">
          <div>
            <label for="ble_mac">MAC адрес BLE логгера</label>
            <input type="text" id="ble_mac" name="ble_mac" placeholder="A4:C1:38:XX:XX:XX">
            <div class="help">Оставьте пустым для автопоиска по имени AP_*</div>
          </div>
          <div class="checkbox">
            <input type="checkbox" id="ble_keep" name="ble_keep_connected" value="1">
            <label for="ble_keep">Удерживать BLE соединение постоянно (быстрее опрос, но DeyeCloud не будет работать)</label>
          </div>
        </div>

        <div id="rs485_fields" class="hidden">
          <div class="row">
            <div>
              <label for="modbus_slave_id">Modbus Slave ID</label>
              <input type="number" id="modbus_slave_id" name="modbus_slave_id" value="1" min="1" max="247">
            </div>
            <div>
              <label for="rs485_baud">Baud rate</label>
              <select id="rs485_baud" name="rs485_baud">
                <option value="9600">9600</option>
                <option value="19200">19200</option>
              </select>
            </div>
          </div>
        </div>

        <div class="checkbox">
          <input type="checkbox" id="read_only" name="read_only" value="1" checked>
          <label for="read_only">Только чтение (запись в инвертор запрещена)</label>
        </div>
      </fieldset>

      <!-- MQTT/Server Section -->
      <fieldset class="section">
        <legend>MQTT Сервер (куда слать данные)</legend>
        <div>
          <label for="mqtt_server">Адрес сервера</label>
          <input type="text" id="mqtt_server" name="mqtt_server" placeholder="mqtt.example.com">
        </div>
        <div class="row">
          <div>
            <label for="mqtt_port">Порт *</label>
            <input type="number" id="mqtt_port" name="mqtt_port" required value="8883" min="1" max="65535">
          </div>
          <div>
            <label for="mqtt_use_tls">TLS/SSL</label>
            <select id="mqtt_use_tls" name="mqtt_use_tls">
              <option value="1">Да (рекомендуется, порт 8883)</option>
              <option value="0">Нет (порт 1883)</option>
            </select>
          </div>
        </div>
        <div>
          <label for="mqtt_client_id">Device ID / Client ID</label>
          <input type="text" id="mqtt_client_id" name="mqtt_client_id" placeholder="deye-XXXXXX (авто из MAC)">
          <div class="help">Уникальный идентификатор: deye-XXXXXX — последние 6 hex-цифр MAC-адреса Wi-Fi. Оставьте пустым для автоопределения, можно переопределить вручную.</div>
        </div>
        <div>
          <label for="mqtt_username">Username</label>
          <input type="text" id="mqtt_username" name="mqtt_username" placeholder="device_user">
        </div>
        <div>
          <label for="mqtt_password">Password / API Key</label>
          <input type="password" id="mqtt_password" name="mqtt_password" autocomplete="current-password">
        </div>
        <div>
          <label for="ingest_url">HTTP-приём данных (вместо MQTT)</label>
          <input type="text" id="ingest_url" name="ingest_url" placeholder="https://server/api/v1/ingest">
          <div class="help">Пусто — HTTP-отправка выключена. Отправляется конверт device_id/fw/boot_id/seq/ts/ts_quality и агрегаты за 5 минут.</div>
        </div>
        <div>
          <label for="ingest_token">Токен устройства</label>
          <input type="password" id="ingest_token" name="ingest_token" autocomplete="off">
          <div class="help">Передаётся заголовком Authorization: Bearer</div>
        </div>
      </fieldset>

      <!-- Polling Section -->
      <fieldset class="section">
        <legend>Настройки опроса</legend>
        <div class="row">
          <div>
            <label for="poll_interval">Интервал опроса (сек) *</label>
            <input type="number" id="poll_interval" name="poll_interval_sec" required value="5" min="5" max="300">
          </div>
          <div>
            <label for="transport_timeout_ms">Таймаут запроса (мс) *</label>
            <input type="number" id="transport_timeout_ms" name="transport_timeout_ms" required value="1500" min="500" max="10000">
            <div class="help">Сколько ждать ответа на один блок регистров</div>
          </div>
        </div>
      </fieldset>

      <!-- Network Section -->
      <fieldset class="section">
        <legend>Сеть</legend>
        <div>
          <label for="hostname">Имя устройства (.local)</label>
          <input type="text" id="hostname" name="hostname" placeholder="deye-XXXXXX">
          <div class="help">Пусто — имя из Device ID. Открывается как http://имя.local/</div>
        </div>
        <div class="checkbox">
          <input type="checkbox" id="ap_always_on" name="ap_always_on" value="1">
          <label for="ap_always_on">Держать точку доступа DeyeHub-XXXXXX включённой рядом с Wi-Fi</label>
        </div>
        <div class="row">
          <div>
            <label for="static_ip">Статический IP</label>
            <input type="text" id="static_ip" name="static_ip" placeholder="192.168.1.50 (пусто = DHCP)">
          </div>
          <div>
            <label for="gateway">Шлюз</label>
            <input type="text" id="gateway" name="gateway" placeholder="192.168.1.1">
          </div>
        </div>
        <div class="row">
          <div>
            <label for="subnet">Маска</label>
            <input type="text" id="subnet" name="subnet" placeholder="255.255.255.0">
          </div>
          <div>
            <label for="dns1">DNS</label>
            <input type="text" id="dns1" name="dns1" placeholder="192.168.1.1">
          </div>
        </div>
      </fieldset>

      <!-- Web Auth Section -->
      <fieldset class="section">
        <legend>Локальный веб-доступ (опционально)</legend>
        <div class="row">
          <div>
            <label for="web_username">Логин</label>
            <input type="text" id="web_username" name="web_username" value="admin">
          </div>
          <div>
            <label for="web_password">Пароль</label>
            <input type="password" id="web_password" name="web_password" value="admin" autocomplete="current-password">
          </div>
        </div>
      </fieldset>

      <button type="submit" id="submitBtn">Сохранить и перезагрузить</button>
    </form>

    <button type="button" class="btn-secondary" onclick="location.href='/scan'">Сканировать WiFi сети</button>
    <button type="button" class="btn-secondary" onclick="if(confirm('Перезагрузить устройство?')) location.href='/reboot'">Перезагрузить</button>
    <button type="button" class="btn-secondary" onclick="location.href='/ota'">Обновление прошивки (OTA)</button>
  </div>
</div>

<script>
// Show/hide fields based on transport mode
const transportSelect = document.getElementById('transport_mode');
const solarmanFields = document.getElementById('solarman_fields');
const bleFields = document.getElementById('ble_fields');
const rs485Fields = document.getElementById('rs485_fields');

function updateFields() {
  const mode = transportSelect.value;
  solarmanFields.classList.toggle('hidden', mode !== '1');
  bleFields.classList.toggle('hidden', mode !== '0');
  rs485Fields.classList.toggle('hidden', mode !== '2');
  
  // Required fields handling
  document.getElementById('inverter_ip').required = (mode === '1');
  document.getElementById('inverter_sn').required = (mode === '1');
}

transportSelect.addEventListener('change', updateFields);
updateFields(); // Initial

async function discoverLogger(){
  const btn=document.getElementById('discoverBtn');
  const msg=document.getElementById('discoverMsg');
  btn.disabled=true; btn.textContent='Поиск...'; msg.textContent='Широковещательный запрос UDP 48899, ждём до 5 секунд...';
  try{
    const r=await fetch('/api/discover'); const d=await r.json();
    if(d.found){
      document.getElementById('inverter_ip').value=d.ip;
      if(d.sn) document.getElementById('inverter_sn').value=d.sn;
      msg.textContent='Найден логгер '+d.ip+', SN '+d.sn+(d.mac?', MAC '+d.mac:'')+'. Проверьте и сохраните.';
    } else {
      msg.textContent='Логгер не ответил: '+(d.error||'нет ответа')+'. Проверьте, что плата и логгер в одной сети.';
    }
  }catch(e){ msg.textContent='Ошибка запроса: '+e; }
  btn.disabled=false; btn.textContent='Найти логгер в сети (UDP 48899)';
}

// Form submission feedback
document.getElementById('configForm').addEventListener('submit', function(e) {
  const btn = document.getElementById('submitBtn');
  btn.disabled = true;
  btn.textContent = 'Сохранение...';
});

// Status display
const urlParams = new URLSearchParams(window.location.search);
const status = urlParams.get('status');
const msg = urlParams.get('msg');
if (status) {
  const div = document.createElement('div');
  div.className = 'status ' + (status === 'ok' ? 'success' : 'error');
  div.textContent = decodeURIComponent(msg || (status === 'ok' ? 'Сохранено успешно' : 'Ошибка сохранения'));
  document.getElementById('status').appendChild(div);
}
</script>
</body>
</html>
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
  server.on("/config", HTTP_GET, [this]() { handleConfig(); });
  server.on("/save", HTTP_POST, [this]() { handleSave(); });
  server.on("/finish", HTTP_POST, [this]() {
    server.send(200, "text/html; charset=utf-8", "<html><body style='font-family:sans-serif;padding:20px'><h3>Перезагрузка... Подключайтесь к вашей Wi-Fi сети и откройте устройство по IP.</h3></body></html>");
    delay(800);
    ESP.restart();
  });
  server.on("/scan", HTTP_GET, [this]() { handleScan(); });
  server.on("/reboot", HTTP_GET, [this]() { handleReboot(); });
  server.on("/status", HTTP_GET, [this]() { handleStatus(); });
  server.on("/api/discover", HTTP_GET, [this]() { handleApiDiscover(); });
  server.on("/live", HTTP_GET, [this]() { handleLive(); });
  server.on("/api/live", HTTP_GET, [this]() { handleApiLive(); });
  server.on("/ota", HTTP_GET, [this]() { handleOTA(); });
  server.on("/ota", HTTP_POST, [this]() { handleOTAResult(); }, [this]() { handleOTAUpload(); });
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
  // Always show a human-friendly page. In provisioning show Wi-Fi setup;
  // after Wi-Fi is configured show current IP and link to full config.
  server.send(200, "text/html", renderConfigPage());
}

void WebServerManager::handleConfig() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }
  if ((configMode || captivePortalActive) && !WiFi.isConnected()) {
    server.sendHeader("Location", "/");
    server.send(302);
    return;
  }

  Config c = config.get();
  StaticJsonDocument<2048> d;
  d["wifi_ssid"] = c.wifi_ssid;
  d["wifi_password"] = c.wifi_password;
  d["transport_mode"] = (int)c.transport_mode;
  d["protocol_version"] = c.protocol_version;
  d["inverter_ip"] = c.inverter_ip;
  d["inverter_sn"] = c.inverter_sn;
  d["modbus_slave_id"] = c.modbus_slave_id;
  d["rs485_baud"] = c.rs485_baud;
  d["ble_mac"] = c.ble_mac;
  d["ble_keep_connected"] = c.ble_keep_connected;
  d["read_only"] = c.read_only;
  d["mqtt_server"] = c.mqtt_server;
  d["mqtt_port"] = c.mqtt_port;
  d["mqtt_use_tls"] = c.mqtt_use_tls ? 1 : 0;
  d["mqtt_client_id"] = c.mqtt_client_id;
  d["mqtt_username"] = c.mqtt_username;
  d["mqtt_password"] = c.mqtt_password;
  d["ingest_url"] = c.ingest_url;
  d["ingest_token"] = c.ingest_token;
  d["poll_interval_sec"] = c.poll_interval_sec;
  d["transport_timeout_ms"] = c.transport_timeout_ms;
  d["hostname"] = c.hostname;
  d["ap_always_on"] = c.ap_always_on;
  d["static_ip"] = c.static_ip;
  d["gateway"] = c.gateway;
  d["subnet"] = c.subnet;
  d["dns1"] = c.dns1;
  d["web_username"] = c.web_username;
  d["web_password"] = c.web_password;

  if (d.overflowed()) {
    server.send(500, "text/plain", "Config too large");
    return;
  }

  String json;
  serializeJson(d, json);
  json.replace("</", "<\\/");

  String html = CONFIG_HTML;
  String inj = "<script>const C=" + json +
    ";for(const k in C){const e=document.getElementById(k)||document.getElementsByName(k)[0];"
    "if(!e)continue;if(e.type==='checkbox')e.checked=!!C[k];else e.value=C[k];}"
    "updateFields();</script></body>";
  html.replace("</body>", inj);
  server.send(200, "text/html", html);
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
      html += "<div class='status ok'><b>Подключено к Wi‑Fi:</b> " + staSsid + "<br><b>IP адрес устройства:</b> <code>" + ip + "</code><br><br>Теперь подключите телефон/компьютер к этой же сети и откройте:<br><code>http://" + ip + "/config</code></div>";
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

  // LAN page: show IP/status and link to protected full config
  String html;
  html.reserve(2500);
  html += "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
          "<title>Deye Hub</title><style>body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;margin:0;padding:20px;background:#f5f5f5;color:#222}"
          ".card{max-width:520px;margin:0 auto;background:#fff;border-radius:12px;padding:24px;box-shadow:0 2px 8px rgba(0,0,0,.1)}"
          "code{background:#f3f3f3;padding:2px 5px;border-radius:4px} .ok{color:#1a7a42} .bad{color:#b33}"
          "a.btn{display:inline-block;margin-top:16px;padding:12px 16px;background:#007cba;color:#fff;text-decoration:none;border-radius:8px;font-weight:600}</style></head><body><div class='card'>"
          "<h1 style='margin:0 0 12px;color:#007cba'>Deye Hub</h1>";
  if (connected) {
    html += "<p class='ok'><b>Wi‑Fi подключен:</b> " + staSsid + "</p>";
    html += "<p><b>IP адрес устройства:</b> <code>" + ip + "</code></p>";
    html += "<p>Для настройки инвертора и MQTT откройте <a class='btn' href='/config'>Открыть настройки</a></p>";
    html += "<p><a class='btn' href='/live'>Живые данные инвертора</a></p>";
    html += "<p><a class='btn' href='/ota' style='background:#5a6b7b'>Обновление прошивки</a></p>";
  } else {
    html += "<p class='bad'><b>Wi‑Fi не подключен.</b></p><p>Подключитесь к точке доступа устройства и настройте Wi‑Fi заново.</p>";
  }
  html += "<p style='margin-top:16px;color:#666;font-size:.9em'>MQTT: " + String(config.getMqttServer().isEmpty() ? "не настроен" : "настроен") + " | FW " DEYE_HUB_VERSION "</p>";
  html += "</div></body></html>";
  return html;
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
  const bool wifiOnly = server.hasArg("wifi_ssid") && !server.hasArg("mqtt_server");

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
    newCfg.read_only = server.hasArg("read_only");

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
    if (server.hasArg("poll_interval_sec")) newCfg.poll_interval_sec = server.arg("poll_interval_sec").toInt();
    if (server.hasArg("transport_timeout_ms")) newCfg.transport_timeout_ms = server.arg("transport_timeout_ms").toInt();
    if (server.hasArg("hostname")) {
      newCfg.hostname = server.arg("hostname");
      newCfg.hostname.trim();
    }
    newCfg.ap_always_on = server.hasArg("ap_always_on");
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

void WebServerManager::handleStatus() {
  StaticJsonDocument<1536> doc;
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
  doc["inverter_sn"] = config.getInverterSN();
  doc["poll_interval_sec"] = config.getPollIntervalSec();
  doc["transport_timeout_ms"] = config.getTransportTimeoutMs();
  doc["read_only"] = config.getReadOnly();
  doc["heap"] = ESP.getFreeHeap();
  doc["uptime"] = millis() / 1000;
  doc["partition"] = running ? running->label : "?";
  doc["ota_state"] = st.otaState;
  doc["reboot_reason"] = st.rebootReason;

  uint32_t age = TelemetryCache::ageMs();
  doc["telemetry_available"] = age != UINT32_MAX;
  doc["telemetry_age_sec"] = (age == UINT32_MAX) ? -1 : (int)(age / 1000);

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
  server.send(200, "application/json", output);
}

void WebServerManager::handleApiDiscover() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }

  LoggerDiscovery::Result r = LoggerDiscovery::discover(5000);
  RuntimeStats::noteDiscovery(r.found, r.ip, r.sn, r.error);

  StaticJsonDocument<256> doc;
  doc["found"] = r.found;
  doc["ip"] = r.ip;
  doc["sn"] = r.sn;
  doc["mac"] = r.mac;
  doc["replies"] = r.replies;
  doc["error"] = r.error;

  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

void WebServerManager::handleApiLive() {
  String cached = TelemetryCache::get();
  uint32_t age = TelemetryCache::ageMs();

  String out;
  out.reserve(cached.length() + 96);
  out += "{\"age_ms\":";
  out += (age == UINT32_MAX) ? String(-1) : String((long)age);
  out += ",\"stale\":";
  out += (age == UINT32_MAX || age > 30000) ? "true" : "false";
  out += ",\"telemetry\":";
  out += cached.isEmpty() ? String("null") : cached;
  out += "}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

void WebServerManager::handleLive() {
  String html;
  html.reserve(5600);
  html += R"HTML(<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'>
<meta name='viewport' content='width=device-width,initial-scale=1'>
<title>Deye Hub - живой опрос</title><style>
body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;margin:0;padding:16px;background:#eef1f4;color:#222}
.wrap{max-width:780px;margin:0 auto}h1{font-size:1.2rem;margin:0 0 8px;color:#007cba}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:12px;margin-top:12px}
.card{background:#fff;border-radius:12px;padding:14px 16px;box-shadow:0 1px 4px rgba(0,0,0,.08)}
.card h2{font-size:.85rem;margin:0 0 8px;color:#666;text-transform:uppercase;letter-spacing:.04em}
.row{display:flex;justify-content:space-between;gap:10px;font-size:.95rem;padding:3px 0;border-bottom:1px dashed #f0f0f0}
.row:last-child{border:0}.row b{font-variant-numeric:tabular-nums;font-weight:600}
.meta{font-size:.85rem;color:#555;background:#fff;border-radius:10px;padding:10px 14px;line-height:1.5}
.bad{color:#b3261e;font-weight:600}.ok{color:#1a7a42;font-weight:600}a{color:#007cba}
</style></head><body><div class='wrap'>
<h1>Deye Hub - живой опрос</h1>
<div class='meta' id='meta'>Загрузка...</div>
<div class='grid'>
<div class='card'><h2>Солнце</h2><div id='pv'></div></div>
<div class='card'><h2>Батарея</h2><div id='bat'></div></div>
<div class='card'><h2>Сеть</h2><div id='grid'></div></div>
<div class='card'><h2>Нагрузка</h2><div id='load'></div></div>
<div class='card'><h2>Температуры и аварии</h2><div id='diag'></div></div>
</div>
<p class='meta' style='margin-top:12px'><a href='/'>Главная</a> &middot; <a href='/config'>Настройки</a> &middot; <a href='/ota'>Прошивка</a></p>
</div><script>
function n(v,d){if(v===undefined||v===null||isNaN(v))return '-';return Number(v).toFixed(d===undefined?0:d);}
function row(k,v){return '<div class="row"><span>'+k+'</span><b>'+v+'</b></div>';}
function put(id,html){document.getElementById(id).innerHTML=html;}
async function tick(){
 try{
  var r=await fetch('/api/live'); var d=await r.json(); var t=d.telemetry;
  var m=document.getElementById('meta');
  if(!t){m.innerHTML='<span class="bad">Данных ещё нет</span> - инвертор не отвечает. Проверьте IP и SN логгера, Wi-Fi и порт 8899.';return;}
  var pv=t.pv||{},bat=t.battery||{},grid=t.grid||{},load=t.load||{},tmp=t.temp||{};
  m.innerHTML='Опрос: '+n(d.age_ms/1000,1)+' с назад &middot; состояние <b>'+(t.state||'?')+'</b> &middot; блоки '+(t.blocks_ok||0)+'/'+(t.blocks_total||0)+(t.partial?' (частично)':'') &middot; <span class="'+(d.stale?'bad':'ok')+'">'+(d.stale?'устарело':'онлайн')+'</span> &middot; SN '+(t.serial||t.inverter_sn||'-')+' &middot; деление '+t.coarse_scale+' Вт';
  put('pv',row('PV1',n(pv.pv1_w)+' Вт / '+n(pv.pv1_v,1)+' В / '+n(pv.pv1_a,1)+' А')+row('PV2',n(pv.pv2_w)+' Вт / '+n(pv.pv2_v,1)+' В / '+n(pv.pv2_a,1)+' А')+row('Сегодня',n(pv.today_kwh,2)+' кВт·ч')+row('Всего',n(pv.total_kwh,1)+' кВт·ч'));
  put('bat',row('SOC',n(bat.soc)+' %')+row('Напряжение',n(bat.voltage_v,2)+' В')+row('Ток',n(bat.current_a,2)+' А')+row('Мощность',n(bat.power_w)+' Вт ('+(bat.power_w>=0?'разряд':'заряд')+')')+row('Температура',n(bat.temp_c,1)+' °C')+row('Сегодня заряд/разряд',n(bat.today_charge_kwh,2)+' / '+n(bat.today_discharge_kwh,2)));
  put('grid',row('Напряжение',n(grid.voltage_v,1)+' В')+row('Частота',n(grid.freq_hz,2)+' Гц')+row('Мощность',n(grid.power_w)+' Вт ('+(grid.power_w>=0?'импорт':'экспорт')+')')+row('Реле',grid.relay?'замкнуто':'разомкнуто')+row('Сегодня импорт/экспорт',n(grid.today_import_kwh,2)+' / '+n(grid.today_export_kwh,2)));
  put('load',row('Нагрузка',n(load.power_w)+' Вт')+row('Выход инвертора',n(load.inverter_w)+' Вт')+row('Напряжение',n(load.voltage_v,1)+' В')+row('Потребление сегодня',n(load.today_kwh,2)+' кВт·ч'));
  put('diag',row('DC / AC',n(tmp.dc_c,1)+' / '+n(tmp.ac_c,1)+' °C')+row('Alarm',t.alarm||'-')+row('Fault',t.fault||'-'));
 }catch(e){document.getElementById('meta').innerHTML='<span class="bad">Нет связи с устройством</span>';}
}
tick();setInterval(tick,3000);
</script></body></html>)HTML";
  server.send(200, "text/html; charset=utf-8", html);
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
  html += "Активный раздел: <code>";
  html += running ? running->label : "?";
  html += "</code> &rarr; запись в <code>";
  html += next ? next->label : "нет свободного слота";
  html += "</code><br>Свободно во флеше: ";
  html += String(ESP.getFreeSketchSpace() / 1024);
  html += " KB<br><a href='/config'>&larr; Настройки</a></p>";
  html += F("<form id='f'><input type='file' id='bin' accept='.bin,application/octet-stream' required>"
            "<progress id='p' value='0' max='100'></progress>"
            "<button type='submit' id='btn'>Загрузить и прошить</button></form>"
            "<div id='st' class='muted'>Файл прошивки: firmware.bin из сборки PlatformIO (.pio/build/&lt;env&gt;/firmware.bin).</div>"
            "<div class='note'>Не выключайте питание во время прошивки. После записи устройство перезагрузится само; Wi-Fi и настройки сохранятся.</div>"
            "</div><script>"
            "var f=document.getElementById('f'),file=document.getElementById('bin'),btn=document.getElementById('btn'),p=document.getElementById('p'),st=document.getElementById('st');"
            "f.addEventListener('submit',function(e){e.preventDefault();"
            "if(!file.files.length){st.className='err';st.textContent='Выберите .bin файл';return;}"
            "var fd=new FormData();fd.append('firmware',file.files[0],file.files[0].name);"
            "var xhr=new XMLHttpRequest();xhr.open('POST','/ota');"
            "btn.disabled=true;btn.textContent='Прошивка...';p.style.display='block';st.className='muted';st.textContent='Загрузка...';"
            "xhr.upload.onprogress=function(ev){if(ev.lengthComputable){var pct=Math.round(ev.loaded*100/ev.total);p.value=pct;st.textContent='Передано '+pct+'% ('+Math.round(ev.loaded/1024)+' KB)';}};"
            "xhr.onload=function(){if(xhr.status===200){st.className='muted';st.textContent='Прошивка применена, устройство перезагружается...';}"
            "else{btn.disabled=false;btn.textContent='Загрузить и прошить';st.className='err';st.textContent='Ошибка: '+(xhr.responseText||xhr.status);}};"
            "xhr.onerror=function(){btn.disabled=false;btn.textContent='Загрузить и прошить';st.className='err';st.textContent='Соединение прервалось. Проверьте устройство.';};"
            "xhr.send(fd);});"
            "</script></body></html>");
  server.send(200, "text/html; charset=utf-8", html);
}

void WebServerManager::handleOTAUpload() {
  HTTPUpload& upload = server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    otaSuccess = false;
    otaFailed = false;
    otaError = "";
    otaWritten = 0;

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
    if (!esp_ota_get_next_update_partition(nullptr)) {
      otaFailed = true;
      otaError = "В таблице разделов нет свободного OTA-слота";
      return;
    }

    uint32_t slotSize = ESP.getFreeSketchSpace();
    if (upload.totalSize > 0 && upload.totalSize > slotSize) {
      otaFailed = true;
      otaError = "Файл больше слота OTA (" + String(slotSize / 1024) + " KB)";
      Serial.printf("OTA: too big: %u > %u\n", (unsigned)upload.totalSize, (unsigned)slotSize);
      return;
    }
    if (!Update.begin(slotSize, U_FLASH)) {
      otaFailed = true;
      otaError = String("Не удалось начать обновление: ") + Update.errorString();
      Serial.printf("OTA: Update.begin failed: %s\n", Update.errorString());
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
    if (!Update.end(true)) {
      otaFailed = true;
      otaError = String("Не удалось завершить обновление: ") + Update.errorString();
      Serial.printf("OTA: Update.end failed: %s\n", Update.errorString());
      return;
    }
    otaSuccess = true;
    Serial.printf("OTA: finished, %u bytes written\n", (unsigned)otaWritten);
    return;
  }

  if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    otaFailed = true;
    otaError = "Загрузка прервана";
    Serial.println("OTA: upload aborted");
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

  String msg = otaError.isEmpty() ? String("Обновление не удалось") : otaError;
  server.send(400, "text/plain; charset=utf-8", msg);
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