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
    <button class="nav-btn active" data-tab="overview" onclick="switchTab('overview', this)">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="7" height="7"/><rect x="14" y="3" width="7" height="7"/><rect x="14" y="14" width="7" height="7"/><rect x="3" y="14" width="7" height="7"/></svg>
      Обзор
    </button>
    <button class="nav-btn" data-tab="inverter" onclick="switchTab('inverter', this)">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M12 2v20M17 5H9.5a3.5 3.5 0 0 0 0 7h5a3.5 3.5 0 0 1 0 7H6"/></svg>
      Инвертор
    </button>
    <button class="nav-btn" data-tab="bridge" onclick="switchTab('bridge', this)">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/></svg>
      Мост
    </button>
    <button class="nav-btn" data-tab="system" onclick="switchTab('system', this)">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="4 17 10 11 4 5"/><line x1="12" y1="19" x2="20" y2="19"/></svg>
      Система
    </button>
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
      <strong id="page-title" style="font-size:1.05rem">Обзор</strong>
    </div>
    <div class="status-group">
      <div class="badge"><span class="dot" id="dot-deye"></span>Deye: <b id="st-deye">—</b></div>
      <div class="badge"><span class="dot" id="dot-wifi"></span>Wi-Fi: <b id="st-wifi">—</b></div>
      <div class="badge"><span class="dot" id="dot-mqtt"></span>MQTT: <b id="st-mqtt">—</b></div>
      <span class="badge" id="st-uptime">—</span>
      <button class="icon-btn" title="Обновить" onclick="refreshAll(true)">↻</button>
    </div>
  </header>

  <div class="content">
    <!-- ============ ОБЗОР ============ -->
    <div id="tab-overview" class="tab active">
      <div class="flow-box">
        <div class="card-hdr">Потоки энергии в реальном времени</div>
        <svg class="flow-svg" viewBox="0 0 680 210">
          <path d="M 140 50 L 300 105" class="flow-line" id="line-pv"/>
          <path d="M 140 160 L 300 105" class="flow-line" id="line-grid"/>
          <path d="M 380 105 L 540 50" class="flow-line" id="line-bat"/>
          <path d="M 380 105 L 540 160" class="flow-line" id="line-load"/>
          <path d="M 340 140 L 340 185" class="flow-line"/>
          <rect x="20" y="20" width="120" height="56" rx="8" fill="#162032" stroke="#f59e0b" stroke-width="1.5"/>
          <text x="80" y="42" fill="#94a3b8" font-size="11" text-anchor="middle">СОЛНЦЕ (PV)</text>
          <text x="80" y="63" fill="#f8fafc" font-size="15" font-weight="bold" text-anchor="middle" id="svg-pv">—</text>
          <rect x="20" y="132" width="120" height="56" rx="8" fill="#162032" stroke="#3b82f6" stroke-width="1.5"/>
          <text x="80" y="154" fill="#94a3b8" font-size="11" text-anchor="middle">СЕТЬ (GRID)</text>
          <text x="80" y="175" fill="#f8fafc" font-size="15" font-weight="bold" text-anchor="middle" id="svg-grid">—</text>
          <rect x="290" y="70" width="100" height="70" rx="10" fill="#1e293b" stroke="#3b82f6" stroke-width="2"/>
          <text x="340" y="100" fill="#3b82f6" font-size="13" font-weight="bold" text-anchor="middle">DEYE</text>
          <text x="340" y="118" fill="#94a3b8" font-size="11" text-anchor="middle" id="svg-inv">—</text>
          <rect x="540" y="20" width="120" height="56" rx="8" fill="#162032" stroke="#10b981" stroke-width="1.5"/>
          <text x="600" y="42" fill="#94a3b8" font-size="11" text-anchor="middle">БАТАРЕЯ (АКБ)</text>
          <text x="600" y="63" fill="#10b981" font-size="15" font-weight="bold" text-anchor="middle" id="svg-bat">—</text>
          <rect x="540" y="132" width="120" height="56" rx="8" fill="#162032" stroke="#8b5cf6" stroke-width="1.5"/>
          <text x="600" y="154" fill="#94a3b8" font-size="11" text-anchor="middle">ДОМ (LOAD)</text>
          <text x="600" y="175" fill="#f8fafc" font-size="15" font-weight="bold" text-anchor="middle" id="svg-load">—</text>
          <rect x="280" y="182" width="120" height="24" rx="5" fill="#162032" stroke="#334155"/>
          <text x="340" y="198" fill="#94a3b8" font-size="11" text-anchor="middle" id="svg-gen">GEN: —</text>
        </svg>
      </div>

      <div class="grid">
        <div class="card">
          <div class="card-hdr">Солнечные панели (PV)</div>
          <div class="metric-val" id="m-pv-w">—</div>
          <div class="metric-sub" id="m-pv-sub">—</div>
        </div>
        <div class="card">
          <div class="card-hdr">Аккумулятор (АКБ)</div>
          <div class="metric-val" style="color:var(--green)" id="m-bat-soc">—</div>
          <div class="metric-sub" id="m-bat-sub">—</div>
        </div>
        <div class="card">
          <div class="card-hdr">Городская сеть</div>
          <div class="metric-val" id="m-grid-w">—</div>
          <div class="metric-sub" id="m-grid-sub">—</div>
        </div>
        <div class="card">
          <div class="card-hdr">Нагрузка дома</div>
          <div class="metric-val" id="m-load-w">—</div>
          <div class="metric-sub" id="m-load-sub">—</div>
        </div>
      </div>

      <div class="grid-2">
        <div class="card">
          <div class="card-hdr"><span>История мощности</span><span class="pill" id="trend-state">—</span></div>
          <canvas id="trend" height="180" style="width:100%;display:block"></canvas>
          <div class="metric-sub" style="margin-top:8px">PV · Нагрузка · Сеть · АКБ (данные копятся по одной точке в минуту)</div>
        </div>
        <div class="card">
          <div class="card-hdr"><span>Состояние устройства</span><span class="pill" id="fresh-state">—</span></div>
          <div class="metric-line"><span>Инвертор</span><b id="ov-state">—</b></div>
          <div class="metric-line"><span>Серийный номер</span><b id="ov-serial">—</b></div>
          <div class="metric-line"><span>Прошивка</span><b id="ov-fw">—</b></div>
          <div class="metric-line"><span>Транспорт</span><b id="ov-transport">—</b></div>
          <div class="metric-line"><span>IP адрес</span><b id="ov-ip">—</b></div>
          <div class="metric-line"><span>Возраст данных</span><b id="ov-age">—</b></div>
          <div class="actions" style="margin-top:14px">
            <button class="btn" onclick="refreshAll(true)">Обновить</button>
            <button class="btn btn-sec" onclick="openTab('inverter')">Настройки инвертора</button>
            <button class="btn btn-sec" onclick="openTab('bridge')">Мост и сеть</button>
          </div>
        </div>
      </div>
    </div>

    <!-- ============ ИНВЕРТОР ============ -->
    <div id="tab-inverter" class="tab">
      <div class="grid-2">
        <div class="card">
          <div class="card-hdr"><span>Настройки инвертора</span><span class="pill" id="set-state">—</span></div>
          <div id="set-body">
            <div class="metric-line"><span>Данные ещё не запрошены</span><b>—</b></div>
          </div>
          <div class="actions" style="margin-top:12px">
            <button class="btn" onclick="refreshSettings()">Запросить из инвертора</button>
          </div>
          <div class="status-line" id="set-status"></div>
          <div class="notice">Чтение настроек только показывает текущие значения. Запись параметров управляется блокираторами и профилем инвертора.</div>
        </div>
        <div class="card">
          <div class="card-hdr"><span>Безопасность записи</span><span class="pill" id="write-state">—</span></div>
          <div class="metric-line"><span>read_only</span><b id="ro-state">—</b></div>
          <div class="metric-line"><span>local_lock</span><b id="ll-state">—</b></div>
          <div class="metric-line"><span>writes_enabled</span><b id="we-state">—</b></div>
          <div class="metric-line"><span>Модель / профиль</span><b id="sec-profile">—</b></div>
          <div class="metric-line"><span>Раздел</span><b id="sec-part">—</b></div>
          <div class="actions" style="margin-top:12px">
            <button class="btn btn-sec btn-sm" id="unlock-ro" onclick="unlockSecurity('read_only')">Снять read_only</button>
            <button class="btn btn-sec btn-sm" id="unlock-ll" onclick="unlockSecurity('local_lock')">Снять local_lock</button>
            <button class="btn btn-danger btn-sm" id="unlockWrites" onclick="unlockSecurity('all')">Снять read_only / local_lock</button>
          </div>
          <div class="status-line" id="sec-status"></div>
          <div class="notice">Снятие блокировок не разрешает запись в инвертор: профиль, WriteGuard, whitelist, диапазоны и readback остаются отдельными блокировками. Изменение параметров инвертора опасно. Обычное сохранение настроек Portal снова включает read_only.</div>
        </div>
      </div>

      <div class="card">
        <div class="card-hdr"><span>Сканер регистров инвертора</span><span class="pill" id="scan-state">—</span></div>
        <div class="actions" style="margin-bottom:12px">
          <button class="btn" id="scan-start" onclick="startScan()">▶ Начать сканирование</button>
          <button class="btn btn-danger" id="scan-stop" onclick="stopScan()" disabled>■ Остановить</button>
          <button class="btn btn-sec" id="scan-verify" onclick="verifyScan()" disabled>✓ Verify</button>
          <a class="btn btn-sec" id="scan-csv" href="/api/diagnostic/scan/export?format=csv">⤓ CSV</a>
          <a class="btn btn-sec" id="scan-json" href="/api/diagnostic/scan/export?format=json">⤓ JSON</a>
        </div>
        <div class="metric-sub" id="scan-progress">—</div>
        <div class="tbl-wrap" style="margin-top:10px">
          <table>
            <thead><tr><th>Адрес</th><th>Имя</th><th>Категория</th><th>Raw</th><th>Значение</th><th>Ед.</th><th>Статус</th></tr></thead>
            <tbody id="scan-table"></tbody>
          </table>
        </div>
      </div>
    </div>

    <!-- ============ МОСТ ============ -->
    <div id="tab-bridge" class="tab">
      <form id="deviceConfigForm" onsubmit="saveDeviceConfig(event)">
        <input type="hidden" name="full_config" value="1">
        <div class="grid-2">
          <div class="card">
            <div class="card-hdr">Связь с Deye (транспорт)</div>
            <div class="form-grid">
              <div class="fg"><label>Протокол подключения</label>
                <select id="cfg_transport_mode" name="transport_mode">
                  <option value="1">Wi-Fi · Solarman V5 (TCP 8899)</option>
                  <option value="2">RS-485 Modbus RTU (UART)</option>
                  <option value="0">BLE · WiBLE</option>
                </select></div>
              <div class="fg"><label>Модель инвертора</label>
                <select id="cfg_inverter_model" name="inverter_model">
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
              <div class="fg"><label>IP адрес логгера / инвертора</label><input id="cfg_inverter_ip" name="inverter_ip" inputmode="decimal" placeholder="192.168.1.50"></div>
              <div class="fg"><label>Serial Number логгера</label><input id="cfg_inverter_sn" name="inverter_sn" inputmode="numeric" placeholder="0 = авто"></div>
              <div class="fg"><label>Modbus Slave ID</label><input id="cfg_modbus_slave_id" name="modbus_slave_id" type="number" value="1"></div>
              <div class="fg"><label>Скорость RS-485</label>
                <select id="cfg_rs485_baud" name="rs485_baud"><option value="9600">9600</option><option value="19200">19200</option><option value="115200">115200</option></select></div>
              <div class="fg"><label>Интервал опроса (сек)</label><input id="cfg_poll_interval_sec" name="poll_interval_sec" type="number" min="1" value="5"></div>
              <div class="fg"><label>Таймаут запроса (мс)</label><input id="cfg_transport_timeout_ms" name="transport_timeout_ms" type="number" min="500" max="10000" value="5000"></div>
              <div class="fg"><label>Холодный блок (0 = авто)</label><input id="cfg_poll_cold_every" name="poll_cold_every" type="number" min="0" max="100" value="0"></div>
            </div>
            <div class="row-between">
              <span>Автоматически находить IP логгера</span>
              <label class="switch"><input type="checkbox" id="cfg_inverter_auto" name="inverter_auto"><span class="slider"></span></label>
            </div>
          </div>

          <div class="card">
            <div class="card-hdr">Сеть Wi-Fi и адресация</div>
            <div class="form-grid">
              <div class="fg"><label>Wi-Fi SSID (домашняя сеть)</label><input id="cfg_wifi_ssid" name="wifi_ssid" maxlength="32"></div>
              <div class="fg"><label>Новый пароль Wi-Fi (пусто = не менять)</label><input id="cfg_wifi_password" name="wifi_password" type="password" autocomplete="new-password" placeholder="••••••••"></div>
              <div class="fg"><label>Имя устройства</label><input id="cfg_hostname" name="hostname" maxlength="32"></div>
              <div class="fg"><label>Static IP (пусто = DHCP)</label><input id="cfg_static_ip" name="static_ip" placeholder="192.168.1.50"></div>
              <div class="fg"><label>Шлюз</label><input id="cfg_gateway" name="gateway" placeholder="192.168.1.1"></div>
              <div class="fg"><label>Маска подсети</label><input id="cfg_subnet" name="subnet" placeholder="255.255.255.0"></div>
              <div class="fg"><label>DNS</label><input id="cfg_dns1" name="dns1" placeholder="1.1.1.1"></div>
            </div>
            <div class="notice">Если поля IP пустые, плата возьмёт адрес от роутера. Пароль Wi-Fi в браузер не передаётся: оставьте поле пустым, чтобы сохранить текущий.</div>
            <div class="actions" style="margin-top:14px">
              <button class="btn" type="button" id="wifiScanBtn" onclick="scanWifi()">Найти сеть</button>
            </div>
          </div>
        </div>
        <div class="card" style="margin-bottom:20px">
          <div class="card-hdr">Дополнительно</div>
          <div class="form-grid">
            <div class="fg"><label>Масштаб мощности</label>
              <select id="cfg_power_scale" name="power_scale"><option value="0">Авто</option><option value="1">x1</option><option value="10">x10</option></select></div>
            <div class="fg"><label>OTA: адрес манифеста</label><input id="cfg_ota_manifest_url" name="ota_manifest_url" placeholder="https://..."></div>
            <div class="fg"><label>HTTP-приём (ingest URL)</label><input id="cfg_ingest_url" name="ingest_url" placeholder="https://..."></div>
          </div>
          <div class="actions">
            <button class="btn" type="submit" id="cfgSaveBtn">Сохранить настройки и перезагрузить</button>
            <button class="btn btn-sec" type="button" onclick="loadDeviceConfig()">Обновить из платы</button>
          </div>
          <div class="status-line" id="cfgStatus"></div>
        </div>
      </form>

      <form id="cloudForm" onsubmit="saveCloudConfig(event)">
        <div class="grid-2">
          <div class="card">
            <div class="card-hdr"><span>MQTT брокер</span><span class="pill" id="mqtt-state">—</span></div>
            <div class="form-grid">
              <div class="fg"><label>Хост брокера</label><input id="mqtt_server" name="mqtt_server" placeholder="broker.example.com"></div>
              <div class="fg"><label>Порт</label><input id="mqtt_port" name="mqtt_port" type="number" value="1883"></div>
              <div class="fg"><label>TLS</label>
                <select id="mqtt_use_tls" name="mqtt_use_tls"><option value="0">Выключен</option><option value="1">Включён</option></select></div>
              <div class="fg"><label>Client ID</label><input id="mqtt_client_id" name="mqtt_client_id" placeholder="deye-xxxxxx"></div>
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
      </form>
    </div>

    <!-- ============ СИСТЕМА ============ -->
    <div id="tab-system" class="tab">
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
const tabTitles = { overview: 'Обзор', inverter: 'Инвертор', bridge: 'Мост', system: 'Система' };
function switchTab(id, btn) {
  document.querySelectorAll('.tab').forEach(t => t.classList.toggle('active', t.id === 'tab-' + id));
  document.querySelectorAll('.nav-btn').forEach(b => b.classList.toggle('active', b.dataset.tab === id));
  setText('page-title', tabTitles[id] || 'Deye Hub');
  closeMenu();
  if (location.hash !== '#' + id) history.replaceState(null, '', '#' + id);
  if (id === 'inverter') { loadSettings(); refreshAll(); }
  if (id === 'bridge') { loadDeviceConfig(); loadCloud(); }
  if (id === 'system') { loadOta(); loadSystemInfo(); loadLog(); }
  if (id === 'overview') refreshAll();
}
function openTab(id) {
  const btn = document.querySelector('.nav-btn[data-tab="' + id + '"]');
  switchTab(id, btn);
}
function toggleMenu() { $('sidebar').classList.toggle('open'); $('scrim').classList.toggle('show'); }
function closeMenu() { $('sidebar').classList.remove('open'); $('scrim').classList.remove('show'); }

