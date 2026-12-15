#pragma once
#include <Arduino.h>

// Self-contained LAN portal. Kept in PROGMEM; no LittleFS upload is required.
static const char DEYE_HUB_PORTAL_HTML[] PROGMEM = R"DEYEPORTAL(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<meta name="theme-color" content="#070a11">
<title>Deye Hub</title>
<style>
  :root {
    --bg: #070a11; --panel: #0f1626; --panel-2: #131c2e; --panel-3: #182238;
    --line: rgba(148,163,184,.16); --line-2: rgba(148,163,184,.30);
    --text: #e9eefb; --muted: #93a1b8; --dim: #6b7a92;
    --accent: #4f8cff; --accent-2: #7c5cff; --ok: #22c55e; --warn: #f5a524; --bad: #f2555a;
    --r: 16px; --r-sm: 10px;
    --shadow: 0 22px 48px -30px rgba(0,0,0,.95);
  }
  * { box-sizing: border-box; }
  html, body { height: 100%; }
  body {
    margin: 0; color: var(--text); font: 14px/1.55 ui-sans-serif, system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
    background:
      radial-gradient(1100px 560px at 12% -12%, #16233d 0%, transparent 62%),
      radial-gradient(900px 520px at 102% -4%, #1c1740 0%, transparent 58%),
      var(--bg);
    -webkit-font-smoothing: antialiased;
  }
  .app { display: flex; min-height: 100vh; }

  /* ---------- sidebar ---------- */
  .rail {
    width: 252px; flex: 0 0 252px; position: sticky; top: 0; height: 100vh; z-index: 60;
    display: flex; flex-direction: column; gap: 16px; padding: 18px 14px;
    background: linear-gradient(180deg, rgba(17,24,39,.94), rgba(8,12,20,.96));
    border-right: 1px solid var(--line); backdrop-filter: blur(14px);
  }
  .brand { display: flex; align-items: center; gap: 11px; padding: 4px 8px 14px; border-bottom: 1px solid var(--line); }
  .brand-mark {
    width: 36px; height: 36px; border-radius: 11px; display: grid; place-items: center; flex-shrink: 0;
    background: linear-gradient(140deg, var(--accent), var(--accent-2)); box-shadow: 0 8px 20px -10px var(--accent);
  }
  .brand-mark svg { width: 19px; height: 19px; stroke: #fff; fill: none; stroke-width: 2.2; }
  .brand b { display: block; font-size: .98rem; letter-spacing: .01em; }
  .brand small { display: block; color: var(--dim); font-size: .72rem; }
  .nav { display: flex; flex-direction: column; gap: 4px; flex: 1; }
  .nav-btn {
    display: flex; align-items: center; gap: 11px; width: 100%; padding: 10px 12px; border: 0; border-radius: 11px;
    background: transparent; color: var(--muted); font: inherit; font-size: .9rem; text-align: left; cursor: pointer;
    transition: background .16s, color .16s, transform .16s;
  }
  .nav-btn svg { width: 17px; height: 17px; stroke: currentColor; fill: none; stroke-width: 1.9; flex-shrink: 0; }
  .nav-btn:hover { background: rgba(255,255,255,.05); color: var(--text); }
  .nav-btn.active {
    color: #fff; font-weight: 600;
    background: linear-gradient(135deg, rgba(79,140,255,.95), rgba(124,92,255,.85));
    box-shadow: 0 12px 26px -16px var(--accent);
  }
  .rail-foot { border-top: 1px solid var(--line); padding: 12px 8px 2px; color: var(--dim); font-size: .76rem; line-height: 1.7; }
  .rail-foot b { color: var(--muted); font-weight: 600; }

  /* ---------- main ---------- */
  .main { flex: 1; min-width: 0; display: flex; flex-direction: column; }
  .topbar {
    position: sticky; top: 0; z-index: 50; display: flex; align-items: center; gap: 14px; flex-wrap: wrap;
    padding: 12px 22px; border-bottom: 1px solid var(--line);
    background: rgba(9,13,22,.82); backdrop-filter: blur(14px);
  }
  .titles { min-width: 0; }
  .titles h1 { margin: 0; font-size: 1.06rem; font-weight: 650; letter-spacing: .01em; }
  .titles p { margin: 1px 0 0; font-size: .76rem; color: var(--dim); }
  .chips { margin-left: auto; display: flex; align-items: center; gap: 8px; flex-wrap: wrap; }
  .chip {
    display: inline-flex; align-items: center; gap: 7px; padding: 6px 11px; border-radius: 999px;
    background: rgba(255,255,255,.04); border: 1px solid var(--line); font-size: .78rem; color: var(--muted); white-space: nowrap;
  }
  .chip b { color: var(--text); font-weight: 600; }
  .dot { width: 8px; height: 8px; border-radius: 50%; background: var(--bad); display: inline-block; flex-shrink: 0; }
  .dot.ok { background: var(--ok); box-shadow: 0 0 0 3px rgba(34,197,94,.16); }
  .dot.warn { background: var(--warn); box-shadow: 0 0 0 3px rgba(245,165,36,.16); }
  .icon-btn {
    width: 34px; height: 34px; border-radius: 10px; border: 1px solid var(--line); background: rgba(255,255,255,.04);
    color: var(--text); font-size: 1rem; cursor: pointer; display: grid; place-items: center; transition: .16s;
  }
  .icon-btn:hover { border-color: var(--accent); color: var(--accent); }
  .menu-toggle { display: none; width: 34px; height: 34px; border-radius: 10px; border: 1px solid var(--line); background: rgba(255,255,255,.04); color: var(--text); font-size: 1rem; cursor: pointer; }

  .content { padding: 22px; width: 100%; max-width: 1200px; margin: 0 auto; }
  .tab { display: none; }
  .tab.active { display: block; animation: rise .22s ease; }
  @keyframes rise { from { opacity: 0; transform: translateY(6px); } to { opacity: 1; transform: none; } }

  /* ---------- cards ---------- */
  .card {
    background: linear-gradient(180deg, rgba(255,255,255,.045), rgba(255,255,255,.012));
    border: 1px solid var(--line); border-radius: var(--r); padding: 18px; box-shadow: var(--shadow); min-width: 0;
  }
  .card + .card, .grid + .card, .card + .grid, .grid + .grid { margin-top: 16px; }
  .card-hdr { display: flex; align-items: center; justify-content: space-between; gap: 10px; margin-bottom: 14px; }
  .card-hdr h2 { margin: 0; font-size: .95rem; font-weight: 620; letter-spacing: .01em; }
  .card-hdr .sub { font-size: .76rem; color: var(--dim); font-weight: 400; }
  .grid { display: grid; gap: 16px; }
  .grid-4 { grid-template-columns: repeat(auto-fit, minmax(210px, 1fr)); }
  .grid-2 { grid-template-columns: repeat(auto-fit, minmax(330px, 1fr)); }
  .grid-3 { grid-template-columns: repeat(auto-fit, minmax(260px, 1fr)); }

  .kpi { position: relative; overflow: hidden; }
  .kpi::after {
    content: ""; position: absolute; inset: auto -30% -60% auto; width: 150px; height: 150px; border-radius: 50%;
    background: radial-gradient(circle, rgba(79,140,255,.20), transparent 70%); pointer-events: none;
  }
  .kpi .k-label { font-size: .76rem; text-transform: uppercase; letter-spacing: .07em; color: var(--dim); }
  .kpi .k-val { font-size: 1.72rem; font-weight: 700; letter-spacing: -.01em; margin: 6px 0 3px; }
  .kpi .k-sub { font-size: .78rem; color: var(--muted); }
  .kpi.pv .k-val { color: #f5b544; }
  .kpi.bat .k-val { color: #34d399; }
  .kpi.grid .k-val { color: #60a5fa; }
  .kpi.load .k-val { color: #a78bfa; }

  /* ---------- flow ---------- */
  .flow { width: 100%; height: auto; display: block; }
  .flow .node-label { fill: var(--dim); font-size: 10.5px; letter-spacing: .08em; text-transform: uppercase; }
  .flow .node-val { fill: var(--text); font-size: 14px; font-weight: 700; }
  .flow .node-val.small { font-size: 12px; font-weight: 600; }
  .flow .link { stroke: var(--line-2); stroke-width: 2.5; fill: none; }
  .flow .link.on { stroke: var(--ok); stroke-dasharray: 7 7; animation: dash 1s linear infinite; }
  .flow .link.rev { stroke: var(--warn); stroke-dasharray: 7 7; animation: dashRev 1s linear infinite; }
  @keyframes dash { to { stroke-dashoffset: -14; } }
  @keyframes dashRev { to { stroke-dashoffset: 14; } }

  /* ---------- forms ---------- */
  .form-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(190px, 1fr)); gap: 12px; }
  .fg { margin-bottom: 12px; min-width: 0; }
  .fg label { display: block; font-size: .78rem; color: var(--muted); margin-bottom: 5px; }
  input, select, textarea {
    width: 100%; padding: 9px 11px; border-radius: var(--r-sm); border: 1px solid var(--line);
    background: rgba(6,10,18,.75); color: var(--text); font: inherit; font-size: .88rem; outline: none;
    transition: border-color .15s, box-shadow .15s; -webkit-appearance: none; appearance: none;
  }
  input[type="checkbox"] { width: auto; padding: 0; appearance: auto; -webkit-appearance: auto; }
  input[type="file"] { padding: 7px 9px; font-size: .82rem; }
  input[type="file"]::file-selector-button {
    margin-right: 10px; padding: 6px 12px; border: 1px solid var(--line); border-radius: 8px;
    background: rgba(255,255,255,.06); color: var(--text); font: inherit; font-size: .8rem; cursor: pointer;
  }
  select {
    background-image: linear-gradient(45deg, transparent 50%, var(--muted) 50%), linear-gradient(135deg, var(--muted) 50%, transparent 50%);
    background-position: calc(100% - 16px) 50%, calc(100% - 11px) 50%;
    background-size: 5px 5px, 5px 5px; background-repeat: no-repeat; padding-right: 30px;
  }
  input::placeholder, textarea::placeholder { color: #55637a; }
  input:focus, select:focus, textarea:focus { border-color: var(--accent); box-shadow: 0 0 0 3px rgba(79,140,255,.16); }
  textarea { min-height: 104px; font: 12px/1.5 ui-monospace, Consolas, monospace; resize: vertical; }
  .input-row { display: flex; gap: 8px; align-items: stretch; }
  .input-row input { flex: 1; min-width: 0; }
  .input-row .btn { flex-shrink: 0; }
  .hint { font-size: .78rem; color: var(--dim); line-height: 1.5; margin-top: 8px; }
  .hint b { color: var(--muted); font-weight: 600; }

  .btn {
    display: inline-flex; align-items: center; justify-content: center; gap: 7px; padding: 9px 15px; border: 0; border-radius: var(--r-sm);
    background: linear-gradient(135deg, var(--accent), #3f74e0); color: #fff; font: inherit; font-size: .86rem; font-weight: 600;
    cursor: pointer; text-decoration: none; transition: filter .15s, transform .15s;
  }
  .btn:hover { filter: brightness(1.08); }
  .btn:active { transform: translateY(1px); }
  .btn:disabled { opacity: .42; cursor: not-allowed; filter: none; }
  .btn-sec { background: rgba(255,255,255,.05); border: 1px solid var(--line); color: var(--text); font-weight: 500; }
  .btn-sec:hover { border-color: var(--line-2); filter: none; background: rgba(255,255,255,.08); }
  .btn-danger { background: linear-gradient(135deg, #ef4444, #c62f36); }
  .btn-sm { padding: 6px 11px; font-size: .78rem; }
  .actions { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; }

  .row { display: flex; align-items: center; justify-content: space-between; gap: 12px; padding: 10px 0; border-bottom: 1px solid var(--line); font-size: .86rem; }
  .row:last-child { border-bottom: 0; }
  .row > span { color: var(--muted); }
  .row > b { font-weight: 600; text-align: right; }

  .switch { position: relative; display: inline-block; width: 42px; height: 23px; flex-shrink: 0; }
  .switch input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; inset: 0; background: #2b3648; border-radius: 999px; cursor: pointer; transition: .2s; }
  .slider::before { content: ""; position: absolute; width: 17px; height: 17px; left: 3px; top: 3px; background: #fff; border-radius: 50%; transition: .2s; }
  .switch input:checked + .slider { background: var(--accent); }
  .switch input:checked + .slider::before { transform: translateX(19px); }

  .pill {
    display: inline-flex; align-items: center; gap: 6px; padding: 4px 10px; border-radius: 999px; font-size: .74rem;
    background: rgba(255,255,255,.05); border: 1px solid var(--line); color: var(--muted); white-space: nowrap;
  }
  .pill.ok { color: #6ee7a8; border-color: rgba(34,197,94,.35); background: rgba(34,197,94,.10); }
  .pill.warn { color: #fbbf5c; border-color: rgba(245,165,36,.35); background: rgba(245,165,36,.10); }
  .pill.bad { color: #fca5a5; border-color: rgba(242,85,90,.35); background: rgba(242,85,90,.10); }

  .tbl-wrap { overflow: auto; max-height: 420px; border: 1px solid var(--line); border-radius: var(--r-sm); }
  table { width: 100%; border-collapse: collapse; min-width: 520px; }
  th, td { padding: 9px 11px; text-align: left; font-size: .82rem; border-bottom: 1px solid var(--line); }
  th { position: sticky; top: 0; z-index: 1; background: var(--panel-2); color: var(--muted); font-weight: 600; font-size: .74rem; text-transform: uppercase; letter-spacing: .05em; }
  tbody tr:hover { background: rgba(255,255,255,.03); }
  td.empty { color: var(--dim); text-align: center; padding: 18px; }

  .console {
    background: #05080f; border: 1px solid var(--line); border-radius: var(--r-sm); padding: 12px; height: 260px;
    overflow: auto; font: 12px/1.6 ui-monospace, Consolas, monospace; white-space: pre-wrap; overflow-wrap: anywhere;
  }
  .log-ERR { color: #fca5a5; } .log-WARN { color: #fbbf5c; } .log-INFO { color: #7dd3fc; } .log-OK { color: #6ee7a8; }
  .filter-bar { display: flex; gap: 6px; flex-wrap: wrap; }
  .f-btn {
    padding: 5px 11px; border-radius: 999px; border: 1px solid var(--line); background: rgba(255,255,255,.04);
    color: var(--muted); font: inherit; font-size: .76rem; cursor: pointer; transition: .15s;
  }
  .f-btn:hover { color: var(--text); border-color: var(--line-2); }
  .f-btn.active { background: rgba(79,140,255,.18); border-color: rgba(79,140,255,.55); color: #cfe0ff; }

  .progress-wrap { height: 8px; border-radius: 999px; background: rgba(255,255,255,.06); overflow: hidden; margin-top: 12px; display: none; }
  .progress-bar { height: 100%; width: 0; border-radius: 999px; background: linear-gradient(90deg, var(--accent), var(--accent-2)); transition: width .25s; }

  .status-line { font-size: .8rem; color: var(--muted); min-height: 18px; margin-top: 10px; }
  .status-line.bad { color: #fca5a5; } .status-line.good { color: #6ee7a8; }

  .qr-box { display: flex; gap: 16px; align-items: flex-start; flex-wrap: wrap; }
  #qr-canvas { background: #fff; padding: 8px; border-radius: 12px; display: none; }
  .topic-list {
    font: 12px/1.7 ui-monospace, Consolas, monospace; color: var(--muted); background: rgba(6,10,18,.75);
    border: 1px solid var(--line); border-radius: var(--r-sm); padding: 12px; white-space: pre-wrap; overflow-wrap: anywhere;
  }
  .toast {
    position: fixed; left: 50%; bottom: 26px; transform: translate(-50%, 16px); z-index: 200;
    padding: 11px 20px; border-radius: 12px; background: rgba(20,28,44,.96); border: 1px solid var(--line-2);
    color: var(--text); font-size: .86rem; box-shadow: 0 20px 40px -20px #000; opacity: 0; pointer-events: none; transition: .22s;
  }
  .toast.show { opacity: 1; transform: translate(-50%, 0); }
  .scrim { display: none; }

  @media (max-width: 860px) {
    .rail { position: fixed; inset: 0 auto 0 0; transform: translateX(-102%); transition: transform .24s ease; }
    .rail.open { transform: none; }
    .menu-toggle { display: grid; place-items: center; }
    .scrim.show { display: block; position: fixed; inset: 0; background: rgba(0,0,0,.55); z-index: 55; }
    .content { padding: 14px; }
    .topbar { padding: 10px 14px; }
    .chips { width: 100%; margin-left: 0; }
    .kpi .k-val { font-size: 1.5rem; }
  }
</style>
</head>
<body>
<div class="app">
  <aside class="rail" id="sidebar">
    <div class="brand">
      <span class="brand-mark"><svg viewBox="0 0 24 24"><polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"/></svg></span>
      <div><b>Deye Hub</b><small>портал инвертора</small></div>
    </div>
    <nav class="nav">
      <button class="nav-btn active" data-tab="overview" onclick="switchTab('overview', this)">
        <svg viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="14" width="7" height="7" rx="1.5"/><rect x="3" y="14" width="7" height="7" rx="1.5"/></svg>
        Обзор
      </button>
      <button class="nav-btn" data-tab="inverter" onclick="switchTab('inverter', this)">
        <svg viewBox="0 0 24 24"><path d="M12 2v20M17 5H9.5a3.5 3.5 0 0 0 0 7h5a3.5 3.5 0 0 1 0 7H6"/></svg>
        Инвертор
      </button>
      <button class="nav-btn" data-tab="bridge" onclick="switchTab('bridge', this)">
        <svg viewBox="0 0 24 24"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/></svg>
        Мост
      </button>
      <button class="nav-btn" data-tab="system" onclick="switchTab('system', this)">
        <svg viewBox="0 0 24 24"><polyline points="4 17 10 11 4 5"/><line x1="12" y1="19" x2="20" y2="19"/></svg>
        Система
      </button>
    </nav>
    <div class="rail-foot">
      Версия <b id="sidever">—</b><br>
      <span id="sideip">—</span>
    </div>
  </aside>
  <div class="scrim" id="scrim" onclick="closeMenu()"></div>

  <main class="main">
    <header class="topbar">
      <button class="menu-toggle" onclick="toggleMenu()" aria-label="Меню">☰</button>
      <div class="titles">
        <h1 id="page-title">Обзор</h1>
        <p id="page-sub">Живые данные инвертора</p>
      </div>
      <div class="chips">
        <span class="chip"><i class="dot" id="dot-deye"></i>Deye <b id="st-deye">—</b></span>
        <span class="chip"><i class="dot" id="dot-wifi"></i>Wi-Fi <b id="st-wifi">—</b></span>
        <span class="chip"><i class="dot" id="dot-mqtt"></i>MQTT <b id="st-mqtt">—</b></span>
        <span class="chip" id="st-uptime">—</span>
        <button class="icon-btn" onclick="refreshAll(true)" title="Обновить данные">↻</button>
      </div>
    </header>

    <div class="content">
      <!-- ================= ОБЗОР ================= -->
      <section id="tab-overview" class="tab active">
        <div class="grid grid-4">
          <div class="card kpi pv">
            <div class="k-label">Солнце · PV</div>
            <div class="k-val" id="m-pv-w">—</div>
            <div class="k-sub" id="m-pv-sub">—</div>
          </div>
          <div class="card kpi bat">
            <div class="k-label">Аккумулятор</div>
            <div class="k-val" id="m-bat-soc">—</div>
            <div class="k-sub" id="m-bat-sub">—</div>
          </div>
          <div class="card kpi grid">
            <div class="k-label">Городская сеть</div>
            <div class="k-val" id="m-grid-w">—</div>
            <div class="k-sub" id="m-grid-sub">—</div>
          </div>
          <div class="card kpi load">
            <div class="k-label">Нагрузка дома</div>
            <div class="k-val" id="m-load-w">—</div>
            <div class="k-sub" id="m-load-sub">—</div>
          </div>
        </div>

        <div class="card">
          <div class="card-hdr">
            <h2>Потоки энергии</h2>
            <span class="sub">Зелёная линия — энергия идёт в устройство, жёлтая — обратно</span>
          </div>
          <svg class="flow" viewBox="0 0 720 262" role="img" aria-label="Схема потоков энергии">
            <defs>
              <linearGradient id="invGrad" x1="0" y1="0" x2="1" y2="1">
                <stop offset="0" stop-color="#1b2a47"/><stop offset="1" stop-color="#141d31"/>
              </linearGradient>
            </defs>
            <path class="link" id="line-pv" d="M 186 57 C 236 57 240 108 288 112"/>
            <path class="link" id="line-grid" d="M 186 205 C 236 205 240 154 288 150"/>
            <path class="link" id="line-bat" d="M 440 112 C 492 108 496 57 546 57"/>
            <path class="link" id="line-load" d="M 440 150 C 492 154 496 205 546 205"/>
            <path class="link" id="line-gen" d="M 364 176 L 364 200"/>

            <rect x="20" y="18" width="166" height="78" rx="14" fill="#101a2c" stroke="#f5b544" stroke-opacity=".55"/>
            <text class="node-label" x="38" y="42">Солнце · PV</text>
            <text class="node-val" x="38" y="70" id="svg-pv">—</text>

            <rect x="20" y="166" width="166" height="78" rx="14" fill="#101a2c" stroke="#4f8cff" stroke-opacity=".55"/>
            <text class="node-label" x="38" y="190">Сеть · Grid</text>
            <text class="node-val" x="38" y="218" id="svg-grid">—</text>

            <rect x="288" y="88" width="152" height="88" rx="16" fill="url(#invGrad)" stroke="#4f8cff" stroke-width="1.6"/>
            <text class="node-label" x="306" y="112">Инвертор</text>
            <text class="node-val small" x="306" y="136" id="svg-inv">—</text>
            <text class="node-label" x="306" y="160" id="svg-inv2">—</text>

            <rect x="546" y="18" width="154" height="78" rx="14" fill="#101a2c" stroke="#22c55e" stroke-opacity=".55"/>
            <text class="node-label" x="564" y="42">Батарея</text>
            <text class="node-val" x="564" y="70" id="svg-bat">—</text>

            <rect x="546" y="166" width="154" height="78" rx="14" fill="#101a2c" stroke="#a78bfa" stroke-opacity=".55"/>
            <text class="node-label" x="564" y="190">Дом · Load</text>
            <text class="node-val" x="564" y="218" id="svg-load">—</text>

            <rect x="288" y="200" width="152" height="40" rx="12" fill="#101a2c" stroke="#64748b" stroke-opacity=".45"/>
            <text class="node-label" x="306" y="225" id="svg-gen">Генератор —</text>
          </svg>
          <div class="hint">Значения обновляются каждые 10 секунд. Прочерк означает, что инвертор не прислал это поле.</div>
        </div>

        <div class="grid grid-2">
          <div class="card">
            <div class="card-hdr">
              <h2>История мощности</h2>
              <span class="pill" id="trend-state">—</span>
            </div>
            <canvas id="trend" height="190" style="width:100%;display:block"></canvas>
            <div class="hint">Одна точка в минуту. <b style="color:#f5b544">PV</b> · <b style="color:#a78bfa">Нагрузка</b> · <b style="color:#4f8cff">Сеть</b> · <b style="color:#22c55e">АКБ</b></div>
          </div>
          <div class="card">
            <div class="card-hdr">
              <h2>Состояние устройства</h2>
              <span class="pill" id="fresh-state">—</span>
            </div>
            <div class="row"><span>Инвертор</span><b id="ov-state">—</b></div>
            <div class="row"><span>Серийный номер инвертора</span><b id="ov-serial">—</b></div>
            <div class="row"><span>SN логгера</span><b id="ov-logger">—</b></div>
            <div class="row"><span>Прошивка</span><b id="ov-fw">—</b></div>
            <div class="row"><span>Транспорт</span><b id="ov-transport">—</b></div>
            <div class="row"><span>IP платы</span><b id="ov-ip">—</b></div>
            <div class="row"><span>Возраст данных</span><b id="ov-age">—</b></div>
            <div class="actions" style="margin-top:14px">
              <button class="btn" onclick="refreshAll(true)">Обновить</button>
              <button class="btn btn-sec" onclick="openTab('bridge')">Найти логгер</button>
              <button class="btn btn-sec" onclick="openTab('inverter')">Настройки инвертора</button>
            </div>
          </div>
        </div>
      </section>

      <!-- ================= ИНВЕРТОР ================= -->
      <section id="tab-inverter" class="tab">
        <div class="grid grid-2">
          <div class="card">
            <div class="card-hdr">
              <h2>Настройки инвертора</h2>
              <span class="pill" id="set-state">—</span>
            </div>
            <div id="set-body">
              <div class="row"><span>Данные ещё не запрошены</span><b>—</b></div>
            </div>
            <div class="actions" style="margin-top:14px">
              <button class="btn" onclick="refreshSettings()">Прочитать из инвертора</button>
            </div>
            <div class="status-line" id="set-status"></div>
            <div class="hint">
              Кнопка просит плату прочитать регистры настроек и показывает ответ. Это <b>только чтение</b>:
              прошивка 1.4.49 не записывает параметры инвертора из портала.
            </div>
          </div>
          <div class="card">
            <div class="card-hdr">
              <h2>Блокировки записи</h2>
              <span class="pill" id="write-state">—</span>
            </div>
            <div class="row"><span>read_only</span><b id="ro-state">—</b></div>
            <div class="row"><span>local_lock</span><b id="ll-state">—</b></div>
            <div class="row"><span>writes_enabled</span><b id="we-state">—</b></div>
            <div class="row"><span>Модель / профиль</span><b id="sec-profile">—</b></div>
            <div class="row"><span>Раздел прошивки</span><b id="sec-part">—</b></div>
            <div class="actions" style="margin-top:14px">
              <button class="btn btn-sec btn-sm" id="unlock-ro" onclick="unlockSecurity('read_only')">Снять read_only</button>
              <button class="btn btn-sec btn-sm" id="unlock-ll" onclick="unlockSecurity('local_lock')">Снять local_lock</button>
              <button class="btn btn-danger btn-sm" id="unlockWrites" onclick="unlockSecurity('all')">Снять read_only / local_lock</button>
            </div>
            <div class="status-line" id="sec-status"></div>
            <div class="hint">
              Снятие блокировок не разрешает запись в инвертор: профиль, WriteGuard, whitelist, диапазоны и readback остаются отдельными блокировками.
              Изменение параметров инвертора опасно. Обычное сохранение настроек Portal снова включает read_only.
            </div>
          </div>
        </div>

        <div class="card">
          <div class="card-hdr">
            <h2>Сканер регистров</h2>
            <span class="pill" id="scan-state">—</span>
          </div>
          <div class="hint" style="margin-top:0;margin-bottom:12px">
            Сканер по очереди читает регистры инвертора и показывает, какие из них отвечают. Это диагностика: она ничего не меняет.
            «Verify» повторно читает найденные регистры и отмечает нестабильные.
          </div>
          <div class="actions">
            <button class="btn" id="scan-start" onclick="startScan()">Начать сканирование</button>
            <button class="btn btn-danger" id="scan-stop" onclick="stopScan()" disabled>Остановить</button>
            <button class="btn btn-sec" id="scan-verify" onclick="verifyScan()" disabled>Проверить повторно</button>
            <a class="btn btn-sec" id="scan-csv" href="/api/diagnostic/scan/export?format=csv">Скачать CSV</a>
            <a class="btn btn-sec" id="scan-json" href="/api/diagnostic/scan/export?format=json">Скачать JSON</a>
          </div>
          <div class="progress-wrap" id="scan-prog-wrap"><div class="progress-bar" id="scan-prog-bar"></div></div>
          <div class="status-line" id="scan-progress">—</div>
          <div class="tbl-wrap" style="margin-top:12px">
            <table>
              <thead><tr><th>Адрес</th><th>Имя</th><th>Категория</th><th>Raw</th><th>Значение</th><th>Ед.</th><th>Статус</th></tr></thead>
              <tbody id="scan-table"></tbody>
            </table>
          </div>
        </div>
      </section>

      <!-- ================= МОСТ ================= -->
      <section id="tab-bridge" class="tab">
        <div class="card">
          <div class="card-hdr">
            <h2>Поиск логгера в сети</h2>
            <span class="pill" id="disc-state">—</span>
          </div>
          <div class="hint" style="margin-top:0">
            Плата проверит адреса своей подсети на порт <b>8899</b> и покажет устройства, которые отвечают как логгер Deye.
            Поиск занимает до двух минут. Найденный адрес можно применить одной кнопкой.
          </div>
          <div class="actions" style="margin-top:12px">
            <button class="btn" id="disc-start" onclick="startDiscover()">Найти логгер</button>
            <button class="btn btn-sec" id="disc-stop" onclick="stopDiscover()" disabled>Остановить</button>
          </div>
          <div class="progress-wrap" id="disc-prog-wrap"><div class="progress-bar" id="disc-prog-bar"></div></div>
          <div class="status-line" id="disc-progress">Поиск не запускался</div>
          <div class="tbl-wrap" style="margin-top:12px">
            <table>
              <thead><tr><th>IP</th><th>Порт 8899</th><th>Протокол V5</th><th>SN</th><th></th></tr></thead>
              <tbody id="disc-table"></tbody>
            </table>
          </div>
          <div class="status-line" id="disc-status"></div>
        </div>

        <form id="deviceConfigForm" onsubmit="saveDeviceConfig(event)">
          <input type="hidden" name="full_config" value="1">
          <div class="grid grid-2">
            <div class="card">
              <div class="card-hdr"><h2>Связь с инвертором</h2></div>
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
                <div class="fg"><label>Modbus Slave ID</label><input id="cfg_modbus_slave_id" name="modbus_slave_id" type="number" value="1"></div>
                <div class="fg"><label>Скорость RS-485</label>
                  <select id="cfg_rs485_baud" name="rs485_baud"><option value="9600">9600</option><option value="19200">19200</option><option value="115200">115200</option></select></div>
                <div class="fg"><label>Интервал опроса, сек</label><input id="cfg_poll_interval_sec" name="poll_interval_sec" type="number" min="1" value="5"></div>
                <div class="fg"><label>Таймаут запроса, мс</label><input id="cfg_transport_timeout_ms" name="transport_timeout_ms" type="number" min="500" max="10000" value="5000"></div>
                <div class="fg"><label>Холодный блок (0 = авто)</label><input id="cfg_poll_cold_every" name="poll_cold_every" type="number" min="0" max="100" value="0"></div>
              </div>
            </div>

            <div class="card">
              <div class="card-hdr"><h2>Адрес логгера</h2></div>
              <div class="fg">
                <label>IP адрес логгера</label>
                <div class="input-row">
                  <input id="cfg_inverter_ip" name="inverter_ip" inputmode="decimal" placeholder="192.168.1.50">
                  <button class="btn" type="button" id="applyIpBtn" onclick="applyManual()">Применить</button>
                </div>
                <div class="hint">Ввели адрес руками? Нажмите «Применить»: плата сохранит его, проверит порт 8899 и предложит перезагрузку.</div>
              </div>
              <div class="fg">
                <label>Serial Number логгера (пусто = авто)</label>
                <input id="cfg_inverter_sn" name="inverter_sn" inputmode="numeric" placeholder="например 1234567890">
                <div class="hint">SN нужен для протокола Solarman V5. Если не знаете — оставьте пустым, плата возьмёт его из ответа логгера.</div>
              </div>
              <div class="row">
                <span>Искать логгер автоматически при старте</span>
                <label class="switch"><input type="checkbox" id="cfg_inverter_auto" name="inverter_auto"><span class="slider"></span></label>
              </div>
              <div class="status-line" id="apply-status"></div>
            </div>
          </div>

          <div class="grid grid-2">
            <div class="card">
              <div class="card-hdr"><h2>Сеть Wi-Fi</h2></div>
              <div class="form-grid">
                <div class="fg"><label>SSID домашней сети</label><input id="cfg_wifi_ssid" name="wifi_ssid" maxlength="32"></div>
                <div class="fg"><label>Новый пароль (пусто = не менять)</label><input id="cfg_wifi_password" name="wifi_password" type="password" autocomplete="new-password" placeholder="••••••••"></div>
                <div class="fg"><label>Имя устройства</label><input id="cfg_hostname" name="hostname" maxlength="32"></div>
                <div class="fg"><label>Static IP (пусто = DHCP)</label><input id="cfg_static_ip" name="static_ip" placeholder="192.168.1.50"></div>
                <div class="fg"><label>Шлюз</label><input id="cfg_gateway" name="gateway" placeholder="192.168.1.1"></div>
                <div class="fg"><label>Маска подсети</label><input id="cfg_subnet" name="subnet" placeholder="255.255.255.0"></div>
                <div class="fg"><label>DNS</label><input id="cfg_dns1" name="dns1" placeholder="1.1.1.1"></div>
              </div>
              <div class="hint">Пустые поля IP — плата возьмёт адрес от роутера. Пароль Wi-Fi в браузер не передаётся: пустое поле сохраняет текущий.</div>
              <div class="actions" style="margin-top:12px">
                <button class="btn btn-sec" type="button" id="wifiScanBtn" onclick="scanWifi()">Найти сеть</button>
              </div>
            </div>

            <div class="card">
              <div class="card-hdr"><h2>Дополнительно</h2></div>
              <div class="fg"><label>Масштаб мощности</label>
                <select id="cfg_power_scale" name="power_scale"><option value="0">Авто</option><option value="1">x1</option><option value="10">x10</option></select>
                <div class="hint">Множитель, если мощность в карточках занижена или завышена в 10 раз.</div>
              </div>
              <div class="fg"><label>OTA: адрес манифеста</label><input id="cfg_ota_manifest_url" name="ota_manifest_url" placeholder="https://...">
                <div class="hint">JSON-файл с версией и ссылкой на образ. Кнопка проверки — во вкладке «Система».</div>
              </div>
              <div class="fg"><label>HTTP-приём (ingest URL)</label><input id="cfg_ingest_url" name="ingest_url" placeholder="https://...">
                <div class="hint">Плата будет отправлять сюда телеметрию по HTTP.</div>
              </div>
              <div class="actions" style="margin-top:6px">
                <button class="btn" type="submit" id="cfgSaveBtn">Сохранить и перезагрузить</button>
                <button class="btn btn-sec" type="button" onclick="loadDeviceConfig()">Обновить из платы</button>
              </div>
              <div class="status-line" id="cfgStatus"></div>
              <div class="hint">Сохранение всех настроек включает read_only. Для смены только адреса логгера используйте кнопку «Применить» выше.</div>
            </div>
          </div>
        </form>

        <form id="cloudForm" onsubmit="saveCloudConfig(event)">
          <div class="grid grid-2">
            <div class="card">
              <div class="card-hdr"><h2>MQTT брокер</h2><span class="pill" id="mqtt-state">—</span></div>
              <div class="form-grid">
                <div class="fg"><label>Хост брокера</label><input id="mqtt_server" name="mqtt_server" placeholder="broker.example.com"></div>
                <div class="fg"><label>Порт</label><input id="mqtt_port" name="mqtt_port" type="number" value="1883"></div>
                <div class="fg"><label>TLS</label>
                  <select id="mqtt_use_tls" name="mqtt_use_tls"><option value="0">Выключен</option><option value="1">Включён</option></select></div>
                <div class="fg"><label>Client ID</label><input id="mqtt_client_id" name="mqtt_client_id" placeholder="deye-xxxxxx"></div>
                <div class="fg"><label>Логин</label><input id="mqtt_username" name="mqtt_username" autocomplete="off"></div>
                <div class="fg"><label>Пароль (пусто = не менять)</label><input id="mqtt_password" name="mqtt_password" type="password" autocomplete="new-password" placeholder="••••••••"></div>
              </div>
              <div class="row">
                <span>Разрешить TLS без проверки сертификата</span>
                <label class="switch"><input type="checkbox" id="mqtt_allow_insecure" name="mqtt_allow_insecure"><span class="slider"></span></label>
              </div>
              <div class="row">
                <span>Удалить сохранённый пароль MQTT</span>
                <label class="switch"><input type="checkbox" id="clear_password" name="clear_password"><span class="slider"></span></label>
              </div>
              <div class="fg" style="margin-top:12px"><label>CA-сертификат (PEM) для TLS с проверкой</label><textarea id="ca_pem" name="ca_pem" placeholder="-----BEGIN CERTIFICATE-----"></textarea></div>
              <div class="row">
                <span>Удалить CA-сертификат</span>
                <label class="switch"><input type="checkbox" id="clear_ca" name="clear_ca"><span class="slider"></span></label>
              </div>
              <div class="status-line" id="ca-state">—</div>
              <div class="actions" style="margin-top:12px">
                <button class="btn" type="submit" id="cloudSaveBtn">Сохранить MQTT и перезагрузить</button>
                <button class="btn btn-sec" type="button" onclick="loadCloud()">Обновить</button>
              </div>
              <div class="status-line" id="cloudStatus"></div>
            </div>
            <div class="card">
              <div class="card-hdr"><h2>Топики и QR для приложения</h2></div>
              <div class="topic-list" id="topic-list">—</div>
              <div class="qr-box" style="margin-top:14px">
                <div id="qr-canvas"></div>
                <div style="flex:1;min-width:170px">
                  <div class="hint" style="margin-top:0" id="connection">Проверка…</div>
                  <div class="actions" style="margin-top:10px">
                    <button class="btn btn-sec" type="button" id="qrBtn" onclick="showQr()">Сформировать QR</button>
                    <button class="btn btn-sec" type="button" onclick="hideQr()">Скрыть QR</button>
                  </div>
                  <div class="status-line" id="qrStatus"></div>
                  <div class="hint">QR содержит адрес брокера, логин и пароль. Показывайте его только своим.</div>
                </div>
              </div>
            </div>
          </div>
        </form>
      </section>

      <!-- ================= СИСТЕМА ================= -->
      <section id="tab-system" class="tab">
        <div class="card">
          <div class="card-hdr">
            <h2>Живой лог</h2>
            <div class="actions">
              <button class="btn btn-sec btn-sm" onclick="loadLog()">Обновить</button>
              <button class="btn btn-sec btn-sm" onclick="clearLogView()">Очистить вид</button>
            </div>
          </div>
          <div class="fg" style="margin-bottom:10px">
            <input id="logSearch" placeholder="Поиск по тексту лога, например modbus или timeout" oninput="renderLog()">
          </div>
          <div class="filter-bar">
            <button class="f-btn active" data-f="ALL" onclick="setLogFilter('ALL', this)">Все</button>
            <button class="f-btn" data-f="MODBUS" onclick="setLogFilter('MODBUS', this)">Modbus</button>
            <button class="f-btn" data-f="MQTT" onclick="setLogFilter('MQTT', this)">MQTT</button>
            <button class="f-btn" data-f="WIFI" onclick="setLogFilter('WIFI', this)">Wi-Fi</button>
            <button class="f-btn" data-f="ERR" onclick="setLogFilter('ERR', this)">Ошибки</button>
          </div>
          <div class="console" id="log-box" style="margin-top:10px"></div>
          <div class="hint">Лог обновляется сам, пока открыта эта вкладка. Поиск и фильтры работают по уже загруженным строкам.</div>
        </div>

        <div class="grid grid-2">
          <div class="card">
            <div class="card-hdr"><h2>Прошивка (OTA)</h2><span class="pill" id="ota-state">—</span></div>
            <div class="row"><span>Активный раздел</span><b id="ota-running">—</b></div>
            <div class="row"><span>Другой раздел</span><b id="ota-next">—</b></div>
            <div class="row"><span>Версия</span><b id="ota-ver">—</b></div>
            <div class="row"><span>Свободно под прошивку</span><b id="ota-free">—</b></div>
            <div class="fg" style="margin-top:12px"><label>Файл прошивки (.bin)</label><input type="file" id="ota-file" accept=".bin"></div>
            <button class="btn" id="ota-btn" type="button" onclick="uploadOta()"><span id="ota-btn-text">Загрузить и прошить</span></button>
            <div class="progress-wrap" id="ota-prog-wrap"><div class="progress-bar" id="ota-prog-bar"></div></div>
            <div class="status-line" id="ota-status-line"></div>
            <div class="actions" style="margin-top:10px">
              <button class="btn btn-sec btn-sm" id="ota-check" onclick="checkOta()">Проверить обновление</button>
              <button class="btn btn-danger btn-sm" id="ota-switch" onclick="switchSlot()" disabled>Загрузиться с другого раздела</button>
              <button class="btn btn-sec btn-sm" onclick="rebootDevice()">Перезагрузить плату</button>
            </div>
            <div class="hint">Прошивка пишется во второй раздел. Если новый образ не запустится, плата вернётся на старый.</div>
          </div>

          <div class="card">
            <div class="card-hdr"><h2>Плата и память</h2><span class="pill" id="sys-state">—</span></div>
            <div id="sys-body"><div class="row"><span>Загрузка…</span><b>—</b></div></div>
            <div class="actions" style="margin-top:12px">
              <button class="btn btn-sec btn-sm" onclick="loadSystemInfo()">Обновить</button>
              <button class="btn btn-sec btn-sm" onclick="exportConfig()">Скачать конфиг JSON</button>
              <a class="btn btn-sec btn-sm" href="/status" target="_blank" rel="noopener">Полный /status</a>
            </div>
          </div>
        </div>
      </section>
    </div>
  </main>
</div>

<div class="toast" id="toast"></div>

<script src="/qrcode.js"></script>
<script>
const $ = id => document.getElementById(id);
let statusData = null, otaData = null, cloudSt = null, scanPoll = null, discPoll = null;
let logLines = [], logFilter = 'ALL', lastLogKey = '';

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
  setTimeout(() => t.classList.remove('show'), 2400);
}
function num(v, d) { return (v === null || v === undefined || v === '' || isNaN(Number(v))) ? '—' : Number(v).toFixed(d === undefined ? 0 : d); }
function fmtW(v) { const s = num(v, 0); return s === '—' ? '—' : s + ' Вт'; }
function fmtV(v) { const s = num(v, 1); return s === '—' ? '—' : s + ' В'; }
function setText(id, txt) { const e = $(id); if (e) e.textContent = txt; }
function setPill(id, txt, cls) { const e = $(id); if (!e) return; e.textContent = txt; e.className = 'pill ' + (cls || ''); }

/* ---------- меню и вкладки ---------- */
const tabTitles = {
  overview: ['Обзор', 'Живые данные инвертора'],
  inverter: ['Инвертор', 'Настройки, блокировки и сканер регистров'],
  bridge: ['Мост', 'Логгер, Wi-Fi и MQTT'],
  system: ['Система', 'Лог, прошивка и плата']
};
function switchTab(id, btn) {
  document.querySelectorAll('.tab').forEach(t => t.classList.toggle('active', t.id === 'tab-' + id));
  document.querySelectorAll('.nav-btn').forEach(b => b.classList.toggle('active', b.dataset.tab === id));
  const meta = tabTitles[id] || ['Deye Hub', ''];
  setText('page-title', meta[0]);
  setText('page-sub', meta[1]);
  closeMenu();
  if (location.hash !== '#' + id) history.replaceState(null, '', '#' + id);
  if (id === 'inverter') { loadSettings(); refreshAll(); }
  if (id === 'bridge') { loadDeviceConfig(); loadCloud(); pollDiscover(); }
  if (id === 'system') { loadOta(); loadSystemInfo(); loadLog(); }
  if (id === 'overview') refreshAll();
}
function openTab(id) {
  const btn = document.querySelector('.nav-btn[data-tab="' + id + '"]');
  switchTab(id, btn);
}
function toggleMenu() { $('sidebar').classList.toggle('open'); $('scrim').classList.toggle('show'); }
function closeMenu() { $('sidebar').classList.remove('open'); $('scrim').classList.remove('show'); }

/* ---------- обзор ---------- */
async function refreshAll(manual) {
  try {
    const [l, s, h] = await Promise.all([get('/api/live'), get('/status'), get('/api/history?points=120')]);
    statusData = s;
    const f = l.fields || {};
    drawHistory(h);

    const pv = Number(f.pv_power), grid = Number(f.grid_power), bat = Number(f.battery_power), load = Number(f.load_power);
    setText('svg-pv', fmtW(f.pv_power));
    setText('svg-grid', fmtW(f.grid_power));
    setText('svg-bat', num(f.battery_soc) + (num(f.battery_soc) === '—' ? '' : '%') + ' · ' + fmtW(f.battery_power));
    setText('svg-load', fmtW(f.load_power));
    setText('svg-gen', 'Генератор ' + fmtW(f.generator_power));
    setText('svg-inv', f.inverter_status || (s.transport_connected ? 'Связь есть' : 'Нет связи'));
    setText('svg-inv2', s.transport_name || '—');
    $('line-pv').setAttribute('class', 'link' + (pv > 20 ? ' on' : ''));
    $('line-load').setAttribute('class', 'link' + (load > 20 ? ' on' : ''));
    $('line-grid').setAttribute('class', 'link' + (Math.abs(grid) > 20 ? (grid < 0 ? ' rev' : ' on') : ''));
    $('line-bat').setAttribute('class', 'link' + (Math.abs(bat) > 20 ? (bat < 0 ? ' rev' : ' on') : ''));
    $('line-gen').setAttribute('class', 'link' + (Number(f.generator_power) > 20 ? ' on' : ''));

    setText('m-pv-w', fmtW(f.pv_power));
    setText('m-pv-sub', 'PV1 ' + fmtV(f.pv1_voltage) + ' · PV2 ' + fmtV(f.pv2_voltage) + ' · PV3 ' + fmtV(f.pv3_voltage));
    setText('m-bat-soc', num(f.battery_soc) + (num(f.battery_soc) === '—' ? '' : ' %'));
    setText('m-bat-sub', fmtV(f.battery_voltage) + ' · ' + num(f.battery_current, 1) + (num(f.battery_current, 1) === '—' ? '' : ' А') + ' · ' + (f.battery_state || '—'));
    setText('m-grid-w', fmtW(f.grid_power));
    setText('m-grid-sub', fmtV(f.grid_voltage) + ' · ' + num(f.grid_frequency, 2) + (num(f.grid_frequency, 2) === '—' ? '' : ' Гц') + ' · ' + (f.grid_connected === true ? 'сеть есть' : f.grid_connected === false ? 'сети нет' : '—'));
    setText('m-load-w', fmtW(f.load_power));
    setText('m-load-sub', fmtV(f.load_voltage) + ' · ' + (f.inverter_status || '—'));

    setText('ov-state', f.inverter_status || '—');
    setText('ov-serial', f.serial_number || s.inverter_serial || '—');
    setText('ov-logger', s.logger_sn ? String(s.logger_sn) : '—');
    setText('ov-fw', s.fw_version || '—');
    setText('ov-transport', (s.transport_name || '—') + (s.transport_connected ? ' · подключён' : ' · нет связи'));
    setText('ov-ip', s.ip || '—');
    setText('ov-age', (l.age_ms === -1 || l.age_ms < 0) ? 'Нет данных' : (Math.round(l.age_ms / 1000) + ' сек'));
    setPill('fresh-state', l.stale ? 'Данные устарели' : 'Данные свежие', l.stale ? 'warn' : 'ok');
    setText('sidever', s.fw_version || '—');
    setText('sideip', s.ip || '—');

    $('dot-deye').className = 'dot' + (s.transport_connected ? ' ok' : '');
    setText('st-deye', s.transport_connected ? (s.transport_name || 'OK') : 'нет');
    $('dot-wifi').className = 'dot' + (s.wifi_connected ? ' ok' : '');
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
  const w = c.clientWidth || 560, hh = 190;
  if (c.width !== Math.round(w * dpr) || c.height !== Math.round(hh * dpr)) { c.width = Math.round(w * dpr); c.height = Math.round(hh * dpr); }
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, w, hh);
  const pts = (h && Array.isArray(h.points)) ? h.points : [];
  setPill('trend-state', pts.length ? (pts.length + ' точек') : 'нет данных', pts.length ? 'ok' : 'warn');
  if (!pts.length) {
    ctx.fillStyle = '#6b7a92'; ctx.font = '13px system-ui';
    ctx.fillText('История накопится после нескольких минут работы', 12, 32);
    return;
  }
  const series = [
    {i: 1, color: '#f5b544'}, {i: 2, color: '#a78bfa'}, {i: 3, color: '#4f8cff'}, {i: 4, color: '#22c55e'}
  ];
  let max = 1;
  pts.forEach(p => series.forEach(z => { const v = p[z.i]; if (v !== null && v !== undefined && isFinite(Number(v))) max = Math.max(max, Math.abs(Number(v))); }));
  const left = 10, right = w - 10, top = 10, bottom = hh - 14;
  ctx.strokeStyle = 'rgba(148,163,184,.18)'; ctx.lineWidth = 1;
  for (let n = 0; n < 4; n++) { const y = top + (bottom - top) * n / 3; ctx.beginPath(); ctx.moveTo(left, y); ctx.lineTo(right, y); ctx.stroke(); }
  ctx.fillStyle = '#6b7a92'; ctx.font = '10px system-ui';
  ctx.fillText(Math.round(max) + ' Вт', left + 2, top + 10);
  series.forEach(z => {
    ctx.strokeStyle = z.color; ctx.lineWidth = 2; ctx.lineJoin = 'round'; ctx.beginPath(); let started = false;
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

/* ---------- инвертор ---------- */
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
      $('set-body').innerHTML = '<div class="row"><span>Настройки ещё не прочитаны из инвертора</span><b>—</b></div>';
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
    $('set-body').innerHTML = rows.map(r => '<div class="row"><span>' + esc(r[0]) + '</span><b>' + esc(r[1]) + '</b></div>').join('');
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

/* ---------- сканер регистров ---------- */
async function startScan() {
  $('scan-start').disabled = true; $('scan-stop').disabled = false;
  $('scan-prog-wrap').style.display = 'block';
  try { await post('/api/diagnostic/scan/start'); if (scanPoll) clearInterval(scanPoll); scanPoll = setInterval(pollScan, 1000); pollScan(); }
  catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); $('scan-start').disabled = false; $('scan-stop').disabled = true; }
}
async function stopScan() {
  if (scanPoll) { clearInterval(scanPoll); scanPoll = null; }
  try { await post('/api/diagnostic/scan/stop'); setText('scan-progress', 'Остановка…'); } catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); }
  $('scan-start').disabled = false; $('scan-stop').disabled = true;
}
async function verifyScan() {
  try { await post('/api/diagnostic/scan/verify'); if (scanPoll) clearInterval(scanPoll); scanPoll = setInterval(pollScan, 1000); setText('scan-progress', 'Повторная проверка запущена…'); }
  catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); }
}
async function pollScan() {
  try {
    const d = await get('/api/diagnostic/scan');
    const pct = d.total_registers ? Math.round(d.current_index * 100 / d.total_registers) : 0;
    $('scan-prog-bar').style.width = pct + '%';
    setText('scan-progress', d.verify_pass ? ('Проверка: стабильно ' + d.stable_count + ', нестабильно ' + d.unstable_count) : (d.current_index + ' / ' + d.total_registers + ' (' + pct + '%) · OK ' + d.success_count + ' · ошибок ' + d.fail_count));
    setPill('scan-state', d.running ? 'Идёт сканирование' : (d.verify_pass ? 'Проверка' : 'Готово'), d.running ? 'warn' : 'ok');
    $('scan-stop').disabled = !d.running;
    $('scan-start').disabled = d.running;
    $('scan-verify').disabled = d.running || !d.total_registers;
    const rows = (d.results || []).slice().reverse().map(r => {
      const val = r.value !== undefined ? r.value : (r.calculated !== undefined ? r.calculated : '—');
      return '<tr><td>0x' + esc(r.addr) + '</td><td>' + esc(r.name || '') + '</td><td>' + esc(r.category || '') + '</td><td>' + (r.raw !== undefined ? esc(r.raw) : '—') + '</td><td>' + esc(val) + '</td><td>' + esc(r.unit || '') + '</td><td>' + (r.success ? (r.unstable ? 'нестабильно' : 'OK') : 'ошибка: ' + esc(r.error || '')) + '</td></tr>';
    }).join('');
    $('scan-table').innerHTML = rows || '<tr><td colspan="7" class="empty">Результатов пока нет</td></tr>';
    if (!d.running && scanPoll) { clearInterval(scanPoll); scanPoll = null; }
  } catch (e) { setText('scan-progress', 'Ошибка: ' + e.message); }
}

/* ---------- поиск логгера ---------- */
const discStates = {
  idle: 'Не запускался', scanning: 'Сканирование', verifying: 'Проверка кандидатов',
  configured: 'Найден и настроен', need_sn: 'Нужен SN логгера', not_found: 'Не найден', failed: 'Ошибка'
};
async function startDiscover() {
  $('disc-start').disabled = true;
  setText('disc-status', 'Запуск поиска…');
  try {
    await post('/api/discover', {});
    if (discPoll) clearInterval(discPoll);
    discPoll = setInterval(pollDiscover, 2000);
    pollDiscover();
  } catch (e) { setText('disc-status', 'Ошибка: ' + e.message); $('disc-start').disabled = false; }
}
async function stopDiscover() {
  try { await post('/api/discover/cancel'); setText('disc-status', 'Поиск остановлен'); }
  catch (e) { setText('disc-status', 'Ошибка: ' + e.message); }
  if (discPoll) { clearInterval(discPoll); discPoll = null; }
  $('disc-start').disabled = false; $('disc-stop').disabled = true;
}
async function pollDiscover() {
  try {
    const d = await get('/api/discover/all');
    const st = d.state || 'idle';
    const running = (st === 'scanning' || st === 'verifying');
    setPill('disc-state', discStates[st] || st, st === 'configured' ? 'ok' : (st === 'failed' || st === 'not_found') ? 'bad' : (running ? 'warn' : ''));
    $('disc-start').disabled = running;
    $('disc-stop').disabled = !running;
    const total = Number(d.total || 0), scanned = Number(d.scanned || 0);
    const pct = total ? Math.min(100, Math.round(scanned * 100 / total)) : 0;
    $('disc-prog-wrap').style.display = running ? 'block' : 'none';
    $('disc-prog-bar').style.width = pct + '%';
    let line = 'Подсеть ' + (d.subnet || '—') + ' · проверено ' + scanned + ' из ' + (total || '—');
    if (d.last_scan_s_ago !== null && d.last_scan_s_ago !== undefined) line += ' · прошлый поиск ' + d.last_scan_s_ago + ' сек назад';
    if (d.last_error) line += ' · ' + d.last_error;
    setText('disc-progress', line);
    const rows = (d.candidates || []).map(c => {
      const v5 = c.v5 ? 'да' : (c.tcp ? 'порт открыт' : 'нет');
      return '<tr><td>' + esc(c.ip) + '</td><td>' + (c.tcp ? 'открыт' : 'закрыт') + '</td><td>' + v5 + '</td><td>' + esc(c.sn || '—') + '</td>' +
        '<td><button class="btn btn-sm" type="button" onclick="useCandidate(\'' + esc(c.ip) + '\',\'' + esc(c.sn || '') + '\')">Применить</button></td></tr>';
    }).join('');
    $('disc-table').innerHTML = rows || '<tr><td colspan="5" class="empty">Кандидатов пока нет</td></tr>';
    if (!running && discPoll) { clearInterval(discPoll); discPoll = null; }
  } catch (e) { setText('disc-progress', 'Ошибка: ' + e.message); }
}
function useCandidate(ip, sn) {
  $('cfg_inverter_ip').value = ip;
  if (sn) $('cfg_inverter_sn').value = sn;
  applyManual();
}
async function applyManual() {
  const ip = ($('cfg_inverter_ip').value || '').trim();
  const sn = ($('cfg_inverter_sn').value || '').trim();
  if (!ip) { setText('apply-status', 'Введите IP логгера'); return; }
  const btn = $('applyIpBtn'); btn.disabled = true;
  setText('apply-status', 'Сохранение и проверка ' + ip + ' …');
  try {
    const d = await post('/api/transport/apply', {ip: ip, sn: sn});
    const p = d.probe || {};
    if (!p.ok) {
      setText('apply-status', 'Сохранено, но порт 8899 не ответил (' + (p.errno || 'ошибка') + '). Проверьте адрес и питание логгера.');
      return;
    }
    setText('apply-status', 'Сохранено, логгер отвечает за ' + p.ms + ' мс.');
    if (confirm('Адрес сохранён и логгер отвечает. Перезагрузить плату, чтобы применить?')) { location.href = '/reboot'; return; }
  } catch (e) { setText('apply-status', 'Ошибка: ' + e.message); }
  finally { btn.disabled = false; }
}

/* ---------- мост: конфигурация ---------- */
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

/* ---------- мост: MQTT ---------- */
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
  $('dot-mqtt').className = 'dot' + (s.mqtt_connected ? ' ok' : '');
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

/* ---------- система: лог ---------- */
function setLogFilter(f, btn) {
  logFilter = f;
  document.querySelectorAll('.f-btn').forEach(b => b.classList.toggle('active', b.dataset.f === f));
  renderLog();
}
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
  const q = ($('logSearch').value || '').trim().toLowerCase();
  const shown = logLines.filter(line => {
    if (q && line.toLowerCase().indexOf(q) < 0) return false;
    if (logFilter === 'ALL') return true;
    if (logFilter === 'ERR') return /err|fail|ошиб|timeout/i.test(line);
    return line.toLowerCase().indexOf(logFilter.toLowerCase()) >= 0;
  });
  if (!shown.length) { box.innerHTML = '<span style="color:var(--dim)">Сообщений нет</span>'; return; }
  box.innerHTML = shown.map(line => {
    let cls = 'log-INFO';
    if (/err|fail|ошиб/i.test(line)) cls = 'log-ERR';
    else if (/warn|предупр/i.test(line)) cls = 'log-WARN';
    else if (/modbus|solarman/i.test(line)) cls = 'log-OK';
    return '<div class="' + cls + '">' + esc(line) + '</div>';
  }).join('');
  box.scrollTop = box.scrollHeight;
}

/* ---------- система: OTA ---------- */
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
async function checkOta() {
  setText('ota-status-line', 'Проверка манифеста…');
  try {
    const d = await get('/api/ota/check');
    setText('ota-status-line', d.message || (d.ok ? 'Проверка выполнена' : 'Обновлений нет'));
  } catch (e) { setText('ota-status-line', 'Ошибка: ' + e.message); }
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

/* ---------- система: плата ---------- */
async function loadSystemInfo() {
  try {
    const d = await get('/api/system');
    const rows = [];
    Object.entries(d.board || {}).forEach(([k, v]) => rows.push([k, v]));
    Object.entries(d.storage || {}).forEach(([k, v]) => rows.push([k, v]));
    $('sys-body').innerHTML = rows.map(r => '<div class="row"><span>' + esc(r[0]) + '</span><b>' + esc(r[1] === null || r[1] === '' ? '—' : r[1]) + '</b></div>').join('');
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

/* ---------- запуск ---------- */
document.querySelectorAll('.nav-btn').forEach(b => b.addEventListener('click', () => switchTab(b.dataset.tab, b)));
document.addEventListener('keydown', e => { if (e.key === 'Escape') closeMenu(); });
if (location.hash === '#bridge' || location.hash === '#wifi' || location.hash === '#cloud') openTab('bridge');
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
