/* Deye Hub MQTT dialog for TEXHIKA 0.2.3 UI. Self-contained overlay. */
(function () {
  'use strict';
  function call(method, args) { try { if (window.DeyeHubNative) return DeyeHubNative.call(method, JSON.stringify(args === undefined ? [] : (Array.isArray(args) ? args : [args]))); } catch (e) {} return ''; }
  function el(tag, cls, html) { var e = document.createElement(tag); if (cls) e.className = cls; if (html) e.innerHTML = html; return e; }

  var btn = el('button', 'dh-mqtt-fab', 'MQTT');
  btn.style.cssText = 'position:fixed;right:14px;bottom:14px;z-index:9999;padding:10px 14px;border-radius:999px;border:none;background:#1f6feb;color:#fff;font-weight:700;cursor:pointer;box-shadow:0 4px 12px rgba(0,0,0,.25)';
  document.body.appendChild(btn);

  var dlg = el('div', 'dh-mqtt-dlg');
  dlg.style.cssText = 'position:fixed;inset:0;z-index:10000;display:none;align-items:center;justify-content:center;background:rgba(0,0,0,.45)';
  dlg.innerHTML = '' +
    '<div style="background:#fff;border-radius:12px;padding:16px;width:min(420px,92vw);max-height:90vh;overflow:auto;font-family:system-ui,sans-serif">' +
    '<h3 style="margin:0 0 10px">MQTT · Deye Hub</h3>' +
    '<label>Хост брокера<br><input id="dh_host" style="width:100%"></label><br>' +
    '<label>Порт<br><input id="dh_port" style="width:100%" value="8883"></label><br>' +
    '<label>Device ID<br><input id="dh_device" style="width:100%"></label><br>' +
    '<label>Користувач<br><input id="dh_user" style="width:100%"></label><br>' +
    '<label>Пароль<br><input id="dh_pass" type="password" style="width:100%"></label><br>' +
    '<label>Topic prefix<br><input id="dh_prefix" style="width:100%" value="deye"></label><br>' +
    '<label><input type="checkbox" id="dh_tls" checked> TLS</label><br><br>' +
    '<label>CA-сертифікат (PEM)<br><textarea id="dh_cert" rows="6" style="width:100%;font-family:monospace;font-size:11px" placeholder="-----BEGIN CERTIFICATE----- ..."></textarea></label><br>' +
    '<button id="dh_loadcert" style="margin:4px 0">Завантажити з файлу</button><br>' +
    '<div style="display:flex;gap:8px;margin-top:8px">' +
    '<button id="dh_connect">Підключити</button>' +
    '<button id="dh_disconnect">Відключити</button>' +
    '<button id="dh_close">Закрити</button></div>' +
    '<div id="dh_status" style="margin-top:8px;font-size:13px"></div>' +
    '<hr><label>Команда<br><input id="dh_cmd" style="width:100%" placeholder="reboot"></label><br>' +
    '<button id="dh_send" style="margin-top:4px">Відправити</button>' +
    '<pre id="dh_result" style="margin-top:8px;font-size:12px;white-space:pre-wrap"></pre>' +
    '</div>';
  document.body.appendChild(dlg);

  function open() { dlg.style.display = 'flex'; loadConfig(); }
  function close() { dlg.style.display = 'none'; }
  btn.onclick = open;
  dlg.querySelector('#dh_close').onclick = close;

  function val(id) { return (dlg.querySelector('#' + id).value || '').trim(); }
  function set(id, v) { var e = dlg.querySelector('#' + id); if (e) e.value = v || ''; }

  function loadConfig() {
    try {
      var r = call('mqttConfig', []);
      if (r) {
        var c = JSON.parse(r);
        set('dh_host', c.host); set('dh_port', c.port); set('dh_device', c.device);
        set('dh_user', c.user); set('dh_prefix', c.topicPrefix);
        dlg.querySelector('#dh_tls').checked = !!c.tls;
        if (c.hasCert) dlg.querySelector('#dh_cert').placeholder = '(сертифікат збережено)';
      }
    } catch (e) {}
  }

  dlg.querySelector('#dh_connect').onclick = function () {
    var o = {
      host: val('dh_host'), port: val('dh_port'), device: val('dh_device'),
      user: val('dh_user'), password: val('dh_pass'), topicPrefix: val('dh_prefix'),
      tls: dlg.querySelector('#dh_tls').checked,
      cert: val('dh_cert')
    };
    call('mqttSaveConfig', [o]);
    call('mqttConnect', []);
  };
  dlg.querySelector('#dh_disconnect').onclick = function () { call('mqttDisconnect', []); };
  dlg.querySelector('#dh_loadcert').onclick = function () { call('mqttPickCert', []); };
  dlg.querySelector('#dh_send').onclick = function () {
    var cmd = val('dh_cmd');
    if (!cmd) return;
    var r = call('mqttSendCommand', [cmd, '{}']);
    try { var j = JSON.parse(r); dlg.querySelector('#dh_result').textContent = 'cmd_id: ' + (j.cmd_id || j.error || r); } catch (e) { dlg.querySelector('#dh_result').textContent = r; }
  };

  window.onMqttStatus = function (s) {
    var e = dlg.querySelector('#dh_status');
    if (e) e.textContent = (s && (s.kind || s.text)) ? (s.kind + ': ' + (s.text || '')) : JSON.stringify(s || {});
  };
  window.onMqttCmdAck = function (a) {
    var e = dlg.querySelector('#dh_result');
    if (e) e.textContent = JSON.stringify(a || {});
  };
  window.onMqttCertLoaded = function (text) {
    set('dh_cert', text);
  };

  // also expose a global opener
  window.openDeyeMqtt = open;
})();