/* ---- обзор ---- */
async function refreshAll(manual) {
  try {
    const [l, s, h] = await Promise.all([get('/api/live'), get('/status'), get('/api/history?points=120')]);
    statusData = s;
    const f = l.fields || {};
    drawHistory(h);

    // поток энергии
    const pv = Number(f.pv_power), grid = Number(f.grid_power), bat = Number(f.battery_power), load = Number(f.load_power);
    const has = v => f.hasOwnProperty('pv_power') && v !== null && !isNaN(v);
    setText('svg-pv', fmtW(f.pv_power));
    setText('svg-grid', fmtW(f.grid_power));
    setText('svg-bat', num(f.battery_soc) + (num(f.battery_soc) === '—' ? '' : '%') + ' (' + fmtW(f.battery_power) + ')');
    setText('svg-load', fmtW(f.load_power));
    setText('svg-gen', 'GEN: ' + fmtW(f.generator_power));
    setText('svg-inv', f.inverter_status || (s.transport_connected ? 'Связь' : 'Нет связи'));
    $('line-pv').setAttribute('class', (pv > 20 ? 'flow-active' : 'flow-line'));
    $('line-load').setAttribute('class', (load > 20 ? 'flow-active' : 'flow-line'));
    $('line-grid').setAttribute('class', (Math.abs(grid) > 20 ? (grid < 0 ? 'flow-rev' : 'flow-active') : 'flow-line'));
    $('line-bat').setAttribute('class', (Math.abs(bat) > 20 ? (bat < 0 ? 'flow-rev' : 'flow-active') : 'flow-line'));

    setText('m-pv-w', fmtW(f.pv_power));
    setText('m-pv-sub', 'PV1: ' + fmtV(f.pv1_voltage) + ' | PV2: ' + fmtV(f.pv2_voltage) + ' | PV3: ' + fmtV(f.pv3_voltage));
    setText('m-bat-soc', num(f.battery_soc) + (num(f.battery_soc) === '—' ? '' : ' %'));
    setText('m-bat-sub', fmtV(f.battery_voltage) + ' | ' + num(f.battery_current, 1) + (num(f.battery_current,1) === '—' ? '' : ' А') + ' | ' + (f.battery_state || '—'));
    setText('m-grid-w', fmtW(f.grid_power));
    setText('m-grid-sub', fmtV(f.grid_voltage) + ' | ' + num(f.grid_frequency, 2) + (num(f.grid_frequency,2) === '—' ? '' : ' Гц') + ' | ' + (f.grid_connected === true ? 'сеть есть' : f.grid_connected === false ? 'сети нет' : '—'));
    setText('m-load-w', fmtW(f.load_power));
    setText('m-load-sub', fmtV(f.load_voltage) + ' | ' + (f.inverter_status || '—'));

    // состояние
    setText('ov-state', f.inverter_status || '—');
    setText('ov-serial', f.serial_number || '—');
    setText('ov-fw', s.fw_version || '—');
    setText('ov-transport', (s.transport_name || '—') + (s.transport_connected ? ' · подключён' : ' · нет связи'));
    setText('ov-ip', s.ip || '—');
    setText('ov-age', l.age_ms === -1 || l.age_ms < 0 ? 'Нет данных' : (Math.round(l.age_ms / 1000) + ' сек'));
    setPill('fresh-state', l.stale ? 'Данные устарели' : 'Данные актуальны', l.stale ? 'warn' : 'ok');
    setText('sidever', s.fw_version || '—');
    setText('sideip', s.ip || '—');

    // шапка
    $('dot-deye').className = 'dot ' + (s.transport_connected ? 'ok' : '');
    setText('st-deye', s.transport_connected ? (s.transport_name || 'OK') : 'нет');
    $('dot-wifi').className = 'dot ' + (s.wifi_connected ? 'ok' : '');
    setText('st-wifi', s.wifi_connected ? (s.rssi + ' dBm') : 'нет');
    setText('st-uptime', 'Аптайм ' + (s.uptime === undefined ? '—' : Math.floor(s.uptime / 60) + ' мин'));
    renderSecurity(s);
  } catch (e) {
    setPill('fresh-state', 'Ошибка связи', 'bad');
    $('dot-wifi').className = 'dot';
    if (manual) toast('Нет связи с платой');
  }
}

