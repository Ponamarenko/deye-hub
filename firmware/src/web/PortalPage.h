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
    color-scheme: dark;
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
  .submenu { margin: -2px 0 8px 26px; display: flex; flex-direction: column; gap: 2px; }
  .submenu.closed { display: none; }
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
  .form-grid.cols-1 { grid-template-columns: 1fr; }
  .form-grid.cols-2 { grid-template-columns: repeat(2, 1fr); }
  .form-grid.cols-3 { grid-template-columns: repeat(3, 1fr); }
  .fg .hint { font-size: .78rem; color: var(--muted); margin-top: 4px; line-height: 1.35; }
  .fg { margin-bottom: 12px; }
  .fg label { display: block; font-size: .8rem; color: var(--muted); margin-bottom: 5px; }
  input:not([type="checkbox"]):not([type="radio"]):not([type="file"]), select, textarea {
    width: 100%; padding: 8px 10px; border-radius: 6px; border: 1px solid var(--border);
    background: var(--bg); color: var(--text); font-size: .9rem; outline: none;
  }
  input[type="file"] { width: 100%; padding: 8px 10px; border-radius: 6px; border: 1px solid var(--border); background: var(--bg); color: var(--text); font-size: .9rem; outline: none; }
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
  .console { background: #070b14; border: 1px solid var(--border); border-radius: 6px; padding: 10px; height: 520px; max-height: 72vh; overflow-y: auto; font-family: Consolas, monospace; font-size: .8rem; line-height: 1.45; white-space: pre-wrap; overflow-wrap: anywhere; }
  .log-ERR { color: #f87171; } .log-WARN { color: #fbbf24; } .log-INFO { color: #34d399; } .log-OK { color: #38bdf8; }
  .progress-wrap { width: 100%; height: 10px; background: var(--bg); border-radius: 5px; overflow: hidden; margin-top: 10px; border: 1px solid var(--border); display: none; }
  .progress-bar { height: 100%; width: 0%; background: var(--green); transition: width .2s; }
  .qr-box { display: flex; gap: 16px; align-items: flex-start; flex-wrap: wrap; }
  #qr-canvas { background: #fff; padding: 14px; border-radius: 8px; width: 236px; height: 236px; display: none; flex: 0 0 auto; }
  #qr-canvas img, #qr-canvas canvas { width: 100% !important; height: 100% !important; display: block; image-rendering: pixelated; }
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
    .form-grid.cols-2, .form-grid.cols-3 { grid-template-columns: 1fr; }
    .form-grid.cols-2 > .fg, .form-grid.cols-3 > .fg { grid-column: auto !important; grid-row: auto !important; }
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
    <button class="nav-btn nav-group-btn" id="nav-link-group" onclick="toggleGroup('link')">
      <span style="display:flex;align-items:center;gap:12px"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/></svg>2. ШЛЮЗ (Настройки моста)</span>
      <span class="chev">&#9662;</span>
    </button>
    <div class="submenu" id="submenu-link">
      <button class="nav-btn nav-sub" data-tab="link-search" onclick="switchTab('link-search', this)">Поиск и адрес логгера</button>
      <button class="nav-btn nav-sub" data-tab="link-deye" onclick="switchTab('link-deye', this)">Связь с Deye</button>
      <button class="nav-btn nav-sub" data-tab="link-registers" onclick="switchTab('link-registers', this)">Регистры</button>
    </div>
    <button class="nav-btn nav-group-btn" id="nav-net-group" onclick="toggleGroup('net')">
      <span style="display:flex;align-items:center;gap:12px"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M1.42 9a16 16 0 0 1 21.16 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></svg>3. СЕТЬ (Настройки моста)</span>
      <span class="chev">&#9662;</span>
    </button>
    <div class="submenu" id="submenu-net">
      <button class="nav-btn nav-sub" data-tab="net-wifi" onclick="switchTab('net-wifi', this)">Сеть Wi-Fi и AP</button>
      <button class="nav-btn nav-sub" data-tab="net-mqtt" onclick="switchTab('net-mqtt', this)">MQTT брокер</button>
    </div>
    <button class="nav-btn nav-group-btn" id="nav-sys-group" onclick="toggleGroup('sys')">
      <span style="display:flex;align-items:center;gap:12px"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg>4. СИСТЕМА (Диагностика)</span>
      <span class="chev" id="sys-chev">&#9662;</span>
    </button>
    <div class="submenu" id="submenu-sys">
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
    <!-- ============ ШЛЮЗ: ПОИСК ЛОГГЕРА ============ -->
    <div id="tab-link-search" class="tab">
      <div class="card">
        <div class="card-hdr"><span>Ручной ввод адреса логгера</span></div>
        <form id="formLinkManual" onsubmit="return saveDeviceConfig(event)">
          <div class="form-grid cols-2">
            <div class="fg" style="grid-column:1;grid-row:1"><label>IP адрес логгера</label><input id="cfg_inverter_ip" name="inverter_ip" type="text" inputmode="decimal" placeholder="192.168.1.50"></div>
            <div class="fg" style="grid-column:1;grid-row:2"><label>Serial Number логгера</label><input id="cfg_inverter_sn" name="inverter_sn" type="text" inputmode="numeric" placeholder="0 = авто"></div>
            <div class="fg" style="grid-column:2;grid-row:1"><label>Логин веб-страницы логгера</label><input id="cfg_logger_http_user" name="logger_http_user" type="text" autocomplete="off" placeholder="admin"></div>
            <div class="fg" style="grid-column:2;grid-row:2"><label>Пароль веб-страницы логгера (пусто = не менять)</label><input id="cfg_logger_http_pass" name="logger_http_pass" type="password" autocomplete="new-password" placeholder="••••••••"></div>
          </div>
          <div class="row-between">
            <span>Искать логгер автоматически при старте<br><small style="color:var(--muted)">поиск IP и серийных номеров логгера и инвертора в локальной сети</small></span>
            <label class="switch"><input type="checkbox" id="cfg_inverter_auto" name="inverter_auto"><span class="slider"></span></label>
          </div>
          <div class="actions" style="margin-top:12px">
            <button class="btn" type="submit">Сохранить вручную</button>
          </div>
          <div class="status-line" id="linkManualStatus"></div>
        </form>
      </div>

      <div class="card" style="margin-top:20px">
        <div class="card-hdr"><span>Поиск логгера в сети</span><span class="pill" id="disc-state">—</span></div>
        <div class="metric-sub">Сканирует локальную подсеть (TCP 8899, идентификация логгера и инвертора через Solarman V5/Modbus). Проверенного кандидата можно применить одной кнопкой — плата сохранит его адрес и серийник и перезагрузится.</div>
        <div class="actions" style="margin:12px 0">
          <button class="btn" id="disc-start" onclick="startDiscover()">Искать логгер</button>
          <button class="btn btn-sec" id="disc-cancel" onclick="cancelDiscover()" disabled>Остановить</button>
          <button class="btn btn-sec" onclick="loadDiscover()">Обновить статус</button>
          <span class="pill" id="disc-progress">—</span>
        </div>
        <div id="disc-results"><div class="metric-line"><span>Кандидаты не загружены</span><b>—</b></div></div>
        <div class="status-line" id="disc-status"></div>
      </div>
    </div>

    <!-- ============ ШЛЮЗ: СВЯЗЬ С DEYE ============ -->
    <div id="tab-link-deye" class="tab">
      <form id="formLinkDeye" onsubmit="return saveDeviceConfig(event)">
        <div class="card">
          <div class="card-hdr">Связь с Deye (транспорт)</div>
          <div class="form-grid cols-3">
            <div class="fg" style="grid-column:1;grid-row:1"><label>Протокол подключения</label>
              <select id="cfg_transport_mode" name="transport_mode">
                <option value="1">Wi-Fi · Solarman V5 (TCP 8899)</option>
                <option value="2">RS-485 Modbus RTU (UART)</option>
                <option value="0">BLE · WiBLE</option>
              </select></div>
            <div class="fg" style="grid-column:1;grid-row:2"><label>Модель инвертора</label><select id="cfg_inverter_model" name="inverter_model">
                  <option value="legacy_map">Старая карта регистров (кандидат)</option>
                  <option value="sg02lp1_family">Семейство SG02LP1 (кандидат)</option>
                  <option value="unknown_model">Не выбрана / только идентификация</option>
                  <option value="sg01lp1_eu">SUN-xxK-SG01LP1-EU</option>
                  <option value="sg02lp1_am2">SUN-xxK-SG02LP1-AM2</option>
                  <option value="sg02lp1_am3">SUN-xxK-SG02LP1-EU-AM3</option>
                  <option value="sg03lp1_eu">SUN-xxK-SG03LP1-EU</option>
                  <option value="sg04lp1_sm1">SUN-xxK-SG04LP1-SM1</option>
                  <option value="sg04lp1_sm2">SUN-xxK-SG04LP1-SM2</option>
                  <option value="sg05lp1_eu">SUN-xxK-SG05LP1-EU</option>
                  <option value="sg06lp1_sm1">SUN-xxK-SG06LP1-SM1</option>
                  <option value="sg06lp1_sm2">SUN-xxK-SG06LP1-SM2</option>
                  <option value="sg01lp1_us">SUN-xxK-SG01LP1-US</option>
                  <option value="sg04lp3_eu">SUN-xxK-SG04LP3-EU</option>
                  <option value="sg05lp3_sm2">SUN-xxK-SG05LP3-SM2</option>
                  <option value="sg01hp3_am2">SUN-xxK-SG01HP3-AM2</option>
                  <option value="sg02hp3_am3">SUN-xxK-SG02HP3-AM3</option>
                </select></div>
            <div class="fg" style="grid-column:2;grid-row:1"><label>Скорость RS-485</label>
              <select id="cfg_rs485_baud" name="rs485_baud"><option value="9600">9600</option><option value="19200">19200</option><option value="115200">115200</option></select></div>
            <div class="fg" style="grid-column:2;grid-row:2"><label>Modbus Slave ID</label><input id="cfg_modbus_slave_id" name="modbus_slave_id" type="number" value="1"></div>
            <div class="fg" style="grid-column:3;grid-row:1"><label>Интервал опроса (сек)</label><input id="cfg_poll_interval_sec" name="poll_interval_sec" type="number" min="1" value="5"></div>
            <div class="fg" style="grid-column:3;grid-row:2"><label>Таймаут запроса (мс)</label><input id="cfg_transport_timeout_ms" name="transport_timeout_ms" type="number" min="500" max="10000" value="5000"></div>
          </div>
          <div class="actions" style="margin-top:14px">
            <button class="btn" type="submit">Сохранить настройки и перезагрузить</button>
            <button class="btn btn-sec" type="button" onclick="loadDeviceConfig()">Обновить из платы</button>
          </div>
          <div class="status-line" id="linkDeyeStatus"></div>
        </div>
      </form>
    </div>

    <!-- ============ ШЛЮЗ: РЕГИСТРЫ ============ -->
    <div id="tab-link-registers" class="tab">
      <div class="card">
        <div class="card-hdr"><span>Сканер регистров инвертора</span><span class="pill" id="scan-state">—</span></div>
        <div class="metric-sub">Только чтение (FC03) по известным диапазонам регистров LP1/LP3 через общий транспорт с поллером. Во время сканирования опрос телеметрии может прерываться. Ошибка одного регистра не останавливает остальные — причина пишется в живой лог.</div>
        <div class="actions" style="margin:12px 0">
          <button class="btn" id="scan-start" onclick="startScan()">▶ Начать сканирование</button>
          <button class="btn btn-danger" id="scan-stop" onclick="stopScan()" disabled>■ Остановить</button>
          <button class="btn btn-sec" id="scan-verify" onclick="verifyScan()" disabled>✓ Повторная проверка</button>
          <a class="btn btn-sec" id="scan-csv" href="/api/diagnostic/scan/export?format=csv">⤓ CSV</a>
          <a class="btn btn-sec" id="scan-json" href="/api/diagnostic/scan/export?format=json">⤓ JSON</a>
        </div>
        <div class="metric-sub" id="scan-progress">—</div>
        <div class="progress-wrap" id="scan-prog-wrap"><div class="progress-bar" id="scan-prog-bar"></div></div>
        <div class="filter-bar" style="margin-top:12px">
          <input id="scan-search" type="text" placeholder="Фильтр: имя, адрес или категория" style="max-width:280px" oninput="renderScanTable()">
          <label style="display:inline-flex;align-items:center;gap:6px;font-size:.82rem;color:var(--muted)"><input type="checkbox" id="scan-only-errors" onchange="renderScanTable()"> Только ошибки</label>
          <button class="btn btn-sec btn-sm" type="button" onclick="pollScan()">Обновить</button>
        </div>
        <div class="tbl-wrap" style="margin-top:10px">
          <table>
            <thead><tr><th>Адрес</th><th>Имя</th><th>Категория</th><th>Raw</th><th>Значение</th><th>Ед.</th><th>Статус</th></tr></thead>
            <tbody id="scan-table"></tbody>
          </table>
        </div>
      </div>

      <div class="card" style="margin-top:20px">
        <div class="card-hdr"><span>Оценка профиля по якорным регистрам</span><button class="btn btn-sec btn-sm" type="button" onclick="loadRegReport()">Обновить</button></div>
        <div id="scan-report"><div class="metric-line"><span>Отчёт не загружен</span><b>—</b></div></div>
        <div class="metric-sub" style="margin-top:8px">Только подсказка по уже прочитанным значениям: профиль автоматически не переключается, запись в инвертор запрещена.</div>
      </div>
    </div>

    <!-- ============ СЕТЬ: WI-FI ============ -->
    <div id="tab-net-wifi" class="tab">
      <form id="formNetWifi" onsubmit="return saveDeviceConfig(event)">
        <div class="card">
          <div class="card-hdr">Сеть Wi-Fi и адресация</div>
          <div class="form-grid cols-1">
            <div class="fg"><label>Wi-Fi SSID</label><input id="cfg_wifi_ssid" name="wifi_ssid" type="text" maxlength="32"><div class="hint">Имя вашей домашней сети Wi-Fi. Кнопка «Найти сеть» ниже поможет выбрать.</div></div>
            <div class="fg"><label>Новый пароль Wi-Fi</label><input id="cfg_wifi_password" name="wifi_password" type="password" autocomplete="new-password" placeholder="••••••••"><div class="hint">Оставьте пустым, чтобы сохранить текущий пароль. Пароль в браузер не передаётся.</div></div>
            <div class="fg"><label>Имя устройства</label><input id="cfg_hostname" name="hostname" type="text" maxlength="32"><div class="hint">Имя платы в локальной сети.</div></div>
            <div class="fg"><label>Static IP</label><input id="cfg_static_ip" name="static_ip" type="text" placeholder="192.168.1.50"><div class="hint">Пусто = DHCP: адрес выдаст роутер.</div></div>
            <div class="fg"><label>Шлюз</label><input id="cfg_gateway" name="gateway" type="text" placeholder="192.168.1.1"><div class="hint">Основной шлюз. Обычно это адрес роутера.</div></div>
            <div class="fg"><label>Маска подсети</label><input id="cfg_subnet" name="subnet" type="text" placeholder="255.255.255.0"><div class="hint">Маска подсети, например 255.255.255.0.</div></div>
            <div class="fg"><label>DNS</label><input id="cfg_dns1" name="dns1" type="text" placeholder="1.1.1.1"><div class="hint">DNS-сервер, например 1.1.1.1. Пусто — значение роутера.</div></div>
          </div>
          <div class="actions" style="margin-top:14px">
            <button class="btn" type="submit">Сохранить Wi-Fi и перезагрузить</button>
            <button class="btn btn-sec" type="button" id="wifiScanBtn" onclick="scanWifi()">Найти сеть</button>
            <button class="btn btn-sec" type="button" onclick="loadDeviceConfig()">Обновить из платы</button>
          </div>
          <div class="status-line" id="netWifiStatus"></div>
        </div>
      </form>

      <div class="card" style="margin-top:20px">
        <div class="card-hdr"><span>Аварийная точка доступа (AP)</span><span class="pill" id="ap-state">—</span></div>
        <div id="ap-body"><div class="metric-line"><span>Загрузка…</span><b>—</b></div></div>
        <div class="metric-sub" style="margin-top:10px">Имя сети и пароль заданы прошивкой (`DeyeHub-XXXXXX` / `admin123`). AP поднимается сама при потере домашней сети; кнопка ниже держит её включённой 10 минут.</div>
        <div class="actions" style="margin-top:12px">
          <button class="btn btn-sec btn-sm" onclick="loadApStatus()">Обновить статус AP</button>
          <button class="btn btn-sec btn-sm" onclick="recoverAp()">Включить AP на 10 минут</button>
        </div>
      </div>
    </div>

    <!-- ============ СЕТЬ: MQTT ============ -->
    <div id="tab-net-mqtt" class="tab">
      <form id="formNetMqtt" onsubmit="return saveCloudConfig(event)">
        <div class="card">
          <div class="card-hdr"><span>MQTT брокер</span><span class="pill" id="mqtt-state">—</span></div>
          <div class="form-grid">
            <div class="fg"><label>Хост брокера</label><input id="mqtt_server" name="mqtt_server" placeholder="broker.example.com"></div>
            <div class="fg"><label>Порт</label><input id="mqtt_port" name="mqtt_port" type="number" placeholder="8883 (TLS) / 1883"></div>
            <div class="fg"><label>TLS</label>
              <select id="mqtt_use_tls" name="mqtt_use_tls"><option value="0">Выключен</option><option value="1">Включён</option></select></div>
            <div class="fg"><label>Client ID (префикс топиков deye/&lt;id&gt;/)</label><input id="mqtt_client_id" name="mqtt_client_id" placeholder="deye-xxxxxx"></div>
            <div class="fg"><label>Логин</label><input id="mqtt_username" name="mqtt_username" autocomplete="off"></div>
            <div class="fg"><label>Пароль (пусто = не менять)</label><input id="mqtt_password" name="mqtt_password" type="password" autocomplete="new-password" placeholder="••••••••"></div>
          </div>
          <div class="row-between">
            <span>Разрешить небезопасный TLS (без проверки сертификата)</span>
            <label class="switch"><input type="checkbox" id="mqtt_allow_insecure" name="mqtt_allow_insecure"><span class="slider"></span></label>
          </div>
          <div class="row-between">
            <span>Удалить сохранённый пароль MQTT</span>
            <label class="switch"><input type="checkbox" id="clear_password" name="clear_password"><span class="slider"></span></label>
          </div>
          <div class="fg" style="margin-top:12px"><label>CA-сертификат (PEM), если нужен TLS с проверкой</label><textarea id="ca_pem" name="ca_pem" placeholder="-----BEGIN CERTIFICATE-----"></textarea></div>
          <div class="row-between">
            <span>Удалить CA-сертификат</span>
            <label class="switch"><input type="checkbox" id="clear_ca" name="clear_ca"><span class="slider"></span></label>
          </div>
          <div class="metric-sub" id="ca-state" style="margin-top:8px">—</div>
          <div class="actions" style="margin-top:12px">
            <button class="btn" type="submit" id="cloudSaveBtn">Сохранить MQTT и перезагрузить</button>
            <button class="btn btn-sec" type="button" onclick="loadCloud()">Обновить</button>
          </div>
          <div class="status-line" id="cloudStatus"></div>
        </div>
      </form>
    </div>

    <!-- ============ СИСТЕМА: ЖИВОЙ ЛОГ ============ -->
    <div id="tab-sys-log" class="tab active">
      <div class="card" style="margin-bottom:20px">
        <div class="card-hdr">
          <span>Живой лог</span>
          <span class="actions">
            <button class="btn btn-sec btn-sm" id="log-pause-btn" onclick="toggleLogPause(this)">Пауза</button>
            <label style="display:inline-flex;align-items:center;gap:6px;font-size:.82rem;color:var(--muted)"><input type="checkbox" id="log-autoscroll" checked> Автопрокрутка</label>
            <span class="pill" id="log-count">—</span>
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
          <div class="actions" style="margin-top:12px">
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
let statusData = null, otaData = null, cloudSt = null, settingsTimer = null, scanPoll = null, lastLogKey = '', discoverTimer = null;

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
async function postSave(body) {
  const r = await fetch('/save?format=json', {method: 'POST', credentials: 'same-origin',
    headers: {'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8'}, body: body});
  const t = await r.text();
  let d = {};
  try { d = JSON.parse(t); } catch (_) {
    if (!r.ok) throw Error(t || ('HTTP ' + r.status));
    d = {ok: true};
  }
  if (!r.ok || d.ok === false) throw Error(d.error || t || ('HTTP ' + r.status));
  return d;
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
const tabTitles = { 'link-search': '2. ШЛЮЗ · Поиск и адрес логгера', 'link-deye': '2. ШЛЮЗ · Связь с Deye', 'link-registers': '2. ШЛЮЗ · Регистры инвертора', 'net-wifi': '3. СЕТЬ · Wi-Fi и AP', 'net-mqtt': '3. СЕТЬ · MQTT брокер', 'sys-log': '4. СИСТЕМА · Живой лог', 'sys-qr': '4. СИСТЕМА · QR-конфиг', 'sys-service': '4. СИСТЕМА · Обслуживание' };
function switchTab(id, btn) {
  document.querySelectorAll('.tab').forEach(t => t.classList.toggle('active', t.id === 'tab-' + id));
  document.querySelectorAll('.nav-btn').forEach(b => b.classList.toggle('active', b.dataset.tab === id));
  setText('page-title', tabTitles[id] || 'Deye Hub');
  closeMenu();
  if (location.hash !== '#' + id) history.replaceState(null, '', '#' + id);
  if (id === 'link-search') { loadDeviceConfig(); loadDiscover(); }
  if (id === 'link-deye') loadDeviceConfig();
  if (id === 'link-registers') pollScan();
  if (id === 'net-wifi') { loadDeviceConfig(); loadApStatus(); }
  if (id === 'net-mqtt') loadCloud();
  if (discoverTimer) { clearInterval(discoverTimer); discoverTimer = null; }
  if (scanPoll) { clearInterval(scanPoll); scanPoll = null; }
  if (id === 'link-search') discoverTimer = setInterval(() => { loadDiscover(); }, 3000);
  if (id === 'sys-log') loadLog();
  if (id === 'sys-qr') { refreshCloudStatus(); loadQrTopics(); }
  if (id === 'sys-service') loadOta();
}
function openTab(id) {
  const btn = document.querySelector('.nav-btn[data-tab="' + id + '"]');
  switchTab(id, btn);
}
function toggleMenu() { $('sidebar').classList.toggle('open'); $('scrim').classList.toggle('show'); }
function closeMenu() { $('sidebar').classList.remove('open'); $('scrim').classList.remove('show'); }
function toggleGroup(g) {
  const sub = $('submenu-' + g), btn = $('nav-' + g + '-group');
  if (sub) sub.classList.toggle('closed');
  if (btn) btn.classList.toggle('closed');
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
    new QRCode(box, {text: JSON.stringify(d), width: 208, height: 208, colorDark: '#000000', colorLight: '#ffffff', correctLevel: QRCode.CorrectLevel.M});
    setText('qrStatus', 'QR-код создан');
  } catch (e) { setText('qrStatus', 'Ошибка QR: ' + e.message); }
  finally { b.disabled = false; }
}
function hideQr() { const b = $('qr-canvas'); b.replaceChildren(); b.style.display = 'none'; setText('qrStatus', 'QR скрыт'); }

/* ---- система: лог ---- */
let logFilter = 'ALL';
let logPaused = false;
function setLogFilter(f, btn) {
  logFilter = f;
  document.querySelectorAll('.f-btn').forEach(b => b.classList.toggle('active', b.dataset.f === f));
  renderLog();
}
function toggleLogPause(btn) {
  logPaused = !logPaused;
  if (btn) btn.textContent = logPaused ? 'Продолжить' : 'Пауза';
  if (!logPaused) loadLog();
}
let logLines = [];
function clearLogView() { lastLogKey = ''; logLines = []; $('log-box').textContent = ''; }
async function loadLog() {
  if (logPaused) return;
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
  if (!shown.length) { box.innerHTML = '<span style="color:var(--muted)">Сообщений нет</span>'; setText('log-count', '0 строк'); return; }
  box.innerHTML = shown.map(line => {
    let cls = 'log-INFO';
    if (/err|fail|ошиб/i.test(line)) cls = 'log-ERR';
    else if (/warn|предупр/i.test(line)) cls = 'log-WARN';
    else if (/modbus|solarman/i.test(line)) cls = 'log-OK';
    else if (/mqtt/i.test(line)) cls = 'log-INFO';
    return '<div class="' + cls + '">' + esc(line) + '</div>';
  }).join('');
  const asEl = $('log-autoscroll');
  if (!asEl || asEl.checked) box.scrollTop = box.scrollHeight;
  setText('log-count', shown.length + ' строк');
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
    await postSave(fd.toString());
    toast('Конфиг восстановлен, плата перезагружается…');
    setTimeout(() => { fetch('/reboot', {credentials: 'same-origin'}).catch(() => {}); }, 800);
  } catch (e) { toast('Ошибка восстановления: ' + e.message); }
  input.value = '';
}


/* ---- шлюз/сеть: конфиг устройства ---- */
function waitBack() {
  toast('Плата перезагружается… ждите');
  let n = 0;
  const t = setInterval(async () => {
    n++;
    try { await get('/status'); clearInterval(t); toast('Связь восстановлена'); refreshAll(); }
    catch (_) { if (n > 30) { clearInterval(t); toast('Плата не ответила, обновите страницу'); } }
  }, 2000);
}
async function loadDeviceConfig() {
  try {
    const c = await get('/api/config');
    const set = (id, v) => { const e = $(id); if (e) e.value = (v === null || v === undefined) ? '' : v; };
    set('cfg_wifi_ssid', c.wifi_ssid);
    set('cfg_hostname', c.hostname);
    set('cfg_static_ip', c.static_ip); set('cfg_gateway', c.gateway);
    set('cfg_subnet', c.subnet); set('cfg_dns1', c.dns1);
    set('cfg_transport_mode', c.transport_mode);
    set('cfg_inverter_model', c.inverter_model);
    set('cfg_inverter_ip', c.inverter_ip);
    set('cfg_inverter_sn', c.inverter_sn ? String(c.inverter_sn) : '');
    set('cfg_logger_http_user', c.logger_http_user);
    const lpw = $('cfg_logger_http_pass');
    if (lpw) lpw.placeholder = c.logger_http_pass_set ? '•••••••• (сохранён)' : '••••••••';
    set('cfg_modbus_slave_id', c.modbus_slave_id);
    set('cfg_rs485_baud', c.rs485_baud);
    set('cfg_poll_interval_sec', c.poll_interval_sec);
    set('cfg_transport_timeout_ms', c.transport_timeout_ms);
    const autoEl = $('cfg_inverter_auto'); if (autoEl) autoEl.checked = !!c.inverter_auto;
    const pw = $('cfg_wifi_password');
    if (pw) pw.placeholder = c.wifi_password_set ? '•••••••• (сохранён)' : '••••••••';
  } catch (e) {
    setText('linkManualStatus', 'Ошибка загрузки: ' + e.message);
    setText('linkDeyeStatus', 'Ошибка загрузки: ' + e.message);
    setText('netWifiStatus', 'Ошибка загрузки: ' + e.message);
  }
}
async function scanWifi() {
  try {
    const list = await get('/scan');
    const txt = list.slice(0, 12).map(x => x.ssid + ' (' + x.rssi + ' dBm)').join('\n');
    const ssid = prompt('Выберите сеть (введите SSID вручную при необходимости):\n' + txt, list.length ? list[0].ssid : '');
    if (ssid) $('cfg_wifi_ssid').value = ssid;
  } catch (e) { toast('Сканирование недоступно'); }
}
async function saveDeviceConfig(ev) {
  ev.preventDefault();
  const form = ev.target;
  const statusEl = form.querySelector('.status-line');
  const setStatus = t => { if (statusEl) statusEl.textContent = t; };
  const btn = form.querySelector('[type="submit"]');
  if (btn) btn.disabled = true;
  setStatus('Сохранение…');
  const fd = new FormData();
  const pick = ['wifi_ssid', 'hostname', 'static_ip', 'gateway', 'subnet', 'dns1', 'transport_mode', 'inverter_model', 'inverter_ip', 'inverter_sn', 'logger_http_user', 'modbus_slave_id', 'rs485_baud', 'poll_interval_sec', 'transport_timeout_ms'];
  pick.forEach(k => { const e = form.elements.namedItem(k); if (e) fd.set(k, e.value); });
  const autoEl = form.elements.namedItem('inverter_auto');
  if (autoEl && autoEl.checked) fd.set('inverter_auto', '1');
  const pwEl = form.elements.namedItem('wifi_password');
  if (pwEl && pwEl.value) fd.set('wifi_password', pwEl.value);
  const lpwEl = form.elements.namedItem('logger_http_pass');
  if (lpwEl && lpwEl.value) fd.set('logger_http_pass', lpwEl.value);
  fd.set('full_config', '1');
  try {
    await postSave(new URLSearchParams(fd).toString());
    setStatus('Сохранено. Плата перезагружается…');
    waitBack();
  } catch (e) { setStatus('Ошибка сохранения: ' + e.message); if (btn) btn.disabled = false; }
}

/* ---- шлюз: сканер регистров ---- */
let scanData = null;  // scanPoll is declared with the other UI timers above
function fmtScanVal(v) { return (typeof v === 'number') ? String(Math.round(v * 100) / 100) : esc(v); }
function renderScanTable() {
  const box = $('scan-table'); if (!box) return;
  const list = (scanData && Array.isArray(scanData.results)) ? scanData.results : [];
  const qEl = $('scan-search'), q = qEl ? qEl.value.trim().toLowerCase() : '';
  const onlyErrEl = $('scan-only-errors'), onlyErr = !!(onlyErrEl && onlyErrEl.checked);
  const rows = list.slice().reverse().filter(r => {
    if (onlyErr && r.success) return false;
    if (!q) return true;
    const hay = (String(r.addr || '') + ' ' + String(r.addr_dec || '') + ' ' + String(r.name || '') + ' ' + String(r.category || '')).toLowerCase();
    return hay.includes(q);
  }).map(r => {
    let val = '—';
    if (r.addr_dec === 3 && r.ascii) val = '<span title="серийник инвертора (регистры 3–7, ASCII)">' + esc(r.ascii) + '</span>';
    else if (r.calculated !== undefined) val = fmtScanVal(r.calculated);
    else if (r.value !== undefined) val = fmtScanVal(r.value);
    const raw = Array.isArray(r.raw_values) ? r.raw_values.join(' ') : (r.raw !== undefined ? String(r.raw) : '—');
    const status = r.success ? (r.unstable ? 'нестабильно' : 'OK') : 'ошибка: ' + esc(r.error || '');
    return '<tr><td>0x' + esc(r.addr) + '</td><td>' + esc(r.name || '') + '</td><td>' + esc(r.category || '') + '</td><td>' + esc(raw) + '</td><td>' + val + '</td><td>' + esc(r.unit || '') + '</td><td>' + status + '</td></tr>';
  }).join('');
  box.innerHTML = rows || '<tr><td colspan="7" style="color:var(--muted)">Результатов пока нет</td></tr>';
}
async function pollScan() {
  try {
    const d = await get('/api/diagnostic/scan');
    scanData = d;
    const pct = d.total_registers ? Math.round(d.current_index * 100 / d.total_registers) : 0;
    setText('scan-progress', d.verify_pass ? ('Повторная проверка: стабильно ' + d.stable_count + ', нестабильно ' + d.unstable_count) : (d.current_index + ' / ' + d.total_registers + ' (' + pct + '%) · OK ' + d.success_count + ' · ошибок ' + d.fail_count + (d.link_unhealthy ? ' · связь недоступна' : '')));
    setPill('scan-state', d.running ? 'Идёт сканирование' : (d.verify_pass ? 'Проверка завершена' : 'Готово'), d.running ? 'warn' : (d.link_unhealthy ? 'bad' : 'ok'));
    const wrap = $('scan-prog-wrap'), bar = $('scan-prog-bar');
    if (wrap && bar) { wrap.style.display = d.total_registers ? 'block' : 'none'; bar.style.width = pct + '%'; }
    $('scan-stop').disabled = !d.running;
    $('scan-start').disabled = d.running;
    $('scan-verify').disabled = d.running || !d.current_index;
    renderScanTable();
    if (d.running && !scanPoll) scanPoll = setInterval(pollScan, 1500);
    if (!d.running && scanPoll) { clearInterval(scanPoll); scanPoll = null; }
    if (!d.running) loadRegReport();
  } catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); }
}
async function startScan() {
  $('scan-start').disabled = true; $('scan-stop').disabled = false;
  try { await post('/api/diagnostic/scan/start'); pollScan(); }
  catch (e) {
    // Keep the reason visible: polling here would overwrite it with 0/0.
    setText('scan-progress', 'Ошибка старта: ' + e.message);
    setPill('scan-state', 'Ошибка старта', 'bad');
    toast('Скан не запустился: ' + e.message);
    $('scan-start').disabled = false; $('scan-stop').disabled = true;
  }
}
async function stopScan() {
  try { await post('/api/diagnostic/scan/stop'); setText('scan-progress', 'Остановка…'); } catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); }
  pollScan();
}
async function verifyScan() {
  try { await post('/api/diagnostic/scan/verify'); pollScan(); }
  catch (e) {
    setText('scan-progress', 'Ошибка: ' + e.message);
    toast('Проверка не запустилась: ' + e.message);
  }
}
async function loadRegReport() {
  const box = $('scan-report'); if (!box) return;
  try {
    const d = await get('/api/diagnostic/report');
    const rows = (d.candidates || []).map(c => {
      const ev = (c.evidence || []).map(e => esc(e.reg) + ' ' + (e.value !== undefined ? esc(fmtScanVal(e.value)) : '—') + ' (' + esc(e.status) + ')').join(' · ');
      return '<div class="metric-line"><span>' + esc(c.profile) + ' — якоря ' + esc(c.anchors_ok) + '/' + esc(c.anchors_total) + '</span><b>' + ev + '</b></div>';
    }).join('');
    box.innerHTML = (rows || '<div class="metric-line"><span>Нет данных</span><b>—</b></div>') +
      '<div class="metric-sub" style="margin-top:6px">Fw ' + esc(d.fw_version || '—') + ' · RSSI ' + esc(d.rssi !== undefined ? d.rssi : '—') + ' dBm · heap ' + esc(d.heap_internal !== undefined ? d.heap_internal : '—') + ' B · сканировано ' + esc(d.scanned || 0) + ', успешно ' + esc(d.success || 0) + (d.note ? ' · ' + esc(d.note) : '') + '</div>';
  } catch (e) { box.innerHTML = '<div class="metric-line"><span>Ошибка отчёта</span><b>' + esc(e.message) + '</b></div>'; }
}

