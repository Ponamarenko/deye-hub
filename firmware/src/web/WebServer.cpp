#include "WebServer.h"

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
        
        <div>
          <label for="protocol_version">Версия протокола инвертора</label>
          <select id="protocol_version" name="protocol_version">
            <option value="0">Старая (Solarman V5 / Modbus)</option>
            <option value="1">Новая (WiBLE BLE)</option>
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
      </fieldset>

      <!-- MQTT/Server Section -->
      <fieldset class="section">
        <legend>MQTT Сервер (куда слать данные)</legend>
        <div>
          <label for="mqtt_server">Адрес сервера *</label>
          <input type="text" id="mqtt_server" name="mqtt_server" required placeholder="mqtt.example.com">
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
          <label for="mqtt_client_id">Device ID / Client ID *</label>
          <input type="text" id="mqtt_client_id" name="mqtt_client_id" required placeholder="deye-001">
          <div class="help">Уникальный идентификатор этого устройства</div>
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
</script>
</body>
</html>
)HTML";

WebServerManager::WebServerManager(ConfigManager& configManager) 
  : config(configManager), server(80), dnsServer() {
}

void WebServerManager::begin(bool provisioningMode) {
  configMode = provisioningMode;
  
  if (provisioningMode) {
    // Generate unique AP name
    uint32_t chipId = (uint32_t)(ESP.getEfuseMac() & 0xFFFFFF);
    apSSID = "DeyeHub-" + String(chipId, HEX);
    apSSID.toUpperCase();
    
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apSSID.c_str(), apPassword.c_str());
    
    // Start captive portal DNS
    dnsServer.start(53, "*", WiFi.softAPIP());
    
    captivePortalActive = true;
    Serial.printf("Captive Portal started: %s (password: %s)\n", apSSID.c_str(), apPassword.c_str());
    Serial.printf("AP IP: %s\n", WiFi.softAPIP().toString().c_str());
  } else {
    // Keep current mode if STA already connected; otherwise ensure STA
    if (WiFi.getMode() == WIFI_MODE_NULL) {
      WiFi.mode(WIFI_STA);
    }
  }
  
  // Routes
  server.on("/", HTTP_GET, [this]() { handleRoot(); });
  server.on("/config", HTTP_GET, [this]() { handleConfig(); });
  server.on("/save", HTTP_POST, [this]() { handleSave(); });
  server.on("/scan", HTTP_GET, [this]() { handleScan(); });
  server.on("/reboot", HTTP_GET, [this]() { handleReboot(); });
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
  if (captivePortalActive || configMode) {
    server.send(200, "text/html", renderConfigPage());
  } else {
    handleStatus();
  }
}

void WebServerManager::handleConfig() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, config.get().web_username.c_str(), config.get().web_password.c_str());
    return;
  }
  server.send(200, "text/html", renderConfigPage());
}

String WebServerManager::renderConfigPage() {
  String html = CONFIG_HTML;
  Config cfg = config.get();
  
  // Replace template values
  html.replace("{{wifi_ssid}}", cfg.wifi_ssid);
  html.replace("{{wifi_password}}", cfg.wifi_password);
  html.replace("{{transport_mode}}", String(cfg.transport_mode));
  html.replace("{{protocol_version}}", String(cfg.protocol_version));
  html.replace("{{inverter_ip}}", cfg.inverter_ip);
  html.replace("{{inverter_sn}}", String(cfg.inverter_sn));
  html.replace("{{ble_mac}}", cfg.ble_mac);
  html.replace("{{ble_keep_connected}}", cfg.ble_keep_connected ? "checked" : "");
  html.replace("{{modbus_slave_id}}", String(cfg.modbus_slave_id));
  html.replace("{{rs485_baud}}", String(cfg.rs485_baud));
  html.replace("{{mqtt_server}}", cfg.mqtt_server);
  html.replace("{{mqtt_port}}", String(cfg.mqtt_port));
  html.replace("{{mqtt_use_tls}}", cfg.mqtt_use_tls ? "1" : "0");
  html.replace("{{mqtt_client_id}}", cfg.mqtt_client_id);
  html.replace("{{mqtt_username}}", cfg.mqtt_username);
  html.replace("{{mqtt_password}}", cfg.mqtt_password);
  html.replace("{{poll_interval_sec}}", String(cfg.poll_interval_sec));
  html.replace("{{web_username}}", cfg.web_username);
  html.replace("{{web_password}}", cfg.web_password);
  
  // Handle selected attributes
  // This is simplified - in production you'd do proper templating
  return html;
}