function drawHistory(h) {
  const c = $('trend'); if (!c) return;
  const ctx = c.getContext('2d');
  const dpr = window.devicePixelRatio || 1;
  const w = c.clientWidth || 560, hh = 180;
  if (c.width !== Math.round(w * dpr) || c.height !== Math.round(hh * dpr)) { c.width = Math.round(w * dpr); c.height = Math.round(hh * dpr); }
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, w, hh);
  const pts = (h && Array.isArray(h.points)) ? h.points : [];
  setPill('trend-state', pts.length ? (pts.length + ' точек') : 'нет данных', pts.length ? 'ok' : 'warn');
  if (!pts.length) {
    ctx.fillStyle = '#94a3b8'; ctx.font = '13px system-ui';
    ctx.fillText('История пока не накоплена после запуска устройства', 12, 30);
    return;
  }
  const series = [
    {i: 1, color: '#f59e0b'}, {i: 2, color: '#8b5cf6'}, {i: 3, color: '#3b82f6'}, {i: 4, color: '#10b981'}
  ];
  let max = 1;
  pts.forEach(p => series.forEach(z => { const v = p[z.i]; if (v !== null && v !== undefined && isFinite(Number(v))) max = Math.max(max, Math.abs(Number(v))); }));
  const left = 8, right = w - 8, top = 8, bottom = hh - 12;
  ctx.strokeStyle = '#334155'; ctx.lineWidth = 1;
  for (let n = 0; n < 4; n++) { const y = top + (bottom - top) * n / 3; ctx.beginPath(); ctx.moveTo(left, y); ctx.lineTo(right, y); ctx.stroke(); }
  series.forEach(z => {
    ctx.strokeStyle = z.color; ctx.lineWidth = 2; ctx.beginPath(); let started = false;
    pts.forEach((p, i) => {
      const v = p[z.i];
      if (v === null || v === undefined || !isFinite(Number(v))) { started = false; return; }
      const x = left + (right - left) * (pts.length < 2 ? 0 : i / (pts.length - 1));
      const y = top + ((max - Number(v)) / (2 * max)) * (bottom - top);
      if (!started) { ctx.moveTo(x, y); started = true; } else ctx.lineTo(x, y);
    });
    ctx.stroke();
  });
}
window.addEventListener('resize', () => { get('/api/history?points=120').then(drawHistory).catch(() => {}); });

