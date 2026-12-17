/* Deye Hub MQTT dialog for TEXHIKA 0.2.4 UI. Self-contained overlay, themed. */
(function () {
  'use strict';
  function call(method, args) { try { if (window.DeyeHubNative) return DeyeHubNative.call(method, JSON.stringify(args === undefined ? [] : (Array.isArray(args) ? args : [args]))); } catch (e) {} return ''; }
  function el(tag, cls, html) { var e = document.createElement(tag); if (cls) e.className = cls; if (html) e.innerHTML = html; return e; }

  // Inject themed styles once.
  if (!document.getElementById('dh-mqtt-style')) {
    var st = document.createElement('style');
    st.id = 'dh-mqtt-style';
    st.textContent = [
      '.dh-mqtt-fab{position:fixed;right:14px;bottom:14px;z-index:9999;padding:10px 16px;border-radius:999px;border:1px solid var(--edge,#c4cebd);background:var(--accent,#4d773b);color:#fff;font-weight:700;cursor:pointer;box-shadow:0 4px 12px rgba(0,0,0,.25);font:inherit}',
      '.dh-mqtt-dlg{position:fixed;inset:0;z-index:10000;display:none;align-items:center;justify-content:center;background:rgba(8,18,11,.72);backdrop-filter:blur(2px)}',
      '.dh-card{background:var(--surface,#f9fbf5);color:var(--ink,#21382b);border:1px solid var(--edge,#c4cebd);border-radius:20px;padding:20px;width:min(440px,92vw);max-height:90vh;overflow:auto;font:16px/1.45 system-ui,-apple-system,Arial,sans-serif;box-shadow:0 12px 32px rgba(0,0,0,.25)}',
      '.dh-card h3{margin:0 0 4px;font-size:20px}',
      '.dh-card .dh-sub{font-size:13px;color:var(--muted,#5a6e60);margin:0 0 12px}',
      '.dh-card label{display:block;margin:10px 0 0;font-size:13px;font-weight:600;color:var(--muted,#5a6e60)}',
      '.dh-card input,.dh-card textarea,.dh-card select{display:block;width:100%;min-height:44px;margin-top:4px;padding:10px 12px;border:1px solid var(--edge,#c4cebd);border-radius:10px;background:var(--bg,#edf1e8);color:var(--ink,#21382b);font:inherit;font-size:15px;box-sizing:border-box}',
      '.dh-card textarea{min-height:90px;font-family:ui-monospace,SFMono-Regular,Menlo,monospace;font-size:12px;resize:vertical}',
      '.dh-card .dh-row{display:flex;gap:8px;margin-top:12px;flex-wrap:wrap}',
      '.dh-card button{min-height:44px;padding:9px 14px;border:1px solid var(--edge,#c4cebd);border-radius:12px;background:var(--surface,#f9fbf5);color:var(--ink,#21382b);cursor:pointer;font:inherit;font-weight:600}',
      '.dh-card button.primary{background:var(--accent,#4d773b);color:#fff;border-color:var(--accent,#4d773b)}',
      '.dh-card button.ghost{background:transparent}',
      '.dh-card .dh-status{margin-top:10px;font-size:13px;color:var(--muted,#5a6e60);min-height:18px}',
      '.dh-card .dh-status.ok{color:var(--accent,#4d773b)}',
      '.dh-card .dh-status.err{color:#ce6e53}',
      '.dh-card hr{border:none;border-top:1px solid var(--edge,#c4cebd);margin:14px 0}',
      '.dh-card pre{white-space:pre-wrap;overflow-wrap:anywhere;font:12px/1.5 ui-monospace,monospace;background:var(--bg,#edf1e8);padding:8px;border-radius:10px;margin-top:8px}',
      '.dh-card .dh-check{display:flex;align-items:center;gap:8px;margin-top:10px;font-size:14px;color:var(--ink,#21382b)}',
      '.dh-card .dh-check input{width:auto;min-height:auto;margin:0}'
    ].join('');
    document.head.appendChild(st);
  }

  var btn = el('button', 'dh-mqtt-fab', 'MQTT');
  document.body.appendChild(btn);

  var dlg = el('div', 'dh-mqtt-dlg');
  dlg.innerHTML = '' +
    '<div class="dh-card">' +
    '<h3>Deye Hub · MQTT</h3>' +
    '<p class="dh-sub">Підключення до плати через MQTT-брокер</p>' +
    '<label>Хост брокера<input id="dh_host" placeholder="j177d124.aka.eu-central-1.emqxsl.com"></label>' +
    '<label>Порт<input id="dh_port" value="8883"></label>' +
    '<label>Device ID<input id="dh_device" placeholder="deye-001"></label>' +
    '<label>Користувач<input id="dh_user"></label>' +
    '<label>Пароль<input id="dh_pass" type="password"></label>' +
    '<label>Topic prefix<input id="dh_prefix" value="deye"></label>' +
    '<label class="dh-check"><input type="checkbox" id="dh_tls" checked> TLS</label>' +
    '<label>CA-сертифікат (PEM)<textarea id="dh_cert" placeholder="-----BEGIN CERTIFICATE----- ..."></textarea></label>' +
    '<div class="dh-row">' +
    '<button id="dh_loadcert" class="ghost">З файлу</button>' +
    '<button id="dh_scanqr" class="ghost">Сканувати QR</button>' +
    '</div>' +
    '<div class="dh-row">' +
    '<button id="dh_connect" class="primary">Підключити</button>' +
    '<button id="dh_disconnect">Відключити</button>' +
    '<button id="dh_close" class="ghost">Закрити</button>' +
    '</div>' +
    '<div id="dh_status" class="dh-status"></div>' +
    '<hr>' +
    '<label>Команда<input id="dh_cmd" placeholder="reboot"></label>' +
    '<button id="dh_send" class="primary" style="margin-top:8px">Відправити</button>' +
    '<pre id="dh_result"></pre>' +
    '</div>';
  document.body.appendChild(dlg);

  function open() { dlg.style.display = 'flex'; loadConfig(); }
  function close() { dlg.style.display = 'none'; }
  btn.onclick = open;
  dlg.querySelector('#dh_close').onclick = close;
  dlg.addEventListener('click', function (e) { if (e.target === dlg) close(); });

  function val(id) { return (dlg.querySelector('#' + id).value || '').trim(); }
  function set(id, v) { var e = dlg.querySelector('#' + id); if (e) e.value = v || ''; }
  function status(text, kind) {
    var e = dlg.querySelector('#dh_status');
    if (!e) return;
    e.textContent = text || '';
    e.className = 'dh-status' + (kind ? ' ' + kind : '');
  }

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
    status('Підключення…');
  };
  dlg.querySelector('#dh_disconnect').onclick = function () { call('mqttDisconnect', []); status('Відключено'); };
  dlg.querySelector('#dh_loadcert').onclick = function () { call('mqttPickCert', []); };
  dlg.querySelector('#dh_scanqr').onclick = function () { call('mqttScanQr', []); status('Сканування QR…'); };
  dlg.querySelector('#dh_send').onclick = function () {
    var cmd = val('dh_cmd');
    if (!cmd) return;
    var r = call('mqttSendCommand', [cmd, '{}']);
    try { var j = JSON.parse(r); dlg.querySelector('#dh_result').textContent = 'cmd_id: ' + (j.cmd_id || j.error || r); } catch (e) { dlg.querySelector('#dh_result').textContent = r; }
  };

  window.onMqttStatus = function (s) {
    if (!s) return;
    var kind = s.kind || '';
    var text = s.text || '';
    var cls = (kind === 'connected') ? 'ok' : (kind === 'error' ? 'err' : '');
    status((text ? text : JSON.stringify(s)), cls);
  };
  window.onMqttCmdAck = function (a) {
    var e = dlg.querySelector('#dh_result');
    if (e) e.textContent = JSON.stringify(a || {});
  };
  window.onMqttCertLoaded = function (text) {
    set('dh_cert', text);
    status('Сертифікат завантажено', 'ok');
  };
  window.onMqttQrScanned = function (text) {
    var filled = false;
    // QrConfig v1/v2 (firmware board QR): {v, h, p, d, u, pw, t, tls, c}
    try {
      var q = JSON.parse(text);
      if (q && typeof q === 'object' && q.v) {
        if (q.h) { set('dh_host', q.h); filled = true; }
        if (q.p) { set('dh_port', q.p); filled = true; }
        if (q.d) { set('dh_device', q.d); filled = true; }
        if (q.u) { set('dh_user', q.u); filled = true; }
        if (q.pw) { set('dh_pass', q.pw); filled = true; }
        if (q.t) { set('dh_prefix', q.t); filled = true; }
        if (typeof q.tls !== 'undefined') { dlg.querySelector('#dh_tls').checked = !!q.tls; filled = true; }
        if (q.c || q.ca || q.cert) { set('dh_cert', q.c || q.ca || q.cert); filled = true; }
      }
    } catch (e) {}
    // JSON (generic)
    if (!filled) {
      try {
        var o = JSON.parse(text);
        if (o && typeof o === 'object') {
          if (o.host) { set('dh_host', o.host); filled = true; }
          if (o.port) { set('dh_port', o.port); filled = true; }
          if (o.device || o.deviceId || o.serial) { set('dh_device', o.device || o.deviceId || o.serial); filled = true; }
          if (o.user || o.username) { set('dh_user', o.user || o.username); filled = true; }
          if (o.password || o.pass) { set('dh_pass', o.password || o.pass); filled = true; }
          if (o.topicPrefix || o.prefix) { set('dh_prefix', o.topicPrefix || o.prefix); filled = true; }
          if (typeof o.tls !== 'undefined') { dlg.querySelector('#dh_tls').checked = !!o.tls; filled = true; }
          if (o.cert || o.ca || o.certificate) { set('dh_cert', o.cert || o.ca || o.certificate); filled = true; }
        }
      } catch (e) {}
    }
    // URL
    if (!filled) {
      try {
        var u = new URL(text);
        if (u.hostname) { set('dh_host', u.hostname); filled = true; }
        if (u.port) { set('dh_port', u.port); filled = true; }
        var path = (u.pathname || '').replace(/^\/+/, '');
        if (path) { set('dh_device', path); filled = true; }
        u.searchParams.forEach(function (v, k) {
          var key = k.toLowerCase();
          if (key === 'host') set('dh_host', v);
          else if (key === 'port') set('dh_port', v);
          else if (key === 'device' || key === 'deviceid' || key === 'serial') set('dh_device', v);
          else if (key === 'user' || key === 'username') set('dh_user', v);
          else if (key === 'pass' || key === 'password') set('dh_pass', v);
          else if (key === 'prefix' || key === 'topicprefix') set('dh_prefix', v);
          else if (key === 'tls') dlg.querySelector('#dh_tls').checked = (v !== '0' && v !== 'false');
          else if (key === 'cert' || key === 'ca') set('dh_cert', v);
        });
      } catch (e) {}
    }
    // Query/key-value form: v=1&h=...&p=... or h=...;p=...
    if (!filled && text.indexOf('=') >= 0 && text.indexOf('://') < 0) {
      try {
        text.split(/[&;\n]+/).forEach(function (pair) {
          var i = pair.indexOf('=');
          if (i <= 0) return;
          var k = pair.slice(0, i).trim().toLowerCase();
          var v = decodeURIComponent(pair.slice(i + 1).trim());
          if (!v) return;
          if (k === 'h' || k === 'host') { set('dh_host', v); filled = true; }
          else if (k === 'p' || k === 'port') { set('dh_port', v); filled = true; }
          else if (k === 'd' || k === 'device' || k === 'deviceid' || k === 'serial') { set('dh_device', v); filled = true; }
          else if (k === 'u' || k === 'user' || k === 'username') { set('dh_user', v); filled = true; }
          else if (k === 'pw' || k === 'pass' || k === 'password') { set('dh_pass', v); filled = true; }
          else if (k === 't' || k === 'prefix' || k === 'topicprefix') { set('dh_prefix', v); filled = true; }
          else if (k === 'tls') { dlg.querySelector('#dh_tls').checked = (v !== '0' && v !== 'false'); filled = true; }
          else if (k === 'c' || k === 'ca' || k === 'cert') { set('dh_cert', v); filled = true; }
        });
      } catch (e) {}
    }
    // host:port or host:port/device
    if (!filled && text.indexOf('://') < 0 && text.indexOf(':') >= 0) {
      var parts = text.split('/');
      var hp = parts[0].split(':');
      if (hp[0]) { set('dh_host', hp[0]); filled = true; }
      if (hp[1]) { set('dh_port', hp[1]); filled = true; }
      if (parts[1]) { set('dh_device', parts[1]); filled = true; }
    }
    if (!filled) {
      // treat as device id
      set('dh_device', text);
    }
    status('QR відскановано', 'ok');
  };

  window.openDeyeMqtt = open;
})();