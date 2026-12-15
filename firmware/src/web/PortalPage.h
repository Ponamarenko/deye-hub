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
<title>Deye ESP32 Gateway</title>
<style>
  :root {
    --bg: #0f172a;
    --sidebar: #111827;
    --card: #1e293b;
    --card-alt: #162032;
    --border: #334155;
    --text: #f8fafc;
    --muted: #94a3b8;
    --accent: #3b82f6;
    --accent-hover: #2563eb;
    --green: #10b981;
    --yellow: #f59e0b;
    --red: #ef4444;
    --purple: #8b5cf6;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
  body { background: var(--bg); color: var(--text); display: flex; min-height: 100vh; overflow-x: hidden; font-size: 14px; }

  /* Боковое меню */
  .sidebar {
    width: 245px; background: var(--sidebar); border-right: 1px solid var(--border);
    display: flex; flex-direction: column; transition: transform 0.25s ease; z-index: 100; flex-shrink: 0;
  }
  .logo {
    height: 60px; padding: 0 20px; font-size: 1.1rem; font-weight: 700; display: flex; align-items: center; gap: 10px;
    border-bottom: 1px solid var(--border); color: var(--text);
  }
  .logo svg { color: var(--accent); }
  .nav { padding: 14px 10px; display: flex; flex-direction: column; gap: 6px; flex: 1; }
  .nav-btn {
    display: flex; align-items: center; gap: 12px; padding: 11px 14px; border-radius: 8px;
    background: transparent; border: none; color: var(--muted); font-size: 0.92rem; cursor: pointer;
    text-align: left; transition: all 0.15s;
  }
  .nav-btn:hover { background: rgba(255,255,255,0.05); color: var(--text); }
  .nav-btn.active { background: var(--accent); color: #fff; font-weight: 500; }
  .nav-btn svg { width: 18px; height: 18px; flex-shrink: 0; }

  /* Основной контейнер */
  .main { flex: 1; display: flex; flex-direction: column; min-width: 0; }

  /* Шапка портала */
  .topbar {
    min-height: 60px; border-bottom: 1px solid var(--border); padding: 8px 20px;
    display: flex; align-items: center; justify-content: space-between; flex-wrap: wrap; gap: 10px;
    background: rgba(17, 24, 39, 0.9); backdrop-filter: blur(8px); position: sticky; top: 0; z-index: 50;
  }
  .topbar-left { display: flex; align-items: center; gap: 12px; }
  .menu-toggle { display: none; background: none; border: none; color: var(--text); cursor: pointer; padding: 4px; }
  .status-group { display: flex; align-items: center; flex-wrap: wrap; gap: 8px; }
  .badge {
    display: inline-flex; align-items: center; gap: 6px; font-size: 0.8rem; padding: 5px 10px;
    border-radius: 6px; background: var(--card); border: 1px solid var(--border); white-space: nowrap;
  }
  .dot { width: 8px; height: 8px; border-radius: 50%; background: var(--red); flex-shrink: 0; }
  .dot.ok { background: var(--green); box-shadow: 0 0 6px var(--green); }
  .dot.warn { background: var(--yellow); }
  .icon-btn {
    background: var(--card); border: 1px solid var(--border); color: var(--text); border-radius: 6px;
    width: 32px; height: 32px; display: inline-flex; align-items: center; justify-content: center;
    cursor: pointer; transition: 0.2s;
  }
  .icon-btn:hover { border-color: var(--accent); color: var(--accent); }
  .spin { animation: spin 0.6s linear; }
  @keyframes spin { 100% { transform: rotate(360deg); } }

  /* Контент и вкладки */
  .content { padding: 20px; max-width: 1280px; width: 100%; margin: 0 auto; }
  .tab { display: none; animation: fadeIn 0.2s ease; }
  .tab.active { display: block; }
  @keyframes fadeIn { from { opacity: 0; transform: translateY(4px); } to { opacity: 1; transform: translateY(0); } }

  .section-title { font-size: 1rem; font-weight: 600; margin-bottom: 14px; color: var(--text); display: flex; align-items: center; justify-content: space-between; }
  .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(230px, 1fr)); gap: 16px; margin-bottom: 20px; }
  .grid-2 { display: grid; grid-template-columns: repeat(auto-fit, minmax(340px, 1fr)); gap: 16px; margin-bottom: 20px; }
  .card { background: var(--card); border: 1px solid var(--border); border-radius: 10px; padding: 18px; }
  .card-hdr { font-size: 0.85rem; font-weight: 600; color: var(--muted); text-transform: uppercase; letter-spacing: 0.03em; margin-bottom: 14px; display: flex; justify-content: space-between; align-items: center; }
  .metric-val { font-size: 1.7rem; font-weight: 700; margin-bottom: 4px; }
  .metric-sub { font-size: 0.82rem; color: var(--muted); }

  /* Потоки энергии (SVG схема) */
  .flow-box { background: var(--card); border: 1px solid var(--border); border-radius: 10px; padding: 16px; margin-bottom: 20px; overflow-x: auto; }
  .flow-svg { width: 100%; min-width: 560px; height: 210px; display: block; }
  .flow-line { stroke: var(--border); stroke-width: 3; fill: none; }
  .flow-active { stroke: var(--green); stroke-width: 3; fill: none; stroke-dasharray: 8 6; animation: dash 1s linear infinite; }
  .flow-rev { stroke: var(--yellow); stroke-width: 3; fill: none; stroke-dasharray: 8 6; animation: dashRev 1s linear infinite; }
  @keyframes dash { to { stroke-dashoffset: -14; } }
  @keyframes dashRev { to { stroke-dashoffset: 14; } }

  /* Формы, инпуты, кнопки */
  .form-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 12px; }
  .fg { margin-bottom: 12px; }
  .fg label { display: block; font-size: 0.8rem; color: var(--muted); margin-bottom: 5px; }
  input[type="text"], input[type="number"], input[type="password"], input[type="time"], select {
    width: 100%; padding: 8px 10px; border-radius: 6px; border: 1px solid var(--border);
    background: var(--bg); color: var(--text); font-size: 0.9rem; outline: none;
  }
  input:focus, select:focus { border-color: var(--accent); }
  .btn {
    background: var(--accent); color: #fff; border: none; padding: 9px 16px; border-radius: 6px;
    font-size: 0.88rem; font-weight: 500; cursor: pointer; transition: 0.15s; display: inline-flex; align-items: center; gap: 6px;
  }
  .btn:hover { background: var(--accent-hover); }
  .btn-sec { background: var(--card-alt); border: 1px solid var(--border); color: var(--text); }
  .btn-sec:hover { border-color: var(--accent); }
  .btn-danger { background: var(--red); }
  .btn-sm { padding: 5px 10px; font-size: 0.8rem; }
  .btn:disabled { opacity: 0.45; cursor: not-allowed; }
  input:disabled, select:disabled { opacity: 0.55; cursor: not-allowed; }

  /* Переключатель */
  .row-between { display: flex; justify-content: space-between; align-items: center; padding: 10px 0; border-bottom: 1px solid var(--border); gap: 10px; }
  .row-between:last-child { border-bottom: none; }
  .switch { position: relative; display: inline-block; width: 42px; height: 22px; flex-shrink: 0; }
  .switch input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; cursor: pointer; inset: 0; background: #334155; border-radius: 22px; transition: .2s; }
  .slider:before { position: absolute; content: ""; height: 16px; width: 16px; left: 3px; bottom: 3px; background: #fff; border-radius: 50%; transition: .2s; }
  input:checked + .slider { background: var(--accent); }
  input:checked + .slider:before { transform: translateX(20px); }

  /* Таблица Time of Use */
  .tbl-wrap { overflow-x: auto; }
  table { width: 100%; border-collapse: collapse; min-width: 520px; }
  th, td { padding: 8px 10px; text-align: left; border-bottom: 1px solid var(--border); font-size: 0.85rem; }
  th { color: var(--muted); font-weight: 500; }
  td input { padding: 5px 7px; font-size: 0.85rem; }

  /* Консоль и фильтры */
  .filter-bar { display: flex; gap: 6px; margin-bottom: 10px; flex-wrap: wrap; }
  .f-btn { background: var(--bg); border: 1px solid var(--border); color: var(--muted); padding: 4px 10px; border-radius: 4px; cursor: pointer; font-size: 0.78rem; }
  .f-btn.active { background: var(--accent); color: #fff; border-color: var(--accent); }
  .console {
    background: #070b14; border: 1px solid var(--border); border-radius: 6px; padding: 10px;
    height: 220px; overflow-y: auto; font-family: "Consolas", monospace; font-size: 0.8rem; line-height: 1.45;
  }
  .log-MODBUS { color: #38bdf8; }
  .log-MQTT { color: #a78bfa; }
  .log-ERR { color: #f87171; }
  .log-INFO { color: #34d399; }

  /* OTA Прогресс бар */
  .progress-wrap { width: 100%; height: 10px; background: var(--bg); border-radius: 5px; overflow: hidden; margin-top: 10px; border: 1px solid var(--border); display: none; }
  .progress-bar { height: 100%; width: 0%; background: var(--green); transition: width 0.2s; }

  /* QR и топики */
  .qr-box { display: flex; gap: 16px; align-items: flex-start; flex-wrap: wrap; }
  #qr-canvas { background: #fff; padding: 8px; border-radius: 8px; width: 150px; height: 150px; }
  .qr-placeholder {
    background: var(--bg); border: 1px dashed var(--border); border-radius: 8px; width: 150px; height: 150px;
    display: flex; align-items: center; justify-content: center; text-align: center; color: var(--muted);
    font-size: 0.8rem; padding: 10px;
  }
  .topic-list { font-family: monospace; font-size: 0.8rem; color: var(--muted); background: var(--bg); padding: 10px; border-radius: 6px; border: 1px solid var(--border); flex: 1; min-width: 220px; }

  .toast {
    position: fixed; bottom: 20px; right: 20px; background: var(--green); color: #fff;
    padding: 10px 18px; border-radius: 8px; font-weight: 500; opacity: 0; transition: 0.25s; pointer-events: none; z-index: 200;
  }
  .toast.show { opacity: 1; }
  .toast.err { background: var(--red); }

  /* Read-only сборка */
  fieldset.ro { border: 0; padding: 0; margin: 0; min-width: 0; }
  .ro-note { background: #2a2113; border: 1px solid var(--yellow); color: #fde68a; border-radius: 8px; padding: 10px 14px; font-size: 0.85rem; margin-bottom: 16px; line-height: 1.5; }
  .ro-banner { background: #172e27; border: 1px solid var(--green); color: #a7f3d0; border-radius: 8px; padding: 9px 14px; font-size: 0.85rem; margin-bottom: 16px; line-height: 1.5; }

  @media (max-width: 768px) {
    .sidebar { position: fixed; inset: 0 auto 0 0; transform: translateX(-100%); }
    .sidebar.open { transform: translateX(0); }
    .menu-toggle { display: block; }
  }
</style>
</head>
<body>

  <!-- БОКОВОЕ МЕНЮ -->
  <aside class="sidebar" id="sidebar">
    <div class="logo">
      <svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"/></svg>
      <span>Deye Gateway</span>
    </div>
    <nav class="nav">
      <button class="nav-btn active" onclick="switchTab('overview', this)">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="7" height="7"/><rect x="14" y="3" width="7" height="7"/><rect x="14" y="14" width="7" height="7"/><rect x="3" y="14" width="7" height="7"/></svg>
        1. Обзор (Дашборд)
      </button>
      <button class="nav-btn" onclick="switchTab('inverter', this)">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M12 2v20M17 5H9.5a3.5 3.5 0 0 1 0 7h5a3.5 3.5 0 0 1 0 7H6"/></svg>
        2. Инвертор (Deye)
      </button>
      <button class="nav-btn" onclick="switchTab('bridge', this)">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/></svg>
        3. Мост (Шлюз)
      </button>
      <button class="nav-btn" onclick="switchTab('system', this)">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="4 17 10 11 4 5"/><line x1="12" y1="19" x2="20" y2="19"/></svg>
        4. Система (Диагностика)
      </button>
    </nav>
  </aside>

  <!-- ПРАВАЯ ОБЛАСТЬ -->
  <div class="main">
    <!-- ШАПКА ПОРТАЛА -->
    <header class="topbar">
      <div class="topbar-left">
        <button class="menu-toggle" onclick="document.getElementById('sidebar').classList.toggle('open')">
          <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="18" x2="21" y2="18"/></svg>
        </button>
        <strong id="page-title" style="font-size: 1.05rem;">1. Обзор (Дашборд)</strong>
      </div>
      <div class="status-group">
        <div class="badge"><span class="dot" id="st-rs485-dot"></span>Deye: <b id="st-rs485">—</b></div>
        <div class="badge"><span class="dot" id="st-wifi-dot"></span>Wi-Fi: <b id="st-wifi">—</b></div>
        <div class="badge"><span class="dot" id="st-mqtt-dot"></span>MQTT: <b id="st-mqtt">—</b></div>
        <button class="icon-btn" title="Обновить данные" onclick="pollNow(this)">
          <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="23 4 23 10 17 10"/><path d="M20.49 15a9 9 0 1 1-2.12-9.36L23 10"/></svg>
        </button>
      </div>
    </header>

    <div class="content">
      <div class="ro-banner">Read-only сборка: портал только отображает данные инвертора. Запись регистров и команд управления отключена на уровне прошивки.</div>
      <!-- ==================== 1. ОБЗОР ==================== -->
      <div id="tab-overview" class="tab active">
        <!-- Потоки энергии -->
        <div class="flow-box">
          <div class="card-hdr">Потоки энергии в реальном времени</div>
          <svg class="flow-svg" viewBox="0 0 680 210">
            <!-- Линии -->
            <path d="M 140 50 L 300 105" class="flow-line" id="line-pv"/>
            <path d="M 140 160 L 300 105" class="flow-line" id="line-grid"/>
            <path d="M 380 105 L 540 50" class="flow-line" id="line-bat"/>
            <path d="M 380 105 L 540 160" class="flow-line" id="line-load"/>
            <path d="M 340 140 L 340 185" class="flow-line" id="line-gen"/>

            <!-- Узел Солнце -->
            <rect x="20" y="20" width="120" height="56" rx="8" fill="#162032" stroke="#f59e0b" stroke-width="1.5"/>
            <text x="80" y="42" fill="#94a3b8" font-size="11" text-anchor="middle">СОЛНЦЕ (PV)</text>
            <text x="80" y="63" fill="#f8fafc" font-size="15" font-weight="bold" text-anchor="middle" id="svg-pv">—</text>

            <!-- Узел Сеть -->
            <rect x="20" y="132" width="120" height="56" rx="8" fill="#162032" stroke="#3b82f6" stroke-width="1.5"/>
            <text x="80" y="154" fill="#94a3b8" font-size="11" text-anchor="middle">СЕТЬ (GRID)</text>
            <text x="80" y="175" fill="#f8fafc" font-size="15" font-weight="bold" text-anchor="middle" id="svg-grid">—</text>

            <!-- Центр: Инвертор -->
            <rect x="290" y="70" width="100" height="70" rx="10" fill="#1e293b" stroke="#3b82f6" stroke-width="2"/>
            <text x="340" y="100" fill="#3b82f6" font-size="13" font-weight="bold" text-anchor="middle">DEYE</text>
            <text x="340" y="118" fill="#94a3b8" font-size="11" text-anchor="middle" id="svg-inv-status">—</text>

            <!-- Узел АКБ -->
            <rect x="540" y="20" width="120" height="56" rx="8" fill="#162032" stroke="#10b981" stroke-width="1.5"/>
            <text x="600" y="42" fill="#94a3b8" font-size="11" text-anchor="middle">БАТАРЕЯ (АКБ)</text>
            <text x="600" y="63" fill="#10b981" font-size="15" font-weight="bold" text-anchor="middle" id="svg-bat">—</text>

            <!-- Узел Дом -->
            <rect x="540" y="132" width="120" height="56" rx="8" fill="#162032" stroke="#8b5cf6" stroke-width="1.5"/>
            <text x="600" y="154" fill="#94a3b8" font-size="11" text-anchor="middle">ДОМ (LOAD)</text>
            <text x="600" y="175" fill="#f8fafc" font-size="15" font-weight="bold" text-anchor="middle" id="svg-load">—</text>

            <!-- Узел GEN -->
            <rect x="280" y="182" width="120" height="24" rx="5" fill="#162032" stroke="#334155"/>
            <text x="340" y="198" fill="#94a3b8" font-size="11" text-anchor="middle" id="svg-gen">GEN: —</text>
          </svg>
        </div>

        <!-- Карточки телеметрии -->
        <div class="grid">
          <div class="card">
            <div class="card-hdr">Солнечные панели (PV)</div>
            <div class="metric-val" id="m-pv-w">—</div>
            <div class="metric-sub" id="m-pv-v">PV1: — | PV2: —</div>
          </div>
          <div class="card">
            <div class="card-hdr">Аккумулятор (АКБ)</div>
            <div class="metric-val" style="color: var(--green);" id="m-bat-soc">—</div>
            <div class="metric-sub" id="m-bat-va">—</div>
          </div>
          <div class="card">
            <div class="card-hdr">Нагрузка дома</div>
            <div class="metric-val" id="m-load-w">—</div>
            <div class="metric-sub" id="m-load-va">Выход UPS: —</div>
          </div>
          <div class="card">
            <div class="card-hdr">Городская сеть</div>
            <div class="metric-val" id="m-grid-v">—</div>
            <div class="metric-sub" id="m-grid-hz">—</div>
          </div>
        </div>

        <!-- Быстрые действия -->
        <div class="card">
          <div class="card-hdr">Быстрые действия</div>
          <div style="display: flex; flex-wrap: wrap; gap: 20px; align-items: center; justify-content: space-between;">
            <div style="display: flex; align-items: center; gap: 12px;">
              <span style="color: var(--muted);">Заряд АКБ от городской сети (Grid Charge): запись отключена</span>
              <label class="switch"><input type="checkbox" id="qa-grid-chg" disabled><span class="slider"></span></label>
            </div>
            <button class="btn" onclick="pollNow(this)">Обновить показания</button>
          </div>
        </div>
      </div>

      <!-- ==================== 2. ИНВЕРТОР ==================== -->
      <div id="tab-inverter" class="tab">
        <div class="ro-note">Только чтение. Режимы работы, батарея, Time of Use и порт GEN отображаются для обзора; запись в инвертор отключена и будет подключена отдельным этапом после подтверждения карты регистров записи.</div>
        <fieldset class="ro" disabled>
        <div class="grid-2">
          <!-- Режимы работы -->
          <div class="card">
            <div class="card-hdr">Режимы работы (Work Mode)</div>
            <div class="fg">
              <label>Основной режим (System Work Mode)</label>
              <select id="inv-mode">
                <option value="0">Selling First (Продажа в сеть)</option>
                <option value="1">Zero Export To Load (Покрытие нагрузки)</option>
                <option value="2">Zero Export To CT (По трансформатору тока)</option>
              </select>
            </div>
            <div class="fg">
              <label>Макс. мощность отдачи / лимит (Вт)</label>
              <input type="number" id="inv-max-sell" placeholder="—">
            </div>
            <div class="row-between">
              <span>Разрешить экспорт солнечной энергии</span>
              <label class="switch"><input type="checkbox" id="inv-solar-sell"><span class="slider"></span></label>
            </div>
            <button class="btn" style="margin-top: 12px;" onclick="saveSection('inverter_mode')">Применить режим</button>
          </div>

          <!-- Батарея -->
          <div class="card">
            <div class="card-hdr">Параметры батареи</div>
            <div class="form-grid">
              <div class="fg"><label>Макс. ток заряда (А)</label><input type="number" id="bat-max-chg" placeholder="—"></div>
              <div class="fg"><label>Макс. ток разряда (А)</label><input type="number" id="bat-max-dis" placeholder="—"></div>
              <div class="fg"><label>Ток заряда от сети (А)</label><input type="number" id="bat-grid-a" placeholder="—"></div>
              <div class="fg"><label>Отключение АКБ (Shutdown %)</label><input type="number" id="bat-shut" placeholder="—"></div>
            </div>
            <div class="row-between">
              <span>Заряд от сети (Grid Charge)</span>
              <label class="switch"><input type="checkbox" id="bat-grid-en"><span class="slider"></span></label>
            </div>
            <div class="row-between">
              <span>Заряд от генератора (GEN Charge)</span>
              <label class="switch"><input type="checkbox" id="bat-gen-en"><span class="slider"></span></label>
            </div>
            <button class="btn" style="margin-top: 12px;" onclick="saveSection('battery')">Сохранить АКБ</button>
          </div>
        </div>

        <!-- Расписание Time of Use -->
        <div class="card" style="margin-bottom: 20px;">
          <div class="card-hdr">
            <span>Расписание Time of Use (6 слотов)</span>
            <label style="display: inline-flex; align-items: center; gap: 6px; text-transform: none; color: var(--text);">
              <input type="checkbox" id="tou-enable"> Включить расписание
            </label>
          </div>
          <div class="tbl-wrap">
            <table>
              <thead>
                <tr><th>Слот</th><th>Время старта</th><th>Мощность (Вт)</th><th>Целевой SOC (%)</th><th>Заряд от сети</th></tr>
              </thead>
              <tbody id="tou-body"></tbody>
            </table>
          </div>
          <div class="metric-sub" style="margin-top: 10px;">Значения слотов не читаются в этой сборке портала и показаны пустыми; запись расписания отключена.</div>
          <button class="btn" style="margin-top: 14px;" onclick="saveSection('tou')">Записать расписание в Deye</button>
        </div>

        <!-- Порт GEN / Smart Load -->
        <div class="card">
          <div class="card-hdr">Порт GEN / Smart Load</div>
          <div class="form-grid">
            <div class="fg">
              <label>Режим порта GEN</label>
              <select id="gen-mode">
                <option value="0">Generator Input (Вход генератора)</option>
                <option value="1">Smart Load Output (Умная нагрузка)</option>
                <option value="2">Micro Inverter Input (Микроинвертор)</option>
              </select>
            </div>
            <div class="fg"><label>ВКЛ Smart Load при SOC ≥ (%)</label><input type="number" id="gen-on-soc" placeholder="—"></div>
            <div class="fg"><label>ВЫКЛ Smart Load при SOC ≤ (%)</label><input type="number" id="gen-off-soc" placeholder="—"></div>
          </div>
          <button class="btn" style="margin-top: 8px;" onclick="saveSection('gen_port')">Сохранить настройки GEN</button>
        </div>
        </fieldset>
      </div>

      <!-- ==================== 3. МОСТ ==================== -->
      <div id="tab-bridge" class="tab">
        <div class="ro-note">Только чтение. Текущие параметры подключения отображаются из конфигурации устройства; сохранение и перезагрузка из этого портала будут подключены следующим этапом.</div>
        <fieldset class="ro" disabled>
        <div class="grid-2">
          <!-- Связь с Deye -->
          <div class="card">
            <div class="card-hdr">Связь с Deye (Modbus / Solarman)</div>
            <div class="fg">
              <label>Протокол подключения</label>
              <select id="br-proto" onchange="toggleProtoFields()">
                <option value="rs485">RS485 Modbus RTU (UART)</option>
                <option value="solarman">Wi-Fi Logger Solarman V5 (TCP 8899)</option>
              </select>
            </div>
            <div id="rs485-fields" class="form-grid">
              <div class="fg"><label>Скорость (Baudrate)</label><select id="br-baud"><option>9600</option><option>19200</option><option>115200</option></select></div>
              <div class="fg"><label>Modbus Slave ID</label><input type="number" id="br-slave" placeholder="—"></div>
            </div>
            <div id="solarman-fields" class="form-grid" style="display:none;">
              <div class="fg"><label>IP адрес логгера</label><input type="text" id="br-sm-ip" placeholder="—"></div>
              <div class="fg"><label>Serial Number логгера</label><input type="number" id="br-sm-sn" placeholder="—"></div>
            </div>
            <div class="fg"><label>Интервал опроса (сек)</label><input type="number" id="br-interval" placeholder="—"></div>
            <div class="metric-sub" id="br-transport-state">Транспорт: —</div>
          </div>

          <!-- MQTT Брокер -->
          <div class="card">
            <div class="card-hdr">MQTT Брокер</div>
            <div class="form-grid">
              <div class="fg"><label>Хост брокера</label><input type="text" id="mq-host" placeholder="—"></div>
              <div class="fg"><label>Порт</label><input type="number" id="mq-port" placeholder="—"></div>
              <div class="fg"><label>Логин</label><input type="text" id="mq-user" placeholder="—"></div>
              <div class="fg"><label>Пароль</label><input type="password" id="mq-pass" placeholder="не отображается"></div>
              <div class="fg"><label>Префикс топиков</label><input type="text" id="mq-prefix" placeholder="—"></div>
              <div class="fg">
                <label>Формат публикации</label>
                <select id="mq-fmt"><option value="json">Единый JSON пакет</option><option value="raw">Отдельные топики (Raw)</option></select>
              </div>
            </div>
            <div class="row-between">
              <span>Использовать TLS</span>
              <label class="switch"><input type="checkbox" id="mq-tls"><span class="slider"></span></label>
            </div>
            <div class="metric-sub" id="mq-state">MQTT: —</div>
          </div>
        </div>

        <!-- Сеть Wi-Fi -->
        <div class="card">
          <div class="card-hdr">Сеть Wi-Fi и точка доступа</div>
          <div class="form-grid">
            <div class="fg"><label>Wi-Fi SSID</label><input type="text" id="wf-ssid" placeholder="—"></div>
            <div class="fg"><label>Wi-Fi Пароль</label><input type="password" id="wf-pass" placeholder="не отображается"></div>
            <div class="fg"><label>Static IP (пусто = DHCP)</label><input type="text" id="wf-ip" placeholder="—"></div>
            <div class="fg"><label>IP устройства (DHCP)</label><input type="text" id="wf-dhcp-ip" placeholder="—" readonly></div>
          </div>
          <button class="btn" style="margin-top: 10px;" onclick="saveBridgeAll()">Сохранить настройки моста и перезагрузить</button>
        </div>
        </fieldset>
      </div>

      <!-- ==================== 4. СИСТЕМА ==================== -->
      <div id="tab-system" class="tab">
        <!-- Живой лог -->
        <div class="card" style="margin-bottom: 20px;">
          <div class="card-hdr">
            <span>Живой лог (Web-консоль)</span>
            <button class="btn btn-sec btn-sm" onclick="document.getElementById('log-box').innerHTML=''">Очистить</button>
          </div>
          <div class="filter-bar">
            <button class="f-btn active" onclick="setLogFilter('ALL', this)">ALL</button>
            <button class="f-btn" onclick="setLogFilter('MODBUS', this)">MODBUS</button>
            <button class="f-btn" onclick="setLogFilter('MQTT', this)">MQTT</button>
            <button class="f-btn" onclick="setLogFilter('ERR', this)">ERR</button>
          </div>
          <div class="console" id="log-box"></div>
        </div>

        <div class="grid-2">
          <!-- Raw Modbus -->
          <div class="card">
            <div class="card-hdr">Raw Modbus (только чтение)</div>
            <div class="ro-note" style="margin-bottom: 12px;">Прямой доступ к регистрам временно отключён в read-only сборке.</div>
            <fieldset class="ro" disabled>
            <div class="form-grid">
              <div class="fg"><label>Адрес регистра (Dec)</label><input type="number" id="mb-reg" value="186"></div>
              <div class="fg"><label>Значение (для записи)</label><input type="number" id="mb-val" placeholder="0"></div>
            </div>
            <div style="display: flex; gap: 10px; margin-bottom: 12px;">
              <button class="btn btn-sec" onclick="modbusOp('read')">Прочитать (FC03)</button>
              <button class="btn" onclick="modbusOp('write')">Записать (FC16)</button>
            </div>
            </fieldset>
            <div style="font-family: monospace; font-size: 0.85rem; color: var(--green);" id="mb-res">Результат: отключено</div>
          </div>

          <!-- OTA и Бэкап -->
          <div class="card">
            <div class="card-hdr">Обслуживание и OTA-обновление</div>
            <div class="fg">
              <label>Прошивка по воздуху (файл .bin)</label>
              <input type="file" id="ota-file" accept=".bin" style="padding: 6px; background: var(--bg); border: 1px solid var(--border); border-radius: 6px; width: 100%; color: var(--muted);">
            </div>
            <button class="btn" onclick="uploadOTA()">Загрузить прошивку (OTA)</button>
            <div class="progress-wrap" id="ota-prog-wrap"><div class="progress-bar" id="ota-prog-bar"></div></div>

            <hr style="border: 0; border-top: 1px solid var(--border); margin: 16px 0;">
            <div style="display: flex; flex-wrap: wrap; gap: 8px;">
              <button class="btn btn-sec btn-sm" onclick="exportBackup()">Скачать настройки (JSON)</button>
              <button class="btn btn-danger btn-sm" onclick="rebootDevice()">Ребут ESP32</button>
            </div>
            <div class="metric-sub" style="margin-top: 10px;">Импорт настроек появится следующим этапом.</div>
          </div>
        </div>

        <!-- QR-конфиг -->
        <div class="card">
          <div class="card-hdr">QR-конфиг для мобильного приложения и список топиков</div>
          <div class="qr-box">
            <div class="qr-placeholder" id="qr-placeholder">QR-конфиг загружается…</div>
            <div class="topic-list" id="topic-list">
              <b>Состояние MQTT:</b> —<br><br>
              Топики публикуются с префиксом устройства; точный список — в документации MQTT этого репозитория.
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>

  <div class="toast" id="toast">Сохранено!</div>

<script>
  let currentTab = 'overview';
  let currentFilter = 'ALL';
  let lastLogKey = '';

  // Инициализация 6 слотов Time of Use: значения не читаются из инвертора
  // в read-only сборке, поэтому слоты рендерятся пустыми и отключёнными.
  const touBody = document.getElementById('tou-body');
  for (let idx = 0; idx < 6; idx++) {
    const tr = document.createElement('tr');
    tr.innerHTML = '<td>#' + (idx + 1) + '</td>' +
      '<td><input type="time" id="tou-t-' + idx + '" disabled></td>' +
      '<td><input type="number" id="tou-p-' + idx + '" placeholder="—" disabled style="width:80px"></td>' +
      '<td><input type="number" id="tou-s-' + idx + '" placeholder="—" disabled style="width:70px"></td>' +
      '<td><input type="checkbox" id="tou-g-' + idx + '" disabled></td>';
    touBody.appendChild(tr);
  }

  // Переключение вкладок
  function switchTab(id, btn) {
    document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
    document.querySelectorAll('.nav-btn').forEach(b => b.classList.remove('active'));
    document.getElementById('tab-' + id).classList.add('active');
    btn.classList.add('active');
    document.getElementById('page-title').innerText = btn.innerText.trim();
    document.getElementById('sidebar').classList.remove('open');
    currentTab = id;
    if (id === 'system') { refreshLog(); drawQRPanel(); }
  }

  function toggleProtoFields() {
    const isRs = document.getElementById('br-proto').value === 'rs485';
    document.getElementById('rs485-fields').style.display = isRs ? 'grid' : 'none';
    document.getElementById('solarman-fields').style.display = isRs ? 'none' : 'grid';
  }

  function showToast(msg, isErr) {
    const t = document.getElementById('toast');
    t.innerText = msg;
    t.className = 'toast show' + (isErr ? ' err' : '');
    setTimeout(() => { t.className = 'toast'; }, 2500);
  }

  // ---- Форматирование значений: null остаётся «—», ноль не выдумывается ----
  function isNum(v) { return v !== null && v !== undefined && !isNaN(Number(v)); }
  function fmtW(v) { return isNum(v) ? Math.round(Number(v)) + ' Вт' : '—'; }
  function fmtV(v) { return isNum(v) ? Number(v).toFixed(1) + ' В' : '—'; }
  function fmtA(v) { return isNum(v) ? (Number(v) > 0 ? '+' : '') + Number(v).toFixed(1) + ' А' : '—'; }
  function setLine(id, mode) {
    const el = document.getElementById(id);
    if (!el) return;
    el.className = mode === 'fwd' ? 'flow-active' : (mode === 'rev' ? 'flow-rev' : 'flow-line');
  }
  function lineMode(v) {
    if (!isNum(v)) return 'off';
    if (Number(v) > 10) return 'fwd';
    if (Number(v) < -10) return 'rev';
    return 'off';
  }

  function updateTelemetry(f, stale) {
    const set = (id, txt) => { const el = document.getElementById(id); if (el) el.textContent = txt; };
    if (!f) {
      set('svg-pv', '—'); set('m-pv-w', '—'); set('svg-bat', '—'); set('m-bat-soc', '—');
      set('svg-load', '—'); set('m-load-w', '—'); set('svg-grid', '—'); set('m-grid-v', '—');
      ['line-pv', 'line-grid', 'line-bat', 'line-load', 'line-gen'].forEach(id => setLine(id, 'off'));
      return;
    }
    // PV
    set('svg-pv', fmtW(f.pv_power));
    set('m-pv-w', fmtW(f.pv_power));
    const pvParts = [];
    if (isNum(f.pv1_voltage)) pvParts.push('PV1: ' + fmtV(f.pv1_voltage));
    if (isNum(f.pv2_voltage)) pvParts.push('PV2: ' + fmtV(f.pv2_voltage));
    if (isNum(f.pv3_voltage)) pvParts.push('PV3: ' + fmtV(f.pv3_voltage));
    set('m-pv-v', pvParts.length ? pvParts.join(' | ') : 'PV: —');
    setLine('line-pv', lineMode(f.pv_power));
    // Батарея
    const socTxt = isNum(f.battery_soc) ? Math.round(Number(f.battery_soc)) + ' %' : '—';
    set('m-bat-soc', socTxt);
    set('svg-bat', isNum(f.battery_soc)
      ? Math.round(Number(f.battery_soc)) + '% (' + (!isNum(f.battery_power) ? '—' : (Number(f.battery_power) > 0 ? '+' : '') + Math.round(Number(f.battery_power)) + ' Вт') + ')'
      : '—');
    const batParts = [];
    if (isNum(f.battery_voltage)) batParts.push(fmtV(f.battery_voltage));
    if (isNum(f.battery_current)) batParts.push(fmtA(f.battery_current));
    if (f.battery_state) batParts.push(String(f.battery_state));
    set('m-bat-va', batParts.length ? batParts.join(' | ') : '—');
    setLine('line-bat', lineMode(f.battery_power));
    // Нагрузка
    set('svg-load', fmtW(f.load_power));
    set('m-load-w', fmtW(f.load_power));
    set('m-load-va', 'Выход UPS: ' + fmtV(f.load_voltage));
    setLine('line-load', lineMode(f.load_power));
    // Сеть
    set('svg-grid', fmtW(f.grid_power));
    set('m-grid-v', fmtV(f.grid_voltage));
    const gridParts = [];
    if (isNum(f.grid_frequency)) gridParts.push(Number(f.grid_frequency).toFixed(2) + ' Гц');
    if (isNum(f.grid_power)) gridParts.push('Сеть: ' + fmtW(f.grid_power));
    set('m-grid-hz', gridParts.length ? gridParts.join(' | ') : '—');
    setLine('line-grid', isNum(f.grid_power) && Math.abs(Number(f.grid_power)) > 10 ? 'fwd' : 'off');
    // GEN и статус инвертора
    set('svg-gen', 'GEN: ' + fmtW(f.generator_power));
    setLine('line-gen', lineMode(f.generator_power));
    set('svg-inv-status', stale ? 'нет данных' : (f.inverter_status ? String(f.inverter_status).slice(0, 16) : '—'));
  }

  function setDot(id, ok, warn) {
    const el = document.getElementById(id);
    if (!el) return;
    el.className = 'dot' + (ok ? ' ok' : (warn ? ' warn' : ''));
  }

  async function refreshLive() {
    try {
      const r = await fetch('/api/live', { credentials: 'same-origin' });
      if (!r.ok) throw new Error('HTTP ' + r.status);
      const d = await r.json();
      updateTelemetry(d.fields || null, !!d.stale);
      setDot('st-rs485-dot', d.fields && !d.stale, !!d.stale);
      document.getElementById('st-rs485').textContent = d.fields ? (d.stale ? 'Нет связи' : 'OK') : '—';
    } catch (e) {
      updateTelemetry(null, true);
      setDot('st-rs485-dot', false, true);
      document.getElementById('st-rs485').textContent = '—';
    }
  }

  async function refreshStatus() {
    try {
      const r = await fetch('/status', { credentials: 'same-origin' });
      if (!r.ok) throw new Error('HTTP ' + r.status);
      const d = await r.json();
      if (isNum(d.rssi)) {
        document.getElementById('st-wifi').textContent = Math.round(Number(d.rssi)) + ' dBm';
        setDot('st-wifi-dot', Number(d.rssi) > -75, Number(d.rssi) <= -75);
      }
      if (d.transport_name) {
        const el = document.getElementById('br-transport-state');
        if (el) el.textContent = 'Транспорт: ' + d.transport_name + (d.transport_connected ? ' (подключён)' : ' (нет связи)');
        document.getElementById('br-proto').value = String(d.transport_name).toLowerCase().includes('solar') ? 'solarman' : 'rs485';
        toggleProtoFields();
      }
      if (d.ip) document.getElementById('wf-dhcp-ip').value = d.ip;
    } catch (e) { /* бейджи останутся прежними */ }
  }

  async function refreshCloud() {
    try {
      const r = await fetch('/api/cloud/status', { credentials: 'same-origin' });
      if (!r.ok) throw new Error('HTTP ' + r.status);
      const d = await r.json();
      document.getElementById('st-mqtt').textContent = d.mqtt_connected ? 'OK' : 'Не подключён';
      setDot('st-mqtt-dot', !!d.mqtt_connected, false);
      if (d.server) document.getElementById('mq-host').value = d.server;
      if (d.port) document.getElementById('mq-port').value = d.port;
      document.getElementById('mq-tls').checked = !!d.tls_enabled;
      const st = document.getElementById('mq-state');
      if (st) st.textContent = 'MQTT: ' + (d.mqtt_connected ? 'подключён' : 'не подключён') + (d.tls_enabled ? ', TLS включён' : ', TLS выключен');
      const tl = document.getElementById('topic-list');
      if (tl && currentTab === 'system') {
        tl.innerHTML = '<b>Состояние MQTT:</b> ' + (d.mqtt_connected ? 'подключён' : 'не подключён') +
          (d.server ? '<br><b>Брокер:</b> ' + d.server + ':' + (d.port || '—') : '') +
          '<br><br>Топики публикуются с префиксом устройства; точный список — в документации MQTT этого репозитория.';
      }
    } catch (e) { /* бейдж останется прежним */ }
  }

  function refreshAll() {
    refreshLive();
    refreshStatus();
    refreshCloud();
    if (currentTab === 'system') refreshLog();
  }

  // ---- Консоль лога (/api/log: строки без типа, тип определяется по тексту) ----
  function classifyLog(line) {
    const s = String(line).toUpperCase();
    if (s.includes('MQTT')) return 'MQTT';
    if (s.includes('ERR') || s.includes('ОШИБ') || s.includes('FAIL') || s.includes('TIMEOUT') || s.includes('ТАЙМ')) return 'ERR';
    if (s.includes('MODBUS') || s.includes('SOLARMAN') || s.includes('RS485') || s.includes('ОПРОС')) return 'MODBUS';
    return 'INFO';
  }

  function addLog(type, msg) {
    const box = document.getElementById('log-box');
    const div = document.createElement('div');
    div.dataset.type = type;
    div.className = 'log-' + type;
    div.textContent = '[' + new Date().toLocaleTimeString() + '] [' + type + '] ' + msg;
    if (currentFilter !== 'ALL' && currentFilter !== type) div.style.display = 'none';
    box.appendChild(div);
    if (box.children.length > 150) box.removeChild(box.firstChild);
    box.scrollTop = box.scrollHeight;
  }

  function setLogFilter(flt, btn) {
    currentFilter = flt;
    document.querySelectorAll('.f-btn').forEach(b => b.classList.remove('active'));
    btn.classList.add('active');
    document.querySelectorAll('#log-box div').forEach(line => {
      line.style.display = (flt === 'ALL' || line.dataset.type === flt) ? 'block' : 'none';
    });
  }

  async function refreshLog() {
    try {
      const r = await fetch('/api/log', { credentials: 'same-origin' });
      if (!r.ok) return;
      const d = await r.json();
      const lines = Array.isArray(d.lines) ? d.lines : [];
      const key = lines.join('\n');
      if (key === lastLogKey) return;
      lastLogKey = key;
      const box = document.getElementById('log-box');
      box.innerHTML = '';
      lines.forEach(line => {
        const type = classifyLog(line);
        const div = document.createElement('div');
        div.dataset.type = type;
        div.className = 'log-' + type;
        div.textContent = String(line);
        if (currentFilter !== 'ALL' && currentFilter !== type) div.style.display = 'none';
        box.appendChild(div);
      });
      box.scrollTop = box.scrollHeight;
    } catch (e) { /* лог недоступен — консоль останется пустой */ }
  }

  // ---- Команды: чтение разрешено, запись отключена (read-only сборка) ----
  function pollNow(btn) {
    const svg = btn.querySelector('svg');
    if (svg) { svg.classList.add('spin'); setTimeout(() => svg.classList.remove('spin'), 600); }
    refreshAll();
  }

  function writeBlocked(sec) {
    addLog('ERR', 'Запись отключена: read-only сборка (' + sec + ')');
    showToast('Запись отключена: прошивка read-only', true);
  }

  function sendCmd(cmd, val) { writeBlocked(cmd); }
  function saveSection(sec) { writeBlocked(sec); }
  function saveBridgeAll() { writeBlocked('bridge'); }
  function modbusOp(op) { writeBlocked('raw_modbus_' + op); }

  async function rebootDevice() {
    if (!confirm('Перезагрузить ESP32?')) return;
    try {
      await fetch('/reboot', { credentials: 'same-origin' });
      showToast('Команда перезагрузки отправлена');
      addLog('INFO', 'Запрошена перезагрузка устройства');
    } catch (e) {
      showToast('Устройство перезагружается…');
    }
  }

  // OTA загрузка прошивки (POST /update, поле update — как в штатном портале)
  function uploadOTA() {
    const fileInput = document.getElementById('ota-file');
    if (!fileInput.files.length) return showToast('Выберите .bin файл!', true);
    const file = fileInput.files[0];
    const wrap = document.getElementById('ota-prog-wrap');
    const bar = document.getElementById('ota-prog-bar');
    wrap.style.display = 'block';
    bar.style.width = '0%';
    addLog('INFO', 'Начало OTA загрузки: ' + file.name + ' (' + file.size + ' байт)');

    const xhr = new XMLHttpRequest();
    const formData = new FormData();
    formData.append('update', file);
    xhr.upload.onprogress = (e) => {
      if (e.lengthComputable) bar.style.width = Math.round((e.loaded / e.total) * 100) + '%';
    };
    xhr.onload = () => {
      if (xhr.status === 200) {
        showToast('Прошивка обновлена! Устройство перезагрузится…');
        addLog('INFO', 'OTA OK');
      } else {
        showToast('Ошибка OTA! Код ' + xhr.status, true);
        addLog('ERR', 'OTA failed: ' + xhr.status);
      }
    };
    xhr.onerror = () => { showToast('Ошибка OTA: связь с устройством потеряна', true); };
    xhr.open('POST', '/update');
    xhr.send(formData);
  }

  // Экспорт настроек: реальные значения устройства из /api/settings
  async function exportBackup() {
    try {
      const r = await fetch('/api/settings', { credentials: 'same-origin' });
      if (!r.ok) throw new Error('HTTP ' + r.status);
      const data = await r.json();
      const blob = new Blob([JSON.stringify(data, null, 2)], { type: 'application/json' });
      const a = document.createElement('a');
      a.href = URL.createObjectURL(blob);
      a.download = 'deye_gateway_settings.json';
      a.click();
      URL.revokeObjectURL(a.href);
      showToast('Настройки скачаны');
      addLog('INFO', 'Экспорт настроек выполнен');
    } catch (e) {
      showToast('Не удалось прочитать настройки', true);
      addLog('ERR', 'Экспорт настроек: ' + e.message);
    }
  }

  // QR-панель: конфиг берётся из /api/cloud/qr-config; сам QR-код будет
  // отрисовываться следующим этапом, фейковая матрица не показывается.
  async function drawQRPanel() {
    const el = document.getElementById('qr-placeholder');
    if (!el) return;
    try {
      const r = await fetch('/api/cloud/qr-config', { credentials: 'same-origin' });
      if (r.status === 409) {
        el.textContent = 'QR недоступен: MQTT не подключён';
        return;
      }
      if (!r.ok) throw new Error('HTTP ' + r.status);
      const d = await r.json();
      el.textContent = 'MQTT-конфиг готов: ' + (d.h || '—') + ':' + (d.p || '—') + ' (клиент ' + (d.d || '—') + '). Отрисовка QR — следующий этап.';
    } catch (e) {
      el.textContent = 'QR-конфиг недоступен';
    }
  }

  refreshAll();
  setInterval(refreshAll, 3000);
</script>
</body>
</html>
)DEYEPORTAL";
