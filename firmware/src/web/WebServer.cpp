#include "WebServer.h"
#include <Update.h>
#include <esp_ota_ops.h>
#include "version.h"
#include "../protocol/TelemetryCache.h"
#include "../protocol/SettingsCache.h"
#include "../network/LoggerDiscovery.h"
#include "../network/DiscoveryGate.h"
#include "../diag/RuntimeStats.h"
#include "../protocol/WriteGuard.h"
#include "../protocol/RegisterMap.h"
#include "LiveFields.h"
#include "../protocol/HistoryBuffer.h"
#include "../transport/BleWibleTransport.h"
#include "../protocol/DeyeProtocol.h"
#include <esp_system.h>

// Implemented in main.cpp.
extern DeyeProtocol* deyeProtocol;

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
  .tabs { display: flex; flex-wrap: wrap; gap: 8px; margin: 0 0 16px; }
  .tab { width: auto; flex: 1 1 auto; padding: 10px 12px; border-radius: 8px;
         border: 1px solid #dde3ea; background: #eef2f6; color: #333; margin: 0;
         font-size: 0.9rem; font-weight: 600; cursor: pointer; }
  .tab.active { background: #007cba; color: white; border-color: #007cba; }
  .tab:active { background: #005a9e; color: white; }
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
    <p class="subtitle">Настройка инвертора, локального сервера и облака</p>
    
    <div id="status"></div>
    
    <div class="tabs">
      <button type="button" class="tab active" data-tab="wifi" onclick="showTab('wifi')">Wi-Fi</button>
      <button type="button" class="tab" data-tab="inverter" onclick="showTab('inverter')">Инвертор</button>
      <button type="button" class="tab" data-tab="server" onclick="showTab('server')">Локальный сервер</button>
      <button type="button" class="tab" data-tab="cloud" onclick="showTab('cloud')">Cloud</button>
      <button type="button" class="tab" data-tab="network" onclick="showTab('network')">Сеть</button>
      <button type="button" class="tab" data-tab="service" onclick="showTab('service')">Служебное</button>
    </div>

    <form id="configForm" method="POST" action="/save">
      <div class="tab-pane" id="pane-wifi">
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

      </div>

      <div class="tab-pane hidden" id="pane-inverter">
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
          <label for="inverter_model">Модель инвертора</label>
          <select id="inverter_model" name="inverter_model">
            <option value="legacy_map" data-status="Старая таблица сохранена для совместимости с прежними настройками.">Legacy — прежняя таблица</option>
            <option value="unknown_model" data-status="Неизвестная модель: безопасный режим, только идентификация.">Не знаю / другая модель</option>
            <optgroup label="Однофазные, 48 В">
              <option value="sg01lp1_eu" data-status="Карта SG01LP1 пока не подтверждена — профиль телеметрии не включается.">SUN-xxK-SG01LP1-EU</option>
              <option value="sg02lp1_am2" data-status="Семейная карта SG02LP1, только предварительное чтение общих полей. Точная карта AM2 не подтверждена.">SUN-xxK-SG02LP1-EU-AM2</option>
              <option value="sg02lp1_am3" data-status="Семейная карта SG02LP1, только предварительное чтение общих полей. Официальная Modbus-карта AM3 не найдена; спорные поля отключены.">SUN-10/12K-SG02LP1-EU-AM3</option>
              <option value="sg02lp1_family" data-status="Общий профиль SG02LP1, если точный суффикс модели неизвестен.">SUN-xxK-SG02LP1-EU — семейство</option>
              <option value="sg03lp1_eu" data-status="Карта SG03LP1 не подтверждена — безопасный режим.">SUN-xxK-SG03LP1-EU</option>
              <option value="sg04lp1_sm1" data-status="Карта SG04LP1-SM1 не подтверждена — безопасный режим.">SUN-xxK-SG04LP1-EU-SM1</option>
              <option value="sg04lp1_sm2" data-status="Карта SG04LP1-SM2 не подтверждена — безопасный режим.">SUN-xxK-SG04LP1-EU-SM2</option>
              <option value="sg05lp1_eu" data-status="Карта SG05LP1 не подтверждена — безопасный режим.">SUN-xxK-SG05LP1-EU</option>
              <option value="sg06lp1_sm1" data-status="Карта SG06LP1-SM1 не подтверждена — безопасный режим.">SUN-xxK-SG06LP1-EU-SM1</option>
              <option value="sg06lp1_sm2" data-status="Карта SG06LP1-SM2 не подтверждена — безопасный режим.">SUN-xxK-SG06LP1-EU-SM2</option>
              <option value="sg01lp1_us" data-status="Отдельная Split-Phase карта США пока не подтверждена — безопасный режим.">SUN-xxK-SG01LP1-US</option>
            </optgroup>
            <optgroup label="Трёхфазные, 48 В">
              <option value="sg04lp3_eu" data-status="Карта SG04LP3 не подтверждена — безопасный режим.">SUN-xxK-SG04LP3-EU</option>
              <option value="sg05lp3_sm2" data-status="Карта SG05LP3-SM2 не подтверждена — безопасный режим.">SUN-xxK-SG05LP3-EU-SM2</option>
            </optgroup>
            <optgroup label="Трёхфазные, высоковольтные">
              <option value="sg01hp3_am2" data-status="Карта SG01HP3-AM2 не подтверждена — безопасный режим.">SUN-xxK-SG01HP3-EU-AM2</option>
              <option value="sg02hp3_am3" data-status="Карта SG02HP3-AM3 не подтверждена — безопасный режим.">SUN-xxK-SG02HP3-EU-AM3</option>
            </optgroup>
          </select>
          <div class="help" id="inverter_model_status" role="status">Выберите точную модель. Будет подключён только подходящий профиль регистров.</div>
        </div>
        <div id="solarman_fields" class="hidden">
          <div>
            <label for="inverter_ip">IP адрес инвертора *</label>
            <input type="text" id="inverter_ip" name="inverter_ip" placeholder="192.168.1.100">
          </div>
          <div>
            <label for="inverter_sn">SN логгера (не инвертора)</label>
            <input type="number" id="inverter_sn" name="inverter_sn" placeholder="3576343262" min="0">
            <div class="help">Для LSW5 — «Device serial number» на странице самого логгера. Пусто — прошивка возьмёт SN из ответа.</div>
          </div>
          <button type="button" class="btn-secondary" id="discoverBtn" onclick="discoverLogger()">Найти логгер в сети</button>
          <div class="help" id="discoverMsg">Поиск: UDP 48899, затем UDP 6021 (AT+YZVER), затем резервный TCP 8899. Для каждого ответа показываются IP, MAC, SN и уровень подтверждения. На время поиска опрос инвертора останавливается.</div>
        </div>

        <div id="ble_fields" class="hidden">
          <div>
            <label for="ble_mac">MAC адрес BLE логгера</label>
            <input type="text" id="ble_mac" name="ble_mac" placeholder="A4:C1:38:XX:XX:XX">
            <button type="button" class="btn-secondary" id="bleDiscoverBtn" onclick="discoverBleLogger()">Найти BLE логгер</button>
            <div class="help" id="bleDiscoverMsg">Сканирует BLE до 5 секунд. При успехе заполнит MAC и имя.</div>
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
        <div class="checkbox">
          <input type="checkbox" id="local_lock" name="local_lock" value="1">
          <label for="local_lock">Локальная блокировка записи (перекрывает любые команды)</label>
        </div>
        <div>
          <label for="power_scale">Масштаб мощности (0 = авто)</label>
          <select id="power_scale" name="power_scale">
            <option value="0">Авто</option>
            <option value="1">×1 (1 Вт)</option>
            <option value="10">×10 (10 Вт)</option>
          </select>
          <div class="help">Только если автоопределение ошиблось. Ручное значение главнее авто.</div>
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
      </div>

      <div class="tab-pane hidden" id="pane-server">
      <fieldset class="section"><legend>Локальный сервер (HTTP API)</legend>
        <div><label for="ingest_url">Адрес локального HTTP-приёмника</label>
        <input type="text" id="ingest_url" name="ingest_url" placeholder="https://sunlink.example/api/v1/ingest">
        <div class="help">Пусто — HTTP-отправка выключена. Передаются телеметрия и агрегаты устройства.</div></div>
        <div><label for="ingest_token">Токен устройства</label>
        <input type="password" id="ingest_token" name="ingest_token" autocomplete="new-password" placeholder="Оставьте пустым, чтобы не менять сохранённый токен">
        <div class="help">Передаётся локальному серверу как Bearer token. Сохранённое значение повторно не показывается.</div></div>
        <div><label for="ota_manifest_url">URL манифеста OTA</label>
        <input type="text" id="ota_manifest_url" name="ota_manifest_url" placeholder="https://server/api/v1/ota/manifest">
        <div class="help">Пусто — автоматическая проверка обновлений отключена. Проверка выполняется раз в 6 часов.</div></div>
      </fieldset></div>
      <div class="tab-pane hidden" id="pane-cloud">
      <fieldset class="section"><legend>Cloud · MQTT broker</legend>
        <div class="help">Пустой адрес брокера отключает облачную отправку. Локальный опрос инвертора продолжает работать независимо.</div>
        <div><label for="mqtt_server">Адрес брокера</label><input type="text" id="mqtt_server" name="mqtt_server" placeholder="j177d124.aka.eu-central-1.emqxsl.com"></div>
        <div class="row"><div><label for="mqtt_port">Порт</label><input type="number" id="mqtt_port" name="mqtt_port" value="8883" min="1" max="65535"></div>
        <div><label for="mqtt_use_tls">TLS</label><select id="mqtt_use_tls" name="mqtt_use_tls"><option value="1">Включено (8883)</option><option value="0">Отключено (только тестовая сеть)</option></select></div></div>
        <div><label for="mqtt_client_id">Client ID устройства</label><input type="text" id="mqtt_client_id" name="mqtt_client_id" placeholder="deye-XXXXXX"><div class="help">Уникальное имя клиента MQTT. По умолчанию используется Device ID платы.</div></div>
        <div><label for="mqtt_username">Username</label><input type="text" id="mqtt_username" name="mqtt_username" autocomplete="username"></div>
        <div><label for="mqtt_password">Password / API Key</label><input type="password" id="mqtt_password" name="mqtt_password" autocomplete="new-password" placeholder="Введите пароль; сохранённый пароль не показывается"><div class="help">Пароль хранится во внутренней конфигурации платы и не возвращается в диагностических ответах.</div></div>
      </fieldset>
      <fieldset class="section"><legend>Сертификат TLS (CA)</legend>
        <div class="help">Для TLS требуется доверенный CA-сертификат EMQX в формате PEM/CRT. Непроверенное TLS-соединение не используется.</div>
        <label for="cloud_ca_file">Файл CA certificate (.pem / .crt)</label><input type="file" id="cloud_ca_file" accept=".pem,.crt,application/x-pem-file">
        <button type="button" class="btn-secondary" id="cloudCaUploadBtn" onclick="uploadCloudCa()">Загрузить CA-сертификат</button><div class="help" id="cloudCaStatus">Выберите CA-файл для загрузки.</div>
      </fieldset>
      <fieldset class="section"><legend>Защита MQTT-команд</legend>
        <div><label for="link_secret">Секрет подписи команд (HMAC-SHA256)</label><input type="password" id="link_secret" name="link_secret" autocomplete="new-password" placeholder="Необязательно"></div>
        <div class="checkbox"><input type="checkbox" id="link_require_sig" name="link_require_sig" value="1"><label for="link_require_sig">Принимать только подписанные команды</label></div>
        <div class="help">Защита входящих MQTT-команд. Режим чтения инвертора остаётся отдельным ограничением.</div>
      </fieldset></div>
      <div class="tab-pane hidden" id="pane-network">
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
        <div class="checkbox">
          <input type="checkbox" id="fallback_ap" name="fallback_ap" value="1" checked>
          <label for="fallback_ap">Запасная точка доступа при потере Wi-Fi (5 минут или 5 неудач подряд)</label>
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
      </div>

      <div class="tab-pane hidden" id="pane-service">
      <fieldset class="section">
        <legend>Служебные страницы</legend>
        <button type="button" class="btn-secondary" onclick="location.href='/status'">Состояние устройства (/status)</button>
        <button type="button" class="btn-secondary" onclick="location.href='/api/live'">Живые данные (/api/live)</button>
        <button type="button" class="btn-secondary" onclick="location.href='/scan'">Сканировать WiFi сети</button>
        <button type="button" class="btn-secondary" onclick="location.href='/ota/status'">Раздел прошивки (/ota/status)</button>
        <button type="button" class="btn-secondary" onclick="location.href='/ota'">Обновление прошивки (OTA)</button>
        <button type="button" class="btn-secondary" onclick="if(confirm('Перезагрузить устройство?')) location.href='/reboot'">Перезагрузить</button>
      </fieldset>
      </div>

      <button type="submit" id="submitBtn">Сохранить и перезагрузить</button>
    </form>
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

// Router-style tabs: one group of fields is visible at a time. All fields stay
// inside the form, so the save button works from any tab.
function showTab(name) {
  document.querySelectorAll('.tab').forEach(function(t) {
    t.classList.toggle('active', t.dataset.tab === name);
  });
  document.querySelectorAll('.tab-pane').forEach(function(p) {
    p.classList.toggle('hidden', p.id !== 'pane-' + name);
  });
  if (history.replaceState) history.replaceState(null, '', '#' + name);
}
(function () {
  const wanted = (location.hash || '').replace('#', '');
  if (document.getElementById('pane-' + wanted)) showTab(wanted);
})();

async function discoverLogger(){
  const btn=document.getElementById('discoverBtn');
  const msg=document.getElementById('discoverMsg');
  btn.disabled=true; btn.textContent='Поиск...';
  msg.textContent='Поиск логгеров: UDP 48899 и UDP 6021, затем резервная проверка TCP 8899. Подождите...';
  try{
    const r=await fetch('/api/discover/all',{cache:'no-store'}); const data=await r.json();
    const list=Array.isArray(data) ? data : (data.devices || []);
    if(Array.isArray(list) && list.length){
      msg.textContent='';
      list.forEach((item,index)=>{
        const card=document.createElement('div');
        card.style.cssText='border:1px solid #d8dee8;border-radius:9px;padding:10px;margin-top:8px;background:#fff;color:#263247';
        const title=document.createElement('strong');
        title.textContent='Deye Logger '+(index+1)+(item.identity_verified?' · личность подтверждена':' · кандидат, нужна проверка');
        card.appendChild(title);
        const details=document.createElement('div');
        details.style.cssText='font-size:.82rem;line-height:1.55;margin:5px 0 8px;white-space:pre-line';
        details.textContent='IP: '+(item.ip||'—')+'\nMAC: '+(item.mac||'не получен')+'\nSN логгера: '+(item.sn||'не получен')+
          (item.inverter_sn?'\nSN инвертора: '+item.inverter_sn:'')+(item.version?'\nПрошивка логгера: '+item.version:'')+
          '\nМетод: '+(item.source||'неизвестен');
        card.appendChild(details);
        if(item.identity_verified === true && item.sn){
          const choose=document.createElement('button');
          choose.type='button'; choose.textContent='Выбрать подтверждённый логгер';
          choose.style.cssText='padding:9px 12px;font-size:.88rem';
          choose.addEventListener('click',()=>{
            document.getElementById('inverter_ip').value=item.ip||'';
            document.getElementById('inverter_sn').value=item.sn;
            msg.textContent='Выбран подтверждённый логгер '+(item.ip||'')+' · MAC '+(item.mac||'не получен')+
              ' · SN '+item.sn+'. Проверьте настройки и сохраните.';
            msg.style.color='#245b35';
          });
          card.appendChild(choose);
        } else {
          const blocked=document.createElement('div');
          blocked.style.cssText='font-size:.82rem;color:#8a5a00;font-weight:600';
          blocked.textContent='Выбор заблокирован: серийный номер логгера не подтверждён.';
          card.appendChild(blocked);
        }
        msg.appendChild(card);
      });
      if(list.some(x=>!x.identity_verified)){
        const note=document.createElement('div');
        note.style.cssText='margin-top:8px;color:#8a5a00';
        note.textContent='Важно: UDP-ответ с версией или открытый TCP-порт сами по себе не подтверждают серийный номер. Для таких кандидатов MAC/SN могут быть недоступны.';
        msg.appendChild(note);
      }
    } else {
      msg.textContent='Логгер не найден: '+(data.error || 'проверьте, что плата и логгер находятся в одной локальной сети.');
    }
  }catch(e){ msg.textContent='Ошибка поиска: '+e; }
  btn.disabled=false; btn.textContent='Найти логгер в сети';
}async function discoverBleLogger(){
  const btn=document.getElementById('bleDiscoverBtn');
  const msg=document.getElementById('bleDiscoverMsg');
  btn.disabled=true; btn.textContent='Поиск...'; msg.textContent='Сканирование BLE до 5 секунд...';
  try{
    const r=await fetch('/api/ble/scan'); const list=await r.json();
    if(Array.isArray(list) && list.length){
      const choice = prompt('Найдены BLE устройства:\n'+list.map((x,i)=> (i+1)+'. '+(x.name||'(без имени)')+'  '+x.mac+'  ('+x.rssi+' dBm)').join('\n')+'\n\nВведите номер нужного:', '1');
      const idx = parseInt(choice,10)-1;
      if(!isNaN(idx) && idx>=0 && idx<list.length){
        document.getElementById('ble_mac').value=list[idx].mac;
        msg.textContent='Выбран BLE логгер '+list[idx].mac+(list[idx].name?', имя '+list[idx].name:'')+'. Проверьте и сохраните.';
      } else {
        msg.textContent='Выбор отменён.';
      }
    } else {
      msg.textContent='BLE устройства не найдены. Включите логгер и попробуйте снова.';
    }
  }catch(e){ msg.textContent='Ошибка запроса: '+e; }
  btn.disabled=false; btn.textContent='Найти BLE логгер';
}

async function uploadCloudCa(){
  const input=document.getElementById('cloud_ca_file'), btn=document.getElementById('cloudCaUploadBtn'), status=document.getElementById('cloudCaStatus');
  if(!input.files || !input.files[0]){status.textContent='Сначала выберите PEM/CRT файл.';return;}
  const file=input.files[0]; if(file.size===0 || file.size>8192){status.textContent='Размер CA-сертификата должен быть от 1 до 8192 байт.';return;}
  btn.disabled=true; btn.textContent='Загрузка...';
  try{const body=new FormData(); body.append('ca_file',file,file.name); const response=await fetch('/cloud/ca',{method:'POST',body:body,cache:'no-store'}); const data=await response.json(); status.textContent=data.message || (response.ok?'CA-сертификат сохранён.':'Ошибка загрузки.'); status.style.color=response.ok?'#245b35':'#9b1c1c';}
  catch(e){status.textContent='Ошибка загрузки: '+e;}
  btn.disabled=false; btn.textContent='Загрузить CA-сертификат';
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

// Control page: shows the inverter settings that the whitelist allows to write.
// Values come from SettingsCache (read by the poller every 60 s); every write
// still goes through /api/write and the WriteGuard whitelist in DeyeProtocol.
const char WebServerManager::CONTROL_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Deye Hub - управление</title>
<style>
  * { box-sizing: border-box; }
  body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
         margin: 0; padding: 20px; background: #f5f5f5; color: #333; }
  .container { max-width: 520px; margin: 0 auto; }
  .card { background: #fff; border-radius: 12px; padding: 20px;
          box-shadow: 0 2px 8px rgba(0,0,0,.1); margin-bottom: 16px; }
  h1 { font-size: 1.4rem; margin: 0 0 6px; color: #007cba; }
  h2 { font-size: 1.05rem; margin: 0 0 12px; padding-bottom: 8px; border-bottom: 1px solid #eee; }
  .sub { color: #666; font-size: .88rem; margin: 0 0 12px; }
  .top { display: flex; gap: 8px; margin-bottom: 14px; }
  .top button { flex: 1; padding: 10px; border: 1px solid #dde3ea; background: #eef2f6;
                border-radius: 8px; font-size: .9rem; font-weight: 600; cursor: pointer; }
  .field { margin-bottom: 14px; padding-bottom: 14px; border-bottom: 1px solid #f2f2f2; }
  .field:last-child { border-bottom: 0; padding-bottom: 0; margin-bottom: 0; }
  .field label { display: block; font-weight: 600; font-size: .9rem; margin-bottom: 6px; }
  .field label span { color: #999; font-weight: 400; font-size: .85rem; }
  .row { display: flex; gap: 8px; align-items: center; }
  input, select { flex: 1; width: 100%; padding: 10px; border: 1px solid #ddd; border-radius: 8px;
                  font-size: 1rem; background: #fafafa; }
  input:focus, select:focus { outline: none; border-color: #007cba; background: #fff; }
  input[type=checkbox] { flex: none; width: 22px; height: 22px; }
  .row button { width: auto; padding: 10px 14px; white-space: nowrap; background: #007cba; color: #fff;
                border: 0; border-radius: 8px; font-size: .88rem; font-weight: 600; cursor: pointer; }
  .row button:active { background: #005a9e; }
  .row button:disabled { background: #ccc; cursor: not-allowed; }
  .res { font-size: .82rem; margin-top: 4px; color: #666; min-height: 1em; }
  .res.ok { color: #1a7a42; }
  .res.bad { color: #b33; }
  .warn { background: #fff6e5; color: #8a5a00; padding: 10px 12px; border-radius: 8px;
          font-size: .88rem; margin-bottom: 12px; }
  .hidden { display: none; }
  #src { font-size: .82rem; color: #666; margin: 0 0 10px; }
  .journal { font-size: .85rem; color: #444; margin: 0; padding-left: 18px; }
  .journal li { margin-bottom: 4px; }
</style>
</head>
<body><div class="container">
<div class="card">
<h1>Управление инвертором</h1>
<p class="sub">Каждая запись проходит белый список адресов. После записи плата читает регистр обратно и сверяет значение. Не больше 20 записей в минуту.</p>
<div class="top">
  <button id="reload" type="button">Обновить</button>
  <button id="home" type="button">На главную</button>
  <button id="settings" type="button">Настройки</button>
</div>
<p id="src">Чтение настроек...</p>
<div id="warn" class="warn hidden"></div>
<div id="fields"></div>
</div>
<div class="card">
<h2>Последние записи</h2>
<ul class="journal" id="journal"><li>нет записей</li></ul>
</div>
</div>
<script>
var F = [
 {k:'work_mode_code', a:0x00F4, n:'Рабочий режим', t:'sel', o:[[0,'Продажа в сеть'],[1,'Нулевой экспорт в нагрузку'],[2,'Нулевой экспорт по CT']]},
 {k:'energy_pattern', a:0x00F3, n:'Приоритет энергии', t:'sel', o:[[0,'Сначала батарея'],[1,'Сначала нагрузка']]},
 {k:'grid_charge', a:0x00E8, n:'Заряд от сети', t:'chk'},
 {k:'generator_charge', a:0x00E7, n:'Заряд от генератора', t:'chk'},
 {k:'max_charge_a', a:0x00D2, n:'Макс. ток заряда, А', t:'num', min:0, max:240},
 {k:'max_discharge_a', a:0x00D3, n:'Макс. ток разряда, А', t:'num', min:0, max:240},
 {k:'grid_charge_a', a:0x00E6, n:'Ток заряда от сети, А', t:'num', min:0, max:240},
 {k:'grid_charge_start_soc', a:0x00E5, n:'SOC начала заряда от сети, %', t:'num', min:0, max:100},
 {k:'shutdown_soc', a:0x00D9, n:'SOC отключения, %', t:'num', min:0, max:100},
 {k:'restart_soc', a:0x00DA, n:'SOC перезапуска, %', t:'num', min:0, max:100},
 {k:'zero_export_w', a:0x00CE, n:'Нулевой экспорт, Вт', t:'num', min:0, max:1000},
 {k:'max_sell_w', a:0x00F5, n:'Макс. продажа в сеть, Вт', t:'num', min:0, max:30000}
];
var box = document.getElementById('fields'), warn = document.getElementById('warn'),
    src = document.getElementById('src'), jl = document.getElementById('journal'),
    EN = false, busy = false;

function hex(a) { return '0x' + ('0000' + a.toString(16).toUpperCase()).slice(-4); }

F.forEach(function (f) {
  var d = document.createElement('div'); d.className = 'field';
  var l = document.createElement('label');
  l.appendChild(document.createTextNode(f.n + ' '));
  var sp = document.createElement('span'); sp.textContent = hex(f.a);
  l.appendChild(sp);
  var row = document.createElement('div'); row.className = 'row';
  var c;
  if (f.t === 'sel') {
    c = document.createElement('select');
    f.o.forEach(function (p) {
      var o = document.createElement('option');
      o.value = String(p[0]); o.textContent = p[1]; c.appendChild(o);
    });
  } else if (f.t === 'chk') {
    c = document.createElement('input'); c.type = 'checkbox';
  } else {
    c = document.createElement('input'); c.type = 'number'; c.min = f.min; c.max = f.max; c.step = '1';
  }
  c.id = 'f-' + f.k;
  var b = document.createElement('button'); b.type = 'button'; b.textContent = 'Записать';
  b.disabled = true;
  var r = document.createElement('div'); r.className = 'res'; r.id = 'r-' + f.k;
  b.onclick = function () { send(f, c, b, r); };
  row.appendChild(c); row.appendChild(b);
  d.appendChild(l); d.appendChild(row); d.appendChild(r);
  box.appendChild(d);
});

function valueOf(f, c) { return f.t === 'chk' ? (c.checked ? 1 : 0) : Number(c.value); }

function setEnabled() {
  var bs = document.querySelectorAll('.row button');
  for (var i = 0; i < bs.length; i++) bs[i].disabled = !EN || busy;
}

function apply(s) {
  F.forEach(function (f) {
    var c = document.getElementById('f-' + f.k);
    if (!c) return;
    if (f.k === 'energy_pattern') { c.value = (s.energy_pattern === 'load_first') ? '1' : '0'; return; }
    if (f.t === 'chk') { c.checked = !!s[f.k]; return; }
    if (s[f.k] !== undefined) c.value = s[f.k];
  });
}

function load() {
  fetch('/api/settings').then(function (x) { return x.json(); }).then(function (d) {
    EN = !!d.writes_enabled;
    if (!EN) {
      warn.className = 'warn';
      warn.textContent = d.read_only
        ? 'Запись выключена: включён режим «только чтение». Снимите галочку read_only на вкладке «Инвертор».'
        : 'Запись выключена локальной блокировкой. Снимите галочку local_lock на вкладке «Инвертор».';
    } else {
      warn.className = 'warn hidden';
    }
    if (!d.available) {
      src.textContent = 'Настройки ещё не прочитаны. Нажмите «Обновить».';
    } else if (d.age_sec < 90) {
      src.textContent = 'Настройки прочитаны ' + d.age_sec + ' с назад.';
    } else {
      src.textContent = 'Настройки прочитаны ' + Math.round(d.age_sec / 60) + ' мин назад.';
    }
    if (d.settings) apply(d.settings);
    setEnabled();
  }).catch(function () { src.textContent = 'Не удалось получить настройки.'; });
}

function journal() {
  fetch('/api/writes').then(function (x) { return x.json(); }).then(function (list) {
    if (!list.length) { jl.innerHTML = '<li>нет записей</li>'; return; }
    var h = '';
    list.slice(0, 8).forEach(function (e) {
      h += '<li>' + hex(e.addr) + ' = ' + e.value + ' - ' +
           (e.ok ? 'ок' : ('ошибка: ' + (e.error || '?'))) + '</li>';
    });
    jl.innerHTML = h;
  }).catch(function () {});
}

function send(f, c, b, r) {
  if (busy) return;
  var v = valueOf(f, c);
  if (f.t !== 'chk' && (isNaN(v) || v < f.min || v > f.max)) {
    r.className = 'res bad'; r.textContent = 'Значение от ' + f.min + ' до ' + f.max;
    return;
  }
  if (!confirm('Записать ' + hex(f.a) + ' = ' + v + '?')) return;
  busy = true; setEnabled();
  r.className = 'res'; r.textContent = 'Отправлено, ждём подтверждения...';
  fetch('/api/write?addr=' + hex(f.a) + '&value=' + v, { method: 'POST' })
    .then(function (x) { return x.json(); })
    .then(function (d) {
      if (!d.queued) throw new Error(d.error || 'очередь занята');
      setTimeout(function () { verify(f, r); }, 4000);
    })
    .catch(function (e) {
      busy = false; setEnabled();
      r.className = 'res bad'; r.textContent = 'Не записано: ' + e.message;
    });
}

function verify(f, r) {
  fetch('/api/writes').then(function (x) { return x.json(); }).then(function (list) {
    var hit = null;
    for (var i = 0; i < list.length; i++) { if (list[i].addr === f.a) { hit = list[i]; break; } }
    busy = false; setEnabled();
    if (!hit) { r.className = 'res'; r.textContent = 'Запись в очереди. Проверьте позже.'; }
    else if (hit.ok) { r.className = 'res ok'; r.textContent = 'Записано и проверено: ' + hit.value; }
    else { r.className = 'res bad'; r.textContent = 'Ошибка: ' + (hit.error || 'неизвестно'); }
    journal(); load();
  }).catch(function () { busy = false; setEnabled(); });
}

document.getElementById('reload').onclick = function () {
  src.textContent = 'Чтение с инвертора...';
  fetch('/api/settings/refresh', { method: 'POST' }).then(function () {
    setTimeout(function () { load(); journal(); }, 5000);
  }).catch(function () { src.textContent = 'Не удалось отправить запрос.'; });
};
document.getElementById('home').onclick = function () { location.href = '/'; };
document.getElementById('settings').onclick = function () { location.href = '/config'; };

load(); journal();
setInterval(function () { if (!busy) { load(); journal(); } }, 15000);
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
  server.on("/cloud/ca", HTTP_POST,
    [this]() {
      if (!configMode && !captivePortalActive && !authenticate()) {
        server.requestAuthentication(BASIC_AUTH, "Deye Hub");
        return;
      }
      server.sendHeader("Cache-Control", "no-store");
      server.send(caUploadValid ? 200 : 400, "application/json",
        caUploadValid ? "{\"ok\":true,\"message\":\"CA-сертификат проверен и сохранён.\"}"
                      : "{\"ok\":false,\"message\":\"CA-сертификат не принят: проверьте PEM/CRT файл.\"}");
    },
    [this]() { handleCloudCaUpload(); });
  server.on("/finish", HTTP_POST, [this]() {
    server.send(200, "text/html; charset=utf-8", "<html><body style='font-family:sans-serif;padding:20px'><h3>Перезагрузка... Подключайтесь к вашей Wi-Fi сети и откройте устройство по IP.</h3></body></html>");
    delay(800);
    ESP.restart();
  });
  server.on("/scan", HTTP_GET, [this]() { handleScan(); });
  server.on("/reboot", HTTP_GET, [this]() { handleReboot(); });
  server.on("/status", HTTP_GET, [this]() { handleStatus(); });
  server.on("/api/discover", HTTP_GET, [this]() { handleApiDiscover(); });
  server.on("/api/discover/all", HTTP_GET, [this]() { handleApiDiscoverAll(); });
  server.on("/api/probe", HTTP_GET, [this]() { handleApiProbe(); });
  server.on("/api/ble/discover", HTTP_GET, [this]() { handleApiBleDiscover(); });
  server.on("/api/ble/scan", HTTP_GET, [this]() { handleApiBleScan(); });
  server.on("/api/rotate_token", HTTP_POST, [this]() { handleApiRotateToken(); });
  server.on("/api/live", HTTP_GET, [this]() { handleApiLive(); });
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
  StaticJsonDocument<3072> d;
  d["wifi_ssid"] = c.wifi_ssid;
  d["transport_mode"] = (int)c.transport_mode;
  d["inverter_profile"] = c.inverter_profile;
  d["inverter_model"] = c.inverter_model;
  d["protocol_version"] = c.protocol_version;
  d["inverter_ip"] = c.inverter_ip;
  d["inverter_sn"] = c.inverter_sn;
  d["modbus_slave_id"] = c.modbus_slave_id;
  d["rs485_baud"] = c.rs485_baud;
  d["ble_mac"] = c.ble_mac;
  d["ble_keep_connected"] = c.ble_keep_connected;
  d["read_only"] = c.read_only;
  d["local_lock"] = c.local_lock;
  d["power_scale"] = c.power_scale;
  d["mqtt_server"] = c.mqtt_server;
  d["mqtt_port"] = c.mqtt_port;
  d["mqtt_use_tls"] = c.mqtt_use_tls ? 1 : 0;
  d["mqtt_client_id"] = c.mqtt_client_id;
  d["mqtt_username"] = c.mqtt_username;
  d["ingest_url"] = c.ingest_url;
  d["ota_manifest_url"] = c.ota_manifest_url;
  d["link_require_sig"] = c.link_require_sig;
  d["mqtt_allow_insecure"] = c.mqtt_allow_insecure;
  d["poll_interval_sec"] = c.poll_interval_sec;
  d["transport_timeout_ms"] = c.transport_timeout_ms;
  d["hostname"] = c.hostname;
  d["ap_always_on"] = c.ap_always_on;
  d["fallback_ap"] = c.fallback_ap;
  d["static_ip"] = c.static_ip;
  d["gateway"] = c.gateway;
  d["subnet"] = c.subnet;
  d["dns1"] = c.dns1;
  d["web_username"] = c.web_username;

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
    "var model=document.getElementById('inverter_model');if(model){if(!C.inverter_model){model.value=C.inverter_profile==='deye_sg02lp1_family_candidate'?'sg02lp1_family':(C.inverter_profile==='identity_only'?'unknown_model':'legacy_map');}var hint=document.getElementById('inverter_model_status');var showHint=function(){var opt=model.options[model.selectedIndex];if(hint&&opt)hint.textContent=opt.getAttribute('data-status')||'';};model.addEventListener('change',showHint);showHint();}"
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
  html.reserve(4200);
  html += "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
          "<title>Deye Hub</title><style>body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;margin:0;padding:20px;background:#f5f5f5;color:#222}"
          ".card{max-width:520px;margin:0 auto;background:#fff;border-radius:12px;padding:24px;box-shadow:0 2px 8px rgba(0,0,0,.1)}"
          "code{background:#f3f3f3;padding:2px 5px;border-radius:4px} .ok{color:#1a7a42} .bad{color:#b33}"
          "a.btn{display:inline-block;margin-top:16px;padding:12px 16px;background:#007cba;color:#fff;text-decoration:none;border-radius:8px;font-weight:600}"
          "button.sw{display:block;width:100%;margin-top:10px;padding:12px 16px;background:#8a5a00;color:#fff;border:0;border-radius:8px;font-size:1rem;font-weight:600;cursor:pointer}"
          "button.sw:disabled{background:#ccc;cursor:not-allowed}"
          ".slotbox{margin-top:18px;padding-top:14px;border-top:1px solid #eee;font-size:.92em;color:#444}"
          ".slotbox .hint{color:#666;font-size:.88em;margin:6px 0 0}"
          "</style></head><body><div class='card'>"
          "<h1 style='margin:0 0 12px;color:#007cba'>Deye Hub</h1>";
  if (connected) {
    html += "<p class='ok'><b>Wi‑Fi подключен:</b> " + staSsid + "</p>";
    html += "<p><b>IP адрес устройства:</b> <code>" + ip + "</code></p>";
    html += "<p>Для настройки инвертора и MQTT откройте <a class='btn' href='/config'>Открыть настройки</a></p>";
    // Rollback must not hide behind /ota: the switch is on the main page.
    html += "<div class='slotbox'><b>Раздел прошивки:</b> <span id='sl'>проверка...</span>"
            "<button type='button' class='sw' id='sw' disabled>Переключить раздел</button>"
            "<p class='hint' id='msg'>Основной — <code>app0</code>, Аварийный — <code>app1</code>. "
            "Настройки в LittleFS сохраняются.</p></div>"
            "<script>"
            "var sw=document.getElementById('sw'),sl=document.getElementById('sl'),msg=document.getElementById('msg');"
            "function st(){fetch('/ota/status').then(function(r){return r.json();}).then(function(d){"
            "sl.textContent=d.running_name+' ('+d.running_label+')';"
            "sw.disabled=!d.can_switch;"
            "msg.textContent=d.can_switch?('Можно переключить на: '+d.next_name+' ('+d.next_label+')')"
            ":'В другом разделе нет прошивки, переключать некуда.';"
            "}).catch(function(){sl.textContent='не удалось прочитать';});}"
            "st();sw.addEventListener('click',function(){"
            "if(!confirm('Переключить раздел и перезагрузиться?'))return;"
            "sw.disabled=true;msg.textContent='Переключение...';"
            "fetch('/ota/switch',{method:'POST'}).then(function(r){return r.json();}).then(function(d){"
            "msg.textContent=d.ok?('Переключено на '+d.switched_to_name+'. Перезагрузка...'):('Ошибка: '+d.error);"
            "if(!d.ok)sw.disabled=false;}).catch(function(){msg.textContent='Перезагрузка...';});});"
            "</script>";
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
  if (server.hasArg("wifi_password") && !server.arg("wifi_password").isEmpty()) newCfg.wifi_password = server.arg("wifi_password");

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
    newCfg.local_lock = server.hasArg("local_lock");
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
    if (server.hasArg("mqtt_password") && !server.arg("mqtt_password").isEmpty()) newCfg.mqtt_password = server.arg("mqtt_password");
    if (server.hasArg("ingest_url")) {
      newCfg.ingest_url = server.arg("ingest_url");
      newCfg.ingest_url.trim();
    }
    if (server.hasArg("ingest_token") && !server.arg("ingest_token").isEmpty()) {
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
    newCfg.ap_always_on = server.hasArg("ap_always_on");
    newCfg.fallback_ap = server.hasArg("fallback_ap");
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
    if (server.hasArg("web_password") && !server.arg("web_password").isEmpty()) newCfg.web_password = server.arg("web_password");
    if (server.hasArg("link_secret") && !server.arg("link_secret").isEmpty()) {
      newCfg.link_secret = server.arg("link_secret");
      newCfg.link_secret.trim();
      if (newCfg.link_secret.length() > 64) {
        server.send(400, "text/plain; charset=utf-8", "Секрет подписи: не больше 64 символов");
        return;
      }
    }
    newCfg.link_require_sig = server.hasArg("link_require_sig");
    newCfg.mqtt_allow_insecure = false; // TLS verification is mandatory for Cloud connections.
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
void WebServerManager::handleCloudCaUpload() {
  if (!configMode && !captivePortalActive && !authenticate()) return;
  HTTPUpload& upload = server.upload();
  static size_t uploadedBytes = 0;
  if (upload.status == UPLOAD_FILE_START) {
    uploadedBytes = 0; caUploadValid = false;
    if (upload.filename.length() < 4 ||
        (!upload.filename.endsWith(".pem") && !upload.filename.endsWith(".PEM") &&
         !upload.filename.endsWith(".crt") && !upload.filename.endsWith(".CRT"))) return;
    if (!LittleFS.exists("/certs")) LittleFS.mkdir("/certs");
    if (LittleFS.exists("/certs/ca.crt.tmp")) LittleFS.remove("/certs/ca.crt.tmp");
    caUploadFile = LittleFS.open("/certs/ca.crt.tmp", "w");
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (!caUploadFile || uploadedBytes + upload.currentSize > 8192) { if (caUploadFile) caUploadFile.close(); return; }
    size_t written = caUploadFile.write(upload.buf, upload.currentSize); uploadedBytes += written;
    if (written != upload.currentSize) caUploadFile.close();
  } else if (upload.status == UPLOAD_FILE_END) {
    if (caUploadFile) caUploadFile.close();
    File check = LittleFS.open("/certs/ca.crt.tmp", "r"); String pem;
    if (check && check.size() > 0 && check.size() <= 8192) pem = check.readString();
    if (check) check.close();
    if (pem.indexOf("-----BEGIN CERTIFICATE-----") >= 0 && pem.indexOf("-----END CERTIFICATE-----") >= 0) {
      if (LittleFS.exists("/certs/ca.crt")) LittleFS.remove("/certs/ca.crt");
      caUploadValid = LittleFS.rename("/certs/ca.crt.tmp", "/certs/ca.crt");
    }
    if (!caUploadValid && LittleFS.exists("/certs/ca.crt.tmp")) LittleFS.remove("/certs/ca.crt.tmp");
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (caUploadFile) caUploadFile.close();
    if (LittleFS.exists("/certs/ca.crt.tmp")) LittleFS.remove("/certs/ca.crt.tmp");
    caUploadValid = false;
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

void WebServerManager::handleControl() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", CONTROL_HTML);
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
  StaticJsonDocument<3072> doc;
  RuntimeStats::Snapshot st = RuntimeStats::get();
  const esp_partition_t* running = esp_ota_get_running_partition();

  doc["device_id"] = config.getMqttClientId();
  doc["fw_version"] = DEYE_HUB_VERSION;
  doc["cloud_ca_installed"] = LittleFS.exists("/certs/ca.crt");
  doc["wifi_connected"] = WiFi.isConnected();
  doc["ip"] = WiFi.localIP().toString();
  doc["hostname"] = config.getHostname().isEmpty() ? config.getMqttClientId() : config.getHostname();
  doc["rssi"] = WiFi.RSSI();
  doc["transport"] = (TransportMode)config.getTransportMode();
  doc["transport_name"] = st.transportName;
  doc["transport_connected"] = st.transportConnected;
  doc["transport_error"] = st.transportError;
  doc["inverter_ip"] = config.getInverterIP();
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

void WebServerManager::handleApiDiscoverAll() {
  if (!configMode && !captivePortalActive) {
    if (!authenticate()) {
      server.requestAuthentication(BASIC_AUTH, "Deye Hub");
      return;
    }
  }

  const String configured = config.getInverterIP();
  const bool configuredWasLive = RuntimeStats::get().transportConnected;

  // Some loggers accept only a few TCP clients, and polling keeps one busy. The
  // poller releases its connection so the probe reaches the logger.
  DiscoveryGate::begin();
  for (int i = 0; i < 40 && RuntimeStats::get().transportConnected; i++) delay(100);

  auto all = LoggerDiscovery::discoverAll(5000, configured);
  DiscoveryGate::end();

  DynamicJsonDocument doc(4096);
  JsonObject root = doc.to<JsonObject>();
  JsonArray arr = root.createNestedArray("devices");
  bool configuredListed = false;
  for (auto& r : all) {
    if (!r.found) continue;
    JsonObject o = arr.createNestedObject();
    o["ip"] = r.ip;
    o["mac"] = r.mac;
    o["sn"] = r.sn;
    o["inverter_sn"] = r.inverterSerial;
    o["version"] = r.version;
    o["source"] = r.source;
    o["identity_verified"] = r.identityVerified;
    if (!configured.isEmpty() && r.ip == configured) configuredListed = true;
  }

  // The gateway already polls this address, so it is a logger even when the
  // probe is refused.
  if (!configuredListed && configuredWasLive && !configured.isEmpty()) {
    JsonObject o = arr.createNestedObject();
    o["ip"] = configured;
    o["mac"] = "";
    o["sn"] = config.getInverterSN();
    o["note"] = "configured logger in use";
    o["source"] = "configured-live";
    o["identity_verified"] = true;
  }
  if (arr.size() == 0) {
    String err = all.empty() ? String("No result") : all[0].error;
    if (err.isEmpty()) err = "No logger answered on UDP 48899, UDP 6021 or TCP 8899";
    root["error"] = err;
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
  const bool ok = otaApplyUpdate(error);
  if (!ok) {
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
