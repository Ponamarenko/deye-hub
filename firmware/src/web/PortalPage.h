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
<meta name="theme-color" content="#0b111c">
<title>Deye Hub</title>
<style>
  :root {
    --bg: #0b111c; --sidebar: #0b111c; --card: #101827; --card-alt: #162032;
    --border: rgba(148,163,184,.18); --line-2: rgba(148,163,184,.32);
    --text: #e9eefb; --muted: #93a1b8; --dim: #6b7a92;
    --accent: #4f8cff; --accent-hover: #3b76e8; --ok: #22c55e; --warn: #f5a524; --bad: #f2555a; --purple: #a78bfa;
    --r: 14px; --r-sm: 10px;
    --shadow: 0 18px 40px -26px rgba(0,0,0,.95);
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  html, body { height: 100%; }
  body { color: var(--text); font: 14px/1.5 ui-sans-serif, system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
    background: var(--bg); -webkit-font-smoothing: antialiased; overflow-x: hidden; }
  .app { display: flex; min-height: 100vh; }

  /* sidebar */
  .sidebar { width: 248px; flex: 0 0 248px; position: sticky; top: 0; height: 100vh; z-index: 60;
    display: flex; flex-direction: column; gap: 12px; padding: 16px 12px;
    background: var(--sidebar); border-right: 1px solid var(--border); overflow-y: auto; }
  .brand { display: flex; align-items: center; gap: 10px; padding: 4px 6px 12px; border-bottom: 1px solid var(--border); }
  .brand-mark { width: 34px; height: 34px; border-radius: 10px; display: grid; place-items: center; flex-shrink: 0;
    background: linear-gradient(135deg, var(--accent), #7c5cff); box-shadow: 0 8px 18px -10px var(--accent); }
  .brand-mark svg { width: 18px; height: 18px; stroke: #fff; fill: none; stroke-width: 2.2; }
  .brand b { display: block; font-size: .96rem; }
  .brand small { display: block; color: var(--dim); font-size: .72rem; }
  .nav { display: flex; flex-direction: column; gap: 3px; flex: 1; }
  .nav-btn { display: flex; align-items: center; gap: 10px; width: 100%; padding: 10px 12px; border: 0; border-radius: 10px;
    background: transparent; color: var(--muted); font: inherit; font-size: .9rem; text-align: left; cursor: pointer; transition: .15s; }
  .nav-btn svg { width: 17px; height: 17px; stroke: currentColor; fill: none; stroke-width: 1.9; flex-shrink: 0; }
  .nav-btn:hover { background: rgba(255,255,255,.05); color: var(--text); }
  .nav-btn.active { color: #fff; font-weight: 600; background: rgba(79,140,255,.16); }
  .nav-group-btn { justify-content: space-between; }
  .nav-group-btn .chev { font-size: .75rem; transition: transform .2s; }
  .nav-group-btn.closed .chev { transform: rotate(-90deg); }
  .submenu { margin: 0 0 6px 24px; display: flex; flex-direction: column; gap: 2px; }
  .submenu.closed { display: none; }
  .nav-sub { font-size: .86rem; padding: 8px 10px; border-radius: 8px; }
  .sidefoot { border-top: 1px solid var(--border); padding: 10px 6px 2px; color: var(--dim); font-size: .74rem; line-height: 1.6; }
  .sidefoot b { color: var(--muted); font-weight: 600; }

  /* main */
  .main { flex: 1; min-width: 0; display: flex; flex-direction: column; }
  .topbar { position: sticky; top: 0; z-index: 50; display: flex; align-items: center; gap: 12px; flex-wrap: wrap;
    padding: 10px 18px; border-bottom: 1px solid var(--border); background: rgba(11,17,28,.94); backdrop-filter: blur(12px); }
  .topbar-left { display: flex; align-items: center; gap: 10px; min-width: 0; }
  .menu-toggle { display: none; width: 34px; height: 34px; border-radius: 10px; border: 1px solid var(--border);
    background: rgba(255,255,255,.04); color: var(--text); font-size: 1rem; cursor: pointer; }
  .titles { min-width: 0; }
  .titles h1 { margin: 0; font-size: 1rem; font-weight: 650; }
  .titles p { margin: 1px 0 0; font-size: .74rem; color: var(--dim); }
  .status-group { margin-left: auto; display: flex; align-items: center; gap: 6px; flex-wrap: wrap; }
  .badge { display: inline-flex; align-items: center; gap: 6px; font-size: .76rem; padding: 5px 9px; border-radius: 999px;
    background: rgba(255,255,255,.04); border: 1px solid var(--border); white-space: nowrap; color: var(--muted); }
  .badge b { color: var(--text); font-weight: 600; }
  .badge.opt { }
  .dot { width: 8px; height: 8px; border-radius: 50%; background: var(--bad); flex-shrink: 0; }
  .dot.ok { background: var(--ok); box-shadow: 0 0 0 3px rgba(34,197,94,.16); }
  .dot.warn { background: var(--warn); box-shadow: 0 0 0 3px rgba(245,165,36,.16); }
  .icon-btn { width: 34px; height: 34px; border-radius: 10px; border: 1px solid var(--border); background: rgba(255,255,255,.04);
    color: var(--text); cursor: pointer; display: grid; place-items: center; transition: .15s; }
  .icon-btn:hover { border-color: var(--accent); color: var(--accent); }
  .scrim { display: none; }

  .content { padding: 18px; width: 100%; max-width: 1200px; margin: 0 auto; }
  .tab { display: none; }
  .tab.active { display: block; animation: rise .2s ease; }
  @keyframes rise { from { opacity: 0; transform: translateY(6px); } to { opacity: 1; transform: none; } }

  /* cards */
  .card { background: var(--card); border: 1px solid var(--border); border-radius: var(--r); padding: 16px; box-shadow: var(--shadow); min-width: 0; }
  .card + .card, .grid + .card, .card + .grid, .grid + .grid { margin-top: 14px; }
  .card-hdr { display: flex; align-items: center; justify-content: space-between; gap: 10px; margin-bottom: 12px; }
  .card-title { display: inline-flex; align-items: center; gap: 8px; font-size: .95rem; font-weight: 620; }
  .cico { width: 26px; height: 26px; border-radius: 8px; display: grid; place-items: center; flex-shrink: 0;
    background: rgba(79,140,255,.12); color: var(--accent); }
  .cico svg { width: 14px; height: 14px; stroke: currentColor; fill: none; stroke-width: 2; }
  .card-hdr .sub { font-size: .76rem; color: var(--dim); font-weight: 400; }

  .grid { display: grid; gap: 14px; }
  .grid-2 { grid-template-columns: repeat(auto-fit, minmax(320px, 1fr)); }
  .grid-4 { grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); }

  /* KPI */
  .kpi { position: relative; overflow: hidden; }
  .k-label { font-size: .74rem; text-transform: uppercase; letter-spacing: .07em; color: var(--dim); }
  .k-val { font-size: 1.65rem; font-weight: 700; letter-spacing: -.01em; margin: 4px 0 2px; }
  .k-sub { font-size: .76rem; color: var(--muted); }
  .kpi.pv .k-val { color: #f5b544; }
  .kpi.bat .k-val { color: #34d399; }
  .kpi.grid .k-val { color: #60a5fa; }
  .kpi.load .k-val { color: #a78bfa; }

  /* flow */
  @keyframes dash { to { stroke-dashoffset: -10; } }
  @keyframes dashRev { to { stroke-dashoffset: 10; } }
  /* deye screen */
  .deye-screen { background: var(--card); border: 1px solid var(--border); border-radius: var(--r); padding: 12px; box-shadow: var(--shadow); }
  .deye-svg { width: 80%; height: auto; display: block; margin: 0 auto; }
  .gauge-track { fill: none; stroke: rgba(148,163,184,.22); stroke-width: 4.5; stroke-linecap: round; }
  .gauge-fill { fill: none; stroke: #10b981; stroke-width: 4.5; stroke-linecap: round; stroke-dasharray: 100; stroke-dashoffset: 100; transition: stroke-dashoffset .4s ease; }
  .deye-flow { fill: none; stroke-width: 1.4; stroke-dasharray: 6 4; animation: dash 1.2s linear infinite; transition: opacity .3s; }
  .deye-flow.rev { animation-name: dashRev; }

  /* forms */
  .form-section { margin-top: 16px; padding-top: 12px; border-top: 1px solid var(--border); }
  .form-section:first-child { margin-top: 0; padding-top: 0; border-top: 0; }
  .form-section-title { font-size: .78rem; text-transform: uppercase; letter-spacing: .07em; color: var(--dim); margin-bottom: 10px; }
  .form-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 12px; }
  .form-grid.cols-1 { grid-template-columns: 1fr; }
  .form-grid.cols-2 { grid-template-columns: repeat(2, 1fr); }
  .form-grid.cols-3 { grid-template-columns: repeat(3, 1fr); }
  .fg { margin-bottom: 2px; }
  .fg label { display: block; font-size: .8rem; color: var(--muted); margin-bottom: 5px; }
  .fg.dirty label { color: var(--accent); }
  .fg.dirty label::after { content: " · изменено"; font-size: .72rem; color: var(--accent); font-weight: 500; }
  .hint { font-size: .76rem; color: var(--dim); margin-top: 4px; line-height: 1.35; }
  input:not([type="checkbox"]):not([type="radio"]):not([type="file"]), select, textarea {
    width: 100%; padding: 9px 11px; border-radius: var(--r-sm); border: 1px solid var(--border);
    background: var(--bg); color: var(--text); font-size: .9rem; outline: none; transition: border .15s; }
  input[type="file"] { width: 100%; padding: 9px 11px; border-radius: var(--r-sm); border: 1px solid var(--border);
    background: var(--bg); color: var(--text); font-size: .9rem; outline: none; }
  textarea { min-height: 110px; font: 12px Consolas, monospace; resize: vertical; }
  input:focus, select:focus, textarea:focus { border-color: var(--accent); }
  .fg.dirty input, .fg.dirty select, .fg.dirty textarea { border-color: var(--accent); background: rgba(79,140,255,.06); }
  .row-between { display: flex; justify-content: space-between; align-items: center; padding: 10px 0; border-bottom: 1px solid var(--border); gap: 10px; }
  .row-between:last-child { border-bottom: none; }
  .row-between.dirty-row span { color: var(--accent); }
  .switch { position: relative; display: inline-block; width: 42px; height: 22px; flex-shrink: 0; }
  .switch input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; cursor: pointer; inset: 0; background: #334155; border-radius: 22px; transition: .2s; }
  .slider:before { position: absolute; content: ""; height: 16px; width: 16px; left: 3px; bottom: 3px; background: #fff; border-radius: 50%; transition: .2s; }
  input:checked + .slider { background: var(--accent); }
  input:checked + .slider:before { transform: translateX(20px); }

  /* buttons */
  .btn { background: var(--accent); color: #fff; border: none; padding: 9px 16px; border-radius: var(--r-sm);
    font-size: .88rem; font-weight: 500; cursor: pointer; transition: .15s; display: inline-flex; align-items: center; gap: 6px;
    min-height: 40px; }
  .btn:hover { background: var(--accent-hover); }
  .btn:disabled { opacity: .45; cursor: not-allowed; }
  .btn-sec { background: var(--card-alt); border: 1px solid var(--border); color: var(--text); }
  .btn-sec:hover { border-color: var(--accent); background: var(--card-alt); }
  .btn-danger { background: var(--bad); }
  .btn-sm { padding: 6px 11px; font-size: .8rem; min-height: 34px; }
  .actions { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; }
  .form-actions { margin-top: 12px; }

  /* pill */
  .pill { display: inline-block; font-size: .74rem; padding: 4px 9px; border-radius: 999px; background: var(--card-alt);
    border: 1px solid var(--border); color: var(--muted); }
  .pill.ok { color: var(--ok); border-color: rgba(34,197,94,.35); }
  .pill.warn { color: var(--warn); border-color: rgba(245,165,36,.35); }
  .pill.bad { color: var(--bad); border-color: rgba(242,85,90,.35); }

  /* tables / candidates */
  .tbl-wrap { overflow-x: auto; max-height: 420px; overflow-y: auto; }
  table { width: 100%; border-collapse: collapse; min-width: 520px; }
  th, td { padding: 8px 10px; text-align: left; border-bottom: 1px solid var(--border); font-size: .85rem; }
  th { color: var(--muted); font-weight: 500; position: sticky; top: 0; background: var(--card); }
  .cand-list { display: grid; gap: 10px; }
  .cand { background: var(--card-alt); border: 1px solid var(--border); border-radius: var(--r-sm); padding: 12px; }
  .cand-top { display: flex; align-items: center; justify-content: space-between; gap: 8px; margin-bottom: 8px; }
  .cand-ip { font-size: 1rem; font-weight: 650; }
  .cand-meta { display: grid; grid-template-columns: repeat(auto-fit, minmax(140px, 1fr)); gap: 6px 12px; margin-bottom: 10px; }
  .cand-meta div { font-size: .78rem; }
  .cand-meta span { display: block; color: var(--dim); font-size: .72rem; margin-bottom: 1px; }
  .cand-meta b { color: var(--text); font-weight: 600; }
  .cand-apply { width: 100%; justify-content: center; }

  /* log */
  .filter-bar { display: flex; gap: 6px; margin-bottom: 10px; flex-wrap: wrap; }
  .f-btn { background: var(--bg); border: 1px solid var(--border); color: var(--muted); padding: 5px 10px; border-radius: 6px;
    cursor: pointer; font-size: .78rem; min-height: 30px; }
  .f-btn.active { background: var(--accent); color: #fff; border-color: var(--accent); }
  .f-count { opacity: .75; margin-left: 4px; font-size: .72rem; }
  .log-toolbar { display: flex; gap: 8px; align-items: center; flex-wrap: wrap; margin-bottom: 10px; }
  .log-search { flex: 1 1 180px; }
  .console { background: #070b14; border: 1px solid var(--border); border-radius: var(--r-sm); padding: 10px;
    height: 460px; max-height: 62vh; overflow-y: auto; font-family: Consolas, "SF Mono", monospace; font-size: .8rem;
    line-height: 1.45; white-space: pre-wrap; overflow-wrap: anywhere; position: relative; }
  .log-line { display: flex; gap: 8px; padding: 1px 0; }
  .log-tag { flex: 0 0 auto; font-size: .68rem; padding: 1px 5px; border-radius: 4px; font-weight: 700; line-height: 1.5; }
  .log-tag.ERR { background: rgba(242,85,90,.18); color: var(--bad); }
  .log-tag.WARN { background: rgba(245,165,36,.18); color: var(--warn); }
  .log-tag.OK { background: rgba(34,197,94,.16); color: var(--ok); }
  .log-tag.INFO { background: rgba(79,140,255,.16); color: var(--accent); }
  .log-text { flex: 1 1 auto; }
  .log-ERR { color: #f87171; } .log-WARN { color: #fbbf24; } .log-INFO { color: #34d399; } .log-OK { color: #38bdf8; }
  .log-down { position: absolute; right: 12px; bottom: 12px; display: none; box-shadow: var(--shadow); }
  .log-down.show { display: inline-flex; }

  /* progress */
  .progress-wrap { width: 100%; height: 8px; background: var(--bg); border-radius: 999px; overflow: hidden; border: 1px solid var(--border); }
  .progress-bar { height: 100%; width: 0%; background: var(--ok); transition: width .2s; }

  /* qr / topic */
  .qr-box { display: flex; gap: 16px; align-items: flex-start; flex-wrap: wrap; }
  #qr-canvas { background: #fff; padding: 12px; border-radius: 10px; width: 220px; height: 220px; display: none; flex: 0 0 auto; }
  #qr-canvas img, #qr-canvas canvas { width: 100% !important; height: 100% !important; display: block; image-rendering: pixelated; }
  .topic-list { font-family: Consolas, monospace; font-size: .8rem; color: var(--muted); background: var(--bg);
    padding: 10px; border-radius: var(--r-sm); border: 1px solid var(--border); flex: 1; min-width: 200px; white-space: pre-wrap; }

  /* metrics / status */
  .metric-line { display: flex; justify-content: space-between; gap: 10px; padding: 8px 0; border-bottom: 1px solid var(--border); font-size: .86rem; }
  .metric-line:last-child { border-bottom: none; }
  .metric-line span { color: var(--muted); }
  .metric-row { padding: 8px 0; border-bottom: 1px solid var(--border); }
  .metric-row .metric-line { padding: 0; border-bottom: none; }
  .metric-sub { font-size: .74rem; color: var(--dim); margin-top: 3px; line-height: 1.3; }
  .status-line { font-size: .82rem; color: var(--muted); min-height: 18px; margin-top: 8px; }
  .status-line.bad { color: var(--bad); } .status-line.good { color: var(--ok); }
  .notice { font-size: .82rem; color: var(--muted); margin-top: 10px; line-height: 1.4; }
  .empty { text-align: center; padding: 24px 12px; color: var(--muted); }
  .empty svg { width: 36px; height: 36px; stroke: var(--dim); margin-bottom: 8px; }
  .empty b { display: block; color: var(--text); margin-bottom: 4px; }
  .empty span { font-size: .82rem; color: var(--dim); }

  /* skeleton */
  .skel { background: linear-gradient(90deg, rgba(255,255,255,.04), rgba(255,255,255,.1), rgba(255,255,255,.04));
    background-size: 200% 100%; animation: shimmer 1.3s infinite; border-radius: 6px; }
  @keyframes shimmer { 0% { background-position: 200% 0; } 100% { background-position: -200% 0; } }
  .skel-line { height: 14px; margin: 8px 0; }

  /* toast */
  .toast { position: fixed; bottom: 20px; right: 20px; background: var(--ok); color: #fff; padding: 10px 16px;
    border-radius: var(--r-sm); font-weight: 500; opacity: 0; transition: .25s; pointer-events: none; z-index: 300; max-width: 80vw; }
  .toast.show { opacity: 1; }
  .toast.err { background: var(--bad); }
  .toast.warn { background: var(--warn); color: #1a1a1a; }

  /* overlay / modal */
  .overlay { position: fixed; inset: 0; background: rgba(7,10,17,.72); backdrop-filter: blur(4px);
    display: none; align-items: center; justify-content: center; z-index: 400; }
  .overlay.show { display: flex; }
  .overlay-card { background: var(--card); border: 1px solid var(--border); border-radius: var(--r); padding: 24px;
    text-align: center; box-shadow: var(--shadow); min-width: 260px; }
  .overlay-card .spin { width: 34px; height: 34px; border: 3px solid var(--border); border-top-color: var(--accent);
    border-radius: 50%; animation: spin .8s linear infinite; margin: 0 auto 12px; }
  @keyframes spin { to { transform: rotate(360deg); } }
  .modal-backdrop { position: fixed; inset: 0; background: rgba(7,10,17,.6); display: none; align-items: center;
    justify-content: center; z-index: 350; padding: 16px; }
  .modal-backdrop.show { display: flex; }
  .modal { background: var(--card); border: 1px solid var(--border); border-radius: var(--r); padding: 18px;
    width: 100%; max-width: 460px; box-shadow: var(--shadow); }
  .modal h3 { margin: 0 0 8px; font-size: 1rem; }
  .modal p { margin: 0 0 12px; color: var(--muted); font-size: .88rem; line-height: 1.4; }
  .modal .actions { justify-content: flex-end; margin-top: 12px; }
  .wifi-item { display: flex; align-items: center; justify-content: space-between; padding: 10px 12px;
    border: 1px solid var(--border); border-radius: var(--r-sm); margin-bottom: 6px; cursor: pointer; transition: .15s; }
  .wifi-item:hover { border-color: var(--accent); background: rgba(79,140,255,.06); }
  .wifi-item b { font-weight: 600; }
  .wifi-item small { color: var(--dim); }
  .wifi-signal { display: flex; gap: 2px; align-items: flex-end; }
  .wifi-signal i { width: 4px; border-radius: 2px; background: var(--dim); }
  .wifi-signal i.on { background: var(--ok); }
  .wifi-signal i:nth-child(1) { height: 4px; }
  .wifi-signal i:nth-child(2) { height: 7px; }
  .wifi-signal i:nth-child(3) { height: 10px; }
  .wifi-signal i:nth-child(4) { height: 13px; }

  /* mobile nav / savebar */
  .bottom-nav { display: none; }
  .subnav { display: none; }
  .savebar { display: none; }

  /* mobile */
  @media (max-width: 768px) {
    .sidebar { display: none; }
    .menu-toggle { display: none; }
    .app { flex-direction: column; }
    .topbar { padding: 8px 12px; min-height: 52px; }
    .titles h1 { font-size: .95rem; }
    .status-group .badge b { display: none; }
    .status-group .badge.opt { display: none; }
    .status-group .badge { padding: 5px 7px; }
    .content { padding: 12px 12px 150px; }
    .grid-2, .form-grid.cols-2, .form-grid.cols-3 { grid-template-columns: 1fr; }
    .card { padding: 13px; border-radius: 12px; }
    .deye-svg { width: 100%; }
    input:not([type="checkbox"]):not([type="radio"]):not([type="file"]), select, textarea,
    input[type="file"] { font-size: 16px; }
    .btn, .btn-sec, .btn-danger { min-height: 44px; }
    .btn-sm { min-height: 40px; }
    .f-btn { min-height: 36px; }
    .switch { width: 52px; height: 30px; }
    .switch input:checked + .slider:before { transform: translateX(22px); }
    .slider:before { height: 22px; width: 22px; left: 4px; bottom: 4px; }
    .form-actions .btn { width: 100%; justify-content: center; }
    .console { height: 52vh; font-size: 12px; }
    #qr-canvas { width: 190px; height: 190px; }
    .bottom-nav { display: flex; position: fixed; left: 0; right: 0; bottom: 0; z-index: 80;
      background: rgba(11,17,28,.98); border-top: 1px solid var(--border); padding: 6px 4px calc(6px + env(safe-area-inset-bottom));
      gap: 2px; }
    .bottom-nav button { flex: 1 1 0; border: 0; background: transparent; color: var(--muted); font: inherit;
      font-size: .72rem; padding: 6px 2px; border-radius: 8px; display: flex; flex-direction: column; align-items: center; gap: 2px; cursor: pointer; min-height: 44px; }
    .bottom-nav button svg { width: 20px; height: 20px; stroke: currentColor; fill: none; stroke-width: 2; }
    .bottom-nav button.active { color: var(--accent); }
    .subnav { display: flex; gap: 6px; overflow-x: auto; padding: 8px 12px; border-bottom: 1px solid var(--border);
      background: rgba(11,17,28,.92); position: sticky; top: 52px; z-index: 40; }
    .subnav button { border: 1px solid var(--border); background: var(--card-alt); color: var(--muted); font: inherit;
      font-size: .8rem; padding: 6px 12px; border-radius: 999px; cursor: pointer; white-space: nowrap; flex-shrink: 0; }
    .subnav button.active { background: var(--accent); color: #fff; border-color: var(--accent); }
    .savebar { display: none; position: fixed; left: 12px; right: 12px; bottom: calc(62px + env(safe-area-inset-bottom));
      z-index: 85; background: var(--card); border: 1px solid var(--border); border-radius: var(--r-sm);
      padding: 8px 10px; align-items: center; gap: 10px; box-shadow: var(--shadow); }
    .savebar.show { display: flex; }
    .savebar .note { flex: 1 1 auto; font-size: .78rem; color: var(--dim); }
    .savebar .note.dirty { color: var(--accent); font-weight: 600; }
    .savebar .btn { min-height: 38px; padding: 6px 12px; flex-shrink: 0; }
    .flow { min-width: 520px; }
  }
  @media (min-width: 769px) {
    .bottom-nav, .subnav, .savebar { display: none !important; }
  }
</style>
</head>
<body>
<div class="app">
<aside class="sidebar" id="sidebar">
  <div class="brand">
    <div class="brand-mark"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"/></svg></div>
    <div><b>Deye Hub</b><small>LAN-портал</small></div>
  </div>
  <nav class="nav">
    <button class="nav-btn nav-group-btn" id="nav-overview-group" data-tab="overview" onclick="switchTab('overview', this)">
      <span style="display:flex;align-items:center;gap:10px"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="7" height="9" rx="1"/><rect x="14" y="3" width="7" height="5" rx="1"/><rect x="14" y="12" width="7" height="9" rx="1"/><rect x="3" y="16" width="7" height="5" rx="1"/></svg>1. Обзор</span>
      <span class="chev">&#9662;</span>
    </button>
    <div class="submenu" id="submenu-overview">
      <button class="nav-btn nav-sub" data-tab="overview-state" onclick="switchTab('overview-state', this)">Состояние устройства</button>
      <button class="nav-btn nav-sub" data-tab="overview-history" onclick="switchTab('overview-history', this)">История мощности</button>
    </div>
    <button class="nav-btn nav-group-btn" id="nav-link-group" onclick="toggleGroup('link')">
      <span style="display:flex;align-items:center;gap:10px"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/></svg>2. Шлюз</span>
      <span class="chev">&#9662;</span>
    </button>
    <div class="submenu" id="submenu-link">
      <button class="nav-btn nav-sub" data-tab="link-search" onclick="switchTab('link-search', this)">Логгер</button>
      <button class="nav-btn nav-sub" data-tab="link-deye" onclick="switchTab('link-deye', this)">Связь с Deye</button>
      <button class="nav-btn nav-sub" data-tab="link-registers" onclick="switchTab('link-registers', this)">Регистры</button>
    </div>
    <button class="nav-btn nav-group-btn" id="nav-net-group" onclick="toggleGroup('net')">
      <span style="display:flex;align-items:center;gap:10px"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M1.42 9a16 16 0 0 1 21.16 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></svg>3. Сеть</span>
      <span class="chev">&#9662;</span>
    </button>
    <div class="submenu" id="submenu-net">
      <button class="nav-btn nav-sub" data-tab="net-wifi" onclick="switchTab('net-wifi', this)">Wi-Fi и адресация</button>
      <button class="nav-btn nav-sub" data-tab="net-ap" onclick="switchTab('net-ap', this)">Аварийная точка (AP)</button>
      <button class="nav-btn nav-sub" data-tab="net-mqtt" onclick="switchTab('net-mqtt', this)">MQTT</button>
    </div>
    <button class="nav-btn nav-group-btn" id="nav-sys-group" onclick="toggleGroup('sys')">
      <span style="display:flex;align-items:center;gap:10px"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg>4. Система</span>
      <span class="chev">&#9662;</span>
    </button>
    <div class="submenu" id="submenu-sys">
      <button class="nav-btn nav-sub" data-tab="sys-log" onclick="switchTab('sys-log', this)">Живой лог</button>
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
      <button class="menu-toggle" onclick="toggleMenu()">&#9776;</button>
      <div class="titles">
        <h1 id="page-title">Обзор</h1>
        <p id="page-sub">Deye Hub</p>
      </div>
    </div>
    <div class="status-group">
      <div class="badge"><span class="dot" id="dot-deye"></span>Deye <b id="st-deye">—</b></div>
      <div class="badge"><span class="dot" id="dot-wifi"></span>Wi-Fi <b id="st-wifi">—</b></div>
      <div class="badge"><span class="dot" id="dot-mqtt"></span>MQTT <b id="st-mqtt">—</b></div>
      <span class="badge opt">Раздел: <b id="st-part">—</b></span>
      <span class="badge opt" id="st-uptime">—</span>
      <button class="icon-btn" title="Обновить" onclick="refreshAll(true)">&#8635;</button>
    </div>
  </header>
  <div class="subnav" id="subnav"></div>

  <div class="content">
    <!-- overview -->
    <div id="tab-overview" class="tab active">
      <div class="card deye-screen">
        <div class="card-hdr">
          <span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M3 12h6l2-4 2 8 2-4h6"/></svg></span>Экран инвертора</span>
          <span class="pill" id="ov-fresh">—</span>
          <button class="btn btn-sec" type="button" onclick="forceRead()" title="Принудительное чтение телеметрии">🔄 Обновить</button>
        </div>
        <svg class="deye-svg" viewBox="0 0 420 260" role="img" aria-label="Экран инвертора Deye">
          <defs>
            <marker id="arrPv" viewBox="0 0 6 6" refX="5" refY="3" markerWidth="5" markerHeight="5" orient="auto-start-reverse"><path d="M0 0L6 3L0 6Z" fill="#f5b544"/></marker>
            <marker id="arrGrid" viewBox="0 0 6 6" refX="5" refY="3" markerWidth="5" markerHeight="5" orient="auto-start-reverse"><path d="M0 0L6 3L0 6Z" fill="#60a5fa"/></marker>
            <marker id="arrBat" viewBox="0 0 6 6" refX="5" refY="3" markerWidth="5" markerHeight="5" orient="auto-start-reverse"><path d="M0 0L6 3L0 6Z" fill="#34d399"/></marker>
            <marker id="arrLoad" viewBox="0 0 6 6" refX="5" refY="3" markerWidth="5" markerHeight="5" orient="auto-start-reverse"><path d="M0 0L6 3L0 6Z" fill="#a78bfa"/></marker>
          </defs>

          <text x="210" y="20" text-anchor="middle" fill="#94a3b8" font-size="9" font-weight="600" id="deye-clock">—</text>
          <path class="deye-flow" id="flow-pv" d="M122 82H152V136H187" stroke="#f5b544" marker-end="url(#arrPv)"/>
          <path class="deye-flow" id="flow-bat" d="M122 195H152V154H187" stroke="#34d399" marker-end="url(#arrBat)"/>
          <path class="deye-flow" id="flow-grid" d="M298 82H268V136H233" stroke="#60a5fa" marker-end="url(#arrGrid)"/>
          <path class="deye-flow" id="flow-load" d="M233 154H268V195H310" stroke="#a78bfa" marker-end="url(#arrLoad)"/>

          <g transform="translate(76,82)">
            <path class="gauge-track" d="M-19.3 23A30 30 0 1 1 19.3 23"/>
            <path class="gauge-fill" id="gauge-pv" pathLength="100" d="M-19.3 23A30 30 0 1 1 19.3 23"/>
            <g fill="none" stroke="#cbd5e1" stroke-linecap="round">
              <circle cx="-10" cy="-9" r="4.5" stroke-width="1.5"/>
              <path d="M-10-16V-14.5M-10-3.5V-2M-17-9H-15.5M-4.5-9H-3M-15-14L-14-13M-6-5L-5-4M-5-14L-6-13M-14-5L-15-4" stroke-width="1.3"/>
              <path d="M-9-4H11L15 11H-13ZM-2-4L-3 11M5-4L6 11M-11 3.5H13M1 11V16M-6 16H8" stroke-width="1.5"/>
            </g>
            <text x="0" y="50" text-anchor="middle" fill="#f5b544" font-size="12" font-weight="700" id="deye-pv">—</text>
            <text x="0" y="62" text-anchor="middle" fill="#94a3b8" font-size="9" font-weight="600">PV</text>
          </g>

          <g transform="translate(344,82)">
            <path class="gauge-track" d="M-19.3 23A30 30 0 1 1 19.3 23"/>
            <path class="gauge-fill" id="gauge-grid" pathLength="100" d="M-19.3 23A30 30 0 1 1 19.3 23"/>
            <path d="M-3-16H3L10 15H-10ZM-12-9H12M-10-1H10M-5-9L6 2L-8 15M5-9L-6 2L8 15" fill="none" stroke="#cbd5e1" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/>
            <text x="0" y="50" text-anchor="middle" fill="#60a5fa" font-size="12" font-weight="700" id="deye-grid">—</text>
            <text x="0" y="62" text-anchor="middle" fill="#94a3b8" font-size="9" font-weight="600">Сеть</text>
          </g>

          <g transform="translate(76,195)">
            <path class="gauge-track" d="M-19.3 23A30 30 0 1 1 19.3 23"/>
            <path class="gauge-fill" id="gauge-bat" pathLength="100" d="M-19.3 23A30 30 0 1 1 19.3 23"/>
            <rect x="-15" y="-3" width="28" height="14" rx="1.5" fill="none" stroke="#cbd5e1" stroke-width="1.6"/>
            <rect x="13" y="1" width="2.5" height="6" fill="#cbd5e1"/>
            <path d="M1-1L-5 4H0L-2 9L4 4H-1Z" fill="#cbd5e1"/>
            <text x="0" y="50" text-anchor="middle" fill="#34d399" font-size="12" font-weight="700" id="deye-bat">—</text>
            <text x="0" y="62" text-anchor="middle" fill="#94a3b8" font-size="9" font-weight="600">АКБ</text>
          </g>

          <g transform="translate(344,195)">
            <path class="gauge-track" d="M-19.3 23A30 30 0 1 1 19.3 23"/>
            <path class="gauge-fill" id="gauge-load" pathLength="100" d="M-19.3 23A30 30 0 1 1 19.3 23"/>
            <path d="M-14 0L0-13L14 0H10V14H-10V0Z" fill="#cbd5e1"/>
            <rect x="-4" y="1" width="8" height="7" fill="#101827"/>
            <path d="M0 1V8M-4 4.5H4" stroke="#cbd5e1" stroke-width="1.2"/>
            <text x="0" y="50" text-anchor="middle" fill="#a78bfa" font-size="12" font-weight="700" id="deye-load">—</text>
            <text x="0" y="62" text-anchor="middle" fill="#94a3b8" font-size="9" font-weight="600">Дом</text>
          </g>

          <circle cx="210" cy="145" r="24" fill="none" stroke="#10b981" stroke-width="3.5"/>
          <text x="210" y="141" text-anchor="middle" fill="#94a3b8" font-size="8" font-weight="600">Инвертор</text>
          <text x="210" y="155" text-anchor="middle" fill="#e9eefb" font-size="10" font-weight="700" id="deye-status">—</text>
        </svg>
      </div>
    </div>

    <!-- overview: state -->
    <div id="tab-overview-state" class="tab">
      <div class="grid grid-2">
        <div class="card">
          <div class="card-hdr">
            <span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="3 17 9 11 13 15 21 7"/></svg></span>Солнце и аккумулятор</span>
            <span class="pill" id="fresh-state">—</span>
          </div>
          <div class="metric-line"><span>Солнце · PV</span><b id="m-pv-w">—</b></div>
          <div class="metric-line"><span>Солнце · PV1</span><b id="m-pv1">—</b></div>
          <div class="metric-line"><span>Солнце · PV2</span><b id="m-pv2">—</b></div>
          <div class="metric-line"><span>Солнце · PV3</span><b id="m-pv3">—</b></div>
          <div class="metric-line"><span>Аккумулятор</span><b id="m-bat-soc">—</b></div>
          <div class="metric-line"><span>Аккумулятор · температура</span><b id="m-bat-temp">—</b></div>
          <div class="metric-line"><span>Аккумулятор · вольты</span><b id="m-bat-v">—</b></div>
          <div class="metric-line"><span>Аккумулятор · амперы</span><b id="m-bat-a">—</b></div>
          <div class="metric-line"><span>Сеть</span><b id="m-grid-w">—</b></div>
          <div class="metric-line"><span>Дом · нагрузка</span><b id="m-load-w">—</b></div>
        </div>
        <div class="card">
          <div class="card-hdr">
            <span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="18" height="18" rx="3"/><path d="M3 9h18M9 21V9"/></svg></span>Инвертор</span>
          </div>
          <div class="metric-line"><span>Инвертор</span><b id="ov-state">—</b></div>
          <div class="metric-line"><span>Серийный номер инвертора</span><b id="ov-serial">—</b></div>
          <div class="metric-line"><span>SN логгера</span><b id="ov-logger">—</b></div>
          <div class="metric-line"><span>Прошивка</span><b id="ov-fw">—</b></div>
          <div class="metric-line"><span>Транспорт</span><b id="ov-transport">—</b></div>
          <div class="metric-line"><span>IP платы</span><b id="ov-ip">—</b></div>
          <div class="metric-line"><span>Возраст данных</span><b id="ov-age">—</b></div>
          <div class="metric-line"><span>PV за день</span><b id="ov-pv-day">—</b></div>
          <div class="metric-line"><span>Импорт из сети за день</span><b id="ov-grid-day">—</b></div>
          <div class="metric-line"><span>Нагрузка за день</span><b id="ov-load-day">—</b></div>
          <div class="actions form-actions" style="margin-top:12px">
            <button class="btn btn-sec btn-sm" onclick="openTab('link-search')">Найти логгер</button>
            <button class="btn btn-sec btn-sm" onclick="openTab('sys-log')">Живой лог</button>
          </div>
        </div>
      </div>
    </div>

    <!-- overview: history -->
    <div id="tab-overview-history" class="tab">
      <div class="card">
        <div class="card-hdr">
          <span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="3 17 9 11 13 15 21 7"/></svg></span>История мощности</span>
          <span class="pill" id="trend-state">—</span>
        </div>
        <canvas id="trend" height="190" style="width:100%;display:block"></canvas>
        <div class="notice">Одна точка в минуту. <b style="color:#f5b544">PV</b> · <b style="color:#a78bfa">Нагрузка</b> · <b style="color:#60a5fa">Сеть</b> · <b style="color:#34d399">АКБ</b></div>
      </div>
    </div>

    <!-- link-search -->
    <div id="tab-link-search" class="tab">
      <div class="card">
        <div class="card-hdr"><span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M20 10c0 6-8 12-8 12s-8-6-8-12a8 8 0 0 1 16 0Z"/><circle cx="12" cy="10" r="3"/></svg></span>Ручной ввод адреса логгера</span></div>
        <form id="formLinkManual" onsubmit="return saveDeviceConfig(event)">
          <div class="form-grid cols-2">
            <div class="fg"><label>IP адрес логгера</label><input id="cfg_inverter_ip" name="inverter_ip" type="text" inputmode="decimal" placeholder="192.168.1.50"><div class="hint">Адрес логгера Solarman в локальной сети.</div></div>
            <div class="fg"><label>Serial Number логгера</label><input id="cfg_inverter_sn" name="inverter_sn" type="text" inputmode="numeric" placeholder="0 = авто"><div class="hint">0 — плата узнает SN сама из /status.html логгера.</div></div>
            <div class="fg"><label>Логин веб-страницы логгера</label><input id="cfg_logger_http_user" name="logger_http_user" type="text" autocomplete="off" placeholder="admin"><div class="hint">Логин страницы логгера (часто admin).</div></div>
            <div class="fg"><label>Пароль веб-страницы логгера</label><input id="cfg_logger_http_pass" name="logger_http_pass" type="password" autocomplete="new-password" placeholder="••••••••"><div class="hint">Пусто = не менять сохранённый.</div></div>
          </div>
          <div class="form-section">
            <div class="form-section-title">Автопоиск</div>
            <div class="row-between">
              <span>Искать логгер автоматически при старте<br><small style="color:var(--dim)">поиск IP и серийных номеров логгера и инвертора в локальной сети</small></span>
              <label class="switch"><input type="checkbox" id="cfg_inverter_auto" name="inverter_auto"><span class="slider"></span></label>
            </div>
          </div>
          <div class="actions form-actions">
            <button class="btn" type="submit">Сохранить вручную</button>
            <button class="btn btn-sec revert-btn" type="button" onclick="revertForm('formLinkManual')" disabled>Сбросить правки</button>
          </div>
          <div class="status-line" id="linkManualStatus"></div>
        </form>
      </div>

      <div class="card" style="margin-top:14px">
        <div class="card-hdr">
          <span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="11" cy="11" r="8"/><path d="m21 21-4.3-4.3"/></svg></span>Поиск логгера в сети</span>
          <span class="pill" id="disc-state">—</span>
        </div>
        <div class="notice">Сканирует локальную подсеть (TCP 8899, 502 и 80 — веб-страница логгера; идентификация через Solarman V5/Modbus, проверочное чтение FC03 и веб-страницу логгера — открытый порт сам по себе не считается подтверждением). Проверенного кандидата можно применить одной кнопкой — плата сохранит его адрес и серийник и перезагрузится.</div>
        <div class="actions form-actions">
          <button class="btn" id="disc-start" onclick="startDiscover()">Искать логгер</button>
          <button class="btn btn-sec" id="disc-cancel" onclick="cancelDiscover()" disabled>Остановить</button>
          <button class="btn btn-sec" onclick="loadDiscover()">Обновить</button>
          <span class="pill" id="disc-progress">—</span>
        </div>
        <div id="disc-bar-wrap" class="progress-wrap" style="display:none;margin-top:10px"><div class="progress-bar" id="disc-bar"></div></div>
        <div id="disc-results" style="margin-top:12px">
          <div class="empty"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="11" cy="11" r="8"/><path d="m21 21-4.3-4.3"/></svg><b>Кандидаты не загружены</b><span>Нажмите «Искать логгер». Поиск идёт по всей подсети и может занять пару минут.</span></div>
        </div>
        <div class="status-line" id="disc-status"></div>
      </div>
    </div>

    <!-- link-deye -->
    <div id="tab-link-deye" class="tab">
      <form id="formLinkDeye" onsubmit="return saveDeviceConfig(event)">
        <div class="card">
          <div class="card-hdr"><span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/></svg></span>Связь с Deye (транспорт)</span></div>
          <div class="form-section">
            <div class="form-section-title">Подключение</div>
            <div class="form-grid cols-3">
              <div class="fg"><label>Протокол подключения</label>
                <select id="cfg_transport_mode" name="transport_mode">
                  <option value="1">Wi-Fi · Solarman V5 (TCP 8899)</option>
                  <option value="2">RS-485 Modbus RTU (UART)</option>
                  <option value="0">BLE · WiBLE</option>
                </select></div>
              <div class="fg"><label>Скорость RS-485</label>
                <select id="cfg_rs485_baud" name="rs485_baud"><option value="9600">9600</option><option value="19200">19200</option><option value="115200">115200</option></select></div>
              <div class="fg"><label>Modbus Slave ID</label><input id="cfg_modbus_slave_id" name="modbus_slave_id" type="number" value="1"></div>
            </div>
          </div>
          <div class="form-section">
            <div class="form-section-title">Инвертор и опрос</div>
            <div class="form-grid cols-3">
              <div class="fg" style="grid-column:span 2"><label>Модель инвертора</label><select id="cfg_inverter_model" name="inverter_model">
                <optgroup label="Подбор и кандидаты">
                  <option value="legacy_map">Старая карта регистров (кандидат)</option>
                  <option value="sg02lp1_family">Семейство SG02LP1 (кандидат)</option>
                  <option value="unknown_model">Не выбрана / только идентификация</option>
                </optgroup>
                <optgroup label="Однофазные (1P)">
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
                </optgroup>
                <optgroup label="Трёхфазные (3P)">
                  <option value="sg04lp3_eu">SUN-xxK-SG04LP3-EU</option>
                  <option value="sg05lp3_sm2">SUN-xxK-SG05LP3-SM2</option>
                  <option value="sg01hp3_am2">SUN-xxK-SG01HP3-AM2</option>
                  <option value="sg02hp3_am3">SUN-xxK-SG02HP3-AM3</option>
                </optgroup>
              </select></div>
              <div class="fg" data-local="1"><label for="deye-rated-kw">Номинал инвертора, кВт</label><input id="deye-rated-kw" type="number" min="0.5" max="100" step="0.5" inputmode="decimal" placeholder="не задан" onkeydown="if(event.key==='Enter'){event.preventDefault();this.blur();}" onchange="saveRatedKw(this.value)"><div class="hint" id="deye-rated-hint">Пусто — шкала 100 кВт.</div></div>
              <div class="fg"><label>Интервал опроса (сек)</label><input id="cfg_poll_interval_sec" name="poll_interval_sec" type="number" min="1" value="5"></div>
              <div class="fg"><label>Таймаут запроса (мс)</label><input id="cfg_transport_timeout_ms" name="transport_timeout_ms" type="number" min="500" max="10000" value="5000"></div>
            </div>
          </div>
          <div class="actions form-actions">
            <button class="btn" type="submit">Сохранить настройки и перезагрузить</button>
            <button class="btn btn-sec revert-btn" type="button" onclick="revertForm('formLinkDeye')" disabled>Сбросить правки</button>
            <button class="btn btn-sec" type="button" onclick="loadDeviceConfig()">Обновить из платы</button>
          </div>
          <div class="status-line" id="linkDeyeStatus"></div>
        </div>
      </form>
    </div>

    <!-- link-registers -->
    <div id="tab-link-registers" class="tab">
      <div class="card">
        <div class="card-hdr"><span>Сканер регистров инвертора</span><span class="pill" id="scan-state">—</span></div>
        <div class="metric-sub">Только чтение (FC03) по известным диапазонам регистров LP1/LP3 через общий транспорт с поллером. Во время сканирования опрос телеметрии может прерываться. Ошибка одного регистра не останавливает остальные — причина пишется в живой лог.</div>
        <div class="fg" style="margin-bottom:10px">
          <label>Модель инвертора</label>
          <select id="scan-model" onchange="setScanModel()">
            <option value="auto">Авто (из профиля)</option>
            <option value="lp1">LP1 (SUN-12K-SG04LP1/05LP1)</option>
            <option value="lp3">LP3 (SUN-12K-SG04LP3/05LP3)</option>
          </select>
          <div class="hint">Выберите модель для сканирования соответствующих регистров. "Авто" — по текущему профилю инвертора.</div>
        </div>
        <div class="actions" style="margin:12px 0">
          <button class="btn" id="scan-start" onclick="startScan()">▶ Начать сканирование</button>
          <button class="btn btn-danger" id="scan-stop" onclick="stopScan()" disabled>■ Остановить</button>
          <button class="btn btn-sec" id="scan-verify" onclick="verifyScan()" disabled>✓ Повторная проверка</button>
          <a class="btn btn-sec" id="scan-csv" href="/api/diagnostic/scan/export?format=csv">⤓ CSV</a>
          <a class="btn btn-sec" id="scan-json" href="/api/diagnostic/scan/export?format=json">⤓ JSON</a>
        </div>
        <div class="metric-sub" id="scan-progress">—</div>
        <div class="progress-wrap" id="scan-prog-wrap" style="display:none;margin-top:10px"><div class="progress-bar" id="scan-prog-bar"></div></div>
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

    <!-- net-wifi -->
    <div id="tab-net-wifi" class="tab">
      <form id="formNetWifi" onsubmit="return saveDeviceConfig(event)">
        <div class="card">
          <div class="card-hdr"><span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M1.42 9a16 16 0 0 1 21.16 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></svg></span>Сеть Wi-Fi и адресация</span></div>
          <div class="form-grid cols-1">
            <div class="fg"><label>Wi-Fi SSID</label><input id="cfg_wifi_ssid" name="wifi_ssid" type="text" maxlength="32"><div class="hint">Имя вашей домашней сети Wi-Fi. Кнопка «Найти сеть» ниже поможет выбрать.</div></div>
            <div class="fg"><label>Новый пароль Wi-Fi</label><input id="cfg_wifi_password" name="wifi_password" type="password" autocomplete="new-password" placeholder="••••••••"><div class="hint">Оставьте пустым, чтобы сохранить текущий пароль. Пароль в браузер не передаётся.</div></div>
            <div class="fg"><label>Имя устройства</label><input id="cfg_hostname" name="hostname" type="text" maxlength="32"><div class="hint">Имя платы в локальной сети.</div></div>
            <div class="fg"><label>Static IP</label><input id="cfg_static_ip" name="static_ip" type="text" placeholder="192.168.1.50"><div class="hint">Пусто = DHCP: адрес выдаст роутер.</div></div>
            <div class="fg"><label>Шлюз</label><input id="cfg_gateway" name="gateway" type="text" placeholder="192.168.1.1"><div class="hint">Основной шлюз. Обычно это адрес роутера.</div></div>
            <div class="fg"><label>Маска подсети</label><input id="cfg_subnet" name="subnet" type="text" placeholder="255.255.255.0"><div class="hint">Маска подсети, например 255.255.255.0.</div></div>
            <div class="fg"><label>DNS</label><input id="cfg_dns1" name="dns1" type="text" placeholder="1.1.1.1"><div class="hint">DNS-сервер, например 1.1.1.1. Пусто — значение роутера.</div></div>
          </div>
          <div class="actions form-actions">
            <button class="btn" type="submit">Сохранить Wi-Fi и перезагрузить</button>
            <button class="btn btn-sec" type="button" id="wifiScanBtn" onclick="scanWifi()">Найти сеть</button>
            <button class="btn btn-sec revert-btn" type="button" onclick="revertForm('formNetWifi')" disabled>Сбросить правки</button>
            <button class="btn btn-sec" type="button" onclick="loadDeviceConfig()">Обновить из платы</button>
          </div>
          <div class="status-line" id="netWifiStatus"></div>
        </div>
      </form>

          </div>

    <!-- net-ap -->
    <div id="tab-net-ap" class="tab">
<div class="card">
        <div class="card-hdr">
          <span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="2" y="7" width="20" height="14" rx="2"/><path d="M16 3h-1a4 4 0 0 0-4 4v0"/></svg></span>Аварийная точка доступа (AP)</span>
          <span class="pill" id="ap-state">—</span>
        </div>
        <div id="ap-body"><div class="skel skel-line" style="width:60%"></div><div class="skel skel-line" style="width:80%"></div><div class="skel skel-line" style="width:50%"></div></div>
        <div class="notice">Имя сети и пароль заданы прошивкой (`DeyeHub-XXXXXX` / `admin123`). AP поднимается сама при потере домашней сети; кнопка ниже держит её включённой 10 минут.</div>
        <div class="actions" style="margin-top:12px">
          <button class="btn btn-sec btn-sm" onclick="loadApStatus()">Обновить статус AP</button>
          <button class="btn btn-sec btn-sm" onclick="recoverAp()">Включить AP на 10 минут</button>
        </div>
      </div>
    </div>

    <!-- net-mqtt -->
    <div id="tab-net-mqtt" class="tab">
      <form id="formNetMqtt" onsubmit="return saveCloudConfig(event)">
        <div class="card">
          <div class="card-hdr">
            <span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M4 4h16v16H4z"/><path d="M8 8h8v8H8z"/></svg></span>MQTT брокер</span>
            <span class="pill" id="mqtt-state">—</span>
          </div>
          <div class="form-section">
            <div class="form-section-title">Брокер</div>
            <div class="form-grid">
              <div class="fg"><label>Хост брокера</label><input id="mqtt_server" name="mqtt_server" placeholder="broker.example.com"></div>
              <div class="fg"><label>Порт</label><input id="mqtt_port" name="mqtt_port" type="number" placeholder="8883 (TLS) / 1883"></div>
              <div class="fg"><label>TLS</label>
                <select id="mqtt_use_tls" name="mqtt_use_tls"><option value="0">Выключен</option><option value="1">Включён</option></select></div>
              <div class="fg"><label>Client ID (префикс топиков deye/&lt;id&gt;/)</label><input id="mqtt_client_id" name="mqtt_client_id" placeholder="deye-xxxxxx"></div>
            </div>
          </div>
          <div class="form-section">
            <div class="form-section-title">Доступ</div>
            <div class="form-grid">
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
          </div>
          <div class="form-section">
            <div class="form-section-title">MQTT Bridge (deyehub/v1/...)</div>
            <div class="form-grid">
              <div class="fg"><label>Включить dual-topic публикацию</label>
                <label class="switch"><input type="checkbox" id="mqtt_bridge_enabled" name="mqtt_bridge_enabled"><span class="slider"></span></label>
              </div>
              <div class="fg"><label>Device ID для deyehub/v1/ (пусто = Client ID)</label><input id="mqtt_bridge_device_id" name="mqtt_bridge_device_id" placeholder="deye-xxxxxx"></div>
            </div>
            <div class="hint">При включении публикуются оба топика: legacy <code>deye/{client_id}/...</code> и новый <code>deyehub/v1/{bridge_device_id}/...</code></div>
          </div>
          <div class="form-section">
            <div class="form-section-title">TLS</div>
            <div class="fg"><label>CA-сертификат (PEM), если нужен TLS с проверкой</label><textarea id="ca_pem" name="ca_pem" placeholder="-----BEGIN CERTIFICATE-----"></textarea></div>
            <div class="row-between">
              <span>Удалить CA-сертификат</span>
              <label class="switch"><input type="checkbox" id="clear_ca" name="clear_ca"><span class="slider"></span></label>
            </div>
            <div class="metric-sub" id="ca-state" style="margin-top:8px">—</div>
          </div>
          <div class="actions form-actions">
            <button class="btn" type="submit" id="cloudSaveBtn">Сохранить MQTT и перезагрузить</button>
            <button class="btn btn-sec revert-btn" type="button" onclick="revertForm('formNetMqtt')" disabled>Сбросить правки</button>
            <button class="btn btn-sec" type="button" onclick="loadCloud()">Обновить</button>
          </div>
          <div class="status-line" id="cloudStatus"></div>
        </div>
      </form>
    </div>

    <!-- sys-log -->
    <div id="tab-sys-log" class="tab active">
      <div class="card" style="margin-bottom:14px">
        <div class="card-hdr">
          <span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M4 17l6-6-6-6"/><path d="M12 19h8"/></svg></span>Живой лог</span>
          <span class="actions">
            <button class="btn btn-sec btn-sm" id="log-pause-btn" onclick="toggleLogPause(this)">Пауза</button>
            <button class="btn btn-sec btn-sm" onclick="copyLog()">Копировать</button>
            <span class="pill" id="log-count">—</span>
            <button class="btn btn-sec btn-sm" onclick="loadLog()">Обновить</button>
            <button class="btn btn-sec btn-sm" onclick="clearLogView()">Очистить</button>
          </span>
        </div>
        <div class="log-toolbar">
          <input class="log-search" type="search" id="log-search" placeholder="Поиск в логе…" oninput="renderLog()">
        </div>
        <div class="filter-bar">
          <button class="f-btn active" data-f="ALL" onclick="setLogFilter('ALL', this)">ALL <span class="f-count" id="fc-ALL"></span></button>
          <button class="f-btn" data-f="MODBUS" onclick="setLogFilter('MODBUS', this)">MODBUS <span class="f-count" id="fc-MODBUS"></span></button>
          <button class="f-btn" data-f="MQTT" onclick="setLogFilter('MQTT', this)">MQTT <span class="f-count" id="fc-MQTT"></span></button>
          <button class="f-btn" data-f="ERR" onclick="setLogFilter('ERR', this)">ERR <span class="f-count" id="fc-ERR"></span></button>
        </div>
        <div class="console" id="log-box"></div>
        <button class="btn btn-sec btn-sm log-down" id="log-down" onclick="scrollLogBottom()">Вниз ↓</button>
      </div>
    </div>

    <!-- sys-qr -->
    <div id="tab-sys-qr" class="tab">
      <div class="card">
        <div class="card-hdr"><span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="7" height="7"/><rect x="14" y="3" width="7" height="7"/><rect x="3" y="14" width="7" height="7"/><rect x="14" y="14" width="3" height="3"/><rect x="18" y="14" width="3" height="3"/><rect x="14" y="18" width="3" height="3"/><rect x="18" y="18" width="3" height="3"/></svg></span>MQTT топики и QR для приложения</span></div>
        <div class="topic-list" id="topic-list">—</div>
        <div class="qr-box" style="margin-top:14px">
          <div id="qr-canvas"></div>
          <div style="flex:1;min-width:160px">
            <div class="notice" id="connection">Проверка…</div>
            <div class="actions" style="margin-top:10px">
              <button class="btn btn-sec" type="button" id="qrBtn" onclick="showQr()">Сформировать QR</button>
              <button class="btn btn-sec" type="button" onclick="hideQr()">Скрыть QR</button>
            </div>
            <div class="status-line" id="qrStatus"></div>
            <div class="actions" style="margin-top:14px">
              <button class="btn btn-sec btn-sm" onclick="exportConfig()">Скачать конфиг JSON</button>
              <label class="btn btn-sec btn-sm" style="cursor:pointer">Восстановить JSON<input type="file" accept=".json" style="display:none" onchange="importConfig(this)"></label>
              <a class="btn btn-sec btn-sm" href="/status" target="_blank" rel="noopener">Полный /status</a>
              <button class="btn btn-sec btn-sm" onclick="exportCaCert()">Экспорт CA сертификата</button>
            </div>
          </div>
        </div>
      </div>
    </div>

    <!-- sys-service -->
    <div id="tab-sys-service" class="tab">
      <div class="grid-2">
        <div class="card">
          <div class="card-hdr">
            <span class="card-title"><span class="cico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"/><polyline points="17 8 12 3 7 8"/><line x1="12" y1="3" x2="12" y2="15"/></svg></span>Прошивка (OTA)</span>
            <span class="pill" id="ota-state">—</span>
          </div>
          <div class="metric-line"><span>Активный раздел</span><b id="ota-running">—</b></div>
          <div class="metric-line"><span>Другой раздел</span><b id="ota-next">—</b></div>
          <div class="metric-line"><span>Версия</span><b id="ota-ver">—</b></div>
          <div class="metric-line"><span>Свободно под прошивку</span><b id="ota-free">—</b></div>
          <div class="fg" style="margin-top:12px"><label>Файл прошивки (.bin)</label><input type="file" id="ota-file" accept=".bin"></div>
          <button class="btn" id="ota-btn" type="button" onclick="uploadOta()"><span id="ota-btn-text">Загрузить и прошить</span></button>
          <div class="progress-wrap" id="ota-prog-wrap" style="display:none;margin-top:10px"><div class="progress-bar" id="ota-prog-bar"></div></div>
          <div class="status-line" id="ota-status-line"></div>
          <div class="actions" style="margin-top:10px">
            <button class="btn btn-danger btn-sm" id="ota-switch" onclick="switchSlot()" disabled>Загрузиться с другого раздела</button>
            <button class="btn btn-sec btn-sm" onclick="rebootDevice()">Перезагрузить плату</button>
          </div>
        </div>

      </div>
    </div>
  </div>
</div>
</div>

<div class="toast" id="toast"></div>

<div class="overlay" id="reboot-overlay">
  <div class="overlay-card">
    <div class="spin"></div>
    <div style="font-weight:600;margin-bottom:4px">Плата перезагружается…</div>
    <div class="notice" id="reboot-overlay-text">Ждём восстановления связи</div>
  </div>
</div>

<div class="modal-backdrop" id="modal-backdrop">
  <div class="modal" id="modal">
    <h3 id="modal-title">Подтверждение</h3>
    <p id="modal-text"></p>
    <div id="modal-body"></div>
    <div class="actions">
      <button class="btn btn-sec" type="button" id="modal-cancel">Отмена</button>
      <button class="btn" type="button" id="modal-ok">ОК</button>
    </div>
  </div>
</div>

<div class="bottom-nav" id="bottom-nav">
  <button data-sec="overview" onclick="openSection('overview')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="7" height="9" rx="1"/><rect x="14" y="3" width="7" height="5" rx="1"/><rect x="14" y="12" width="7" height="9" rx="1"/><rect x="3" y="16" width="7" height="5" rx="1"/></svg>Обзор</button>
  <button data-sec="link" onclick="openSection('link')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/></svg>Шлюз</button>
  <button data-sec="net" onclick="openSection('net')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M1.42 9a16 16 0 0 1 21.16 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></svg>Сеть</button>
  <button data-sec="sys" onclick="openSection('sys')"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82"/></svg>Система</button>
</div>

<div class="savebar" id="savebar">
  <span class="note" id="savebar-note">Правок нет</span>
  <button class="btn" id="savebar-btn" type="button">Сохранить</button>
</div>

<script src="/qrcode.js"></script>
<script>
const $ = id => document.getElementById(id);
let statusData = null, otaData = null, cloudSt = null, settingsTimer = null, scanPoll = null, lastLogKey = '', discoverTimer = null;
let activeTab = 'overview', logPaused = false, logStick = true, logLines = [], logFilter = 'ALL';
const formBaselines = {};
const sectionTabs = { overview: ['overview', 'overview-state', 'overview-history'], link: ['link-search', 'link-deye', 'link-registers'], net: ['net-wifi', 'net-ap', 'net-mqtt'], sys: ['sys-log', 'sys-qr', 'sys-service'] };
const sectionDefault = { overview: 'overview', link: 'link-search', net: 'net-wifi', sys: 'sys-log' };
const sectionOf = {};
Object.keys(sectionTabs).forEach(sec => sectionTabs[sec].forEach(t => sectionOf[t] = sec));
const saveForms = {
  'link-search': { form: 'formLinkManual', label: 'Сохранить вручную' },
  'link-deye': { form: 'formLinkDeye', label: 'Сохранить и перезагрузить' },
  'net-wifi': { form: 'formNetWifi', label: 'Сохранить Wi-Fi' },
  'net-mqtt': { form: 'formNetMqtt', label: 'Сохранить MQTT' }
};
const tabTitles = {
  'overview': ['Обзор', 'Текущие данные инвертора'],
  'overview-state': ['Обзор · Состояние устройства', 'Данные солнца, АКБ и инвертора'],
  'overview-history': ['Обзор · История мощности', 'График мощности'],
  'link-search': ['Шлюз · Логгер', 'Поиск и адрес логгера'],
  'link-deye': ['Шлюз · Связь с Deye', 'Транспорт и опрос'],
  'link-registers': ['Шлюз · Регистры', 'Сканер регистров инвертора'],
  'net-wifi': ['Сеть · Wi-Fi и адресация', 'Домашняя сеть и IP-адресация'],
  'net-ap': ['Сеть · Аварийная AP', 'Точка доступа при потере сети'],
  'net-mqtt': ['Сеть · MQTT', 'Брокер и TLS'],
  'sys-log': ['Система · Живой лог', 'Лог работы платы'],
  'sys-qr': ['Система · QR-конфиг', 'Топики и QR'],
  'sys-service': ['Система · Обслуживание', 'OTA и память']
};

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

async function forceRead() {
  try {
    const r = await post('/api/force-read');
    if (r.success) {
      toast('Запрос на чтение отправлен', 'ok');
      // Refresh overview after a short delay
      setTimeout(() => refreshOverview(), 2000);
    } else {
      toast('Ошибка: ' + (r.message || 'неизвестная'), 'err');
    }
  } catch (e) {
    toast('Ошибка принудительного чтения: ' + e.message, 'err');
  }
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
function toast(msg, type) {
  const t = $('toast'); t.textContent = msg; t.className = 'toast show' + (type ? ' ' + type : '');
  clearTimeout(t._t); t._t = setTimeout(() => t.classList.remove('show'), 2400);
}
function num(v, d) { return (v === null || v === undefined || v === '' || isNaN(Number(v)) ? '—' : Number(v).toFixed(d === undefined ? 0 : d)); }
function fmtW(v) { return num(v, 0) + (num(v,0) === '—' ? '' : ' Вт'); }
function fmtV(v) { return num(v, 1) + (num(v,1) === '—' ? '' : ' В'); }
function setText(id, txt) { const e = $(id); if (e) e.textContent = txt; }
function setPill(id, txt, cls) { const e = $(id); if (!e) return; e.textContent = txt; e.className = 'pill ' + (cls || ''); }

/* ---- menu ---- */
function switchTab(id, btn) {
  document.querySelectorAll('.tab').forEach(t => t.classList.toggle('active', t.id === 'tab-' + id));
  document.querySelectorAll('.nav-btn').forEach(b => b.classList.toggle('active', b.dataset.tab === id));
  const tt = tabTitles[id] || [id, ''];
  setText('page-title', tt[0]); setText('page-sub', tt[1]);
  closeMenu();
  if (location.hash !== '#' + id) history.replaceState(null, '', '#' + id);
  const sec = sectionOf[id] || 'overview';
  document.querySelectorAll('#bottom-nav button').forEach(b => b.classList.toggle('active', b.dataset.sec === sec));
  // subnav
  const sub = $('subnav');
  const tabs = sectionTabs[sec] || [];
  if (tabs.length > 1) {
    sub.innerHTML = tabs.map(t => '<button class="' + (t === id ? 'active' : '') + '" onclick="switchTab(\'' + t + '\', this)">' + esc(tabTitles[t][0].split(' · ').pop()) + '</button>').join('');
    sub.style.display = '';
  } else { sub.innerHTML = ''; sub.style.display = 'none'; }
  // auto-open active group in sidebar
  ['overview','link','net','sys'].forEach(g => {
    const subm = $('submenu-' + g), grp = $('nav-' + g + '-group');
    const open = (sec === g);
    if (subm) subm.classList.toggle('closed', !open);
    if (grp) grp.classList.toggle('closed', !open);
  });
  activeTab = id;
  // data loads
  if (id === 'overview' || id === 'overview-state' || id === 'overview-history') { refreshAll(true); refreshOverview(); }
  if (id === 'link-search') { loadDeviceConfig(); loadDiscover(); }
  if (id === 'link-deye') loadDeviceConfig();
  if (id === 'link-registers') pollScan();
  if (id === 'net-wifi') loadDeviceConfig();
  if (id === 'net-ap') loadApStatus();
  if (id === 'net-mqtt') loadCloud();
  if (discoverTimer) { clearInterval(discoverTimer); discoverTimer = null; }
  if (scanPoll) { clearInterval(scanPoll); scanPoll = null; }
  if (id === 'link-search') discoverTimer = setInterval(() => { loadDiscover(); }, 3000);
  if (id === 'sys-log') loadLog();
  if (id === 'sys-qr') { refreshCloudStatus(); loadQrTopics(); }
  if (id === 'sys-service') loadOta();
  updateSavebar();
}
function openTab(id) { const btn = document.querySelector('.nav-btn[data-tab="' + id + '"]'); switchTab(id, btn); }
function openSection(sec) { switchTab(sectionDefault[sec], null); }
function toggleMenu() { $('sidebar').classList.toggle('open'); $('scrim').classList.toggle('show'); }
function closeMenu() { $('sidebar').classList.remove('open'); $('scrim').classList.remove('show'); }
function toggleGroup(g) {
  const sub = $('submenu-' + g), btn = $('nav-' + g + '-group');
  if (sub) sub.classList.toggle('closed'); if (btn) btn.classList.toggle('closed');
}

/* ---- status ---- */
function applyStatus(s) {
  statusData = s;
  setText('sidever', s.fw_version || '—');
  setText('sideip', s.ip || '—');
  $('dot-deye').className = 'dot ' + (s.transport_connected ? 'ok' : '');
  setText('st-deye', s.transport_connected ? (s.transport_name || 'OK') : 'нет');
  $('dot-wifi').className = 'dot ' + (s.wifi_connected ? 'ok' : '');
  setText('st-wifi', s.wifi_connected ? ((s.rssi === undefined || s.rssi === null) ? '—' : s.rssi + ' dBm') : 'нет');
  const up = Number(s.uptime);
  setText('st-uptime', isFinite(up) ? 'Аптайм ' + (up >= 3600 ? Math.floor(up / 3600) + ' ч ' + Math.floor((up % 3600) / 60) + ' мин' : Math.floor(up / 60) + ' мин') : 'Аптайм —');
  setText('st-part', ((s.partition_name || '') + (s.partition ? ' (' + s.partition + ')' : '')).trim() || '—');
}
async function refreshAll(manual) {
  try {
    const s = await get('/status');
    applyStatus(s);
    if (String(activeTab).indexOf('overview') === 0) refreshOverview();
  } catch (e) {
    setText('st-deye', '—'); setText('st-wifi', '—');
    if (manual) toast('Нет связи с платой', 'err');
  }
}
function renderCloudStatus(s) {
  cloudSt = s;
  $('dot-mqtt').className = 'dot ' + (s.mqtt_connected ? 'ok' : '');
  setText('st-mqtt', s.mqtt_connected ? 'OK' : (s.wifi_connected ? 'нет связи' : 'нет'));
  setPill('mqtt-state', s.mqtt_connected ? 'Подключён' : 'Не подключён', s.mqtt_connected ? 'ok' : 'warn');
  setText('connection', 'Wi-Fi: ' + (s.wifi_connected ? 'подключён' : 'нет') + ' · MQTT: ' + (s.mqtt_connected ? 'подключён' : 'нет') + ' · TLS: ' + (s.tls_enabled ? 'да' : 'нет'));
  const b = $('qrBtn'); if (b) b.disabled = !s.mqtt_connected;
}
async function refreshCloudStatus() {
  try { renderCloudStatus(await get('/api/cloud/status')); } catch (_) { $('dot-mqtt').className = 'dot'; setText('st-mqtt', '—'); }
}
async function loadQrTopics() {
  try {
    const s = await get('/status');
    const id = (s.device_id || 'DEVICE_ID').trim();
    $('topic-list').textContent =
      'Телеметрия (subscribe):\n  deye/' + id + '/telemetry\n  deye/' + id + '/status\n  deye/' + id + '/settings\n\n' +
      'Управление (publish):\n  deye/' + id + '/cmd\n  deye/' + id + '/config\n  deye/' + id + '/cmd_ack';
  } catch (_) {}
}

/* ---- overview ---- */
const DEYE_RATED_KEY = 'deyeRatedKw';
function deyeRatedW() {
  let v = NaN;
  try { v = parseFloat(localStorage.getItem(DEYE_RATED_KEY) || ''); } catch (_) {}
  return (isFinite(v) && v > 0) ? v * 1000 : 100000;
}
function deyeRatedHint() {
  const kw = deyeRatedW() / 1000;
  setText('deye-rated-hint', 'Шкала дуг: ' + kw + ' кВт.');
}
function initRatedKw() {
  const inp = document.getElementById('deye-rated-kw'); if (!inp) return;
  try { inp.value = localStorage.getItem(DEYE_RATED_KEY) || ''; } catch (_) {}
  deyeRatedHint();
}
function saveRatedKw(val) {
  const v = parseFloat(String(val).replace(',', '.'));
  const ok = isFinite(v) && v > 0;
  try {
    if (ok) localStorage.setItem(DEYE_RATED_KEY, String(Math.min(100, v)));
    else localStorage.removeItem(DEYE_RATED_KEY);
  } catch (_) {}
  const inp = document.getElementById('deye-rated-kw');
  if (inp) inp.value = ok ? String(Math.min(100, v)) : '';
  deyeRatedHint();
  refreshOverview();
}
function deyeClock() {
  const el = document.getElementById('deye-clock'); if (!el) return;
  const d = new Date();
  const wd = d.toLocaleDateString('ru-RU', { weekday: 'short' });
  el.textContent = d.toLocaleDateString('ru-RU') + ' ' + d.toTimeString().slice(0,5) + ' · ' + wd;
}
async function refreshOverview() {
  try {
    const [l, s, h] = await Promise.all([get('/api/live'), get('/status'), get('/api/history?points=120')]);
    applyStatus(s);
    const f = (l && l.fields) ? l.fields : {};
    const pv = Number(f.pv_power), grid = Number(f.grid_power), bat = Number(f.battery_power), load = Number(f.load_power);
    setText('deye-pv', fmtW(f.pv_power));
    setText('deye-grid', fmtW(f.grid_power));
    setText('deye-bat', num(f.battery_soc) + (num(f.battery_soc) === '—' ? '' : '%'));
    setText('deye-load', fmtW(f.load_power));
    setText('deye-status', f.inverter_status || (s.transport_connected ? 'Связь есть' : 'Нет связи'));
    const setCirc=(id,val,max)=>{const el=document.getElementById(id); if(!el) return; const v=Number(val); const pct=isNaN(v)?0:Math.max(0,Math.min(100,(Math.abs(v)/max)*100)); el.style.strokeDashoffset=100-pct;el.style.strokeOpacity=pct>0?1:0;};
    // Rated inverter power is not in /api/live. Use the user setting (kW), or 100 kW by default.
    const deyeMax = deyeRatedW();
    setCirc('gauge-pv', f.pv_power, deyeMax);
    setCirc('gauge-grid', f.grid_power, deyeMax);
    setCirc('gauge-bat', f.battery_soc, 100);
    setCirc('gauge-load', f.load_power, deyeMax);
    // Flow arrows: battery and grid reverse on negative power (charge / export).
    const setFlow=(id,arr,v,rev)=>{const el=document.getElementById(id); if(!el) return; el.removeAttribute('marker-start'); el.removeAttribute('marker-end'); const n=Number(v); const on=!isNaN(n)&&Math.abs(n)>20; const back=rev&&n<0; el.style.opacity=on?1:0.3; el.classList.toggle('rev',on&&back); el.setAttribute(back?'marker-start':'marker-end','url(#'+arr+')');};
    setFlow('flow-pv','arrPv',f.pv_power,false);
    setFlow('flow-bat','arrBat',f.battery_power,true);
    setFlow('flow-grid','arrGrid',f.grid_power,true);
    setFlow('flow-load','arrLoad',f.load_power,false);
    setText('m-pv-w', fmtW(f.pv_power));
    setText('m-pv1', fmtW(f.pv1_power));
    setText('m-pv2', fmtW(f.pv2_power));
    setText('m-pv3', fmtW(f.pv3_power));
    setText('m-bat-soc', num(f.battery_soc) + (num(f.battery_soc) === '—' ? '' : ' %'));
    setText('m-bat-temp', num(f.battery_temperature, 1) + (num(f.battery_temperature, 1) === '—' ? '' : ' °C'));
    setText('m-bat-v', fmtV(f.battery_voltage));
    setText('m-bat-a', num(f.battery_current, 1) + (num(f.battery_current, 1) === '—' ? '' : ' А'));
    setText('m-grid-w', fmtW(f.grid_power));
    setText('m-load-w', fmtW(f.load_power));
    setText('ov-state', f.inverter_status || '—');
    setText('ov-serial', f.serial_number || s.inverter_serial || '—');
    setText('ov-logger', s.logger_sn ? String(s.logger_sn) : '—');
    setText('ov-fw', s.fw_version || '—');
    setText('ov-transport', (s.transport_name || '—') + (s.transport_connected ? ' · подключён' : ' · нет связи'));
    setText('ov-ip', s.ip || '—');
    setText('ov-age', (l.age_ms === -1 || l.age_ms < 0) ? 'Нет данных' : (Math.round(l.age_ms / 1000) + ' сек'));
    const fmtKwh = v => (num(v, 2) === '—' ? '—' : num(v, 2) + ' кВт·ч');
    setText('ov-pv-day', fmtKwh(f.pv_energy_today));
    setText('ov-grid-day', fmtKwh(f.grid_energy_today));
    setText('ov-load-day', fmtKwh(f.load_energy_today));
    setPill('fresh-state', l.stale ? 'Данные устарели' : 'Данные свежие', l.stale ? 'warn' : 'ok');
    setPill('ov-fresh', l.stale ? 'Устарели' : 'Свежие', l.stale ? 'warn' : 'ok');
    drawHistory(h);
  } catch (e) { setPill('fresh-state', 'Ошибка связи', 'bad'); }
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
    ctx.fillStyle = '#6b7a92'; ctx.font = '13px system-ui'; ctx.fillText('История накопится после нескольких минут работы', 12, 32); return;
  }
  const series = [{i:1,color:'#f5b544'},{i:2,color:'#a78bfa'},{i:3,color:'#60a5fa'},{i:4,color:'#34d399'}];
  let max = 1;
  pts.forEach(p => series.forEach(z => { const v = p[z.i]; if (v !== null && v !== undefined && isFinite(Number(v))) max = Math.max(max, Math.abs(Number(v))); }));
  const left = 10, right = w - 10, top = 10, bottom = hh - 14;
  ctx.strokeStyle = 'rgba(148,163,184,.18)'; ctx.lineWidth = 1;
  for (let n = 0; n < 4; n++) { const y = top + (bottom - top) * n / 3; ctx.beginPath(); ctx.moveTo(left, y); ctx.lineTo(right, y); ctx.stroke(); }
  ctx.fillStyle = '#6b7a92'; ctx.font = '10px system-ui'; ctx.fillText(Math.round(max) + ' Вт', left + 2, top + 10);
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

/* ---- dirty tracking ---- */
function fieldValue(el) { return el.type === 'checkbox' ? (el.checked ? '1' : '') : el.value; }
function captureBaseline(form) {
  const b = {};
  form.querySelectorAll('input,select,textarea').forEach(el => {
    if (el.closest('[data-local]')) return;
    const k = el.name || el.id; if (k) b[k] = fieldValue(el);
  });
  formBaselines[form.id] = b;
  markDirty(form);
}
function markDirty(form) {
  const b = formBaselines[form.id] || {};
  form.querySelectorAll('.fg').forEach(fg => {
    const el = fg.querySelector('input,select,textarea'); if (!el) return;
    const k = el.name || el.id; if (!k || b[k] === undefined) return;
    fg.classList.toggle('dirty', fieldValue(el) !== b[k]);
  });
  form.querySelectorAll('.row-between').forEach(row => {
    const cb = row.querySelector('input[type="checkbox"]'); if (!cb) return;
    const k = cb.name || cb.id; if (!k || b[k] === undefined) return;
    row.classList.toggle('dirty-row', fieldValue(cb) !== b[k]);
  });
  const any = !!form.querySelector('.fg.dirty, .row-between.dirty-row');
  form.dataset.dirty = any ? '1' : '';
  const rb = form.querySelector('.revert-btn'); if (rb) rb.disabled = !any;
  updateSavebar();
}
function revertForm(id) {
  const form = $(id); const b = formBaselines[id] || {};
  form.querySelectorAll('input,select,textarea').forEach(el => {
    const k = el.name || el.id; if (!k || b[k] === undefined) return;
    if (el.type === 'checkbox') el.checked = (b[k] === '1');
    else el.value = b[k];
  });
  markDirty(form);
}
document.addEventListener('input', e => { const f = e.target && e.target.closest && e.target.closest('form'); if (f && f.id && formBaselines[f.id]) markDirty(f); });
document.addEventListener('change', e => { const f = e.target && e.target.closest && e.target.closest('form'); if (f && f.id && formBaselines[f.id]) markDirty(f); });

/* ---- savebar ---- */
function updateSavebar() {
  const map = saveForms[activeTab];
  const bar = $('savebar');
  if (!map) { bar.classList.remove('show'); return; }
  bar.classList.add('show');
  const btn = $('savebar-btn');
  btn.setAttribute('form', map.form);
  btn.textContent = map.label;
  const form = $(map.form);
  const dirty = form && form.dataset.dirty === '1';
  const note = $('savebar-note');
  note.textContent = dirty ? 'Есть несохранённые правки' : 'Правок нет';
  note.classList.toggle('dirty', !!dirty);
  btn.disabled = !!(form && form.querySelector('[type="submit"]') && form.querySelector('[type="submit"]').disabled);
}
$('savebar-btn').addEventListener('click', () => {
  const map = saveForms[activeTab]; if (!map) return;
  const form = $(map.form); const sb = form && form.querySelector('[type="submit"]');
  if (sb && sb.disabled) return;
  if (form) form.requestSubmit();
});

/* ---- modals ---- */
let modalResolver = null;
function openModal(title, text, bodyHtml, okLabel, danger) {
  return new Promise(resolve => {
    modalResolver = resolve;
    $('modal-title').textContent = title || 'Подтверждение';
    $('modal-text').textContent = text || '';
    $('modal-body').innerHTML = bodyHtml || '';
    const ok = $('modal-ok'); ok.textContent = okLabel || 'ОК';
    ok.className = 'btn' + (danger ? ' btn-danger' : '');
    $('modal-backdrop').classList.add('show');
  });
}
function closeModal(result) {
  $('modal-backdrop').classList.remove('show');
  if (modalResolver) { modalResolver(result); modalResolver = null; }
}
$('modal-cancel').addEventListener('click', () => closeModal(false));
$('modal-ok').addEventListener('click', () => closeModal(true));
$('modal-backdrop').addEventListener('click', e => { if (e.target === $('modal-backdrop')) closeModal(false); });
async function askConfirm(title, text) { return !!(await openModal(title, text, '', 'Подтвердить', true)); }
async function pickWifi(nets) {
  let html = '<div style="max-height:260px;overflow-y:auto">';
  if (!nets.length) html += '<div class="empty"><b>Сети не найдены</b><span>Проверьте Wi-Fi на плате.</span></div>';
  nets.forEach((n, i) => {
    const rssi = Number(n.rssi);
    const bars = rssi >= -50 ? 4 : rssi >= -60 ? 3 : rssi >= -70 ? 2 : 1;
    const dots = [1,2,3,4].map(b => '<i' + (b <= bars ? ' class="on"' : '') + '></i>').join('');
    html += '<div class="wifi-item" data-i="' + i + '"><div><b>' + esc(n.ssid) + '</b><br><small>' + rssi + ' dBm</small></div><div class="wifi-signal">' + dots + '</div></div>';
  });
  html += '</div><div class="fg" style="margin-top:10px"><label>Или введите SSID вручную</label><input id="manual-ssid" type="text" placeholder="SSID"></div>';
  const chosen = await openModal('Выберите сеть Wi-Fi', 'Нажмите на сеть или введите имя вручную.', html, 'Выбрать', false);
  if (!chosen) return null;
  const manual = $('manual-ssid');
  if (manual && manual.value.trim()) return manual.value.trim();
  const active = document.querySelector('.wifi-item.selected');
  if (active) {
    const i = Number(active.getAttribute('data-i'));
    return nets[i] ? nets[i].ssid : null;
  }
  return null;
}
document.addEventListener('click', e => {
  const el = e.target.closest && e.target.closest('.wifi-item');
  if (!el) return;
  document.querySelectorAll('.wifi-item').forEach(x => x.classList.remove('selected'));
  el.classList.add('selected');
  const inp = $('manual-ssid'); if (inp) inp.value = '';
});

/* ---- overview load helpers ---- */
function waitBack() {
  const ov = $('reboot-overlay'); ov.classList.add('show');
  setText('reboot-overlay-text', 'Ждём восстановления связи…');
  let n = 0;
  const t = setInterval(async () => {
    n++;
    try { await get('/status'); clearInterval(t); ov.classList.remove('show'); toast('Связь восстановлена', 'ok'); refreshAll(); }
    catch (_) { if (n > 30) { clearInterval(t); ov.classList.remove('show'); toast('Плата не ответила, обновите страницу', 'err'); } }
  }, 2000);
}

/* ---- device config ---- */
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
    ['formLinkManual','formLinkDeye','formNetWifi'].forEach(id => { const f = $(id); if (f) captureBaseline(f); });
  } catch (e) {
    setText('linkManualStatus', 'Ошибка загрузки: ' + e.message);
    setText('linkDeyeStatus', 'Ошибка загрузки: ' + e.message);
    setText('netWifiStatus', 'Ошибка загрузки: ' + e.message);
  }
}
async function scanWifi() {
  const btn = $('wifiScanBtn'); if (btn) btn.disabled = true;
  try {
    const list = await get('/scan');
    const nets = (Array.isArray(list) ? list : []).filter(x => x && x.ssid).slice(0, 20);
    const ssid = await pickWifi(nets);
    if (ssid) { $('cfg_wifi_ssid').value = ssid; const f = $('formNetWifi'); if (f) markDirty(f); }
  } catch (e) { toast('Сканирование недоступно', 'err'); }
  finally { if (btn) btn.disabled = false; }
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
  updateSavebar();
}

/* ---- шлюз: сканер регистров ---- */
let scanData = null;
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
  } catch (e) { setText('scan-progress', 'Ошибка: ' + (/NetworkError|Failed to fetch/i.test(e.message) ? 'плата временно недоступна, обновится автоматически' : e.message)); }
}
function setScanModel() {
  const model = $('scan-model').value;
  // Store selected model for scan start
  window.scanModel = model;
}

async function startScan() {
  $('scan-start').disabled = true; $('scan-stop').disabled = false;
  const model = $('scan-model').value;
  try { 
    await post('/api/diagnostic/scan/start', {model: model}); 
    pollScan(); 
  }
  catch (e) {
    // Keep the reason visible: polling here would overwrite it with 0/0.
    setText('scan-progress', 'Ошибка старта: ' + e.message);
    setPill('scan-state', 'Ошибка старта', 'bad');
    toast('Скан не запустился: ' + e.message, 'err');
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
    toast('Проверка не запустилась: ' + e.message, 'err');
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

/* ---- discover ---- */
async function startDiscover() {
  try {
    const snEl = $('cfg_inverter_sn');
    const sn = snEl ? snEl.value.trim() : '';
    await post('/api/discover', sn ? {logger_sn: sn} : {});
    toast('Поиск логгера запущен', 'ok');
    if (!discoverTimer) discoverTimer = setInterval(() => { loadDiscover(); }, 3000);
    loadDiscover();
  } catch (e) { toast('Поиск не запущен: ' + e.message, 'err'); }
}
async function cancelDiscover() {
  try { await post('/api/discover/cancel'); toast('Остановка поиска запрошена', 'ok'); loadDiscover(); }
  catch (e) { toast('Ошибка остановки: ' + e.message, 'err'); }
}
function protoText(c) {
  if (c.tcp === 'tcp80') return 'Веб-интерфейс · TCP 80';
  if (c.v5 === 'raw502_ok') return 'Modbus TCP 502 · FC03 OK';
  const port = c.tcp === 'udp48899' ? 'UDP 48899' : 'TCP ' + (c.port || 8899);
  if (c.v5 === 'ok') return port + ' · Solarman V5';
  if (c.v5 && c.v5 !== 'not_tried') return port + ' · V5 ' + c.v5;
  return port;
}
async function loadDiscover() {
  try {
    const d = await get('/api/discover/all');
    const running = !!(d.started_s_ago > 0 || (d.total > 0 && d.scanned < d.total));
    const verifying = running && d.total > 0 && d.scanned >= d.total;
    setPill('disc-state', running ? (verifying ? 'Верификация' : 'Идёт поиск') : (d.result || d.state || '—'), running ? 'warn' : (d.result === 'found' ? 'ok' : ''));
    setPill('disc-progress', d.total ? (d.scanned + ' / ' + d.total) : '—', '');
    const bs = $('disc-start'), bc = $('disc-cancel');
    if (bs) bs.disabled = running; if (bc) bc.disabled = !running;
    const wrap = $('disc-bar-wrap'), bar = $('disc-bar');
    if (wrap && bar) {
      if (d.total > 0) { wrap.style.display = 'block'; bar.style.width = Math.round((d.scanned / d.total) * 100) + '%'; }
      else { wrap.style.display = 'none'; }
    }
    const list = Array.isArray(d.candidates) ? d.candidates : [];
    const cfgSnEl = $('cfg_inverter_sn');
    const cfgSn = cfgSnEl ? cfgSnEl.value.trim() : '';
    if (!list.length) {
      $('disc-results').innerHTML = '<div class="empty"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="11" cy="11" r="8"/><path d="m21 21-4.3-4.3"/></svg><b>Кандидаты не найдены</b><span>' + esc(d.last_error || 'Нажмите «Искать логгер». Поиск идёт по всей подсети и может занять пару минут.') + '</span></div>';
    } else {
      $('disc-results').innerHTML = '<div class="cand-list" style="gap:6px">' + list.map(c => {
        const proto = protoText(c);
        const pillCls = (c.v5 === 'ok' || c.v5 === 'raw502_ok') ? 'ok' : 'warn';
        const snWarn = (cfgSn && c.sn && String(c.sn) !== cfgSn) ? ' ⚠ конфиг: ' + esc(cfgSn) : '';
        const err = c.error ? ' <span style="color:var(--bad)" title="' + esc(c.error) + '">' + esc(c.error.length > 42 ? c.error.slice(0, 42) + '…' : c.error) + '</span>' : '';
        return '<div class="cand" style="display:flex;align-items:center;gap:8px;flex-wrap:wrap;padding:7px 10px">' +
          '<b class="cand-ip" style="font-size:.92rem">' + esc(c.ip) + '</b>' +
          '<span class="pill ' + pillCls + '">' + esc(proto) + '</span>' +
          '<span style="font-size:.78rem;color:var(--dim)">SN логг.: <b style="color:var(--text)">' + (c.sn ? esc(String(c.sn)) + snWarn : '—') + '</b> · SN инв.: <b style="color:var(--text)">' + esc(c.inverter_serial || '—') + '</b> · MAC: ' + esc(c.mac || '—') + err + '</span>' +
          '<span style="margin-left:auto;display:flex;gap:6px">' +
          (c.port80 ? '<a class="btn btn-sec btn-sm" href="http://' + esc(c.ip) + ':80/" target="_blank" rel="noopener">Веб-страница</a>' : '') +
          '<button class="btn btn-sec btn-sm" type="button" onclick="applyCandidate(\'' + esc(String(c.ip)).replace(/'/g,'') + '\',\'' + esc(String(c.sn || '')).replace(/'/g,'') + '\')">Применить</button>' +
          '</span></div>';
      }).join('') + '</div>';
    }
    setText('disc-status', d.last_error ? 'Последняя ошибка: ' + d.last_error : '');
  } catch (e) { setText('disc-status', 'Ошибка статуса: ' + (/NetworkError|Failed to fetch/i.test(e.message) ? 'плата временно недоступна (идёт поиск), обновится автоматически' : e.message)); }
}
async function applyCandidate(ip, sn) {
  const fd = new URLSearchParams(); fd.set('inverter_ip', ip); fd.set('inverter_sn', sn || '0'); fd.set('full_config', '1');
  try {
    await postSave(fd.toString());
    toast('Логгер применён: ' + ip + ', плата перезагружается…', 'ok');
    const ipEl = $('cfg_inverter_ip'), snEl = $('cfg_inverter_sn');
    if (ipEl) ipEl.value = ip; if (snEl) snEl.value = sn || '';
    waitBack();
  } catch (e) { toast('Не удалось применить: ' + e.message, 'err'); }
}

/* ---- AP ---- */
async function loadApStatus() {
  const body = $('ap-body');
  if (body) body.innerHTML = '<div class="skel skel-line" style="width:60%"></div><div class="skel skel-line" style="width:80%"></div>';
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
    body.innerHTML = rows.map(r => '<div class="metric-line"><span>' + esc(r[0]) + '</span><b>' + esc(String(r[1])) + '</b></div>').join('');
    setPill('ap-state', d.active ? 'AP активна' : 'AP выключена', d.active ? 'ok' : '');
  } catch (e) {
    setPill('ap-state', 'Ошибка', 'bad');
    body.innerHTML = '<div class="metric-line"><span>Не удалось загрузить статус AP</span><b>' + esc(e.message) + '</b></div>';
  }
}
async function recoverAp() {
  try { await post('/api/ap/recover'); toast('Точка доступа останется включённой 10 минут', 'ok'); setTimeout(loadApStatus, 1000); }
  catch (e) { toast('Ошибка: ' + e.message, 'err'); }
}

/* ---- MQTT ---- */
async function loadCloud() {
  try {
    const [c, s] = await Promise.all([get('/api/cloud/config'), get('/api/cloud/status')]);
    const set = (id, v) => { const e = $(id); if (e) e.value = (v === null || v === undefined) ? '' : v; };
    set('mqtt_server', c.mqtt_server); set('mqtt_port', c.mqtt_port);
    set('mqtt_use_tls', c.mqtt_use_tls ? '1' : '0');
    set('mqtt_client_id', c.mqtt_client_id); set('mqtt_username', c.mqtt_username);
    set('mqtt_bridge_enabled', c.mqtt_bridge_enabled ? '1' : '0');
    set('mqtt_bridge_device_id', c.mqtt_bridge_device_id);
    const ai = $('mqtt_allow_insecure'); if (ai) ai.checked = !!c.mqtt_allow_insecure;
    const bi = $('mqtt_bridge_enabled'); if (bi) bi.checked = !!c.mqtt_bridge_enabled;
    const pw = $('mqtt_password');
    if (pw) pw.placeholder = c.mqtt_password_set ? '•••••••• (сохранён)' : '••••••••';
    setText('ca-state', c.ca_present ? 'CA-сертификат установлен' : 'CA-сертификат отсутствует');
    cloudSt = s; renderCloudStatus(s);
    const tl = $('topic-list');
    if (tl && c.mqtt_client_id) {
      const id = String(c.mqtt_client_id).trim();
      const bridgeId = c.mqtt_bridge_device_id ? c.mqtt_bridge_device_id : id;
      let topics = 'Legacy топики (deye/...):\n  deye/' + id + '/telemetry\n  deye/' + id + '/status\n  deye/' + id + '/settings\n\nУправление:\n  deye/' + id + '/cmd\n  deye/' + id + '/config\n  deye/' + id + '/cmd_ack';
      if (c.mqtt_bridge_enabled) {
        topics += '\n\nBridge топики (deyehub/v1/...):\n  deyehub/v1/' + bridgeId + '/telemetry\n  deyehub/v1/' + bridgeId + '/status\n  deyehub/v1/' + bridgeId + '/settings\n\nУправление:\n  deyehub/v1/' + bridgeId + '/cmd\n  deyehub/v1/' + bridgeId + '/config\n  deyehub/v1/' + bridgeId + '/cmd_ack';
      }
      tl.textContent = topics;
    }
    const f = $('formNetMqtt'); if (f) captureBaseline(f);
  } catch (e) { setText('cloudStatus', 'Ошибка загрузки: ' + e.message); }
}
async function saveCloudConfig(ev) {
  ev.preventDefault();
  const btn = $('cloudSaveBtn'); if (btn) btn.disabled = true;
  setText('cloudStatus', 'Сохранение…');
  const fd = new FormData();
  ['mqtt_server', 'mqtt_port', 'mqtt_use_tls', 'mqtt_client_id', 'mqtt_username', 'mqtt_bridge_enabled', 'mqtt_bridge_device_id'].forEach(k => {
    const e = ev.target.elements.namedItem(k); if (e) fd.set(k, e.value);
  });
  if ($('mqtt_password').value) fd.set('mqtt_password', $('mqtt_password').value);
  if ($('mqtt_allow_insecure').checked) fd.set('mqtt_allow_insecure', '1');
  if ($('clear_password').checked) fd.set('clear_password', '1');
  if ($('mqtt_bridge_enabled').checked) fd.set('mqtt_bridge_enabled', '1');
  if ($('ca_pem').value.trim()) fd.set('ca_pem', $('ca_pem').value.trim());
  if ($('clear_ca').checked) fd.set('clear_ca', '1');
  try {
    const r = await fetch('/cloud/save', {method: 'POST', credentials: 'same-origin',
      headers: {'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8'}, body: new URLSearchParams(fd).toString()});
    const t = await r.text();
    if (!r.ok) throw Error(t || ('HTTP ' + r.status));
    setText('cloudStatus', 'Сохранено. Плата перезагружается…');
    waitBack();
  } catch (e) { setText('cloudStatus', 'Ошибка: ' + e.message); if (btn) btn.disabled = false; }
  updateSavebar();
}

/* ---- log ---- */
function logLevel(line) {
  if (/err|fail|ошиб/i.test(line)) return 'ERR';
  if (/warn|предупр/i.test(line)) return 'WARN';
  if (/modbus|solarman/i.test(line)) return 'OK';
  return 'INFO';
}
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
function clearLogView() { lastLogKey = ''; logLines = []; const b = $('log-box'); if (b) b.innerHTML = ''; setText('log-count', '0 строк'); }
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
  const box = $('log-box'); if (!box) return;
  const q = (($('log-search') || {}).value || '').toLowerCase();
  const counts = { ALL: 0, MODBUS: 0, MQTT: 0, ERR: 0 };
  logLines.forEach(line => {
    counts.ALL++;
    if (/modbus/i.test(line)) counts.MODBUS++;
    if (/mqtt/i.test(line)) counts.MQTT++;
    if (/err|fail|ошиб|timeout/i.test(line)) counts.ERR++;
  });
  ['ALL','MODBUS','MQTT','ERR'].forEach(k => { const e = $('fc-' + k); if (e) e.textContent = counts[k] ? '(' + counts[k] + ')' : ''; });
  const shown = logLines.filter(line => {
    if (logFilter !== 'ALL') {
      if (logFilter === 'ERR' && !/err|fail|ошиб|timeout/i.test(line)) return false;
      if (logFilter !== 'ERR' && !line.toLowerCase().includes(logFilter.toLowerCase())) return false;
    }
    if (q && !line.toLowerCase().includes(q)) return false;
    return true;
  });
  if (!shown.length) { box.innerHTML = '<span style="color:var(--muted)">Сообщений нет</span>'; setText('log-count', '0 строк'); updateLogDown(); return; }
  box.innerHTML = shown.map(line => {
    const lvl = logLevel(line);
    return '<div class="log-line"><span class="log-tag ' + lvl + '">' + lvl + '</span><span class="log-text log-' + lvl + '">' + esc(line) + '</span></div>';
  }).join('');
  setText('log-count', shown.length + ' строк');
  if (logStick) box.scrollTop = box.scrollHeight;
  updateLogDown();
}
function updateLogDown() {
  const box = $('log-box'), btn = $('log-down'); if (!box || !btn) return;
  const atBottom = box.scrollHeight - box.scrollTop - box.clientHeight < 40;
  btn.classList.toggle('show', !atBottom);
}
const logBoxEl = $('log-box');
if (logBoxEl) logBoxEl.addEventListener('scroll', () => {
  const box = $('log-box');
  logStick = (box.scrollHeight - box.scrollTop - box.clientHeight < 40);
  updateLogDown();
});
function scrollLogBottom() { const box = $('log-box'); if (box) { box.scrollTop = box.scrollHeight; logStick = true; updateLogDown(); } }
function copyLog() {
  const box = $('log-box'); if (!box) return;
  const txt = Array.from(box.querySelectorAll('.log-text')).map(e => e.textContent).join('\n');
  if (navigator.clipboard) navigator.clipboard.writeText(txt).then(() => toast('Скопировано', 'ok')).catch(() => toast('Не удалось скопировать', 'err'));
  else toast('Буфер обмена недоступен', 'warn');
}

/* ---- OTA / system ---- */
async function loadOta() {
  try {
    otaData = await get('/ota/status');
    setText('ota-running', otaData.running_name + ' (' + otaData.running_label + ')  Версия: ' + (otaData.running_version || '—'));
    setText('ota-next', otaData.next_name + ' (' + otaData.next_label + ')  Версия: ' + (otaData.next_version || '—'));
    setText('ota-ver', otaData.fw_version || '—');
    setText('ota-free', otaData.free_sketch_kb + ' KB');
    setPill('ota-state', otaData.can_switch ? 'Другой образ доступен' : 'Нет проверенного образа', otaData.can_switch ? 'warn' : '');
    const sw = $('ota-switch'); if (sw) sw.disabled = !otaData.can_switch;
  } catch (e) { setPill('ota-state', e.message, 'bad'); const sw = $('ota-switch'); if (sw) sw.disabled = true; }
}
function uploadOta() {
  const file = $('ota-file').files && $('ota-file').files[0];
  if (!file || !file.name.toLowerCase().endsWith('.bin')) { toast('Выберите файл .bin', 'err'); return; }
  const wrap = $('ota-prog-wrap'), bar = $('ota-prog-bar');
  if (wrap) wrap.style.display = 'block'; if (bar) bar.style.width = '0%';
  setText('ota-status-line', 'Подготовка OTA…');
  const fd = new FormData(); fd.append('firmware', file, file.name);
  const xhr = new XMLHttpRequest(); xhr.open('POST', '/ota');
  xhr.upload.onprogress = e => {
    if (e.lengthComputable) { const p = Math.round(e.loaded * 100 / e.total); if (bar) bar.style.width = p + '%'; setText('ota-status-line', 'Передано ' + p + '%'); }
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
  if (!(await askConfirm('Переключить раздел', 'Переключить загрузку на ' + otaData.next_name + ' и перезагрузить плату?'))) return;
  try { await post('/ota/switch'); setText('ota-status-line', 'Команда принята, плата перезагружается…'); waitBack(); }
  catch (e) { toast('Ошибка: ' + e.message, 'err'); }
}
function rebootDevice() {
  askConfirm('Перезагрузка', 'Перезагрузить плату Deye Hub?').then(ok => { if (ok) location.href = '/reboot'; });
}
async function exportConfig() {
  try {
    const c = await get('/api/config');
    const blob = new Blob([JSON.stringify(c, null, 2)], {type: 'application/json'});
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob); a.download = 'deye-hub-config.json';
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(a.href), 1000);
    toast('Конфиг скачан', 'ok');
  } catch (e) { toast('Ошибка: ' + e.message, 'err'); }
}

async function exportCaCert() {
  try {
    const qr = await get('/api/cloud/qr-config');
    if (!qr.ca || qr.ca.trim() === '') {
      toast('CA сертификат не настроен (настройте TLS и CA в настройках MQTT)', 'warn');
      return;
    }
    const blob = new Blob([qr.ca], {type: 'application/x-pem-file'});
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob); a.download = 'deye-hub-ca.crt';
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(a.href), 1000);
    toast('CA сертификат экспортирован', 'ok');
  } catch (e) { toast('Ошибка экспорта CA: ' + e.message, 'err'); }
}

async function importConfig(input) {
  const f = input.files && input.files[0]; if (!f) return;
  try {
    const data = JSON.parse(await f.text());
    const fd = new URLSearchParams();
    Object.entries(data).forEach(([k, v]) => { if (v !== null && v !== undefined && String(v) !== '') fd.set(k, String(v)); });
    fd.set('full_config', '1');
    await postSave(fd.toString());
    toast('Конфиг восстановлен, плата перезагружается…', 'ok');
    setTimeout(() => { fetch('/reboot', {credentials: 'same-origin'}).catch(() => {}); }, 800);
  } catch (e) { toast('Ошибка восстановления: ' + e.message, 'err'); }
  input.value = '';
}
async function showQr() {
  const b = $('qrBtn'); if (b) b.disabled = true;
  try {
    const d = await get('/api/cloud/qr-config');
    if (typeof QRCode === 'undefined') throw Error('QRCode не загружен');
    const box = $('qr-canvas'); box.replaceChildren(); box.style.display = 'inline-block';
    new QRCode(box, {text: JSON.stringify(d), width: 192, height: 192, colorDark: '#000000', colorLight: '#ffffff', correctLevel: QRCode.CorrectLevel.M});
    setText('qrStatus', 'QR-код создан');
  } catch (e) { setText('qrStatus', 'Ошибка QR: ' + e.message); }
  finally { if (b) b.disabled = false; }
}
function hideQr() { const b = $('qr-canvas'); b.replaceChildren(); b.style.display = 'none'; setText('qrStatus', 'QR скрыт'); }

/* ---- startup ---- */
document.querySelectorAll('.nav-btn[data-tab]').forEach(b => b.addEventListener('click', () => switchTab(b.dataset.tab, b)));
document.addEventListener('keydown', e => { if (e.key === 'Escape') closeMenu(); });
if (location.hash === '#overview') openTab('overview');
else if (location.hash === '#overview-state') openTab('overview-state');
else if (location.hash === '#overview-history') openTab('overview-history');
else if (location.hash === '#link-search') openTab('link-search');
else if (location.hash === '#link-deye') openTab('link-deye');
else if (location.hash === '#link-registers') openTab('link-registers');
else if (location.hash === '#net-wifi') openTab('net-wifi');
else if (location.hash === '#net-ap') openTab('net-ap');
else if (location.hash === '#net-mqtt') openTab('net-mqtt');
else if (location.hash === '#sys-qr') openTab('sys-qr');
else if (location.hash === '#sys-service') openTab('sys-service');
else if (location.hash === '#sys-log') openTab('sys-log');
else openTab('overview');
refreshAll();
refreshCloudStatus();
setInterval(refreshAll, 10000);
setInterval(refreshCloudStatus, 8000);
setInterval(() => { if ($('tab-sys-log').classList.contains('active')) loadLog(); }, 3000);
setInterval(() => { if (String(activeTab).indexOf('overview') === 0) refreshOverview(); }, 10000);
initRatedKw();
setInterval(deyeClock, 15000);
deyeClock();
</script>
</body>
</html>
)DEYEPORTAL";
