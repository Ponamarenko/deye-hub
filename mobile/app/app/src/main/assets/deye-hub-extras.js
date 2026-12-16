/* Deye Hub additions for the TEXHIKA app.
   The TEXHIKA files stay unchanged. This file only adds:
   - window.Native methods that the Android shell can answer;
   - one extra item in the connection dialog: the Deye Hub board (HTTP)
     or an MQTT broker. The app's own SolarMan V5 / Modbus TCP connection
     stays as it is;
   - QR import of broker settings from the board page /cloud.
   The shell injects this file before the page scripts run. */
(function () {
  'use strict';

  function getBridge() {
    return (typeof window !== 'undefined' && (window.DeyeHubNative || window.DeyeHub || window.Shell)) || null;
  }

  function call(method, arg) {
    try {
      var bridge = getBridge();
      if (!bridge) return '';
      return bridge.call(method, JSON.stringify(arg === undefined ? [] : [arg]));
    } catch (e) { return ''; }
  }

  /* ------------------------------------------------------------ Native ---- */
  function later(fn) { setTimeout(function () { try { fn(); } catch (e) {} }, 0); }

  var Native = {
    refresh: function () { call('refresh'); },
    resumeMonitoring: function () { call('resumeMonitoring'); },
    pauseMonitoring: function () { call('pauseMonitoring'); },
    disconnect: function () { call('disconnect'); },
    uiEvent: function () {},
    uiLanguage: function () {},
    openExternal: function (url) { if (url) call('openExternal', String(url)); },
    locationSettings: function () { call('openSettings'); },
    permissionSettings: function () { call('openSettings'); },
    wifiSettings: function () { call('openSettings'); },
    vpnSettings: function () { call('openSettings'); },
    roleAccess: function (role) {
      later(function () { if (window.onRoleAccess) window.onRoleAccess({ role: role || 'expert', allowed: true }); });
    },
    unlockExpert: function () {
      later(function () {
        if (window.onExpertAccess) window.onExpertAccess({ unlocked: true, profile: 'auto', serial: '', epoch: Date.now(), text: '' });
      });
    },
    discover: function (port, requestId) { call('discover', { port: String(port || '80'), requestId: String(requestId || '') }); },
    stopDiscovery: function () { call('stopDiscovery'); },
    scanWifi: function (requestId) { call('scanWifi', { requestId: String(requestId || '') }); },
    // The app's own connection form (SolarMan V5 / Modbus TCP) goes to the
    // native link. The Deye Hub dialog is a separate item and does not use it.
    connect: function (payload) {
      var form = payload;
      if (typeof form === 'string') { try { form = JSON.parse(form); } catch (e) { form = null; } }
      call('connect', form || {});
    }
  };
  window.Native = Native;

  /* --------------------------------------------------------------- CSS ---- */
  var css = [
    '#dhDialog{width:min(560px,94vw);max-height:92vh;border:1px solid var(--line);border-radius:18px;background:var(--surface);color:var(--ink);padding:0;overflow:auto}',
    '#dhDialog::backdrop{background:rgba(0,0,0,.55)}',
    '#dhBody{display:flex;flex-direction:column;gap:12px;padding:18px 16px 22px}',
    '#dhBody h2{margin:0;font-size:1.15rem}',
    '#dhModes{display:grid;grid-template-columns:1fr 1fr;gap:8px}',
    '#dhModes button{padding:10px 8px;border:1px solid var(--line);border-radius:12px;background:var(--input);color:var(--ink);font:inherit;font-weight:600}',
    '#dhModes button[aria-pressed="true"]{background:var(--accent);color:var(--button-ink);border-color:var(--accent)}',
    '#dhBody label{display:flex;flex-direction:column;gap:6px;font-size:.86rem;color:var(--muted)}',
    '#dhBody input{width:100%;box-sizing:border-box;background:var(--input);border:1px solid var(--line);border-radius:10px;padding:10px;color:var(--ink);font:inherit}',
    '#dhBody .dh-row{display:grid;grid-template-columns:1fr 1fr;gap:10px}',
    '#dhBody label.dh-check{flex-direction:row;align-items:center;gap:10px;color:var(--ink);font-size:.95rem}',
    '#dhBody label.dh-check input{width:auto}',
    '#dhMqttBox{display:flex;flex-direction:column;gap:12px}',
    '#dhStatus{margin:0;min-height:1.2em;font-size:.85rem;color:var(--muted)}',
    '#dhCmdDialog{width:min(560px,94vw);max-height:92vh;border:1px solid var(--line);border-radius:18px;background:var(--surface);color:var(--ink);padding:0;overflow:auto}',
    '#dhCmdDialog::backdrop{background:rgba(0,0,0,.55)}',
    '#dhCmdBody{display:flex;flex-direction:column;gap:12px;padding:18px 16px 22px}',
    '#dhCmdBody h2{margin:0;font-size:1.15rem}',
    '#dhCmdBody label{display:flex;flex-direction:column;gap:6px;font-size:.86rem;color:var(--muted)}',
    '#dhCmdBody input,#dhCmdBody textarea{width:100%;box-sizing:border-box;background:var(--input);border:1px solid var(--line);border-radius:10px;padding:10px;color:var(--ink);font:inherit;font-size:.85rem}',
    '#dhCmdBody textarea{min-height:6em;font-family:ui-monospace,monospace}',
    '#dhCmdResult{white-space:pre-wrap;overflow:auto;min-height:4em;font-family:ui-monospace,monospace;background:var(--input);border:1px solid var(--line);border-radius:10px;padding:10px;font-size:.85rem}'
  ].join('\n');

  /* ---------------------------------------------------------------- UI ---- */
  var mode = 'board';
  var config = {};

  function $(id) { return document.getElementById(id); }

  function setStatus(text) { var s = $('dhStatus'); if (s) s.textContent = text || ''; }

  function setMode(next) {
    mode = next === 'mqtt' ? 'mqtt' : 'board';
    var board = $('dhModeBoard'), mqtt = $('dhModeMqtt');
    if (board) board.setAttribute('aria-pressed', String(mode === 'board'));
    if (mqtt) mqtt.setAttribute('aria-pressed', String(mode === 'mqtt'));
    if ($('dhMqttBox')) $('dhMqttBox').hidden = mode !== 'mqtt';
    if ($('dhHostLabel')) $('dhHostLabel').textContent = mode === 'mqtt' ? 'Адреса брокера MQTT' : 'Адреса плати · IP';
    if ($('dhDeviceLabel')) $('dhDeviceLabel').textContent = mode === 'mqtt' ? 'Device ID' : 'Device ID · не обов’язково';
    if ($('dhHost')) $('dhHost').placeholder = mode === 'mqtt' ? 'broker.example.com' : '192.168.1.50';
    if ($('dhPort')) $('dhPort').value = mode === 'mqtt' ? '8883' : '80';
    setStatus(mode === 'mqtt' ? 'Тема підписки: <префікс>/<Device ID>/telemetry' : 'Дані читаються з /api/live та /status на платі. Типовий порт 80.');
  }

  function fill(cfg) {
    config = cfg || {};
    if (!cfg) return;
    setMode(cfg.kind === 'mqtt' ? 'mqtt' : 'board');
    if ($('dhHost')) $('dhHost').value = cfg.host || '';
    if ($('dhPort')) $('dhPort').value = String(cfg.port || (cfg.kind === 'mqtt' ? 8883 : 80));
    if ($('dhDevice')) $('dhDevice').value = cfg.device || '';
    if ($('dhUser')) $('dhUser').value = cfg.user || '';
    if ($('dhTopic')) $('dhTopic').value = cfg.topicPrefix || 'deye';
    if ($('dhTls')) $('dhTls').checked = cfg.tls !== false;
    if ($('dhPass')) {
      $('dhPass').value = '';
      $('dhPass').placeholder = (cfg.kind === 'mqtt' && cfg.hasPassword) ? 'Збережено · введи новий, щоб змінити' : 'Якщо брокер без пароля — порожньо';
    }
  }

  function prefill() {
    var raw = call('hubConfig');
    var cfg = null;
    try { cfg = raw ? JSON.parse(raw) : null; } catch (e) { cfg = null; }
    fill(cfg || { kind: 'board' });
  }

  function open() {
    var d = $('dhDialog');
    if (!d) return;
    prefill();
    if (!d.open) d.showModal();
  }

  function readForm() {
    function value(id) { var el = $(id); return el ? String(el.value || '').trim() : ''; }
    var out = {
      kind: mode,
      host: value('dhHost'),
      port: value('dhPort'),
      device: value('dhDevice'),
      user: value('dhUser'),
      topicPrefix: value('dhTopic') || 'deye',
      tls: !!($('dhTls') && $('dhTls').checked)
    };
    var pass = value('dhPass');
    if (pass) out.password = pass;
    return out;
  }

  function submit() {
    var form = readForm();
    if (!form.host) { setStatus('Введи адресу.'); return; }
    if (/[\/\s]/.test(form.host) && form.host.indexOf('://') >= 0) form.host = form.host.replace(/^[a-z]+:\/\//i, '').replace(/\/.*$/, '');
    var port = Number(form.port);
    if (!port || port < 1 || port > 65535) { setStatus('Порт має бути від 1 до 65535.'); return; }
    if (mode === 'mqtt' && !form.device) { setStatus('Для MQTT потрібен Device ID.'); return; }
    var saved = call('hubSave', form);
    try { config = saved ? JSON.parse(saved) : config; } catch (e) {}
    call('hubConnect');
    setStatus('Підключаюсь…');
    var d = $('dhDialog');
    if (d && d.open) setTimeout(function () { d.close(); }, 350);
  }

  function syncTlsPort() {
    var tls = $('dhTls'), port = $('dhPort');
    if (!tls || !port) return;
    if (tls.checked && port.value === '1883') port.value = '8883';
    else if (!tls.checked && port.value === '8883') port.value = '1883';
  }

  function wire() {
    var style = document.createElement('style');
    style.id = 'dhStyle';
    style.textContent = css;
    document.head.appendChild(style);

    var dialog = document.createElement('dialog');
    dialog.id = 'dhDialog';
    dialog.setAttribute('aria-labelledby', 'dhTitle');
    dialog.innerHTML = [
      '<div id="dhBody">',
      '<h2 id="dhTitle">Deye Hub · плата або сервер MQTT</h2>',
      '<div id="dhModes" role="group" aria-label="Джерело даних">',
      '<button type="button" id="dhModeBoard" aria-pressed="true">Плата Deye Hub</button>',
      '<button type="button" id="dhModeMqtt" aria-pressed="false">Сервер MQTT</button>',
      '</div>',
      '<label for="dhHost"><span id="dhHostLabel">Адреса плати · IP</span>',
      '<input id="dhHost" autocomplete="off" inputmode="url" placeholder="192.168.1.50"></label>',
      '<div class="dh-row">',
      '<label for="dhPort">Порт<input id="dhPort" inputmode="numeric" value="80"></label>',
      '<label for="dhDevice"><span id="dhDeviceLabel">Device ID · не обов’язково</span><input id="dhDevice" autocomplete="off"></label>',
      '</div>',
      '<div id="dhMqttBox" hidden>',
      '<label for="dhUser">Логін<input id="dhUser" autocomplete="off"></label>',
      '<label for="dhPass">Пароль<input id="dhPass" type="password" autocomplete="off"></label>',
      '<div class="dh-row">',
      '<label for="dhTopic">Префікс теми<input id="dhTopic" autocomplete="off" value="deye"></label>',
      '<label class="dh-check" for="dhTls"><input id="dhTls" type="checkbox" checked><span>TLS (8883)</span></label>',
      '</div>',
      '</div>',
      '<p id="dhStatus" role="status"></p>',
      '<button class="secondary full" id="dhQr" type="button">Сканувати QR-код плати</button>',
      '<button class="primary full" id="dhConnect" type="button">Підключитися</button>',
      '<button class="secondary full" id="dhClose" type="button">Закрити</button>',
      '</div>'
    ].join('');
    document.body.appendChild(dialog);

    $('dhModeBoard').onclick = function () { setMode('board'); };
    $('dhModeMqtt').onclick = function () { setMode('mqtt'); };
    $('dhTls').onchange = syncTlsPort;
    $('dhQr').onclick = function () { setStatus('Відкриваю камеру…'); call('scanQr'); };
    $('dhConnect').onclick = submit;
    $('dhClose').onclick = function () { dialog.close(); };

    // A separate item in the connection dialog. The three original choices
    // (SolarMan V5, Modbus TCP, напряму до логера) stay untouched.
    var entry = document.createElement('button');
    entry.type = 'button';
    entry.id = 'dhOpen';
    entry.className = 'secondary full';
    entry.textContent = 'Deye Hub · плата або сервер MQTT';
    entry.style.marginTop = '10px';
    entry.onclick = open;
    var anchor = $('transportHelp') || $('connectionProtocolChoices') || $('findInverter');
    if (anchor && anchor.parentNode) anchor.insertAdjacentElement('afterend', entry);
    else if ($('findInverter')) $('findInverter').insertAdjacentElement('beforebegin', entry);
    else document.body.appendChild(entry);

    // ---- MQTT commands dialog ----
    var cmdDialog = document.createElement('dialog');
    cmdDialog.id = 'dhCmdDialog';
    cmdDialog.setAttribute('aria-labelledby', 'dhCmdTitle');
    cmdDialog.innerHTML = [
      '<div id="dhCmdBody">',
      '<h2 id="dhCmdTitle">Команди через MQTT</h2>',
      '<label for="dhCmdCommand">Команда<input id="dhCmdCommand" autocomplete="off" placeholder="read_settings"></label>',
      '<label for="dhCmdParams">Параметри (JSON)<textarea id="dhCmdParams" spellcheck="false" placeholder="{}"></textarea></label>',
      '<button type="button" class="primary full" id="dhCmdSend">Відправити</button>',
      '<div id="dhCmdResult" aria-live="polite">Відповідь з’явиться тут.</div>',
      '<button type="button" class="secondary full" id="dhCmdClose">Закрити</button>',
      '</div>'
    ].join('');
    document.body.appendChild(cmdDialog);

    function openCmd() {
      if (!cmdDialog.open) cmdDialog.showModal();
      var r = $('dhCmdResult');
      if (r) r.textContent = 'Відповідь з’явиться тут.';
    }

    $('dhCmdSend').onclick = function () {
      var command = String($('dhCmdCommand').value || '').trim();
      var params = String($('dhCmdParams').value || '').trim() || '{}';
      if (!command) { $('dhCmdResult').textContent = 'Введи команду.'; return; }
      var raw = call('mqttCmd', { command: command, params: params });
      var res = {};
      try { res = raw ? JSON.parse(raw) : {}; } catch (e) { res = {}; }
      if (res.error) { $('dhCmdResult').textContent = 'Помилка: ' + res.error; return; }
      $('dhCmdResult').textContent = 'Відправлено (cmd_id: ' + (res.cmd_id || '') + '). Чекаю відповідь…';
    };
    $('dhCmdClose').onclick = function () { cmdDialog.close(); };

    // Button inside the Deye Hub dialog.
    var cmdEntry = document.createElement('button');
    cmdEntry.type = 'button';
    cmdEntry.className = 'secondary full';
    cmdEntry.textContent = 'Команди через MQTT';
    cmdEntry.style.marginTop = '10px';
    cmdEntry.onclick = openCmd;
    if ($('dhConnect')) $('dhConnect').insertAdjacentElement('afterend', cmdEntry);
    else if ($('dhBody')) $('dhBody').appendChild(cmdEntry);

    window.onMqttCmdAck = function (ack) {
      var box = $('dhCmdResult');
      if (!box) return;
      if (!ack) { box.textContent = 'Порожня відповідь.'; return; }
      if (ack.error) { box.textContent = 'Помилка: ' + ack.error; return; }
      box.textContent = JSON.stringify(ack, null, 2);
    };

    window.onDeyeQr = function (result) {
      if (!result) { setStatus('QR-код не прочитано.'); return; }
      if (result.error) { setStatus('QR: ' + result.error); return; }
      if (result.cancelled) { setStatus('Сканування скасовано.'); return; }
      fill({ kind: 'mqtt', host: result.host, port: result.port, device: result.device, user: result.user, hasPassword: result.hasPassword, topicPrefix: result.topicPrefix, tls: result.tls });
      setStatus('Налаштування з QR-коду імпортовано. Перевір і натисни «Підключитися».');
    };
  }

  function start() {
    if (!document.body) { setTimeout(start, 30); return; }
    wire();
    prefill();
  }

  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start);
  else start();

  window.deyeHubOpen = open;
})();