/* ---- шлюз: поиск логгера ---- */
async function startDiscover() {
  try {
    const snEl = $('cfg_inverter_sn');
    const sn = snEl ? snEl.value.trim() : '';
    await post('/api/discover', sn ? {logger_sn: sn} : {});
    toast('Поиск логгера запущен');
    loadDiscover();
  } catch (e) { toast('Поиск не запущен: ' + e.message); }
}
async function cancelDiscover() {
  try { await post('/api/discover/cancel'); toast('Остановка поиска запрошена'); loadDiscover(); }
  catch (e) { toast('Ошибка остановки: ' + e.message); }
}
async function loadDiscover() {
  try {
    const d = await get('/api/discover/all');
    const running = !!(d.started_s_ago > 0 || (d.total > 0 && d.scanned < d.total));
    const verifying = running && d.total > 0 && d.scanned >= d.total;
    setPill('disc-state', running ? (verifying ? 'Верификация' : 'Идёт поиск') : (d.result || d.state || '—'), running ? 'warn' : (d.result === 'found' ? 'ok' : ''));
    setPill('disc-progress', d.total ? (d.scanned + ' / ' + d.total) : '—', '');
    const bs = $('disc-start'), bc = $('disc-cancel');
    if (bs) bs.disabled = running;
    if (bc) bc.disabled = !running;
    const list = Array.isArray(d.candidates) ? d.candidates : [];
    const protoText = c => {
      if (c.v5 === 'ok') return c.tcp === 'udp48899' ? 'UDP+V5' : 'Solarman V5';
      if (c.tcp === 'udp48899') return (c.v5 && c.v5 !== 'not_tried') ? 'только UDP · V5 ' + c.v5 : 'только UDP';
      if (c.tcp === 'ok') return (c.v5 && c.v5 !== 'not_tried') ? 'TCP 8899 · V5 ' + c.v5 : 'TCP 8899';
      return '—';
    };
    const jsq = v => esc(String(v)).replace(/'/g, '');
    const cfgSnEl = $('cfg_inverter_sn');
    const cfgSn = cfgSnEl ? cfgSnEl.value.trim() : '';
    if (!list.length) {
      $('disc-results').innerHTML = '<div class="metric-line"><span>Кандидаты</span><b>' + esc(d.last_error || 'не найдены') + '</b></div>';
    } else {
      $('disc-results').innerHTML = '<div class="tbl-wrap"><table><thead><tr>' +
        '<th>IP адрес</th><th>Порт</th><th>Протокол</th><th>MAC</th><th>DNS имя</th><th>SN логгера</th><th>Серийник инвертора</th><th></th>' +
        '</tr></thead><tbody>' + list.map(c =>
        '<tr><td>' + esc(c.ip) + '</td>' +
        '<td>' + (c.tcp === 'udp48899' ? '48899' : '8899') + '</td>' +
        '<td>' + esc(protoText(c)) + '</td>' +
        '<td>' + esc(c.mac || '—') + '</td>' +
        '<td>—</td>' +
        '<td>' + (c.sn ? esc(String(c.sn)) + (cfgSn && String(c.sn) !== cfgSn ? '<br><small style="color:var(--yellow)">⚠ в конфиге: ' + esc(cfgSn) + '</small>' : '') : '—') + '</td>' +
        '<td>' + esc(c.inverter_serial || '—') + '</td>' +
        '<td><button class="btn btn-sec btn-sm" type="button" onclick="applyCandidate(\'' + jsq(c.ip) + '\',\'' + jsq(c.sn || '') + '\')">Применить</button></td></tr>'
      ).join('') + '</tbody></table></div>';
    }
    setText('disc-status', d.last_error ? 'Последняя ошибка: ' + d.last_error : '');
  } catch (e) { setText('disc-status', 'Ошибка статуса: ' + e.message); }
}
async function applyCandidate(ip, sn) {
  const fd = new URLSearchParams();
  fd.set('inverter_ip', ip); fd.set('inverter_sn', sn || '0'); fd.set('full_config', '1');
  try {
    await postSave(fd.toString());
    toast('Логгер применён: ' + ip + ', плата перезагружается…');
    const ipEl = $('cfg_inverter_ip'), snEl = $('cfg_inverter_sn');
    if (ipEl) ipEl.value = ip;
    if (snEl) snEl.value = sn || '';
    waitBack();
  } catch (e) { toast('Не удалось применить: ' + e.message); }
}

/* ---- сеть: AP ---- */
async function loadApStatus() {
  try {
    const d = await get('/api/ap');
    const rows = [
      ['Состояние', d.active ? 'включена' : 'выключена'],
      ['Имя сети (SSID)', d.ssid || '—'],
      ['IP точки', d.ip || '—'],
      ['Домашняя сеть', d.sta_connected ? 'подключена' : 'нет связи'],
      ['Аварийная AP разрешена', d.allowed ? 'да' : 'нет'],
      ['Неудачных подключений', (d.failures === undefined || d.failures === null) ? '—' : d.failures],
    ];
    $('ap-body').innerHTML = rows.map(r => '<div class="metric-line"><span>' + esc(r[0]) + '</span><b>' + esc(String(r[1])) + '</b></div>').join('');
    setPill('ap-state', d.active ? 'AP активна' : 'AP выключена', d.active ? 'ok' : '');
  } catch (e) {
    setPill('ap-state', 'Ошибка', 'bad');
    $('ap-body').innerHTML = '<div class="metric-line"><span>Не удалось загрузить статус AP</span><b>' + esc(e.message) + '</b></div>';
  }
}
async function recoverAp() {
  try { await post('/api/ap/recover'); toast('Точка доступа останется включённой 10 минут'); setTimeout(loadApStatus, 1000); }
  catch (e) { toast('Ошибка: ' + e.message); }
}

/* ---- сеть: MQTT ---- */
async function loadCloud() {
  try {
    const [c, s] = await Promise.all([get('/api/cloud/config'), get('/api/cloud/status')]);
    const set = (id, v) => { const e = $(id); if (e) e.value = (v === null || v === undefined) ? '' : v; };
    set('mqtt_server', c.mqtt_server); set('mqtt_port', c.mqtt_port);
    set('mqtt_use_tls', c.mqtt_use_tls ? '1' : '0');
    set('mqtt_client_id', c.mqtt_client_id); set('mqtt_username', c.mqtt_username);
    const ai = $('mqtt_allow_insecure'); if (ai) ai.checked = !!c.mqtt_allow_insecure;
    const pw = $('mqtt_password');
    if (pw) pw.placeholder = c.mqtt_password_set ? '•••••••• (сохранён)' : '••••••••';
    setText('ca-state', c.ca_present ? 'CA-сертификат установлен' : 'CA-сертификат отсутствует');
    cloudSt = s; renderCloudStatus(s);
    const tl = $('topic-list');
    if (tl && c.mqtt_client_id) {
      const id = String(c.mqtt_client_id).trim();
      tl.textContent = 'Телеметрия (subscribe):\n  deye/' + id + '/telemetry\n  deye/' + id + '/status\n  deye/' + id + '/settings\n\nУправление (publish):\n  deye/' + id + '/cmd\n  deye/' + id + '/config\n  deye/' + id + '/cmd_ack';
    }
  } catch (e) { setText('cloudStatus', 'Ошибка загрузки: ' + e.message); }
}
async function saveCloudConfig(ev) {
  ev.preventDefault();
  const btn = $('cloudSaveBtn'); btn.disabled = true;
  setText('cloudStatus', 'Сохранение…');
  const fd = new FormData();
  ['mqtt_server', 'mqtt_port', 'mqtt_use_tls', 'mqtt_client_id', 'mqtt_username'].forEach(k => {
    const e = ev.target.elements.namedItem(k); if (e) fd.set(k, e.value);
  });
  if ($('mqtt_password').value) fd.set('mqtt_password', $('mqtt_password').value);
  if ($('mqtt_allow_insecure').checked) fd.set('mqtt_allow_insecure', '1');
  if ($('clear_password').checked) fd.set('clear_password', '1');
  if ($('ca_pem').value.trim()) fd.set('ca_pem', $('ca_pem').value.trim());
  if ($('clear_ca').checked) fd.set('clear_ca', '1');
  try {
    const r = await fetch('/cloud/save', {method: 'POST', credentials: 'same-origin',
      headers: {'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8'}, body: new URLSearchParams(fd).toString()});
    const t = await r.text();
    if (!r.ok) throw Error(t || ('HTTP ' + r.status));
    setText('cloudStatus', 'Сохранено. Плата перезагружается…');
    waitBack();
  } catch (e) { setText('cloudStatus', 'Ошибка: ' + e.message); btn.disabled = false; }
}

/* ---- запуск ---- */
document.querySelectorAll('.nav-btn[data-tab]').forEach(b => b.addEventListener('click', () => switchTab(b.dataset.tab, b)));
document.addEventListener('keydown', e => { if (e.key === 'Escape') closeMenu(); });
if (location.hash === '#link-search') openTab('link-search');
else if (location.hash === '#link-deye') openTab('link-deye');
else if (location.hash === '#link-registers') openTab('link-registers');
else if (location.hash === '#net-wifi') openTab('net-wifi');
else if (location.hash === '#net-mqtt') openTab('net-mqtt');
else if (location.hash === '#sys-qr') openTab('sys-qr');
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
