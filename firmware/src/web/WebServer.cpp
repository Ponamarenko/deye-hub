#include "WebServer.h"
#include <Preferences.h>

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
            <label for="inverter_sn">Серийный номер (SN) *</label>
            <input type="number" id="inverter_sn" name="inverter_sn" placeholder="12345678" min="0">
            <div class="help">Указан на наклейке логгера, нужен для Solarman V5</div>
          </div>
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
          <input type="text" id="mqtt_client_id" name="mqtt_client_id" placeholder="deye-001">
          <div class="help">Уникальный идентификатор этого устройства (по умолчанию: deye-001)</div>
        </div>
        <div>
          <label for="mqtt_username">Username</label>
          <input type="text" id="mqtt_username" name="mqtt_username" placeholder="device_user">
        </div>
        <div>
          <label for="mqtt_password">Password / API Key</label>
          <input type="password" id="mqtt_password" name="mqtt_password" autocomplete="current-password">
        </div>
      </fieldset>

      <!-- Polling Section -->
      <fieldset class="section">
        <legend>Настройки опроса</legend>
        <div class="row">
          <div>
            <label for="poll_interval">Интервал опроса (сек) *</label>
            <input type="number" id="poll_interval" name="poll_interval_sec" required value="30" min="5" max="300">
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

// New: POST /reboot dialog
function confirmReboot() {
  if (confirm('Вы уверены, что хотите перезагрузить устройство?')) {
    fetch('/reboot', {method: 'POST'})
      .then(response => response.text())
      .then(text => {
        // Show message before restart
        const div = document.createElement('div');
        div.className = 'status success';
        div.textContent = text;
        document.getElementById('status').appendChild(div);
        // Flush and restart after 500ms
        setTimeout(() => { window.location.href = '/'; }, 500);
      })
      .catch(error => {
        console.error('Error:', error);
      });
  }
}

// New: POST /factory_reset dialog
function confirmFactoryReset() {
  if (confirm('Сбросить все настройки и вернуться к первому экрану настройки?')) {
    fetch('/factory_reset', {method: 'POST'})
      .then(response => response.text())
      .then(text => {
        const div = document.createElement('div');
        div.className = 'status success';
        div.textContent = text;
        document.getElementById('status').appendChild(div);
        setTimeout(() => { window.location.href = '/'; }, 500);
      })
      .catch(error => {
        console.error('Error:', error);
      });
  }
}

// New: POST /bootloader - enter download bootloader mode
function confirmBootloader() {
  if (confirm('Плата перейдёт в режим загрузки по USB. Для возврата отключите питание на 5 секунд или прошейте плату.\nПродолжить?')) {
    fetch('/bootloader', {method: 'POST'})
      .then(response => response.text())
      .then(text => {
        const div = document.createElement('div');
        div.className = 'status success';
        div.textContent = text;
        document.getElementById('status').appendChild(div);
        setTimeout(() => { window.location.href = '/'; }, 500);
      })
      .catch(error => {
        console.error('Error:', error);
      });
  }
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
    
    // Always run AP_STA so user can reach 192.168.4.1 to see WiFi status / IP
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apSSID.c_str(), apPassword.c_str());
    
    if (provisioningMode) {
      // Start captive portal DNS for first setup
      dnsServer.start(53, "*", WiFi.softAPIP());
      captivePortalActive = true;
      Serial.printf("Captive Portal started: %s (password: %s)\n", apSSID.c_str(), apPassword.c_str());
    } else {
      captivePortalActive = false;
      Serial.printf("Status AP started: %s (password: %s)\n", apSSID.c_str(), apPassword.c_str());
    }
    Serial.printf("AP IP: %s\n", WiFi.softAPIP().toString().c_str());
    
    // If WiFi configured, also connect to it
    if (wifiConfigured) {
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
    server.send(200, "text/html", "<html><body style='font-family:sans-serif;padding:20px'><h3>Перезагрузка... Подключайтесь к вашей Wi-Fi сети и откройте устройство по IP.</h3></body></html>");
    delay(800);
    ESP.restart();
  });
  server.on("/scan", HTTP_GET, [this]() { handleScan(); });
  server.on("/reboot", HTTP_POST, [this]() { handleReboot(); });
  server.on("/bootloader", HTTP_POST, [this]() { handleBootloader(); });
  server.on("/factory_reset", HTTP_POST, [this]() { handleFactoryReset(); });
  server.on("/clear_safe", HTTP_POST, [this]() { handleClearSafe(); });
  server.on("/status", HTTP_GET, [this]() { handleStatus(); });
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
  StaticJsonDocument<1536> d;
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
  d["poll_interval_sec"] = c.poll_interval_sec;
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
  } else {
    html += "<p class='bad'><b>Wi‑Fi не подключен.</b></p><p>Подключитесь к точке доступа устройства и настройте Wi‑Fi заново.</p>";
  }
  html += "<p style='margin-top:16px;color:#666;font-size:.9em'>MQTT: " + String(config.getMqttServer().isEmpty() ? "не настроен" : "настроен") + " | FW 1.0.28</p>";
  html += "</div></body></html>";
  return html;
}

