/* ESP32 HTTP transport for the TEXHIKA 5.0 web engine.
   Adds window.Native bridge methods expected by app.js and an "ESP32 HTTP"
   dialog with IP, Port, Login, Password. MQTT/HUB/Tailscale are absent. */
(function () {
  'use strict';

  function bridge() {
    return (typeof window !== 'undefined' && (window.DeyeHubNative || window.DeyeHub)) || null;
  }
  function call(method, arg) {
    try {
      var b = bridge();
      if (!b) return '';
      return b.call(method, JSON.stringify(arg === undefined ? [] : [arg]));
    } catch (e) { return ''; }
  }
  function $(id) { return document.getElementById(id); }
  function setStatus(text) { var s = $('dhStatus'); if (s) s.textContent = text || ''; }

  var noop = function () {};
  var Native = {
    ready: function () {
      // MainActivity sends onReady in onPageFinished; avoid the fallback empty state.
      return true;
    },
    connect: function (raw) {
      var form = {};
      try { form = typeof raw === 'string' ? JSON.parse(raw) : (raw || {}); } catch (e) {}
      call('esp32Connect', { attempt: String(form.attempt || '') });
      return true;
    },
    confirmConnection: function () { return true; },
    resumeMonitoring: function () { call('resumeMonitoring'); return true; },
    refreshReadings: function () { call('refresh'); return true; },
    pauseMonitoring: function () { call('pauseMonitoring'); return true; },
    disconnect: function () { call('disconnect'); return true; },
    openWifiSettings: function () { return false; },
    setDemo: noop,
    setAppFontSize: noop,
    setLightSystemBars: noop,
    setScreenMinutes: noop,
    setDisplayNumber: noop,
    setSimpleMode: noop,
    setIndicatorTile: noop,
    startIndicatorPreview: noop,
    stopIndicatorPreview: noop,
    startSettingsPreview: noop,
    startGroup: noop,
    stopGroup: noop,
    discover: noop,
    discoverModbus: noop,
    discoverSubnet: noop,
    quickSearch: noop,
    stopDiscovery: noop,
    repairSimpleConnection: noop,
    cancelPermission: noop,
    grantLocalNetwork: noop,
    previewDiagnostics: noop,
    deleteSavedConnection: noop,
    widgetSnapshot: noop,
    passport: noop
  };
  window.Native = Native;

  var css = [
    '#dhDialog{width:min(520px,94vw);max-height:92vh;border:1px solid var(--line);border-radius:18px;',
    'background:var(--surface,#fff);color:var(--ink,#111);padding:0;overflow:auto}',
    '#dhDialog::backdrop{background:rgba(0,0,0,.55)}',
    '#dhBody{display:flex;flex-direction:column;gap:12px;padding:18px 16px 22px}',
    '#dhBody h2{margin:0;font-size:1.15rem}',
    '#dhBody .dh-hint{margin:0;font-size:.84rem;opacity:.75}',
    '#dhBody label{display:flex;flex-direction:column;gap:6px;font-size:.86rem}',
    '#dhBody input{width:100%;box-sizing:border-box;border:1px solid var(--line,#bbb);',
    'border-radius:10px;padding:10px;font:inherit;background:var(--input,#fff);color:inherit}',
    '#dhBody .dh-row{display:grid;grid-template-columns:1fr 1fr;gap:10px}',
    '#dhBody label.dh-check{flex-direction:row;align-items:center;gap:10px;font-size:.9rem}',
    '#dhBody label.dh-check input{width:auto}',
    '#dhStatus{margin:0;min-height:1.2em;font-size:.85rem;opacity:.8}',
    '#dhOpenMain{position:fixed;right:10px;bottom:12px;z-index:65;border:1px solid var(--line,#bbb);',
    'border-radius:999px;padding:8px 14px;font:inherit;font-weight:600;cursor:pointer;',
    'background:var(--surface,#fff);color:var(--ink,#111);box-shadow:0 2px 10px rgba(0,0,0,.2)}'
  ].join('\n');

  function fill(cfg) {
    cfg = cfg || {};
    if ($('dhHost')) $('dhHost').value = cfg.host || '';
    if ($('dhPort')) $('dhPort').value = String(cfg.port || '80');
    if ($('dhUser')) $('dhUser').value = cfg.user || '';
    if ($('dhPass')) {
      $('dhPass').value = '';
      $('dhPass').placeholder = cfg.hasPassword ? 'Збережено · введи новий, щоб змінити' : 'Пароль веб-інтерфейсу плати';
    }
    if ($('dhClearPass')) $('dhClearPass').checked = false;
    setStatus('GET /api/live і /status. Порт за замовчуванням 80, Basic Auth — за потреби.');
  }
  function prefill() {
    var raw = call('esp32Config');
    var cfg = null;
    try { cfg = raw ? JSON.parse(raw) : null; } catch (e) {}
    fill(cfg || {});
  }
  function open() {
    var d = $('dhDialog');
    if (!d) return;
    prefill();
    if (!d.open) d.showModal();
  }
  function value(id) {
    var el = $(id);
    return el ? String(el.value || '').trim() : '';
  }

  function submit() {
    var host = value('dhHost').replace(/^[a-z]+:\/\//i, '').replace(/\/.*$/, '');
    if (!host) { setStatus('Введи IP-адресу плати.'); return; }
    var port = Number(value('dhPort') || '80');
    if (!port || port < 1 || port > 65535) { setStatus('Порт має бути від 1 до 65535.'); return; }
    var form = {
      host: host,
      port: String(port),
      user: value('dhUser'),
      password: value('dhPass'),
      clearPassword: !!($('dhClearPass') && $('dhClearPass').checked)
    };
    var saved = call('esp32Save', form);
    try {
      var res = saved ? JSON.parse(saved) : null;
      if (res && res.error) { setStatus(res.error); return; }
    } catch (e) {}
    call('esp32Connect', { attempt: '' });
    setStatus('Підключаюсь…');
    var d = $('dhDialog');
    if (d && d.open) setTimeout(function () { d.close(); }, 350);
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
      '<h2 id="dhTitle">ESP32 HTTP · підключення до плати</h2>',
      '<p class="dh-hint">Пряме читання даних ESP32 deye-hub по HTTP (/api/live). HTTP передає пароль без шифрування — використовуй довірену мережу.</p>',
      '<label for="dhHost">IP-адреса плати',
      '<input id="dhHost" autocomplete="off" inputmode="url" placeholder="192.168.25.136"></label>',
      '<div class="dh-row">',
      '<label for="dhPort">Порт<input id="dhPort" inputmode="numeric" value="80"></label>',
      '<label for="dhUser">Логін<input id="dhUser" autocomplete="username"></label>',
      '</div>',
      '<label for="dhPass">Пароль<input id="dhPass" type="password" autocomplete="current-password"></label>',
      '<label class="dh-check" for="dhClearPass"><input id="dhClearPass" type="checkbox"><span>Очистити збережений пароль</span></label>',
      '<p id="dhStatus" role="status"></p>',
      '<button type="button" id="dhConnect">Підключитися</button>',
      '<button type="button" id="dhClose">Закрити</button>',
      '</div>'
    ].join('');
    document.body.appendChild(dialog);

    $('dhConnect').onclick = submit;
    $('dhClose').onclick = function () { dialog.close(); };

    var main = document.createElement('button');
    main.type = 'button';
    main.id = 'dhOpenMain';
    main.textContent = 'ESP32 HTTP';
    main.onclick = open;
    document.body.appendChild(main);

    var anchor = $('findInverter') || $('connectionForm');
    if (anchor && anchor.parentNode) {
      var entry = document.createElement('button');
      entry.type = 'button';
      entry.id = 'dhOpen';
      entry.textContent = 'ESP32 HTTP · налаштування';
      entry.style.marginTop = '10px';
      entry.onclick = open;
      anchor.insertAdjacentElement('afterend', entry);
    }
  }

  function applyBrand() {
    try { document.title = 'Т-Серис HTTP'; } catch (e) {}
    var brand = document.querySelector('.brand-name strong');
    if (brand) brand.textContent = 'Т-Серис HTTP';
    var landscape = document.querySelector('#landscapeBrand span');
    if (landscape) landscape.textContent = 'Т-Серис HTTP';
    var heading = document.querySelector('#deviceHeading');
    if (heading && !heading.textContent.trim()) heading.textContent = 'Т-Серис HTTP';
  }

  function start() {
    if (!document.body) { setTimeout(start, 30); return; }
    wire();
    applyBrand();
    prefill();
    setTimeout(applyBrand, 300);
  }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start);
  else start();

  window.deyeHubOpen = open;
})();
