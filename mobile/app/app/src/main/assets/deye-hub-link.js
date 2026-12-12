/* Deye Hub link additions for the TEXHIKA app.
   The TEXHIKA files stay unchanged. This file only adds:
   - a small source badge: local board / cloud MQTT, age of the data;
   - the "Зв'язок" dialog: source, address, last answer, last error,
     app version, "Copy report";
   - export and import of the settings as text (no password inside);
   - the first-run prompt: "Scan the board QR code" or "Enter the address".
   Loaded by the Android shell before the page scripts run. */
(function () {
  'use strict';

  function bridge() {
    return window.DeyeHubNative || window.DeyeHub || null;
  }

  function call(method, arg) {
    try {
      var b = bridge();
      if (!b) return '';
      return b.call(method, JSON.stringify(arg === undefined ? [] : [arg]));
    } catch (e) {
      return '';
    }
  }

  var css = [
    '#dhLinkBadge{position:fixed;top:8px;right:8px;z-index:60;display:none;align-items:center;gap:6px;',
    'padding:6px 10px;border:1px solid var(--line);border-radius:999px;background:var(--surface);',
    'color:var(--ink);font:inherit;font-size:.75rem;box-shadow:0 2px 10px rgba(0,0,0,.18);max-width:70vw}',
    '#dhLinkBadge .dh-dot{width:8px;height:8px;border-radius:50%;background:var(--muted);flex:0 0 auto}',
    '#dhLinkBadge[data-state="ok"] .dh-dot{background:#22a06b}',
    '#dhLinkBadge[data-state="warn"] .dh-dot{background:#d9a520}',
    '#dhLinkBadge[data-state="bad"] .dh-dot{background:#d9534f}',
    '#dhLinkBadge span{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}',
    '#dhLinkDialog{width:min(560px,94vw);max-height:92vh;border:1px solid var(--line);border-radius:18px;',
    'background:var(--surface);color:var(--ink);padding:0;overflow:auto}',
    '#dhLinkDialog::backdrop{background:rgba(0,0,0,.55)}',
    '#dhLinkBody{display:flex;flex-direction:column;gap:12px;padding:18px 16px 22px}',
    '#dhLinkBody h2{margin:0;font-size:1.15rem}',
    '#dhLinkBody label{display:flex;flex-direction:column;gap:6px;font-size:.86rem;color:var(--muted)}',
    '#dhLinkBody input,#dhLinkReport{width:100%;box-sizing:border-box;background:var(--input);color:var(--ink);',
    'border:1px solid var(--line);border-radius:10px;padding:10px;font:inherit;font-size:.85rem}',
    '#dhLinkReport{white-space:pre-wrap;overflow:auto;min-height:8.5em;font-family:ui-monospace,monospace}',
    '#dhLinkStatus{margin:0;min-height:1.2em;font-size:.82rem;color:var(--muted)}',
    '#dhLinkRow{display:grid;grid-template-columns:1fr 1fr;gap:8px}'
  ].join('\n');

  var status = null;
  var firstRunShown = false;

  function $(id) { return document.getElementById(id); }

  function el(tag, attrs, text) {
    var node = document.createElement(tag);
    if (attrs) Object.keys(attrs).forEach(function (k) { node.setAttribute(k, attrs[k]); });
    if (text !== undefined) node.textContent = text;
    return node;
  }

  function readStatus() {
    var raw = call('linkStatus');
    try { return raw ? JSON.parse(raw) : null; } catch (e) { return null; }
  }

  function badgeText(s) {
    if (!s || !s.kind || s.kind === 'none') return 'немає даних';
    var where = s.label || s.kind;
    if (s.address) where += ' · ' + s.address.replace(/^https?:\/\//, '').replace(/^mqtt:\/\//, '');
    var age = ageText(s.ageSeconds);
    return where + ' · ' + age;
  }

  function ageText(seconds) {
    if (seconds === null || seconds === undefined || seconds < 0) return 'даних немає';
    if (seconds < 5) return 'щойно';
    if (seconds < 90) return seconds + ' с тому';
    return Math.round(seconds / 60) + ' хв тому';
  }

  function badgeState(s) {
    if (!s || !s.kind || s.kind === 'none') return 'bad';
    if (s.lastError) return 'warn';
    if (s.ageSeconds > 90) return 'warn';
    return 'ok';
  }

  function render(s) {
    status = s || null;
    var badge = $('dhLinkBadge');
    if (badge) {
      badge.style.display = 'inline-flex';
      badge.setAttribute('data-state', badgeState(s));
      var text = badge.querySelector('span');
      if (text) text.textContent = badgeText(s);
      badge.title = 'Зв\'язок: ' + badgeText(s) + '. Натисни, щоб відкрити звіт.';
    }
    var box = $('dhLinkReport');
    if (box && box.dataset.lock !== '1') {
      box.value = [
        'Джерело: ' + (s ? (s.label || s.kind) : '—'),
        'Адреса: ' + (s && s.address ? s.address : '—'),
        'Остання відповідь: ' + ageText(s ? s.ageSeconds : -1),
        'Остання помилка: ' + (s && s.lastError ? s.lastError : 'немає'),
        'Версія: ' + (s ? s.version + ' (' + s.versionCode + ')' : '—')
      ].join('\n');
    }
    var pair = $('dhPairBase');
    if (pair && document.activeElement !== pair && s && typeof s.pairBase === 'string') {
      pair.value = s.pairBase;
    }
  }

  function setNote(text) {
    var note = $('dhLinkStatus');
    if (note) note.textContent = text || '';
  }

  window.onLinkStatus = function (s) { render(s); };

  window.onQrWarning = function (info) {
    var text = info && info.text ? info.text : 'QR-код містить пароль.';
    setNote(text);
    var badge = $('dhLinkBadge');
    if (badge) badge.setAttribute('data-state', 'warn');
    openDialog(text);
  };

  function openDialog(note) {
    var dialog = $('dhLinkDialog');
    if (!dialog) return;
    setNote(note || '');
    render(readStatus() || status);
    if (!dialog.open) dialog.showModal();
  }

  function copyReport() {
    var box = $('dhLinkReport');
    var text = call('diagReport');
    if (!text) text = box ? box.value : '';
    if (!text) { setNote('Звіт порожній.'); return; }
    copy(text).then(function (ok) {
      setNote(ok ? 'Звіт скопійовано.' : 'Не вдалося скопіювати. Виділи текст і скопируй вручну.');
    });
  }

  function copy(text) {
    if (navigator.clipboard && navigator.clipboard.writeText) {
      return navigator.clipboard.writeText(text).then(function () { return true; }, function () { return false; });
    }
    return new Promise(function (resolve) {
      try {
        var area = document.createElement('textarea');
        area.value = text;
        area.style.position = 'fixed';
        area.style.opacity = '0';
        document.body.appendChild(area);
        area.select();
        var ok = document.execCommand('copy');
        document.body.removeChild(area);
        resolve(ok);
      } catch (e) { resolve(false); }
    });
  }

  function exportSettings() {
    var text = call('exportSettings');
    var box = $('dhLinkReport');
    if (box) {
      box.dataset.lock = '1';
      box.value = text || 'Експорт недоступний.';
      box.oninput = function () { box.dataset.lock = '1'; };
      box.focus();
      try { box.select(); } catch (e) {}
    }
    copy(text || '');
    setNote('Експорт готовий: пароля в тексті немає. Текст скопійовано.');
  }

  function importSettings() {
    var box = $('dhLinkReport');
    var text = box ? String(box.value || '').trim() : '';
    if (!text) { setNote('Встав текст налаштувань у поле вище.'); return; }
    var raw = call('importSettings', text);
    var result = {};
    try { result = raw ? JSON.parse(raw) : {}; } catch (e) { result = {}; }
    if (result.error) { setNote('Імпорт: ' + result.error); return; }
    if (box) box.dataset.lock = '0';
    setNote('Налаштування імпортовано (' + (result.count || 0) + '). Підключаюсь…');
    call('hubConnect');
    setTimeout(function () { render(readStatus()); }, 800);
  }

  function savePairBase() {
    var input = $('dhPairBase');
    if (!input) return;
    var value = String(input.value || '').trim();
    if (value && value.indexOf('https://') !== 0) {
      setNote('Адреса сервера має починатися з https://');
      return;
    }
    call('setPairBase', value);
    setNote(value ? 'Адресу сервера збережено.' : 'Адресу сервера очищено.');
  }

  function saveManualHost() {
    var host = $('dhManualHost'), port = $('dhManualPort');
    var h = host ? String(host.value || '').trim() : '';
    var p = port ? String(port.value || '').trim() : '80';
    if (!h) { setNote('Введи IP-адресу плати.'); return; }
    var raw = call('setBoardHost', { host: h, port: p || '80' });
    var result = {};
    try { result = raw ? JSON.parse(raw) : {}; } catch (e) { result = {}; }
    if (result.error) { setNote('Адреса: ' + result.error); return; }
    setNote('Адресу збережено. Підключаюсь…');
    var dialog = $('dhLinkDialog');
    if (dialog && dialog.open) dialog.close();
    call('hubConnect');
  }

  function wire() {
    var style = el('style', { id: 'dhLinkStyle' });
    style.textContent = css;
    document.head.appendChild(style);

    var badge = el('button', { id: 'dhLinkBadge', type: 'button', title: 'Зв\'язок' });
    badge.appendChild(el('i', { class: 'dh-dot' }));
    badge.appendChild(el('span', null, 'немає даних'));
    badge.onclick = function () { openDialog(''); };
    document.body.appendChild(badge);

    var dialog = el('dialog', { id: 'dhLinkDialog', 'aria-labelledby': 'dhLinkTitle' });
    dialog.innerHTML = [
      '<div id="dhLinkBody">',
      '<h2 id="dhLinkTitle">Зв\'язок</h2>',
      '<textarea id="dhLinkReport" spellcheck="false" aria-label="Звіт про звʼязок"></textarea>',
      '<p id="dhLinkStatus" role="status"></p>',
      '<div id="dhLinkRow">',
      '<button type="button" class="secondary" id="dhLinkCopy">Скопіювати звіт</button>',
      '<button type="button" class="secondary" id="dhLinkScan">Сканувати QR плати</button>',
      '</div>',
      '<label for="dhManualHost">Адреса вручну · IP плати',
      '<input id="dhManualHost" autocomplete="off" inputmode="url" placeholder="192.168.25.14"></label>',
      '<div id="dhLinkRow">',
      '<label for="dhManualPort">Порт<input id="dhManualPort" inputmode="numeric" value="80"></label>',
      '<button type="button" class="primary" id="dhManualSave">Зберегти адресу</button>',
      '</div>',
      '<label for="dhPairBase">Адреса сервера для QR v2 (https://…)',
      '<input id="dhPairBase" autocomplete="off" inputmode="url" placeholder="https://hub.example.com"></label>',
      '<div id="dhLinkRow">',
      '<button type="button" class="secondary" id="dhPairSave">Зберегти адресу сервера</button>',
      '<button type="button" class="secondary" id="dhLinkRefresh">Оновити</button>',
      '</div>',
      '<div id="dhLinkRow">',
      '<button type="button" class="secondary" id="dhExport">Експорт налаштувань</button>',
      '<button type="button" class="secondary" id="dhImport">Імпорт налаштувань</button>',
      '</div>',
      '<button type="button" class="secondary full" id="dhLinkClose">Закрити</button>',
      '</div>'
    ].join('');
    document.body.appendChild(dialog);

    $('dhLinkCopy').onclick = copyReport;
    $('dhLinkScan').onclick = function () { call('scanQr'); };
    $('dhManualSave').onclick = saveManualHost;
    $('dhPairSave').onclick = savePairBase;
    $('dhLinkRefresh').onclick = function () { call('refresh'); render(readStatus()); };
    $('dhExport').onclick = exportSettings;
    $('dhImport').onclick = importSettings;
    $('dhLinkClose').onclick = function () { dialog.close(); };

    var s = readStatus();
    render(s || { kind: 'none', ageSeconds: -1, label: 'джерело не вибране' });

    // First run: no source and no saved address.
    if (s && s.kind === 'none' && !s.hasSettings && !firstRunShown) {
      firstRunShown = true;
      var start = el('div', { id: 'dhStart' });
      start.innerHTML = [
        '<p style="margin:0 0 8px">Немає джерела даних. Скануй QR-код плати або введи адресу.</p>'
      ].join('');
      var scan = el('button', { type: 'button', class: 'primary full' }, 'Сканувати QR плати');
      scan.onclick = function () { call('scanQr'); };
      var manual = el('button', { type: 'button', class: 'secondary full' }, 'Ввести адресу вручну');
      manual.onclick = function () { openDialog('Введи IP-адресу плати.'); };
      var report = $('dhLinkReport');
      if (report && report.parentNode) {
        report.parentNode.insertBefore(start, report);
        report.parentNode.insertBefore(scan, report);
        report.parentNode.insertBefore(manual, report);
      }
      openDialog('Немає джерела даних.');
    }
  }

  function start() {
    if (!document.body) { setTimeout(start, 30); return; }
    wire();
    setInterval(function () { render(readStatus() || status); }, 5000);
  }

  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start);
  else start();

  window.deyeHubLinkOpen = openDialog;
})();