void WebServerManager::handleSave() {
  // During first-time provisioning (captive portal) do not require auth.
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }
  
  Config newCfg = config.get();
  bool wifiOnly = server.hasArg("wifi_ssid") && !server.hasArg("mqtt_server");

  Serial.printf("handleSave: wifiOnly=%d ssid='%s' pass_len=%d\n", wifiOnly, 
                server.arg("wifi_ssid").c_str(), server.arg("wifi_password").length());

  // WiFi
  if (server.hasArg("wifi_ssid")) newCfg.wifi_ssid = server.arg("wifi_ssid");
  if (server.hasArg("wifi_password")) newCfg.wifi_password = server.arg("wifi_password");

  // Full config only when full form is submitted
  if (!wifiOnly) {
    if (server.hasArg("transport_mode")) newCfg.transport_mode = (TransportMode)server.arg("transport_mode").toInt();
    if (server.hasArg("protocol_version")) newCfg.protocol_version = server.arg("protocol_version").toInt();
    if (server.hasArg("inverter_ip")) newCfg.inverter_ip = server.arg("inverter_ip");
    // Step 5: Only update inverter_sn if explicitly provided; don't overwrite with 0 if omitted
    if (server.hasArg("inverter_sn")) {
      const char* sn_str = server.arg("inverter_sn").c_str();
      // Validate: must be non-empty, all digits, > 0, <= 4294967295
      newCfg.inverter_sn = 0;
      bool valid = true;
      if (sn_str && sn_str[0] != '\0') {
        char* end = nullptr;
        unsigned long sn_val = strtoul(sn_str, &end, 10);
        if (end == sn_str || *end != '\0' || sn_val == 0 || sn_val > 4294967295UL) {
          valid = false;
        } else {
          newCfg.inverter_sn = (uint32_t)sn_val;
        }
      }
      if (!valid) {
        Serial.printf("handleSave: invalid inverter_sn value, keeping previous\n");
      }
    }
    if (server.hasArg("modbus_slave_id")) newCfg.modbus_slave_id = server.arg("modbus_slave_id").toInt();
    if (server.hasArg("rs485_baud")) newCfg.rs485_baud = server.arg("rs485_baud").toInt();
    newCfg.ble_keep_connected = server.hasArg("ble_keep_connected");
    if (server.hasArg("ble_mac")) newCfg.ble_mac = server.arg("ble_mac");

    if (server.hasArg("mqtt_server")) newCfg.mqtt_server = server.arg("mqtt_server");
    if (server.hasArg("mqtt_port")) newCfg.mqtt_port = server.arg("mqtt_port").toInt();
    if (server.hasArg("mqtt_use_tls")) newCfg.mqtt_use_tls = server.arg("mqtt_use_tls").toInt();
    if (server.hasArg("mqtt_client_id")) newCfg.mqtt_client_id = server.arg("mqtt_client_id");
    if (server.hasArg("mqtt_username")) newCfg.mqtt_username = server.arg("mqtt_username");
    if (server.hasArg("mqtt_password")) newCfg.mqtt_password = server.arg("mqtt_password");
    if (server.hasArg("poll_interval_sec")) newCfg.poll_interval_sec = server.arg("poll_interval_sec").toInt();
    if (server.hasArg("web_username")) newCfg.web_username = server.arg("web_username");
    if (server.hasArg("web_password")) newCfg.web_password = server.arg("web_password");
    newCfg.read_only = server.hasArg("read_only");
  }
  
