#pragma once
#include <Arduino.h>

// Self-contained LAN portal. Kept in PROGMEM; no LittleFS upload is required.
// Source of truth: firmware/data/web/index.html (regenerate with
// firmware/tools/build_portal.py).
static const char DEYE_HUB_PORTAL_HTML[] PROGMEM = R"DEYEPORTAL(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Deye Hub</title>
<style>
  :root {
    --bg: #0f172a; --sidebar: #111827; --card: #1e293b; --card-alt: #162032;
    --border: #334155; --text: #f8fafc; --muted: #94a3b8; --accent: #3b82f6;
    --accent-hover: #2563eb; --green: #10b981; --yellow: #f59e0b; --red: #ef4444;
    --purple: #8b5cf6;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
  body { background: var(--bg); color: var(--text); display: flex; min-height: 100vh; overflow-x: hidden; font-size: 14px; }
  .sidebar { width: 245px; background: var(--sidebar); border-right: 1px solid var(--border); display: flex; flex-direction: column; transition: transform .25s ease; z-index: 100; flex-shrink: 0; }
  .logo { height: 60px; padding: 0 20px; font-size: 1.1rem; font-weight: 700; display: flex; align-items: center; gap: 10px; border-bottom: 1px solid var(--border); }
  .logo svg { color: var(--accent); }
  .nav { padding: 14px 10px; display: flex; flex-direction: column; gap: 6px; flex: 1; }
  .nav-btn { display: flex; align-items: center; gap: 12px; padding: 11px 14px; border-radius: 8px; background: transparent; border: none; color: var(--muted); font-size: .92rem; cursor: pointer; text-align: left; transition: all .15s; }
  .nav-btn:hover { background: rgba(255,255,255,.05); color: var(--text); }
  .nav-btn.active { background: var(--accent); color: #fff; font-weight: 500; }
  .nav-btn svg { width: 18px; height: 18px; flex-shrink: 0; }
  .nav-group-btn { justify-content: space-between; }
  .nav-group-btn .chev { transition: transform .2s; font-size: .8rem; }
  .nav-group-btn.closed .chev { transform: rotate(-90deg); }
  #sys-submenu { margin: -2px 0 8px 26px; display: flex; flex-direction: column; gap: 2px; }
  #sys-submenu.closed { display: none; }
  .nav-sub { font-size: .88rem; padding: 8px 12px; border-radius: 8px; }
  .sidefoot { padding: 14px 20px; color: var(--muted); font-size: 12px; border-top: 1px solid var(--border); }
  .main { flex: 1; display: flex; flex-direction: column; min-width: 0; }
  .topbar { min-height: 60px; border-bottom: 1px solid var(--border); padding: 8px 20px; display: flex; align-items: center; justify-content: space-between; flex-wrap: wrap; gap: 10px; background: rgba(17,24,39,.9); backdrop-filter: blur(8px); position: sticky; top: 0; z-index: 50; }
  .topbar-left { display: flex; align-items: center; gap: 12px; }
  .menu-toggle { display: none; background: none; border: none; color: var(--text); cursor: pointer; padding: 4px; }
  .status-group { display: flex; align-items: center; flex-wrap: wrap; gap: 8px; }
  .badge { display: inline-flex; align-items: center; gap: 6px; font-size: .8rem; padding: 5px 10px; border-radius: 6px; background: var(--card); border: 1px solid var(--border); white-space: nowrap; }
  .dot { width: 8px; height: 8px; border-radius: 50%; background: var(--red); flex-shrink: 0; }
  .dot.ok { background: var(--green); box-shadow: 0 0 6px var(--green); }
  .dot.warn { background: var(--yellow); }
  .icon-btn { background: var(--card); border: 1px solid var(--border); color: var(--text); border-radius: 6px; width: 32px; height: 32px; display: inline-flex; align-items: center; justify-content: center; cursor: pointer; transition: .2s; }
  .icon-btn:hover { border-color: var(--accent); color: var(--accent); }
  .spin { animation: spin .6s linear; }
  @keyframes spin { 100% { transform: rotate(360deg); } }
  .content { padding: 20px; max-width: 1280px; width: 100%; margin: 0 auto; }
  .tab { display: none; animation: fadeIn .2s ease; }
  .tab.active { display: block; }
  @keyframes fadeIn { from { opacity: 0; transform: translateY(4px); } to { opacity: 1; transform: translateY(0); } }
  .section-title { font-size: 1rem; font-weight: 600; margin-bottom: 14px; display: flex; align-items: center; justify-content: space-between; gap: 10px; }
  .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(230px, 1fr)); gap: 16px; margin-bottom: 20px; }
  .grid-2 { display: grid; grid-template-columns: repeat(auto-fit, minmax(340px, 1fr)); gap: 16px; margin-bottom: 20px; }
  .card { background: var(--card); border: 1px solid var(--border); border-radius: 10px; padding: 18px; min-width: 0; }
  .card-hdr { font-size: .85rem; font-weight: 600; color: var(--muted); text-transform: uppercase; letter-spacing: .03em; margin-bottom: 14px; display: flex; justify-content: space-between; align-items: center; gap: 10px; }
  .metric-val { font-size: 1.7rem; font-weight: 700; margin-bottom: 4px; }
  .metric-sub { font-size: .82rem; color: var(--muted); }
  .flow-box { background: var(--card); border: 1px solid var(--border); border-radius: 10px; padding: 16px; margin-bottom: 20px; overflow-x: auto; }
  .flow-svg { width: 100%; min-width: 560px; height: 210px; display: block; }
  .flow-line { stroke: var(--border); stroke-width: 3; fill: none; }
  .flow-active { stroke: var(--green); stroke-width: 3; fill: none; stroke-dasharray: 8 6; animation: dash 1s linear infinite; }
  .flow-rev { stroke: var(--yellow); stroke-width: 3; fill: none; stroke-dasharray: 8 6; animation: dashRev 1s linear infinite; }
  @keyframes dash { to { stroke-dashoffset: -14; } }
  @keyframes dashRev { to { stroke-dashoffset: 14; } }
  .form-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 12px; }
  .fg { margin-bottom: 12px; }
  .fg label { display: block; font-size: .8rem; color: var(--muted); margin-bottom: 5px; }
  input[type="text"], input[type="number"], input[type="password"], input[type="time"], select, textarea {
    width: 100%; padding: 8px 10px; border-radius: 6px; border: 1px solid var(--border);
    background: var(--bg); color: var(--text); font-size: .9rem; outline: none;
  }
  textarea { min-height: 110px; font: 12px Consolas, monospace; resize: vertical; }
  input:focus, select:focus, textarea:focus { border-color: var(--accent); }
  .btn { background: var(--accent); color: #fff; border: none; padding: 9px 16px; border-radius: 6px; font-size: .88rem; font-weight: 500; cursor: pointer; transition: .15s; display: inline-flex; align-items: center; gap: 6px; }
  .btn:hover { background: var(--accent-hover); }
  .btn:disabled { opacity: .45; cursor: not-allowed; }
  .btn-sec { background: var(--card-alt); border: 1px solid var(--border); color: var(--text); }
  .btn-sec:hover { border-color: var(--accent); background: var(--card-alt); }
  .btn-danger { background: var(--red); }
  .btn-sm { padding: 5px 10px; font-size: .8rem; }
  .actions { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; }
  .row-between { display: flex; justify-content: space-between; align-items: center; padding: 10px 0; border-bottom: 1px solid var(--border); gap: 10px; }
  .row-between:last-child { border-bottom: none; }
  .switch { position: relative; display: inline-block; width: 42px; height: 22px; flex-shrink: 0; }
  .switch input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; cursor: pointer; inset: 0; background: #334155; border-radius: 22px; transition: .2s; }
  .slider:before { position: absolute; content: ""; height: 16px; width: 16px; left: 3px; bottom: 3px; background: #fff; border-radius: 50%; transition: .2s; }
  input:checked + .slider { background: var(--accent); }
  input:checked + .slider:before { transform: translateX(20px); }
  .tbl-wrap { overflow-x: auto; max-height: 420px; overflow-y: auto; }
  table { width: 100%; border-collapse: collapse; min-width: 520px; }
  th, td { padding: 8px 10px; text-align: left; border-bottom: 1px solid var(--border); font-size: .85rem; }
  th { color: var(--muted); font-weight: 500; position: sticky; top: 0; background: var(--card); }
  .filter-bar { display: flex; gap: 6px; margin-bottom: 10px; flex-wrap: wrap; }
  .f-btn { background: var(--bg); border: 1px solid var(--border); color: var(--muted); padding: 4px 10px; border-radius: 4px; cursor: pointer; font-size: .78rem; }
  .f-btn.active { background: var(--accent); color: #fff; border-color: var(--accent); }
  .console { background: #070b14; border: 1px solid var(--border); border-radius: 6px; padding: 10px; height: 240px; overflow-y: auto; font-family: Consolas, monospace; font-size: .8rem; line-height: 1.45; white-space: pre-wrap; overflow-wrap: anywhere; }
  .log-ERR { color: #f87171; } .log-WARN { color: #fbbf24; } .log-INFO { color: #34d399; } .log-OK { color: #38bdf8; }
  .progress-wrap { width: 100%; height: 10px; background: var(--bg); border-radius: 5px; overflow: hidden; margin-top: 10px; border: 1px solid var(--border); display: none; }
  .progress-bar { height: 100%; width: 0%; background: var(--green); transition: width .2s; }
  .qr-box { display: flex; gap: 16px; align-items: flex-start; flex-wrap: wrap; }
  #qr-canvas { background: #fff; padding: 8px; border-radius: 8px; width: 150px; height: 150px; display: none; }
  .topic-list { font-family: Consolas, monospace; font-size: .8rem; color: var(--muted); background: var(--bg); padding: 10px; border-radius: 6px; border: 1px solid var(--border); flex: 1; min-width: 220px; white-space: pre-wrap; }
  .pill { display: inline-block; font-size: .75rem; padding: 4px 9px; border-radius: 99px; background: var(--card-alt); border: 1px solid var(--border); color: var(--muted); }
  .pill.ok { color: var(--green); border-color: #1b5e4a; } .pill.warn { color: var(--yellow); border-color: #6b4e15; } .pill.bad { color: var(--red); border-color: #6b2229; }
  .metric-line { display: flex; justify-content: space-between; gap: 10px; padding: 8px 0; border-bottom: 1px solid var(--border); font-size: .86rem; }
  .metric-line:last-child { border-bottom: none; }
  .metric-line span { color: var(--muted); }
  .status-line { font-size: .82rem; color: var(--muted); min-height: 18px; margin-top: 8px; }
  .status-line.bad { color: var(--red); } .status-line.good { color: var(--green); }
  .toast { position: fixed; bottom: 20px; right: 20px; background: var(--green); color: #fff; padding: 10px 18px; border-radius: 8px; font-weight: 500; opacity: 0; transition: .25s; pointer-events: none; z-index: 200; }
  .toast.show { opacity: 1; }
  .notice { font-size: .82rem; color: var(--muted); margin-top: 10px; line-height: 1.4; }
  .scrim { display: none; }
  @media (max-width: 768px) {
    .sidebar { position: fixed; inset: 0 auto 0 0; transform: translateX(-100%); }
    .sidebar.open { transform: translateX(0); }
    .menu-toggle { display: block; }
    .scrim.show { display: block; position: fixed; inset: 0; background: rgba(0,0,0,.5); z-index: 90; }
    .content { padding: 14px; }
  }
</style>
</head>
<body>
<aside class="sidebar" id="sidebar">
  <div class="logo">
    <svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"/></svg>
    <span>Deye Hub</span>
  </div>
  <nav class="nav">
    <button class="nav-btn nav-group-btn" id="nav-sys-group" onclick="toggleSysGroup()">
      <span style="display:flex;align-items:center;gap:12px"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg>4. СИСТЕМА (Диагностика)</span>
      <span class="chev" id="sys-chev">&#9662;</span>
    </button>
    <div id="sys-submenu">
      <button class="nav-btn nav-sub active" data-tab="sys-log" onclick="switchTab('sys-log', this)">Живой лог</button>
      <button class="nav-btn nav-sub" data-tab="sys-qr" onclick="switchTab('sys-qr', this)">QR-конфиг</button>
      <button class="nav-btn nav-sub" data-tab="sys-service" onclick="switchTab('sys-service', this)">Обслуживание</button>
    </div>
  </nav>
  <div class="sidefoot">Версия: <b id="sidever">—</b><br><span id="sideip">—</span></div>
</aside>
<div class="scrim" id="scrim" onclick="closeMenu()"></div>

<div class="main">
  <header class="topbar">
    <div class="topbar-left">
      <button class="menu-toggle" onclick="toggleMenu()">
        <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="18" x2="21" y2="18"/></svg>
      </button>
      <strong id="page-title" style="font-size:1.05rem">Живой лог</strong>
    </div>
    <div class="status-group">
      <div class="badge"><span class="dot" id="dot-deye"></span>Deye: <b id="st-deye">—</b></div>
      <div class="badge"><span class="dot" id="dot-wifi"></span>Wi-Fi: <b id="st-wifi">—</b></div>
      <div class="badge"><span class="dot" id="dot-mqtt"></span>MQTT: <b id="st-mqtt">—</b></div>
      <span class="badge">Раздел: <b id="st-part">—</b></span>
      <span class="badge" id="st-uptime">—</span>
      <button class="icon-btn" title="Обновить" onclick="refreshAll(true)">↻</button>
    </div>
  </header>

  <div class="content">
    <!-- ============ СИСТЕМА: ЖИВОЙ ЛОГ ============ -->
    <div id="tab-sys-log" class="tab active">
      <div class="card" style="margin-bottom:20px">
        <div class="card-hdr">
          <span>Живой лог</span>
          <span class="actions">
            <button class="btn btn-sec btn-sm" onclick="loadLog()">Обновить</button>
            <button class="btn btn-sec btn-sm" onclick="clearLogView()">Очистить вид</button>
          </span>
        </div>
        <div class="filter-bar">
          <button class="f-btn active" data-f="ALL" onclick="setLogFilter('ALL', this)">ALL</button>
          <button class="f-btn" data-f="MODBUS" onclick="setLogFilter('MODBUS', this)">MODBUS</button>
          <button class="f-btn" data-f="MQTT" onclick="setLogFilter('MQTT', this)">MQTT</button>
          <button class="f-btn" data-f="ERR" onclick="setLogFilter('ERR', this)">ERR</button>
        </div>
        <div class="console" id="log-box"></div>
      </div>
    </div>

    <!-- ============ СИСТЕМА: QR-КОНФИГ ============ -->
    <div id="tab-sys-qr" class="tab">
          <div class="card">
            <div class="card-hdr">MQTT топики и QR для приложения</div>
            <div class="topic-list" id="topic-list">—</div>
            <div class="qr-box" style="margin-top:14px">
              <div id="qr-canvas"></div>
              <div style="flex:1;min-width:160px">
                <div class="metric-sub" id="connection">Проверка…</div>
                <div class="actions" style="margin-top:10px">
                  <button class="btn btn-sec" type="button" id="qrBtn" onclick="showQr()">Сформировать QR</button>
                  <button class="btn btn-sec" type="button" onclick="hideQr()">Скрыть QR</button>
                </div>
                <div class="status-line" id="qrStatus"></div>
              </div>
            </div>
          </div>
    </div>

    <!-- ============ СИСТЕМА: ОБСЛУЖИВАНИЕ ============ -->
    <div id="tab-sys-service" class="tab">
      <div class="grid-2">
        <div class="card">
          <div class="card-hdr"><span>Прошивка (OTA)</span><span class="pill" id="ota-state">—</span></div>
          <div class="metric-line"><span>Активный раздел</span><b id="ota-running">—</b></div>
          <div class="metric-line"><span>Другой раздел</span><b id="ota-next">—</b></div>
          <div class="metric-line"><span>Версия</span><b id="ota-ver">—</b></div>
          <div class="metric-line"><span>Свободно под прошивку</span><b id="ota-free">—</b></div>
          <div class="fg" style="margin-top:12px"><label>Файл прошивки (.bin)</label><input type="file" id="ota-file" accept=".bin"></div>
          <button class="btn" id="ota-btn" type="button" onclick="uploadOta()"><span id="ota-btn-text">Загрузить и прошить</span></button>
          <div class="progress-wrap" id="ota-prog-wrap"><div class="progress-bar" id="ota-prog-bar"></div></div>
          <div class="status-line" id="ota-status-line"></div>
          <div class="actions" style="margin-top:10px">
            <button class="btn btn-danger btn-sm" id="ota-switch" onclick="switchSlot()" disabled>Загрузиться с другого раздела</button>
            <button class="btn btn-sec btn-sm" onclick="rebootDevice()">Перезагрузить плату</button>
          </div>
        </div>

        <div class="card">
          <div class="card-hdr"><span>Плата и память</span><span class="pill" id="sys-state">—</span></div>
          <div id="sys-body"><div class="metric-line"><span>Загрузка…</span><b>—</b></div></div>
          <div class="actions" style="margin-top:12px">
            <button class="btn btn-sec btn-sm" onclick="loadSystemInfo()">Обновить</button>
            <button class="btn btn-sec btn-sm" onclick="exportConfig()">Скачать конфиг JSON</button>
              <label class="btn btn-sec btn-sm" style="cursor:pointer">Восстановить JSON<input type="file" accept=".json" style="display:none" onchange="importConfig(this)"></label>
            <a class="btn btn-sec btn-sm" href="/status" target="_blank" rel="noopener">Полный /status</a>
          </div>
        </div>
      </div>
    </div>
  </div>
</div>

<div class="toast" id="toast"></div>

<script src="/qrcode.js"></script>
<script>
const $ = id => document.getElementById(id);
let statusData = null, otaData = null, cloudSt = null, settingsTimer = null, scanPoll = null, lastLogKey = '';

function esc(s) { return String(s == null ? '' : s).replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c])); }
async function get(url) {
  const r = await fetch(url, {cache: 'no-store', credentials: 'same-origin'});
  if (!r.ok) throw Error(url + ' · HTTP ' + r.status);
  return r.json();
}
async function post(url, body) {
  const r = await fetch(url, {method: 'POST', cache: 'no-store', credentials: 'same-origin',
    headers: body ? {'Content-Type': 'application/json'} : {}, body: body ? JSON.stringify(body) : undefined});
  const t = await r.text(); let j; try { j = JSON.parse(t); } catch (_) { j = {message: t}; }
  if (!r.ok) throw Error(j.error || j.message || ('HTTP ' + r.status));
  return j;
}
function toast(msg) {
  const t = $('toast'); t.textContent = msg; t.classList.add('show');
  setTimeout(() => t.classList.remove('show'), 2200);
}
function num(v, d) { return (v === null || v === undefined || v === '' || isNaN(Number(v))) ? '—' : Number(v).toFixed(d === undefined ? 0 : d); }
function fmtW(v) { return num(v, 0) + (num(v,0) === '—' ? '' : ' Вт'); }
function fmtV(v) { return num(v, 1) + (num(v,1) === '—' ? '' : ' В'); }
function setText(id, txt) { const e = $(id); if (e) e.textContent = txt; }
function setPill(id, txt, cls) { const e = $(id); if (!e) return; e.textContent = txt; e.className = 'pill ' + (cls || ''); }

/* ---- меню и вкладки ---- */
const tabTitles = { 'sys-log': '4. СИСТЕМА · Живой лог', 'sys-qr': '4. СИСТЕМА · QR-конфиг', 'sys-service': '4. СИСТЕМА · Обслуживание' };
function switchTab(id, btn) {
  document.querySelectorAll('.tab').forEach(t => t.classList.toggle('active', t.id === 'tab-' + id));
  document.querySelectorAll('.nav-btn').forEach(b => b.classList.toggle('active', b.dataset.tab === id));
  setText('page-title', tabTitles[id] || 'Deye Hub');
  closeMenu();
  if (location.hash !== '#' + id) history.replaceState(null, '', '#' + id);
  if (id === 'sys-log') loadLog();
  if (id === 'sys-qr') { refreshCloudStatus(); loadQrTopics(); }
  if (id === 'sys-service') { loadOta(); loadSystemInfo(); }
}
function openTab(id) {
  const btn = document.querySelector('.nav-btn[data-tab="' + id + '"]');
  switchTab(id, btn);
}
function toggleMenu() { $('sidebar').classList.toggle('open'); $('scrim').classList.toggle('show'); }
function closeMenu() { $('sidebar').classList.remove('open'); $('scrim').classList.remove('show'); }
function toggleSysGroup() {
  $('sys-submenu').classList.toggle('closed');
  $('nav-sys-group').classList.toggle('closed');
}
async function loadQrTopics() {
  try {
    const s = await get('/status');
    const id = (s.device_id || 'DEVICE_ID').trim();
    $('topic-list').textContent =
      'Телеметрия (subscribe):\n  deye/' + id + '/telemetry\n  deye/' + id + '/status\n  deye/' + id + '/settings\n\n' +
      'Управление (publish):\n  deye/' + id + '/cmd\n  deye/' + id + '/config\n  deye/' + id + '/cmd_ack';
  } catch (_) { /* список топиков останется прежним */ }
}

/* ---- обзор ---- */
async function refreshAll(manual) {
  try {
    const s = await get('/status');
    statusData = s;
    setText('sidever', s.fw_version || '—');
    setText('sideip', s.ip || '—');
    $('dot-deye').className = 'dot ' + (s.transport_connected ? 'ok' : '');
    setText('st-deye', s.transport_connected ? (s.transport_name || 'OK') : 'нет');
    $('dot-wifi').className = 'dot ' + (s.wifi_connected ? 'ok' : '');
    setText('st-wifi', s.wifi_connected ? ((s.rssi === undefined || s.rssi === null) ? '—' : s.rssi + ' dBm') : 'нет');
    { const up = Number(s.uptime);
      setText('st-uptime', isFinite(up) ? 'Аптайм ' + (up >= 3600 ? Math.floor(up / 3600) + ' ч ' + Math.floor((up % 3600) / 60) + ' мин' : Math.floor(up / 60) + ' мин') : 'Аптайм —'); }
    setText('st-part', ((s.partition_name || '') + (s.partition ? ' (' + s.partition + ')' : '')).trim() || '—');
  } catch (e) {
    setText('st-deye', '—');
    setText('st-wifi', '—');
    if (manual) toast('Нет связи с платой');
  }
}
function renderCloudStatus(s) {
  cloudSt = s;
  $('dot-mqtt').className = 'dot ' + (s.mqtt_connected ? 'ok' : '');
  setText('st-mqtt', s.mqtt_connected ? 'OK' : (s.wifi_connected ? 'нет связи' : 'нет'));
  setPill('mqtt-state', s.mqtt_connected ? 'Подключён' : 'Не подключён', s.mqtt_connected ? 'ok' : 'warn');
  setText('connection', 'Wi-Fi: ' + (s.wifi_connected ? 'подключён' : 'нет') + ' · MQTT: ' + (s.mqtt_connected ? 'подключён' : 'нет') + ' · TLS: ' + (s.tls_enabled ? 'да' : 'нет'));
  $('qrBtn').disabled = !s.mqtt_connected;
}
async function refreshCloudStatus() {
  try { renderCloudStatus(await get('/api/cloud/status')); } catch (_) { $('dot-mqtt').className = 'dot'; setText('st-mqtt', '—'); }
}
async function showQr() {
  const b = $('qrBtn'); b.disabled = true;
  try {
    const d = await get('/api/cloud/qr-config');
    if (typeof QRCode === 'undefined') throw Error('QRCode не загружен');
    const box = $('qr-canvas'); box.replaceChildren(); box.style.display = 'inline-block';
    new QRCode(box, {text: JSON.stringify(d), width: 150, height: 150, colorDark: '#000000', colorLight: '#ffffff', correctLevel: QRCode.CorrectLevel.M});
    setText('qrStatus', 'QR-код создан');
  } catch (e) { setText('qrStatus', 'Ошибка QR: ' + e.message); }
  finally { b.disabled = false; }
}
function hideQr() { const b = $('qr-canvas'); b.replaceChildren(); b.style.display = 'none'; setText('qrStatus', 'QR скрыт'); }

/* ---- система: лог ---- */
let logFilter = 'ALL';
function setLogFilter(f, btn) {
  logFilter = f;
  document.querySelectorAll('.f-btn').forEach(b => b.classList.toggle('active', b.dataset.f === f));
  renderLog();
}
let logLines = [];
function clearLogView() { lastLogKey = ''; logLines = []; $('log-box').textContent = ''; }
async function loadLog() {
  try {
    const d = await get('/api/log');
    logLines = Array.isArray(d.lines) ? d.lines : [];
    const key = logLines.length + ':' + (logLines[logLines.length - 1] || '');
    if (key !== lastLogKey) { lastLogKey = key; renderLog(); }
  } catch (_) {}
}
function renderLog() {
  const box = $('log-box');
  const shown = logLines.filter(line => {
    if (logFilter === 'ALL') return true;
    if (logFilter === 'ERR') return /err|fail|ошиб|timeout/i.test(line);
    return line.toLowerCase().includes(logFilter.toLowerCase());
  });
  if (!shown.length) { box.innerHTML = '<span style="color:var(--muted)">Сообщений нет</span>'; return; }
  box.innerHTML = shown.map(line => {
    let cls = 'log-INFO';
    if (/err|fail|ошиб/i.test(line)) cls = 'log-ERR';
    else if (/warn|предупр/i.test(line)) cls = 'log-WARN';
    else if (/modbus|solarman/i.test(line)) cls = 'log-OK';
    else if (/mqtt/i.test(line)) cls = 'log-INFO';
    return '<div class="' + cls + '">' + esc(line) + '</div>';
  }).join('');
  box.scrollTop = box.scrollHeight;
}

/* ---- система: OTA ---- */
async function loadOta() {
  try {
    otaData = await get('/ota/status');
    setText('ota-running', otaData.running_name + ' (' + otaData.running_label + ')');
    setText('ota-next', otaData.next_name + ' (' + otaData.next_label + ')');
    setText('ota-ver', otaData.fw_version || '—');
    setText('ota-free', otaData.free_sketch_kb + ' KB');
    setPill('ota-state', otaData.can_switch ? 'Другой образ доступен' : 'Нет проверенного образа', otaData.can_switch ? 'warn' : '');
    $('ota-switch').disabled = !otaData.can_switch;
  } catch (e) { setPill('ota-state', e.message, 'bad'); $('ota-switch').disabled = true; }
}
function uploadOta() {
  const file = $('ota-file').files && $('ota-file').files[0];
  if (!file || !file.name.toLowerCase().endsWith('.bin')) { toast('Выберите файл .bin'); return; }
  const wrap = $('ota-prog-wrap'), bar = $('ota-prog-bar');
  wrap.style.display = 'block'; bar.style.width = '0%';
  setText('ota-status-line', 'Подготовка OTA…');
  const fd = new FormData(); fd.append('firmware', file, file.name);
  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/ota');
  xhr.upload.onprogress = e => {
    if (e.lengthComputable) { const p = Math.round(e.loaded * 100 / e.total); bar.style.width = p + '%'; setText('ota-status-line', 'Передано ' + p + '%'); }
  };
  xhr.onload = () => {
    if (xhr.status >= 200 && xhr.status < 300) { setText('ota-status-line', 'Образ записан и проверен. Плата перезагружается…'); setText('ota-btn-text', 'Прошивка отправлена'); waitBack(); }
    else { setText('ota-status-line', 'Ошибка: ' + (xhr.responseText || xhr.status)); setText('ota-btn-text', 'Загрузить и прошить'); }
  };
  xhr.onerror = () => { setText('ota-status-line', 'Соединение прервано. Проверьте плату.'); setText('ota-btn-text', 'Загрузить и прошить'); };
  xhr.send(fd);
}
async function switchSlot() {
  if (!otaData || !otaData.can_switch) return;
  if (!confirm('Переключить загрузку на ' + otaData.next_name + ' и перезагрузить плату?')) return;
  try { await post('/ota/switch'); setText('ota-status-line', 'Команда принята, плата перезагружается…'); waitBack(); }
  catch (e) { toast('Ошибка: ' + e.message); }
}
function rebootDevice() {
  if (!confirm('Перезагрузить плату Deye Hub?')) return;
  location.href = '/reboot';
}

/* ---- система: плата ---- */
async function loadSystemInfo() {
  try {
    const d = await get('/api/system');
    const rows = [];
    Object.entries(d.board || {}).forEach(([k, v]) => rows.push([k, v]));
    Object.entries(d.storage || {}).forEach(([k, v]) => rows.push([k, v]));
    $('sys-body').innerHTML = rows.map(r => '<div class="metric-line"><span>' + esc(r[0]) + '</span><b>' + esc(r[1] === null || r[1] === '' ? '—' : r[1]) + '</b></div>').join('');
    setPill('sys-state', 'Данные получены', 'ok');
  } catch (e) { setPill('sys-state', 'Ошибка', 'bad'); $('sys-body').innerHTML = '<div class="metric-line"><span>Не удалось загрузить /api/system</span><b>' + esc(e.message) + '</b></div>'; }
}
async function exportConfig() {
  try {
    const c = await get('/api/config');
    const blob = new Blob([JSON.stringify(c, null, 2)], {type: 'application/json'});
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob); a.download = 'deye-hub-config.json';
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(a.href), 1000);
    toast('Конфиг скачан');
  } catch (e) { toast('Ошибка: ' + e.message); }
}

async function importConfig(input) {
  const f = input.files && input.files[0];
  if (!f) return;
  try {
    const data = JSON.parse(await f.text());
    const fd = new URLSearchParams();
    Object.entries(data).forEach(([k, v]) => { if (v !== null && v !== undefined && String(v) !== '') fd.set(k, String(v)); });
    fd.set('full_config', '1');
    const r = await fetch('/save?format=json', {method: 'POST', credentials: 'same-origin',
      headers: {'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8'}, body: fd.toString()});
    const d = await r.json().catch(() => ({}));
    if (!r.ok || d.ok === false) throw Error(d.error || ('HTTP ' + r.status));
    toast('Конфиг восстановлен, плата перезагружается…');
    setTimeout(() => { fetch('/reboot', {credentials: 'same-origin'}).catch(() => {}); }, 800);
  } catch (e) { toast('Ошибка восстановления: ' + e.message); }
  input.value = '';
}

/* ---- запуск ---- */
document.querySelectorAll('.nav-btn[data-tab]').forEach(b => b.addEventListener('click', () => switchTab(b.dataset.tab, b)));
document.addEventListener('keydown', e => { if (e.key === 'Escape') closeMenu(); });
if (location.hash === '#sys-qr') openTab('sys-qr');
else if (location.hash === '#sys-service') openTab('sys-service');
else openTab('sys-log');
refreshAll();
refreshCloudStatus();
setInterval(refreshAll, 10000);
setInterval(refreshCloudStatus, 8000);
setInterval(() => { if ($('tab-sys-log').classList.contains('active')) loadLog(); }, 3000);

</script>
</body>
</html>
)DEYEPORTAL";
