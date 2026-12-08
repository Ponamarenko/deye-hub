#include "WebServer.h"
#include "version.h"
#include "protocol/DeyeProtocol.h"
#include <esp_ota_ops.h>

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
          <input type="text" id="mqtt_client_id" name="mqtt_client_id" placeholder="deye-xxxx (авто из MAC)">
          <div class="help">Уникальный идентификатор. Генерируется автоматически из MAC-адреса WiFi (deye-xxxx). Можно переопределить вручную.</div>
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
        <div>
          <label for="power_scale">Power Scale (LSW5)</label>
          <select id="power_scale" name="power_scale">
            <option value="0">Авто</option>
            <option value="1">1x</option>
            <option value="10">10x</option>
          </select>
          <div class="help">Масштаб мощности для LSW5: 0=автоопределение, 1=как есть, 10=делить на 10. Только в /status.</div>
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

      <!-- OTA Partition Switch Section -->
      <fieldset class="section">
        <legend>Переключение раздела прошивки (OTA)</legend>
        <div class="row">
          <div>
            <label>Текущий раздел:</label>
            <div id="ota_running" style="font-family:monospace;font-size:0.9em;color:#666">—</div>
          </div>
          <div>
            <label>Следующий раздел:</label>
            <div id="ota_next" style="font-family:monospace;font-size:0.9em;color:#666">—</div>
          </div>
        </div>
        <button type="button" id="otaSwitchBtn" class="btn" style="background:#dc3545">Переключить раздел и перезагрузить</button>
        <div id="otaResult" style="margin-top:8px;font-size:0.9em"></div>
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

// OTA partition status
async function loadOtaStatus() {
  try {
    const res = await fetch('/ota/status');
    const data = await res.json();
    document.getElementById('ota_running').textContent = data.running_label + ' (0x' + data.running_address.toString(16) + ')';
    document.getElementById('ota_next').textContent = data.next_label + ' (0x' + data.next_address.toString(16) + ')';
    const btn = document.getElementById('otaSwitchBtn');
    btn.disabled = !data.can_switch;
    if (!data.can_switch) {
      btn.textContent = 'Разделы одинаковы — переключение не требуется';
      btn.style.background = '#6c757d';
    }
  } catch (e) {
    console.error('OTA status load failed', e);
  }
}

document.getElementById('otaSwitchBtn').addEventListener('click', async () => {
  const btn = document.getElementById('otaSwitchBtn');
  const result = document.getElementById('otaResult');
  btn.disabled = true;
  btn.textContent = 'Переключаю...';
  try {
    const res = await fetch('/ota/switch', { method: 'POST' });
    const data = await res.json();
    if (data.ok) {
      result.style.color = 'green';
      result.textContent = 'Переключено на ' + data.switched_to + '. Перезагрузка...';
      setTimeout(() => location.reload(), 1500);
    } else {
      result.style.color = 'red';
      result.textContent = 'Ошибка: ' + (data.error || 'неизвестно');
      btn.disabled = false;
      btn.textContent = 'Переключить раздел и перезагрузить';
    }
  } catch (e) {
    result.style.color = 'red';
    result.textContent = 'Ошибка сети';
    btn.disabled = false;
    btn.textContent = 'Переключить раздел и перезагрузить';
  }
});