// Step 6: Validation for Solarman transport mode
  bool solarman = newCfg.transport_mode == 1;  // TransportMode::TRANSPORT_WIFI_SOLARMAN = 1
  if (solarman) {
    if (newCfg.inverter_ip.isEmpty() || newCfg.inverter_sn == 0) {
      Serial.printf("handleSave: Solarman mode but IP/SN missing, rejecting save\n");
      server.send(400, "text/plain", "Укажите IP и серийный номер логгера");
      return;
    }
  }

  // Step 5: Log SN
  Serial.printf("handleSave: sn=%u\n", newCfg.inverter_sn);

  // Save
  if (config.save(newCfg)) {
    Serial.printf("Config saved, rebooting. New SSID: %s\n", newCfg.wifi_ssid.c_str());
    server.send(200, "text/html", "<html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'></head>"
                    "<body style='font-family:sans-serif;padding:20px;max-width:520px;margin:0 auto'>"
                    "<h3>Сохранено. Перезагрузка через 2 секунды...</h3>"
                    "<p>Устройство перезагрузится, подключится к Wi‑Fi и поднимет точку доступа.</p>"
                    "<p>Подключитесь к <code>DeyeHub-XXXXXX</code> (пароль admin123) и откройте <code>http://192.168.4.1</code> — там будет показан IP в вашей сети.</p>"
                    "</body></html>");
    delay(1500);
    ESP.restart();
  } else {
    Serial.println("Config save failed!");
    server.send(400, "text/plain", "Ошибка сохранения конфига (проверьте SSID)");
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
  
  server.send(200, "text/plain", "Устройство будет перезагружено через 500 мс");
  server.client().flush();
  delay(500);
  ESP.restart();
}

void WebServerManager::handleStatus() {
  StaticJsonDocument<512> doc;
  /* cfg removed */
  
  doc["device_id"] = config.getMqttClientId();
  doc["wifi_connected"] = WiFi.isConnected();
  doc["ip"] = WiFi.localIP().toString();
  doc["rssi"] = WiFi.RSSI();
  doc["transport"] = (TransportMode)config.getTransportMode();
  doc["heap"] = ESP.getFreeHeap();
  doc["uptime"] = millis() / 1000;
  doc["fw_version"] = "1.0.28";
  
  String output;
  serializeJsonPretty(doc, output);
  server.send(200, "application/json", output);
}

void WebServerManager::handleBootloader() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }
  
  // Note: RTC_CNTL_FORCE_DOWNLOAD_BOOT and RTC_CNTL_OPTION1_REG are not available
  // in Arduino core 3.20017.0. Use manual method: hold BOOT button, reset, or
  // pull GPIO0 to GND during restart to enter ISP/Download mode.
  server.send(200, "text/plain",
    "Bootloader mode: Hold BOOT button, press Reset, release BOOT. Device will enter ISP mode. Reset power to resume normal operation.");
  server.client().flush();
  delay(500);
  esp_restart();
}

void WebServerManager::handleFactoryReset() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }
  
  // Remove config files
  LittleFS.remove("/config.json");
  LittleFS.remove("/config.json.tmp");
  
  server.send(200, "text/plain",
    "Настройки сброшены. Устройство вернется к порталу первичной настройки после перезагрузки");
  server.client().flush();
  delay(500);
  esp_restart();
}

void WebServerManager::handleClearSafe() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }
  
  // Reset safe mode counter
  Preferences preferences;
  preferences.begin("boot", false);
  preferences.putUInt("cnt", 0);
  preferences.end();
  
  server.send(200, "text/plain",
    "Счётчик безопасного режима сброшен. Устройство будет перезагружено.");
  server.client().flush();
  delay(500);
  esp_restart();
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