/* ---- инвертор ---- */
function renderSecurity(s) {
  const ro = !!s.read_only, ll = !!s.local_lock;
  setText('ro-state', ro ? 'включён' : 'выключен');
  setText('ll-state', ll ? 'включена' : 'выключена');
  setText('we-state', s.writes_enabled ? 'да' : 'нет');
  setText('sec-profile', (s.inverter_model || 'неизвестна') + ' / ' + (s.inverter_profile || 'неизвестен'));
  setText('sec-part', s.partition_name || s.partition || '—');
  setPill('write-state', !ro && !ll ? 'Блокираторы сняты' : 'Запись заблокирована', !ro && !ll ? 'warn' : 'bad');
  $('unlock-ro').disabled = !ro;
  $('unlock-ll').disabled = !ll;
  $('unlockWrites').disabled = !ro && !ll;
}
async function unlockSecurity(target) {
  if (!confirm('Снять блокировку ' + target + '? Это не разрешает запись в инвертор автоматически.\nИзменение настроек инвертора опасно.')) return;
  setText('sec-status', 'Сохранение…');
  try {
    const d = await post('/api/security/unlock', {target: target});
    setText('sec-status', d.restarting ? 'Сохранено, плата перезагружается…' : 'Сохранено');
    waitBack();
  } catch (e) { setText('sec-status', 'Ошибка: ' + e.message); }
}
function waitBack() {
  toast('Плата перезагружается… ждите');
  let n = 0;
  const t = setInterval(async () => {
    n++;
    try { await get('/status'); clearInterval(t); toast('Связь восстановлена'); refreshAll(); loadSettings(); }
    catch (_) { if (n > 30) { clearInterval(t); toast('Плата не ответила, обновите страницу'); } }
  }, 2000);
}
async function loadSettings() {
  try {
    const d = await get('/api/settings');
    if (!d.available || !d.settings) {
      setPill('set-state', 'Нет данных', 'warn');
      $('set-body').innerHTML = '<div class="metric-line"><span>Настройки ещё не прочитаны из инвертора</span><b>—</b></div>';
      return;
    }
    const s = d.settings;
    setPill('set-state', 'Возраст ' + d.age_sec + ' сек', 'ok');
    const rows = [
      ['Режим работы', (s.work_mode || '—') + (s.work_mode_code !== undefined ? ' (' + s.work_mode_code + ')' : '')],
      ['Энергопаттерн', s.energy_pattern || '—'],
      ['Заряд от сети', s.grid_charge ? 'да' : 'нет'],
      ['Заряд от генератора', s.generator_charge ? 'да' : 'нет'],
      ['Макс. ток заряда', num(s.max_charge_a) + ' А'],
      ['Макс. ток разряда', num(s.max_discharge_a) + ' А'],
      ['Ток заряда от сети', num(s.grid_charge_a) + ' А'],
      ['Старт заряда от сети (SOC)', num(s.grid_charge_start_soc) + ' %'],
      ['Отключение АКБ (SOC)', num(s.shutdown_soc) + ' %'],
      ['Включение АКБ (SOC)', num(s.restart_soc) + ' %'],
      ['Zero export', num(s.zero_export_w) + ' Вт'],
      ['Макс. продажа', num(s.max_sell_w) + ' Вт'],
      ['TOU расписание', s.tou_enabled ? 'включено' : 'выключено']
    ];
    $('set-body').innerHTML = rows.map(r => '<div class="metric-line"><span>' + esc(r[0]) + '</span><b>' + esc(r[1]) + '</b></div>').join('');
  } catch (e) {
    setPill('set-state', 'Ошибка', 'bad');
  }
}
async function refreshSettings() {
  setText('set-status', 'Запрос отправлен, ждём ответ инвертора…');
  try {
    await post('/api/settings/refresh');
    await new Promise(r => setTimeout(r, 4000));
    await loadSettings();
    setText('set-status', 'Готово');
  } catch (e) { setText('set-status', 'Ошибка: ' + e.message); }
}