void WebServerManager::handleSave() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, config.get().web_username.c_str(), config.get().web_password.c_str());
    return;
  }
  
  Config newCfg = config.get();
  
  // WiFi
  newCfg.wifi_ssid = server.arg("wifi_ssid");
  newCfg.wifi_password = server.arg("wifi_password");
  
  // Transport
  newCfg.transport_mode = (TransportMode)server.arg("transport_mode").toInt();
  newCfg.protocol_version = server.arg("protocol_version").toInt();
  newCfg.inverter_ip = server.arg("inverter_ip");
  newCfg.inverter_sn = server.arg("inverter_sn").toInt();
  newCfg.modbus_slave_id = server.arg("modbus_slave_id").toInt();
  newCfg.rs485_baud = server.arg("rs485_baud").toInt();
  newCfg.ble_keep_connected = server.hasArg("ble_keep_connected");
  
  // MQTT
  newCfg.mqtt_server = server.arg("mqtt_server");
  newCfg.mqtt_port = server.arg("mqtt_port").toInt();
  newCfg.mqtt_use_tls = server.arg("mqtt_use_tls").toInt();
  newCfg.mqtt_client_id = server.arg("mqtt_client_id");
  newCfg.mqtt_username = server.arg("mqtt_username");
  newCfg.mqtt_password = server.arg("mqtt_password");
  
  // Polling
  newCfg.poll_interval_sec = server.arg("poll_interval_sec").toInt();
  
  // Web auth
  newCfg.web_username = server.arg("web_username");
  newCfg.web_password = server.arg("web_password");
  
  // Save
  if (config.save(newCfg)) {
    server.sendHeader("Location", "/?status=ok&msg=Сохранено%20успешно.%20Перезагрузка...");
    server.send(302);
    delay(1000);
    ESP.restart();
  } else {
    server.sendHeader("Location", "/?status=error&msg=Ошибка%20валидации%20конфига");
    server.send(302);
  }
}

void WebServerManager::handleScan() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, config.get().web_username.c_str(), config.get().web_password.c_str());
    return;
  }
  
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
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
  
  // Restore AP mode if needed
  if (captivePortalActive) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apSSID.c_str(), apPassword.c_str());
  }
}

void WebServerManager::handleReboot() {
  if (!authenticate()) {
    server.requestAuthentication(BASIC_AUTH, config.get().web_username.c_str(), config.get().web_password.c_str());
    return;
  }
  
  server.send(200, "text/html", "<h3>Перезагрузка...</h3>");
  delay(1000);
  ESP.restart();
}

void WebServerManager::handleStatus() {
  StaticJsonDocument<512> doc;
  Config cfg = config.get();
  
  doc["device_id"] = cfg.mqtt_client_id;
  doc["wifi_connected"] = WiFi.isConnected();
  doc["ip"] = WiFi.localIP().toString();
  doc["rssi"] = WiFi.RSSI();
  doc["transport"] = cfg.transport_mode;
  doc["heap"] = ESP.getFreeHeap();
  doc["uptime"] = millis() / 1000;
  doc["fw_version"] = "1.0.0";
  
  String output;
  serializeJsonPretty(doc, output);
  server.send(200, "application/json", output);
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