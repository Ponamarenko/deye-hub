#include "WebServer.h"

WebServer::WebServer(ConfigManager& config) 
  : server(80), dnsServer(53), config(config) {
  
  server.on("/", HTTP_GET, std::bind(&WebServer::handleRoot, this));
  server.on("/provisioning", HTTP_GET, std::bind(&WebServer::handleProvisioning, this));
  server.on("/save-config", HTTP_POST, std::bind(&WebServer::handleSaveConfig, this));
  server.on("/scan-wifi", HTTP_GET, std::bind(&WebServer::handleScanWiFi, this));
  server.on("/status", HTTP_GET, std::bind(&WebServer::handleStatus, this));
  server.onNotFound(std::bind(&WebServer::handleNotFound, this));
}

void WebServer::start(const ConfigManager& config) {
  if (config.isProvisioningMode()) {
    // Запуск Captive Portal
    String apSSID = "DeyeHub-" + String(random(0xFFFF), HEX);
    String apPassword = "deye12345";
    
    WiFi.softAP(apSSID.c_str(), apPassword.c_str());
    delay(100);
    
    dnsServer.start(53, "*", WiFi.softAPIP());
    captivePortal.active = true;
    captivePortal.apSSID = apSSID;
    captivePortal.apPassword = apPassword;
    
    Serial.printf("Captive Portal started: %s/%s\n", apSSID.c_str(), apPassword.c_str());
  } else {
    // Обычный веб-сервер
    server.begin();
    Serial.println("Web server started");
  }
}

void WebServer::loop() {
  if (captivePortal.active) {
    dnsServer.processNextRequest();
  }
  server.handleClient();
}

String WebServer::getProvisioningPage() {
  String html = R"(
<!DOCTYPE html>
<html>
<head>
    <title>Deye Hub - Provisioning</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        .form-group { margin: 15px 0; }
        label { display: block; margin-bottom: 5px; }
        input, select { width: 100%; padding: 8px; box-sizing: border-box; }
        button { background: #007cba; color: white; padding: 10px 20px; border: none; cursor: pointer; }
        .wifi-list { margin: 10px 0; }
    </style>
</head>
<body>
    <h1>Deye Hub Setup</h1>
    
    <div class="form-group">
        <label for="device_id">Device ID:</label>
        <input type="text" id="device_id" placeholder="deye-001">
    </div>
    
    <div class="form-group">
        <label for="wifi_ssid">WiFi Network:</label>
        <input type="text" id="wifi_ssid" placeholder="Network name">
        <button onclick="scanWiFi()">Scan Networks</button>
        <div id="wifi_list" class="wifi-list"></div>
    </div>
    
    <div class="form-group">
        <label for="wifi_password">WiFi Password:</label>
        <input type="password" id="wifi_password">
    </div>
    
    <div class="form-group">
        <label for="transport_mode">Transport Mode:</label>
        <select id="transport_mode">
            <option value="0">BLE (WiBLE)</option>
            <option value="1">WiFi Solarman V5</option>
            <option value="2">RS-485</option>
        </select>
    </div>
    
    <div id="ble_settings" class="form-group">
        <label for="ble_mac">BLE MAC Address:</label>
        <input type="text" id="ble_mac" placeholder="AA:BB:CC:DD:EE:FF">
    </div>
    
    <div id="solarman_settings" class="form-group" style="display:none;">
        <label for="solarman_ip">Solarman IP:</label>
        <input type="text" id="solarman_ip" placeholder="192.168.1.100">
    </div>
    
    <div class="form-group">
        <label for="mqtt_server">MQTT Server:</label>
        <input type="text" id="mqtt_server" placeholder="mqtt.example.com">
    </div>
    
    <div class="form-group">
        <label for="mqtt_port">MQTT Port:</label>
        <input type="number" id="mqtt_port" value="8883">
    </div>
    
    <div class="form-group">
        <label for="mqtt_username">MQTT Username:</label>
        <input type="text" id="mqtt_username">
    </div>
    
    <div class="form-group">
        <label for="mqtt_password">MQTT Password:</label>
        <input type="password" id="mqtt_password">
    </div>
    
    <button onclick="saveConfig()">Save Configuration</button>
    
    <script>
        function scanWiFi() {
            fetch('/scan-wifi')
                .then(response => response.json())
                .then(data => {
                    let list = document.getElementById('wifi_list');
                    list.innerHTML = '<h3>Available Networks:</h3>';
                    data.forEach(network => {
                        let div = document.createElement('div');
                        div.innerHTML = `<label><input type="radio" name="wifi" value="${network.ssid}"> ${network.ssid} (${network.rssi}dBm)</label>`;
                        list.appendChild(div);
                    });
                });
        }
        
        function saveConfig() {
            let config = {
                device_id: document.getElementById('device_id').value,
                wifi_ssid: document.getElementById('wifi_ssid').value,
                wifi_password: document.getElementById('wifi_password').value,
                transport_mode: parseInt(document.getElementById('transport_mode').value),
                ble_mac: document.getElementById('ble_mac').value,
                solarman_ip: document.getElementById('solarman_ip').value,
                mqtt_server: document.getElementById('mqtt_server').value,
                mqtt_port: parseInt(document.getElementById('mqtt_port').value),
                mqtt_username: document.getElementById('mqtt_username').value,
                mqtt_password: document.getElementById('mqtt_password').value
            };
            
            fetch('/save-config', {
                method: 'POST',
                headers: {'Content-Type': 'application/json'},
                body: JSON.stringify(config)
            })
            .then(response => response.json())
            .then(data => {
                alert('Configuration saved! Device will restart.');
                setTimeout(() => location.reload(), 2000);
            });
        }
        
        document.getElementById('transport_mode').addEventListener('change', function() {
            let ble_settings = document.getElementById('ble_settings');
            let solarman_settings = document.getElementById('solarman_settings');
            
            if (this.value == '0') {
                ble_settings.style.display = 'block';
                solarman_settings.style.display = 'none';
            } else if (this.value == '1') {
                ble_settings.style.display = 'none';
                solarman_settings.style.display = 'block';
            } else {
                ble_settings.style.display = 'none';
                solarman_settings.style.display = 'none';
            }
        });
    </script>
</body>
</html>
  )";
  return html;
}

void WebServer::handleRoot() {
  if (captivePortal.active) {
    server.send(200, "text/html", getProvisioningPage());
  } else {
    server.send(200, "text/html", getStatusPage());
  }
}

void WebServer::handleProvisioning() {
  server.send(200, "text/html", getProvisioningPage());
}

void WebServer::handleSaveConfig() {
  // TODO: Реализация сохранения конфигурации
  server.send(200, "application/json", "{\"status\":\"success\"}");
}

void WebServer::handleScanWiFi() {
  // TODO: Реализация сканирования сетей WiFi
  String json = "[{\"ssid\":\"TestNetwork\",\"rssi\":-65}]";
  server.send(200, "application/json", json);
}

void WebServer::handleStatus() {
  // TODO: Реализация страницы статуса
  String html = "<h1>Deye Hub Status</h1><p>Online</p>";
  server.send(200, "text/html", html);
}

void WebServer::handleNotFound() {
  if (captivePortal.active) {
    server.send(200, "text/html", getProvisioningPage());
  } else {
    server.send(404, "text/plain", "Not found");
  }
}