/* ---- сканер регистров ---- */
async function startScan() {
  $('scan-start').disabled = true; $('scan-stop').disabled = false;
  try { await post('/api/diagnostic/scan/start'); if (scanPoll) clearInterval(scanPoll); scanPoll = setInterval(pollScan, 1000); pollScan(); }
  catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); $('scan-start').disabled = false; $('scan-stop').disabled = true; }
}
async function stopScan() {
  if (scanPoll) { clearInterval(scanPoll); scanPoll = null; }
  try { await post('/api/diagnostic/scan/stop'); setText('scan-progress', 'Остановка…'); } catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); }
  $('scan-start').disabled = false; $('scan-stop').disabled = true;
}
async function verifyScan() {
  try { await post('/api/diagnostic/scan/verify'); if (scanPoll) clearInterval(scanPoll); scanPoll = setInterval(pollScan, 1000); setText('scan-progress', 'Verify запущен…'); }
  catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); }
}
async function pollScan() {
  try {
    const d = await get('/api/diagnostic/scan');
    const pct = d.total_registers ? Math.round(d.current_index * 100 / d.total_registers) : 0;
    setText('scan-progress', d.verify_pass ? ('Verify: стабильно ' + d.stable_count + ', нестабильно ' + d.unstable_count) : (d.current_index + ' / ' + d.total_registers + ' (' + pct + '%) · OK ' + d.success_count + ' · ошибок ' + d.fail_count));
    setPill('scan-state', d.running ? 'Идёт сканирование' : (d.verify_pass ? 'Verify' : 'Готово'), d.running ? 'warn' : 'ok');
    $('scan-stop').disabled = !d.running;
    $('scan-start').disabled = d.running;
    $('scan-verify').disabled = d.running || !d.total_registers;
    const rows = (d.results || []).slice().reverse().map(r => {
      const val = r.value !== undefined ? r.value : (r.calculated !== undefined ? r.calculated : '—');
      return '<tr><td>0x' + esc(r.addr) + '</td><td>' + esc(r.name || '') + '</td><td>' + esc(r.category || '') + '</td><td>' + (r.raw !== undefined ? esc(r.raw) : '—') + '</td><td>' + esc(val) + '</td><td>' + esc(r.unit || '') + '</td><td>' + (r.success ? (r.unstable ? 'нестабильно' : 'OK') : 'ошибка: ' + esc(r.error || '')) + '</td></tr>';
    }).join('');
    $('scan-table').innerHTML = rows || '<tr><td colspan="7" style="color:var(--muted)">Результатов пока нет</td></tr>';
    if (!d.running && scanPoll) { clearInterval(scanPoll); scanPoll = null; }
  } catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); }
}