loadOtaStatus();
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
    server.send(200, "text/html; charset=utf-8", "<html><body style='font-family:sans-serif;padding:20px'><h3>Перезагрузка... Подключайтесь к вашей Wi-Fi сети и откройте устройство по IP.</h3></body></html>");
    delay(800);
    ESP.restart();
  });
  server.on("/scan", HTTP_GET, [this]() { handleScan(); });
  server.on("/reboot", HTTP_GET, [this]() { handleReboot(); });
  server.on("/status", HTTP_GET, [this]() { handleStatus(); });
  server.on("/ota/switch", HTTP_POST, [this]() { handleOtaSwitch(); });
  server.on("/ota/status", HTTP_GET, [this]() { handleOtaStatus(); });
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
  d["power_scale"] = c.power_scale;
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
  html += "<p style='margin-top:16px;color:#666;font-size:.9em'>MQTT: " + String(config.getMqttServer().isEmpty() ? "не настроен" : "настроен") + " | FW " + String(DEYE_HUB_VERSION) + "</p>";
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
    if (server.hasArg("mqtt_client_id")) newCfg.mqtt_client_id = server.arg("mqtt_client_id");
    if (server.hasArg("mqtt_username")) newCfg.mqtt_username = server.arg("mqtt_username");
    if (server.hasArg("mqtt_password")) newCfg.mqtt_password = server.arg("mqtt_password");
    if (server.hasArg("poll_interval_sec")) newCfg.poll_interval_sec = server.arg("poll_interval_sec").toInt();
    if (server.hasArg("power_scale")) {
      int ps = server.arg("power_scale").toInt();
      if (ps == 0 || ps == 1 || ps == 10) newCfg.power_scale = ps;
    }
    if (server.hasArg("web_username")) newCfg.web_username = server.arg("web_username");
    if (server.hasArg("web_password")) newCfg.web_password = server.arg("web_password");

    // Проверка по ИТОГОВЫМ значениям
    if (newCfg.transport_mode == TRANSPORT_WIFI_SOLARMAN &&
        (newCfg.inverter_ip.isEmpty() || newCfg.inverter_sn == 0)) {
      Serial.printf("handleSave: reject, solarman ip='%s' sn=%u\n", newCfg.inverter_ip.c_str(), newCfg.inverter_sn);
      server.send(400, "text/plain; charset=utf-8", "Укажите IP и серийный номер логгера");
      return;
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
  StaticJsonDocument<2048> doc;
  
  doc["device_id"] = config.getMqttClientId();
  doc["wifi_connected"] = WiFi.isConnected();
  doc["ip"] = WiFi.localIP().toString();
  doc["rssi"] = WiFi.RSSI();
  doc["transport"] = (TransportMode)config.getTransportMode();
  doc["heap"] = ESP.getFreeHeap();
  doc["uptime"] = millis() / 1000;
  doc["fw_version"] = DEYE_HUB_VERSION;
  doc["power_scale_config"] = config.getPowerScale();
  
  // Add poll blocks status if deyeProtocol is available
  extern DeyeProtocol* deyeProtocol;
  if (deyeProtocol) {
    JsonArray pollArr = doc.createNestedArray("poll");
    JsonArray blocksArr = pollArr.createNestedArray();
    deyeProtocol->fillBlockStatus(blocksArr);
  }
  
  // Serialize to String then send
  String output;
  serializeJson(doc, output);
  server.send(200, "application/json", output);
}

void WebServerManager::handleOtaStatus() {
  StaticJsonDocument<256> doc;
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);

  doc["running_label"] = running ? running->label : "unknown";
  doc["running_address"] = running ? (unsigned long)running->address : 0;
  doc["next_label"] = next ? next->label : "unknown";
  doc["next_address"] = next ? (unsigned long)next->address : 0;
  doc["can_switch"] = running && next && strcmp(running->label, next->label) != 0;

  String output;
  serializeJson(doc, output);
  server.send(200, "application/json", output);
}

void WebServerManager::handleOtaSwitch() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, "Deye Hub");
    return;
  }

  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);

  if (!running || !next || strcmp(running->label, next->label) == 0) {
    server.send(400, "application/json", "{\"error\":\"nothing to switch\"}");
    return;
  }

  // Mark the other partition as bootable
  esp_err_t err = esp_ota_set_boot_partition(next);
  if (err != ESP_OK) {
    server.send(500, "application/json", "{\"error\":\"set boot partition failed\"}");
    return;
  }

  server.send(200, "application/json", "{\"ok\":true,\"switched_to\":\"" + String(next->label) + "\"}");

  // Reboot after short delay so client gets response
  server.client().flush();
  delay(500);
  ESP.restart();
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