/* ---- мост: конфигурация устройства ---- */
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
    set('cfg_modbus_slave_id', c.modbus_slave_id);
    set('cfg_rs485_baud', c.rs485_baud);
    set('cfg_poll_interval_sec', c.poll_interval_sec);
    set('cfg_transport_timeout_ms', c.transport_timeout_ms);
    set('cfg_poll_cold_every', c.poll_cold_every);
    set('cfg_power_scale', c.power_scale);
    set('cfg_ota_manifest_url', c.ota_manifest_url);
    set('cfg_ingest_url', c.ingest_url);
    $('cfg_inverter_auto').checked = !!c.inverter_auto;
  } catch (e) { setText('cfgStatus', 'Ошибка загрузки: ' + e.message); }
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
  const btn = $('cfgSaveBtn'); btn.disabled = true;
  setText('cfgStatus', 'Сохранение…');
  const fd = new FormData();
  const pick = ['wifi_ssid', 'hostname', 'static_ip', 'gateway', 'subnet', 'dns1', 'transport_mode', 'inverter_model', 'inverter_ip', 'inverter_sn', 'modbus_slave_id', 'rs485_baud', 'poll_interval_sec', 'transport_timeout_ms', 'poll_cold_every', 'power_scale', 'ota_manifest_url', 'ingest_url'];
  pick.forEach(k => { const e = ev.target.elements.namedItem(k); if (e) fd.set(k, e.value); });
  if (ev.target.elements.namedItem('inverter_auto').checked) fd.set('inverter_auto', '1');
  if ($('cfg_wifi_password').value) fd.set('wifi_password', $('cfg_wifi_password').value);
  fd.set('full_config', '1');
  try {
    const r = await fetch('/save?format=json', {method: 'POST', credentials: 'same-origin',
      headers: {'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8'}, body: new URLSearchParams(fd).toString()});
    const d = await r.json();
    if (!r.ok || !d.ok) throw Error(d.error || ('HTTP ' + r.status));
    setText('cfgStatus', 'Сохранено. Плата перезагружается…');
    waitBack();
  } catch (e) { setText('cfgStatus', 'Ошибка сохранения: ' + e.message); btn.disabled = false; }
}

/* ---- мост: MQTT ---- */
async function loadCloud() {
  try {
    const [c, s] = await Promise.all([get('/api/cloud/config'), get('/api/cloud/status')]);
    const set = (id, v) => { const e = $(id); if (e) e.value = (v === null || v === undefined) ? '' : v; };
    set('mqtt_server', c.mqtt_server); set('mqtt_port', c.mqtt_port);
    set('mqtt_use_tls', c.mqtt_use_tls ? '1' : '0');
    set('mqtt_client_id', c.mqtt_client_id); set('mqtt_username', c.mqtt_username);
    $('mqtt_allow_insecure').checked = !!c.mqtt_allow_insecure;
    setText('ca-state', c.ca_present ? 'CA-сертификат установлен' : 'CA-сертификат отсутствует');
    cloudSt = s; renderCloudStatus(s);
    updateTopics();
  } catch (e) { setText('cloudStatus', 'Ошибка загрузки: ' + e.message); }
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
function updateTopics() {
  const id = ($('mqtt_client_id').value || 'DEVICE_ID').trim();
  $('topic-list').textContent =
    'Телеметрия (subscribe):\n  deye/' + id + '/telemetry\n  deye/' + id + '/status\n  deye/' + id + '/settings\n\n' +
    'Управление (publish):\n  deye/' + id + '/cmd\n  deye/' + id + '/config\n  deye/' + id + '/cmd_ack';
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
  } catch (e) { setPill('sys-state', 'Ошибка', 'bad'); }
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

/* ---- запуск ---- */
document.querySelectorAll('.nav-btn').forEach(b => b.addEventListener('click', () => switchTab(b.dataset.tab, b)));
document.addEventListener('keydown', e => { if (e.key === 'Escape') closeMenu(); });
if (location.hash === '#bridge' || location.hash === '#wifi') openTab('bridge');
else if (location.hash === '#inverter') openTab('inverter');
else if (location.hash === '#system' || location.hash === '#firmware' || location.hash === '#diagnostics') openTab('system');
refreshAll();
refreshCloudStatus();
setInterval(refreshAll, 10000);
setInterval(refreshCloudStatus, 8000);
setInterval(() => { if ($('tab-system').classList.contains('active')) loadLog(); }, 3000);
setInterval(() => { if ($('tab-overview').classList.contains('active')) get('/api/history?points=120').then(drawHistory).catch(() => {}); }, 30000);

</script>
</body>
</html>
)DEYEPORTAL";
