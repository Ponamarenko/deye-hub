/* Standalone main LCD. The original renderer primitives are in lcd-art.js. */
(() => {
    'use strict';
    const clearFlowLayer = layer => { if (layer) {
        layer.replaceChildren();
        delete layer.dataset.key;
        delete layer.dataset.level;
    } };
    const T = (key, args) => I18n.t(key, args);
    const A = window.LcdArt, defaults = { linzaTint: 'ice', linzaGlass: 'clear', linzaScene: '03', theme: 'linza', palette: 'ice', appearance: 'auto', scene: 'scene', motion: 'on', particles: 'dot' };
    const palettes = { classic: 'Класика', olive: 'Олива', graphite: 'Графіт', ice: 'Крига' };
    const menus = [['battery', 'Налаштування АКБ'], ['work', 'Режим роботи'], ['smart', 'Смартпристрої'],
        ['grid', 'Налаштування мережі'], ['gen', 'Порт генератора'], ['basic', 'Основні налаштування'],
        ['advanced', 'Додаткові функції'], ['device', 'Інформація']];
    const setupNames = { battery: 'Battery Setting', work: 'Work Mode', smart: 'Smart Devices', grid: 'Grid Setting', gen: 'Gen Port Use', basic: 'Basic Setting', advanced: 'Advanced Function', device: 'Device Info.' };
    const extra = `
@media(orientation:landscape) and (max-height:600px){
 :host(#lcd) .screen{aspect-ratio:400/268;max-height:calc(var(--monitor-height,100vh) - 16px)}
}
    :host([data-theme="technika"][data-palette="ice"]) .mi-box { fill:#21303e; stroke:#98afc4; }
    :host([data-theme="technika"][data-palette="ice"]) :is(.mi-panel, .mi-wire) { stroke:#98afc4; }
    :host([data-theme="technika"][data-palette="ice"]) .card-name { fill:#b1c3d2; }
    :host([data-theme="technika"][data-palette="ice"]) .t-fill { stroke:#7e95a9; }
    :host([data-theme="technika"][data-palette="ice"]) .t-glow { stroke:#728ea7; }
    :host([data-theme="technika"][data-palette="ice"]) .t-inner,:host([data-theme="technika"][data-palette="ice"]) .t-letter-light { stroke:#ffffff; }
    :host([data-theme="technika"][data-palette="ice"]) #tehnika-t-fill stop:nth-child(1) { stop-color:#637c91; }
    :host([data-theme="technika"][data-palette="ice"]) #tehnika-t-fill stop:nth-child(2) { stop-color:#344b5f; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .t-fill { stroke:#cfd9e1; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .t-glow { stroke:#a6b8c7; opacity:.9; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-t-fill stop:nth-child(1) { stop-color:#4d6274; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-t-fill stop:nth-child(2) { stop-color:#1f2e3b; }
    :host([data-theme="technika"][data-palette="ice"]) { --tk-surface:#e1e7ec; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) { --tk-surface:#17212a; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) { --bp-face:#1e2c38; --bp-ink:#e2e8ee; --bp-edge:#66829b; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) { --bp-sheet:#e7ecf1f2; --bp-face:#f7f9fa; --bp-ink:#192631; --bp-edge:#7e96ab; --bp-on:#33628b; }
    :host([data-theme="technika"][data-palette="ice"]) .screen { background:#e1e6eb; box-shadow:inset 0 0 0 1px var(--technika-frame-edge); }
    :host([data-theme="technika"][data-palette="ice"]) #tehnika-technika-face stop:nth-child(1) { stop-color:#f2f4f6; }
    :host([data-theme="technika"][data-palette="ice"]) #tehnika-technika-face stop:nth-child(2) { stop-color:#dee4e9; }
    :host([data-theme="technika"][data-palette="ice"]) #tehnika-technika-face stop:nth-child(3) { stop-color:#afbdca; }
    :host([data-theme="technika"][data-palette="ice"]) .track { stroke:#9bacbb; }
    :host([data-theme="technika"][data-palette="ice"]) .settings,
    :host([data-theme="technika"][data-palette="ice"]) .details-screen { background:#dee4e9; }
    :host([data-theme="technika"][data-palette="ice"]) .appearance-dialog { --ap-bg:#e7ebef; --ap-field:#d8e0e7; --ap-active:#40586d; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen { background:#1b2731; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) { --dark-header:linear-gradient(180deg,#2e4254,#253645); --dark-tile:#253645; --dark-field:#1d2a35; --dark-plot:#1c2935; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(1) { stop-color:#344a5d; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(2) { stop-color:#283a4a; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(3) { stop-color:#202e3a; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .track { stroke:#253442; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .settings,
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .details-screen { background:#1d2a35; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .appearance-dialog { --ap-bg:#1d2933; --ap-field:#283a49; --ap-active:#94b0c9; }
    :host([data-theme="technika"][data-palette="ice"]) {
      --technika-frame:#1d2a35; --technika-frame-edge:#425464;
      --flow:#4d6a83; --flow-edge:#3f5a71; --flow-body:#b5c8d8;
    }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen { background:#e1e7ec; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .top,
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .value { fill:#192632; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .scale,
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .unit { fill:#405364; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .soc,
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .soc-side { fill:#254765; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .track { stroke:#9dafbf; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .status { stroke:#3d5265; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .status-ring { stroke:#d9e2ea; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .generator { color:#415669; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-face stop:nth-child(1) { stop-color:#f4f6f8; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-face stop:nth-child(2) { stop-color:#e0e7ed; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-face stop:nth-child(3) { stop-color:#b1c0cd; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-icon-dark stop:nth-child(1) { stop-color:#6e89a0; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-icon-dark stop:nth-child(2) { stop-color:#4a5f72; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-icon-dark stop:nth-child(3) { stop-color:#283c4d; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-icon-light stop:nth-child(1) { stop-color:#f7f8f9; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-icon-light stop:nth-child(2) { stop-color:#d5dee6; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-icon-light stop:nth-child(3) { stop-color:#a1b3c3; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-gear stop:nth-child(1) { stop-color:#8ea3b6; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-gear stop:nth-child(2) { stop-color:#637e95; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-gear stop:nth-child(3) { stop-color:#485d6f; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-gear stop:nth-child(4) { stop-color:#2e4457; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-status stop:nth-child(1) { stop-color:#5f7b93; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-status stop:nth-child(2) { stop-color:#415668; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) #tehnika-technika-status stop:nth-child(3) { stop-color:#273b4c; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#3e4929" i] { stroke:#293d4e; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#394927" i] { stroke:#253746; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [fill="#394927" i],
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [fill="#1c3a2f" i] { fill:#253746; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#1c3a2f" i] { stroke:#253746; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [fill="#486f59" i] { fill:#4f677c; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [fill="#f1f3d4" i] { fill:#f3f6f9; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#e6ebc9" i],
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#f5f8df" i],
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#f3f5dc" i] { stroke:#f1f4f7; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#c3d9cc" i],
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#d3e2cd" i],
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#d2e6d3" i] { stroke:#ccd7e1; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#223d33" i] { stroke:#213241; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .screen [stroke="#d5dfb4" i] { stroke:#dde4eb; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .settings {
      --lcd-ink:#1b2a37; --lcd-line:#5f7c95; --lcd-field:#f3f6f8; --lcd-dark:#253b4e; --lcd-button:#ffffff70;
      --lcd-hover:#ccd7e1; --lcd-hint:#30485d; --lcd-focus:#193d5c;
      --lcd-adjust-surface:#e1e7ed; --lcd-adjust-edge:#6c88a1; --lcd-adjust-button:#edf1f5;
    }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .settings-header { background:linear-gradient(180deg,#beccd9,#e0e6ec); }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .settings-button[data-settings-button="apply"]:enabled { background:#364e63; }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .details-screen {
      --details-ink:#172531; --details-muted:#2e475c; --details-rule:#5d7b9641; --details-zero:#5d7b96b0;
      --details-edge:#5d7b96; --details-metric-edge:#6886a080; --details-metric-face:#f6f8f9a0;
      --details-plot-face:#f3f6f9a6; --details-line:#305677; --details-focus:#305677;
    }
    :host([data-theme="technika"][data-palette="ice"]:not([data-appearance="dark"])) .details-header { background:linear-gradient(180deg,#edf1f4,#cbd7e1); }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) {
      --dark-track:#293c4d; --dark-display-ink:#edf1f5; --dark-value:#f1f5f8; --dark-unit:#becbd7; --dark-soc:#c0d6ea;
      --dark-status:#f4f7fa; --dark-status-edge:#7c97ae;
      --flow:#a5bbcf; --flow-edge:#425b71; --flow-body:#d6e2ec;
      --dark-header:linear-gradient(180deg,#2f4456,#253747); --dark-divider:#6e8aa2; --dark-tile:#253645; --dark-edge:#65829b;
      --dark-ink:#e4eaef; --dark-control-ink:#edf1f4; --dark-muted:#b2c1cf; --dark-field:#1b2935; --dark-field-edge:#829aaf;
      --dark-hover:#304659; --dark-mark:#cfdeec; --dark-apply:#374e62; --dark-plot:#1e2c38; --dark-rule:#31485c;
      --dark-zero:#708aa0; --dark-trace:#c5d4e2;
    }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen { background:#17212a; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .settings,
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .details-screen { background:#1b2935; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .generator { color:#ccd7e1; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .gauge > circle.technika-only { stroke:#7b94a9; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .status-ring { stroke:#dee7ef; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(1) { stop-color:#334a5f; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(2) { stop-color:#283b4c; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(3) { stop-color:#1f2e3b; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(1) { stop-color:#bdcbd7; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(2) { stop-color:#8da2b5; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(3) { stop-color:#5d778d; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-icon-light stop:nth-child(1) { stop-color:#e6ecf1; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-icon-light stop:nth-child(2) { stop-color:#b5c4d1; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-icon-light stop:nth-child(3) { stop-color:#7f96ab; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(1) { stop-color:#beccd8; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(2) { stop-color:#9eb1c1; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(3) { stop-color:#7790a5; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(4) { stop-color:#587288; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-status stop:nth-child(1) { stop-color:#4b6277; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-status stop:nth-child(2) { stop-color:#2e455a; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) #tehnika-technika-status stop:nth-child(3) { stop-color:#1e2d3b; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#3e4929" i] { stroke:#becbd7; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#e6ebc9" i],
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#f5f8df" i],
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#f3f5dc" i],
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#eaf2d1" i] { stroke:#edf1f5; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#c3d9cc" i],
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#d3e2cd" i] { stroke:#d0dbe4; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#394927" i] { stroke:#213241; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [fill="#486f59" i] { fill:#6c88a0; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [fill="#f1f3d4" i] { fill:#e7edf2; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [fill="#394927" i],
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [fill="#2c4538" i],
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .battery-bolt { fill:#213241; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#748451" i] { stroke:#819aaf; }
    :host([data-theme="technika"][data-palette="ice"][data-appearance="dark"]) .screen [stroke="#bdc894" i] { stroke:#becbd7; }

    .ap-swatches{flex-wrap:wrap}
    .ap-swatches [data-value=classic]{background:#81957a}
    :host([data-theme="classic"]) .appearance-dialog,:host([data-look="3d"][data-theme="technika"]) .appearance-dialog {
      --ap-bg:var(--surface);--ap-ink:var(--ink);--ap-muted:var(--muted);--ap-field:var(--bg);
      --ap-edge:var(--edge);--ap-active:var(--accent);--ap-on:var(--surface);
    }
    .ap-swatches [data-value=ice]{background:#617e95}
    :host([data-theme="technika"]) {--rim:#8da767;--halo:rgba(132,170,89,.42)}
    :host([data-theme="technika"][data-palette="graphite"]) {--rim:#969fa5;--halo:rgba(156,170,178,.42)}
    :host([data-theme="technika"][data-palette="ice"]) {--rim:#87a4ba;--halo:rgba(117,155,184,.48)}
    :host([data-theme="technika"][data-frame="on"]) ha-card {
      padding:0; border:2px solid var(--rim); border-radius:13px; background:var(--rim);
      box-shadow:0 0 4px var(--halo);
    }
    :host([data-theme="technika"][data-frame="on"]) .screen {
      border-radius:11px; box-shadow:none;
    }
ha-card{position:relative}.gauge{cursor:pointer}
:host([data-locked]) [data-gear],:host([data-locked]) [data-open-appearance]{visibility:hidden}
.gauge,[data-station] [role="button"]{-webkit-tap-highlight-color:transparent}
[data-station] [role="button"]:focus{outline:none}
[data-station][data-keyboard] [role="button"]:focus-visible .station-hit{stroke:currentColor;stroke-width:1.5;stroke-dasharray:3 2}
.settings-body output.lcd-number-value{display:flex;align-items:center;justify-content:center;text-align:center;white-space:nowrap;overflow:hidden}
.settings-page [data-cache]{border-bottom:1px dotted currentColor}
.settings .native-check{cursor:default}
.settings .native-check[data-experimental]{color:#ffbdbc;outline:1px solid #f52249;border-radius:3px;box-shadow:0 0 6px #ff174466,inset 0 0 5px #ff174422;text-shadow:0 0 6px #ff174455}
:host([data-appearance="dark"]) .settings .native-check[data-experimental]{color:#ff8295;outline-color:#ff4566;text-shadow:0 0 7px #ff174499}
.settings .native-check[data-experimental] input{border-color:#ff4566;box-shadow:0 0 5px #ff174488}
.settings .native-check[data-unknown] input::before{content:"";width:55%;height:1px;background:currentColor;opacity:.7}
/* Match the inverter LCD independently of the surrounding dashboard theme. */
.settings .lcd-surface {
 --lcd-ink:#edfbff;--lcd-line:#bbecfa;--lcd-dark:#071633;--lcd-mark:#091c35;
 --lcd-field:linear-gradient(180deg,#b4d9e0,#90c9cf);
 --lcd-button:#081d621a;--lcd-hover:#2660a5;--lcd-focus:#ffdd88;
 background:linear-gradient(132deg,#813a8e35,transparent 50%),linear-gradient(178deg,#181050 10%,#0c0954 27%,#0c246c 61%,#04608a 100%);
 color:var(--lcd-ink);font:400 3.5cqi/1.16 Arial,sans-serif;color-scheme:light;
}
.settings .lcd-surface .settings-header {
 background:linear-gradient(180deg,#226ba9,#1b579b)!important;color:#fff;
 border-bottom:.43cqi solid var(--lcd-line);box-shadow:none;
}
.settings .settings-header h2 {font:700 5.23cqi/1 Arial,sans-serif;white-space:nowrap}
.settings .settings-header .lcd-readings {
 color:inherit;font:600 2.92cqi/1 Arial,sans-serif;border:1px solid #bfeaf5a8;background:#05246c50;
 border-radius:1.1cqi;padding:0 1.6cqi;min-height:6.9cqi;white-space:nowrap;cursor:pointer;flex:none;
}
.settings .settings-header .lcd-readings:active {background:#123673}
.settings[data-summary] .settings-header h2,.settings[data-photo] .settings-header h2 {font-size:4.34cqi}
.settings[data-photo] .lcd-view-only,.settings[data-summary] .settings-header .lcd-view-only {font-size:2.58cqi}
.settings[data-illustration] .settings-header h2 {font-size:5.2cqi}

.settings .settings-menu {padding:7.2cqi 3.4cqi}
.settings .settings-tiles {column-gap:3.6cqi;row-gap:3.55cqi;grid-template-columns:minmax(0,.78fr) repeat(2,minmax(0,1fr))}
.settings .settings-tile {font:400 3.42cqi/1.19 Arial,sans-serif;padding:0 .32cqi;border-width:.53cqi;border-radius:1.4cqi}
:host([lang=en]) .settings .settings-tile {font-size:4.09cqi}
:host([lang=en]) .settings [data-settings-menu=gen],:host([lang=uk]) .settings [data-settings-menu=advanced] {padding-inline:4cqi}
:host([lang=en]) .settings [data-settings-menu=smart] {font-size:3.95cqi}
:host([lang=uk]) .settings [data-settings-menu=battery],:host([lang=uk]) .settings [data-settings-menu=basic] {font-size:3.06cqi}
.settings .settings-controls {gap:.63cqi}
.settings .settings-page-name {white-space:pre-line;font-size:2.68cqi;line-height:1.12}
.settings .settings-actions,.settings .settings-nav {padding:.67cqi;border-radius:1.3cqi;border-width:.45cqi}
.settings .settings-button {border-radius:1cqi;border-width:.37cqi}
.settings .settings-button svg {color:#c5f7ff}
.settings [data-settings-button=apply]:disabled {opacity:.75}
.settings[data-photo] [data-settings-button=down]:disabled {visibility:hidden}
.settings[data-photo] .native-caption {font-size:var(--caption-font);font-weight:500;white-space:nowrap}
.settings[data-photo] .native-outline {
 position:absolute;box-sizing:border-box;pointer-events:none;border:.47cqi solid var(--lcd-line);border-radius:1.45cqi;
 left:calc(var(--x)*.25cqi);top:calc(var(--y)*.25cqi);width:calc(var(--w)*.25cqi);height:calc(var(--h)*.25cqi)
}
.settings[data-photo] .native-check {font-size:var(--caption-font,3.5cqi);white-space:nowrap}
.settings[data-photo] .native-check input {color:var(--lcd-dark);border-color:#c2faff;opacity:1}
.settings[data-photo] .native-check[data-unknown] input::before {height:.54cqi;opacity:.9}
.settings [data-setting=max_sell_power] output,.settings [data-setting=zero_export_power] output {font-size:2.8cqi}
.settings[data-photo] .native-number {font:500 var(--caption-font,3.05cqi)/1 Arial,sans-serif;font-variant-numeric:tabular-nums}
.settings[data-photo] .native-number output {border-color:#bcf2fa;border-radius:.28cqi}
.settings[data-photo] .native-number[data-plain] output {justify-content:flex-start;color:inherit;background:none;border:0}
.settings[data-photo] .native-number[data-setting=device_main] {font-size:3.03cqi}
.settings[data-photo] .native-number[data-stepper] {
 border:.46cqi solid var(--lcd-line);border-radius:1.47cqi;padding:.93cqi .48cqi;gap:.7cqi;font-size:3.42cqi
}
.settings[data-photo] [data-stepper] span {display:grid;place-items:center;background:var(--lcd-field);border:1px solid var(--lcd-line);border-radius:.5cqi;color:var(--lcd-dark);font-size:4.12cqi;flex:0 0 5.05cqi}
.settings[data-photo] .native-number[data-stepper] output {background:#bdf2fd}
.settings[data-photo] .native-number[data-unmapped]:not([data-plain]) output,.settings[data-photo] .native-check[data-unknown] input {background:#bcdae0}
.settings[data-smart] .settings-body {display:block;position:relative}
.settings[data-smart] .settings-main {height:100%}
.settings[data-smart] .settings-nav {display:none}
.settings[data-smart] .settings-controls,.settings[data-smart] .settings-actions {display:contents}
.settings[data-smart] .settings-button,.settings[data-smart] .sd-link {
 position:absolute;left:var(--sx,73cqi);top:var(--sy,42cqi);width:11.4cqi;height:8cqi;
 border:.27cqi solid #bef7ff;border-radius:1cqi;background:var(--lcd-field);color:var(--lcd-dark);
 font:500 3.02cqi Arial,sans-serif;padding:0;box-sizing:border-box;touch-action:manipulation
}
.settings[data-smart] .sd-link {width:25cqi;height:10cqi;font-size:2.84cqi;cursor:pointer}
.settings[data-smart] button:enabled:active {background:#e3ffff}
.settings[data-smart] .settings-button svg {display:none}
.settings[data-smart] [data-settings-button=cancel]::before {content:'ESC'}
.settings[data-smart] [data-settings-button=apply] {--sx:88cqi}
.settings[data-smart] [data-settings-button=apply]::before {content:'OK'}
.settings[data-smart="0"] [data-settings-button=cancel] {--sx:86cqi;--sy:-7.65cqi;height:6.6cqi}
.settings[data-smart="0"] [data-settings-button=apply] {display:none}
.settings[data-smart="0"] .settings-header .lcd-view-only {margin-right:14cqi}
.settings[data-smart="2"] .settings-button {--sy:41cqi}
.settings[data-smart="2"] .sd-page {--sy:28.6cqi;opacity:.75}
.settings[data-smart="3"] .settings-button {--sy:49.5cqi}
.settings[data-smart="3"] [data-settings-button=cancel] {--sx:57cqi}
.settings[data-smart="3"] [data-settings-button=apply] {--sx:80cqi}
.settings .sd-name {font-size:3cqi;white-space:nowrap}
.settings .sd-name output {display:inline-block;background:var(--lcd-field);color:var(--lcd-dark);padding:1cqi 3cqi;margin-left:1cqi}
.settings[data-smart="2"] .settings-header h2 {font-size:4.1cqi}
.settings[data-smart] .native-outline[data-wire] {border-width:0 0 .36cqi .36cqi;border-radius:0}
.settings[data-smart] .native-number[data-off] output {background:#a82b32;color:white;border:0;justify-content:space-evenly}
.settings[data-smart] [data-off] output::before {content:'○';background:#b6dbe3;color:#971621;font-size:4.8cqi;width:4.6cqi;height:4.6cqi}
#tileEntry{display:flex;gap:10px;align-items:center;width:100%;text-align:left;min-height:48px;padding:6px 12px;border-radius:13px;border:1px solid var(--ap-line,var(--ap-muted));background:var(--ap-field);color:var(--ap-ink);margin:12px 0 3px;font:650 15px/1.3 system-ui,sans-serif;box-shadow:0 2px 3px #17231414}
#tileEntry .tileLogo{height:28px;width:28px;filter:drop-shadow(0 1px 1px #17231425)}
#tileEntry span{flex:1}#tileEntry:active{transform:scale(.985)}
.appearance-dialog{z-index:20;top:8px;left:8px;width:calc(100% - 16px);max-width:352px;max-height:calc(var(--visible-height,100vh) - 32px);overscroll-behavior:contain;font-family:Arial,sans-serif}.ap-heading{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:10px}.ap-heading h2{font:650 15px/1.3 Arial,sans-serif;margin:0}.appearance-dialog .close-appearance{display:grid;place-items:center;flex:none;width:36px;min-height:36px;padding:0;border:0;border-radius:9px;background:var(--ap-field);color:var(--ap-ink);font:22px/1 Arial,sans-serif}.ap-grid{grid-template-columns:minmax(0,1fr);gap:6px}.ap-label{margin-top:4px}.ap-seg button{min-height:40px}.ap-look{grid-template-columns:1.2fr 1fr 1fr}.ap-look button[data-value=auto]{flex-direction:row}.ap-swatches{min-height:40px}.ap-swatches [data-value=olive]{background:#566b39}.ap-swatches [data-value=graphite]{background:#42494d}.ap-note{margin:8px 0 0;color:var(--ap-muted);font-size:12px}.settings-home{position:relative;width:9cqi;height:7cqi;flex:none;padding:0;overflow:hidden}.settings-home svg{position:absolute;left:15%;top:15%;width:70%;height:70%;max-width:70%;max-height:70%;display:block}.settings-tile{white-space:normal}.settings-tile:focus-visible{outline:3px solid #ffe58a}.screen[data-stale=true]{opacity:.5;transition:opacity .25s}.screen[data-stale=true] .dot,.screen[data-stale=true] .flow-layer{display:none}.screen[data-stale=true] *{animation-play-state:paused!important}.lcd-toast[data-tip]{left:6%;right:6%;top:11%;padding:7px 10px;font-size:clamp(12px,3.6vw,15px);line-height:1.25;box-shadow:0 3px 10px #0003}.lcd-toast{pointer-events:none;position:absolute;z-index:30;left:15%;right:15%;top:40%;padding:10px;border:1px solid #a3b18b;border-radius:12px;background:#233527;color:#fff;text-align:center;font:16px/1.4 Arial,sans-serif}.settings-header h2{font-family:Arial,sans-serif}.settings .lcd-surface{min-height:0}[hidden]{display:none!important}`;
    class TehnikaLcd extends HTMLElement {
        constructor() {
            super();
            this.attachShadow({ mode: 'open' });
            this.loadLook();
            this.nativeKnown = false;
            this.night = false;
            this.scale = null;
            this.data = {};
            this.shadowRoot.innerHTML = A.markup();
            this.shadowRoot.querySelector('style').textContent = A.styles + extra;
            const $ = s => this.shadowRoot.querySelector(s);
            this.screen = $('.screen');
            this.popup = $('#appearance-dialog');
            this.wires = Object.fromEntries([...A.wireLayout.map(w => w.name), ...A.poleWireNames].map(name => [name, $('[data-wire="' + name + '"]')]));
            this.container = $('ha-card');
            this.appearanceTrigger = $('[data-open-appearance]');
            this.gear = $('[data-gear]');
            const section = document.createElement('section');
            section.className = 'settings';
            section.hidden = true;
            section.setAttribute('aria-label', 'Налаштування системи');
            section.innerHTML = '<div class="lcd-surface"><header class="settings-header"><h2>Налаштування системи</h2><button class="settings-home" type="button" aria-label="На головний екран"><svg viewBox="0 0 24 24" aria-hidden="true"><path fill="currentColor" d="M12 3.2 2.5 11.6h2.7V20h5.1v-5.6h3.4V20h5.1v-8.4h2.7z"/></svg></button></header><div class="settings-menu"><div class="settings-tiles"></div></div></div>';
            this.container.append(section);
            this.menu = section;
            for (const [id, title] of menus) {
                const button = document.createElement('button');
                button.type = 'button';
                button.className = 'settings-tile';
                button.dataset.settingsMenu = id;
                button.textContent = title;
                button.setAttribute('aria-label', T(title));
                button.onclick = () => this.dispatchEvent(new CustomEvent('readsettings', { detail: id }));
                section.querySelector('.settings-tiles').append(button);
            }
            section.querySelector('.settings-home').onclick = () => this.closeMenu();
            const activate = (el, fn) => { el.addEventListener('click', fn); el.addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === ' ') {
                e.preventDefault();
                fn();
            } }); };
            for (const gauge of A.gaugeLayout) {
                const node = $('[data-gauge="' + gauge.key + '"]');
                node.setAttribute('role', 'button');
                node.setAttribute('tabindex', '0');
                const show = keyboard => this.dispatchEvent(new CustomEvent('station', { detail: { source: gauge.source, keyboard } }));
                node.addEventListener('click', e => show(e.detail === 0));
                node.addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === ' ') {
                    e.preventDefault();
                    show(true);
                } });
            }
            const reading = $('[data-battery-reading]');
            let press = null;
            const cycle = () => {
                if (reading.getAttribute('role') === 'button')
                    this.dispatchEvent(new Event('cyclebatteryreading', { bubbles: true }));
            };
            reading.addEventListener('pointerdown', e => { press = { at: e.timeStamp, x: e.clientX, y: e.clientY, valid: e.isPrimary }; });
            reading.addEventListener('pointermove', e => { if (press && Math.hypot(e.clientX - press.x, e.clientY - press.y) > 10)
                press.valid = false; });
            reading.addEventListener('pointercancel', () => { press = null; });
            reading.addEventListener('click', e => {
                const tap = press;
                press = null;
                if (e.detail === 0 || !tap || tap.valid && e.timeStamp - tap.at < 500)
                    cycle();
            });
            reading.addEventListener('keydown', e => {
                if (e.key === 'Enter' || e.key === ' ') {
                    e.preventDefault();
                    if (!e.repeat)
                        cycle();
                }
            });
            activate(this.gear, () => { this.closeAppearance(); this.screen.toggleAttribute('hidden', true); this.menu.hidden = false; this.setAttribute('data-settings-open', ''); this.syncFlowEngine(); this.menu.querySelector('.settings-home').focus(); });
            activate(this.appearanceTrigger, () => this.popup.hidden ? this.openAppearance() : this.closeAppearance());
            this.popup.addEventListener('click', e => { const b = e.target.closest('button'); if (!b)
                return; if (b.dataset.close !== undefined) {
                this.closeAppearance();
                return;
            } if (b.dataset.key)
                this.setPreference(b.dataset.key, b.dataset.value); });
            for (const type of ['click', 'keydown'])
                this.shadowRoot.addEventListener(type, event => {
                    if (this.hasAttribute('data-locked')) {
                        event.preventDefault();
                        event.stopImmediatePropagation();
                    }
                }, true);
            this.shadowRoot.addEventListener('keydown', e => { if (e.key === 'Escape') {
                e.preventDefault();
                this.back();
            } });
            this.outside = e => { const path = e.composedPath(); if (!this.popup.hidden && !path.includes(this.popup) && !path.includes(this.appearanceTrigger))
                this.closeAppearance(false); };
            this.media = window.matchMedia ? window.matchMedia('(prefers-color-scheme: dark)') : null;
            this.webTheme = () => { if (!this.nativeKnown)
                this.applyAppearance(); };
            if (this.media) {
                if (this.media.addEventListener)
                    this.media.addEventListener('change', this.webTheme);
                else
                    this.media.addListener(this.webTheme);
            }
            this.prefs.motion = 'on';
            this.prefs.particles = 'dot';
            this.applyAppearance();
            this.setTelemetry({}, null, 0);
            this.setLanguage();
            this.compatibility();
        }
        connectedCallback() { document.addEventListener('pointerdown', this.outside, true); }
        disconnectedCallback() { var _a; document.removeEventListener('pointerdown', this.outside, true); clearTimeout(this.toastTimer); if (this.flowFrame)
            cancelAnimationFrame(this.flowFrame); this.flowFrame = 0; (_a = this.observer) === null || _a === void 0 ? void 0 : _a.disconnect(); if (this.resizeHandler)
            window.removeEventListener('resize', this.resizeHandler); }
        loadLook() {
            this.prefs = Object.assign({}, defaults);
            try {
                const saved = JSON.parse((window.TehnikaLook || localStorage).getItem('tehnika-appearance') || '{}');
                if (!saved || typeof saved !== 'object')
                    return;
                // Public 0.2.8 stored one appearance without glass options. Start these profiles
                // on the new defaults, leaving their original palette and 3D layout intact.
                // Every explicit choice now saves the full profile, even for non-glass themes.
                const legacy = !('linzaScene' in saved || 'linzaTint' in saved || 'linzaGlass' in saved);
                for (const key of Object.keys(defaults)) {
                    if (legacy && (key === 'theme' || key === 'appearance'))
                        continue;
                    if (this.valid(key, saved[key]))
                        this.prefs[key] = saved[key];
                }
            }
            catch ( /* Missing or malformed preferences use the same defaults as a fresh install. */_a) { /* Missing or malformed preferences use the same defaults as a fresh install. */ }
        }
        valid(key, value) { const choices = { linzaTint: ['ice', 'olive', 'dawn'], linzaGlass: ['clear', 'matte'], linzaScene: ['01', '02', '03', '04', '07', '08'], theme: ['classic', 'technika', '3d', 'linza'], palette: Object.keys(palettes), appearance: ['light', 'dark', 'auto'], scene: ['scene', 'separate'], motion: ['on'], particles: ['dot'] }; return !!choices[key] && choices[key].includes(value); }
        setPreference(key, value) { var _a, _b, _c, _d; if (!this.valid(key, value))
            return; const focused = (_b = (_a = this.popup) === null || _a === void 0 ? void 0 : _a.querySelector(':focus')) === null || _b === void 0 ? void 0 : _b.dataset; this.prefs[key] = value; try {
            if (!((_c = window.isDemoMode) === null || _c === void 0 ? void 0 : _c.call(window)))
                (window.TehnikaLook || localStorage).setItem('tehnika-appearance', JSON.stringify(this.prefs));
        }
        catch (_e) { } this.applyAppearance(); this.renderAppearance(); if (focused === null || focused === void 0 ? void 0 : focused.key)
            (_d = this.popup.querySelector('[data-key="' + focused.key + '"][data-value="' + focused.value + '"]')) === null || _d === void 0 ? void 0 : _d.focus({ preventScroll: true }); }
        translateTree(root) {
            for (const node of root.querySelectorAll('*')) {
                if (!node.children.length && node.textContent.trim()) {
                    if (!node.dataset.originalText)
                        node.dataset.originalText = node.textContent;
                    node.textContent = T(node.dataset.originalText);
                }
                if (node.hasAttribute('aria-label')) {
                    if (!node.dataset.originalAria)
                        node.dataset.originalAria = node.getAttribute('aria-label');
                    node.setAttribute('aria-label', T(node.dataset.originalAria));
                }
            }
        }
        setLanguage() {
            this.setAttribute('lang', I18n.language);
            I18n.apply(this.shadowRoot);
            for (const n of this.shadowRoot.querySelectorAll('[data-lcd-kind]')) {
                const text = I18n.language === 'en' ? n.dataset.lcdEn : n.dataset.lcdUk;
                if (n.dataset.lcdKind === 'label')
                    n.setAttribute('aria-label', text);
                else
                    n.textContent = text;
            }
            this.menu.setAttribute('aria-label', T('Налаштування системи'));
            this.menu.querySelector('h2').textContent = I18n.language === 'uk' ? 'Налаштування системи' : 'System Setup';
            this.menu.querySelector('.settings-home').setAttribute('aria-label', T('На головний екран'));
            for (const [id, title] of menus) {
                const b = this.menu.querySelector('[data-settings-menu="' + id + '"]');
                b.textContent = I18n.language === 'uk' ? title : setupNames[id];
                b.setAttribute('aria-label', b.textContent);
            }
            this.renderAppearance();
            this.setTelemetry(this.data, this.scale ? this.scale * 1000 : null, this.lastAt || 0, this.microSample);
        }
        setSystemTheme(value) { this.nativeKnown = true; this.night = !!value; this.applyAppearance(); }
        applyAppearance() {
            var _a, _b, _c;
            const p = this.prefs, dark = p.appearance === 'dark' || p.appearance === 'auto' && (this.nativeKnown ? this.night : !!((_a = this.media) === null || _a === void 0 ? void 0 : _a.matches));
            this.dataset.theme = p.theme === 'classic' ? 'classic' : 'technika';
            this.dataset.look = p.theme === '3d' ? '3d' : 'flat';
            this.dataset.palette = p.theme === 'technika' && p.palette !== 'classic' ? p.palette : 'olive';
            this.dataset.appearance = dark ? 'dark' : 'light';
            this.dataset.scene = p.scene;
            this.dataset.motion = p.motion;
            this.dataset.frame = 'on';
            (_c = (_b = this.screen) === null || _b === void 0 ? void 0 : _b.querySelector('.status')) === null || _c === void 0 ? void 0 : _c.setAttribute('fill', this.dataset.theme === 'classic' ? '#fff' : 'url(#tehnika-technika-status)');
            for (const path of this.shadowRoot.querySelectorAll('.gauge .fill'))
                path.setAttribute('stroke', this.dataset.theme === 'classic' ? 'url(#tehnika-lcd-arc)' : 'url(#tehnika-technika-power)');
            if (window.TehnikaLinza)
                window.TehnikaLinza.appearance(this);
            this.update3d();
            this.fitPicture();
            this.syncFlowEngine();
            this.dispatchEvent(new CustomEvent('appearance', { detail: { dark }, bubbles: true }));
        }
        openAppearance() { var _a; this.container.setAttribute('data-pop-open', ''); const toast = this.shadowRoot.querySelector('.lcd-toast'); if (toast)
            toast.hidden = true; this.popup.hidden = false; const top = Math.max(0, this.popup.getBoundingClientRect().top); this.popup.style.maxHeight = Math.max(100, (((_a = window.visualViewport) === null || _a === void 0 ? void 0 : _a.height) || innerHeight) - top - 12) + 'px'; this.appearanceTrigger.setAttribute('aria-expanded', 'true'); this.renderAppearance(); this.popup.querySelector('button').focus(); }
        closeAppearance(focus = true) { this.popup.hidden = true; this.container.removeAttribute('data-pop-open'); this.appearanceTrigger.setAttribute('aria-expanded', 'false'); if (focus)
            this.appearanceTrigger.focus(); }
        renderAppearance() {
            var _a;
            const icons = { auto: '<circle cx="12" cy="12" r="8.5"/><path d="M12 3.5a8.5 8.5 0 0 1 0 17z" fill="currentColor"/>', light: '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M2 12h2M20 12h2M5 5l1.4 1.4M17.6 17.6 19 19M5 19l1.4-1.4M17.6 6.4 19 5"/>', dark: '<path d="M20 14.5A8 8 0 0 1 9.5 4a8 8 0 1 0 10.5 10.5z"/>' };
            const button = (key, v, label, icon = false) => '<button type="button" data-key="' + key + '" data-value="' + v + '" aria-label="' + label + '" aria-pressed="' + (this.prefs[key] === v) + '">' + (icon ? MenuIcons.svg(v, 'ap-color-icon') : '') + '<span class="' + (key === 'theme' ? 'ap-theme-' + v : '') + '">' + label + '</span></button>';
            const row = (key, title, items) => '<span class="ap-label" id="ap-' + key + '">' + title + '</span><div class="ap-seg" role="group" aria-labelledby="ap-' + key + '">' + items.map(([v, label]) => button(key, v, label)).join('') + '</div>';
            this.popup.innerHTML = '<header class="ap-heading"><h2 id="appearance-title">Оформлення</h2><button type="button" class="close-appearance" data-close aria-label="Закрити оформлення">×</button></header><div class="ap-grid">' +
                '<span class="ap-label" id="ap-appearance">Вигляд</span><div class="ap-seg ap-look" role="group" aria-labelledby="ap-appearance">' + [['auto', 'Авто'], ['light', 'Світла'], ['dark', 'Темна']].map(([v, label]) => button('appearance', v, label, true)).join('') + '</div>' +
                row('theme', 'Тема', [['classic', 'КЛАСіК'], ['technika', 'ТЕХНіКА'], ['3d', '3D']]) +
                '<span class="ap-label" id="ap-palette">' + T('Палітра') + ' — ' + T(palettes[this.prefs.palette]) + '</span><div class="ap-swatches" role="group" aria-labelledby="ap-palette">' +
                Object.entries(palettes).map(([value, label]) => '<button type="button" data-key="palette" data-value="' + value + '" aria-label="' + label + '" aria-pressed="' + (this.prefs.palette === value) + '"></button>').join('') +
                '</div>' +
                (this.prefs.theme === '3d' ? row('scene', 'Режим 3D', [['scene', 'Сцена'], ['separate', 'Окремо']]) : '') +
                '</div>';
            const tileEntry = document.createElement('button');
            tileEntry.type = 'button';
            tileEntry.id = 'tileEntry';
            tileEntry.innerHTML = MenuIcons.svg('tiles', 'tileLogo') + '<span>' + (I18n.language === 'uk' ? 'Плитки та шкали' : 'Tiles and scales') + '</span><svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round" stroke-width="2.3" aria-hidden="true"><path d="M9 6l6 6-6 6"/></svg>';
            tileEntry.onclick = () => { this.closeAppearance(false); document.querySelector('[data-config="panel"]').click(); };
            if (!((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window))) {
                const font = document.createElement('slot');
                font.name = 'font';
                const styles = document.createElement('div');
                styles.className = 'strip-style';
                styles.innerHTML = '<span class="ap-label" id="ap-strip">Стиль смуги й плиток</span><div class="ap-seg" role="group" aria-labelledby="ap-strip"></div>';
                const choices = styles.querySelector('.ap-seg');
                const sync = () => { for (const item of choices.children)
                    item.setAttribute('aria-pressed', String(item.dataset.stripStyle === (document.documentElement.dataset.tileStyle || 'line'))); };
                for (const [value, label] of [['line', 'Лінія'], ['segments', 'Сегменти'], ['glass', 'Заливка']]) {
                    const item = document.createElement('button');
                    item.type = 'button';
                    item.dataset.stripStyle = value;
                    item.textContent = T(label);
                    item.onclick = () => { this.dispatchEvent(new CustomEvent('stripstylechange', { detail: value })); sync(); };
                    choices.append(item);
                }
                sync();
                this.popup.append(font, styles, tileEntry);
            }
            if (window.TehnikaLinza)
                window.TehnikaLinza.options(this);
            this.translateTree(this.popup);
        }
        closeMenu() { this.menu.hidden = true; this.removeAttribute('data-settings-open'); this.screen.toggleAttribute('hidden', false); this.syncFlowEngine(); this.gear.focus(); }
        back() { var _a, _b; if ((_a = this.settingsBack) === null || _a === void 0 ? void 0 : _a.call(this))
            return true; if ((_b = this.stationBack) === null || _b === void 0 ? void 0 : _b.call(this))
            return true; if (!this.popup.hidden) {
            this.closeAppearance();
            return true;
        } if (!this.menu.hidden) {
            this.closeMenu();
            return true;
        } return false; }
        notice(text, tip = false) { let n = this.shadowRoot.querySelector('.lcd-toast'); if (!n) {
            n = document.createElement('div');
            n.className = 'lcd-toast';
            n.setAttribute('role', 'status');
            this.container.append(n);
        } n.toggleAttribute("data-tip", tip); n.hidden = false; n.textContent = text; clearTimeout(this.toastTimer); this.toastTimer = setTimeout(() => n.hidden = true, tip ? 4600 : 1500); }
        setBatteryDisplay(display) {
            const changed = JSON.stringify(this.batteryDisplay) !== JSON.stringify(display);
            this.batteryDisplay = display;
            this.renderBatteryDisplay();
            if (changed)
                this.dispatchEvent(new Event('batterydisplaychange'));
        }
        setBatteryReading(choice, title) {
            if (this.readingChoice === choice && this.readingTitle === title)
                return;
            this.readingChoice = choice;
            this.readingTitle = title;
            this.renderBatteryDisplay();
        }
        renderBatteryDisplay() {
            var _a, _b, _c, _d;
            // The indicator is a display preference. Consumers of batteryMode still see the inverter mode.
            const mode = ((_a = this.batteryDisplay) === null || _a === void 0 ? void 0 : _a.mode) || 'soc', aggregate = (_b = this.batteryDisplay) === null || _b === void 0 ? void 0 : _b.aggregate;
            this.dataset.batteryMode = mode;
            const choice = aggregate ? 'auto' : this.readingChoice || 'auto';
            const raw = aggregate ? this.batteryDisplay.soc : (_c = this.data) === null || _c === void 0 ? void 0 : _c.soc;
            const supportsSoc = mode === 'soc' || mode === 'lithium', active = supportsSoc || mode === 'voltage';
            const allowReportedSoc = supportsSoc || mode === 'voltage' && (choice === 'soc' || choice === 'both');
            const soc = allowReportedSoc && Number.isFinite(raw) && raw >= 0 && raw <= 100 ? raw : null;
            const v = this.batteryDisplay ? this.batteryDisplay.voltage : (_d = this.data) === null || _d === void 0 ? void 0 : _d.demoVoltage;
            const voltage = active && !aggregate && Number.isFinite(v) && v > 0 && Math.round(v * 100) !== 65535 && Math.round(v * 10) !== 65535 ? v : null;
            const volts = voltage === null ? '—' : voltage.toFixed(1) + 'V';
            const showVolts = choice === 'voltage' || (choice === 'auto' ? mode === 'voltage' : soc === null);
            const pair = choice === 'both' && soc !== null && voltage !== null;
            const reading = this.shadowRoot.querySelector('[data-battery-reading]');
            const label = reading.querySelector('[data-soc]'), second = reading.querySelector('[data-battery-volts]');
            label.textContent = showVolts ? volts : soc === null ? '—' : Math.round(soc) + '%';
            label.setAttribute('y', pair ? '-18' : '-10');
            second.textContent = pair ? volts : '';
            reading.toggleAttribute('data-pair', pair);
            reading.toggleAttribute('data-wide', showVolts && volts.length > 5);
            const level = soc === null ? '' : soc < 30 ? 'low' : soc < 50 ? 'mid' : 'ok';
            label.dataset.level = showVolts ? '' : level;
            const prefix = aggregate ? (I18n.language === 'uk' ? 'Середній SOC двох інверторів' : 'Mean SOC of two inverters') : showVolts ? T('Напруга') : 'SOC';
            const description = prefix + ': ' + label.textContent + (pair ? ', ' + T('Напруга') + ': ' + volts : '');
            label.setAttribute('aria-label', description);
            const editable = !!this.readingChoice && !aggregate && !this.hasAttribute('data-locked') && mode !== 'none';
            if (editable) {
                reading.setAttribute('role', 'button');
                reading.setAttribute('tabindex', '0');
            }
            else {
                reading.removeAttribute('role');
                reading.removeAttribute('tabindex');
            }
            reading.setAttribute('aria-label', editable ? description + '. ' + this.readingTitle + '. ' + T('Змінити показник АКБ') : description);
            const fill = this.shadowRoot.querySelector('.bat-fill');
            if (fill) {
                fill.setAttribute('width', soc === null ? '0' : (34.8 * soc / 100).toFixed(2));
                fill.setAttribute('fill', soc === null ? 'none' : 'url(#tehnika-bat-' + level + ')');
            }
        }
        setTelemetry(data, nominal, at, sample = null) {
            var _a, _b, _c, _d;
            if (this.id === 'lcd') {
                this.microSample = (sample === null || sample === void 0 ? void 0 : sample.profile) === 'micro-2250-4' ? sample : null;
                if (this.microSample && !this.micro)
                    this.micro = window.MicroCard.attach(this);
                (_a = this.micro) === null || _a === void 0 ? void 0 : _a.render(this.microSample);
            }
            this.lastAt = at;
            this.data = data || {};
            this.scale = typeof nominal === 'number' && nominal > 0 ? nominal / 1000 : null;
            for (const g of A.gaugeLayout) {
                const value = this.data[g.source], valid = typeof value === 'number' && Number.isFinite(value), node = this.shadowRoot.querySelector('[data-gauge="' + g.key + '"]');
                node.querySelector('.value').textContent = valid ? (Math.sign(value) * Math.round(Math.abs(value) / 10) / 100).toFixed(2) : '—';
                node.querySelector('.value').toggleAttribute('data-unavailable', !valid);
                node.querySelector('[data-scale]').textContent = this.scale === null ? '—' : this.scale.toFixed(1);
                node.setAttribute('aria-label', (I18n.language === 'en' ? g.english : g.label) + ': ' + (valid ? (value / 1000).toFixed(2) + ' ' + T('кВт') : T('немає даних')));
                const f = valid && this.scale ? Math.min(1, Math.abs(value) / (this.scale * 1000)) : 0, path = f ? A.arc(0, f) : '';
                node.querySelector('.fill').setAttribute('d', path);
                (_b = node.querySelector('.fill-gloss')) === null || _b === void 0 ? void 0 : _b.setAttribute('d', path);
                for (const p of node.querySelectorAll('.hud-fill,.hud-glow,.hud-edge'))
                    p.setAttribute('d', f ? A.arc3d(f) : '');
                node.toggleAttribute('data-active', f > 0);
            }
            this.renderBatteryDisplay();
            const state = { 0: 'Wait', 1: 'Check', 2: 'ON', 3: 'Alarm', 4: 'Fault' }[this.data.stateCode] || '—', status = this.shadowRoot.querySelector('[data-status-label]');
            status.textContent = state;
            status.toggleAttribute('data-long', state.length > 4);
            status.toggleAttribute('data-on', state === 'ON');
            this.screen.dataset.status = state === '—' ? 'missing' : /Alarm|Fault/.test(state) ? 'fault' : 'normal';
            const off = this.data.gridConnected === 0 || (this.data.gridConnected == null && typeof this.data.gridVoltage === 'number' && this.data.gridVoltage < 20);
            this.toggleAttribute('data-grid-off', off);
            for (const w of A.wireLayout) {
                const node = this.shadowRoot.querySelector('[data-wire="' + w.name + '"]'), key = w.name === 'solar' ? 'pv' : w.name, power = this.data[key];
                node.toggleAttribute('data-disconnected', w.name === 'grid' && off);
                ((_c = this.flowPower) !== null && _c !== void 0 ? _c : (this.flowPower = {}))[w.name] = typeof power === 'number' ? Math.abs(power) : 0;
                node.dataset.flow = typeof power !== 'number' || Math.abs(power) < 5 || w.name === 'grid' && off ? 'off' : (w.name === 'battery' ? -power : power) > 0 ? 'forward' : 'backward';
            }
            this.screen.dataset.batteryFlow = typeof this.data.battery !== 'number' ? 'idle' : this.data.battery < -5 ? 'charge' : this.data.battery > 5 ? 'discharge' : 'idle';
            this.screen.dataset.gridFlow = off ? 'idle' : this.data.grid < -5 ? 'export' : this.data.grid > 5 ? 'import' : 'idle';
            const clock = this.shadowRoot.querySelector('[data-clock]');
            clock.textContent = at ? new Date(at).toLocaleString(I18n.locale, { hour12: false }) : '—';
            this.shadowRoot.querySelector('[data-weekday]').textContent = at ? new Date(at).toLocaleDateString(I18n.locale, { weekday: 'short' }) : '';
            for (const name of A.poleWireNames) {
                const wire = this.wires[name];
                if (!wire)
                    continue;
                const shown = this.dataset.look === '3d' && !off && ((this.dataset.scene === 'scene') === name.startsWith('pole_scene_'));
                wire.dataset.flow = shown && Math.abs(this.data.grid || 0) >= 5 ? (this.data.grid > 0 ? 'forward' : 'backward') : 'off';
                ((_d = this.flowPower) !== null && _d !== void 0 ? _d : (this.flowPower = {}))[name] = Math.abs(this.data.grid || 0);
            }
            this.update3d();
            this.syncFlowEngine();
        }
        syncFlowEngine() {
            const reduce = typeof matchMedia === "function" && matchMedia("(prefers-reduced-motion: reduce)").matches;
            const active = this.isConnected && this.menu.hidden && !this.screen.hasAttribute("hidden") && !document.hidden && !this.directPaused && this.dataset.motion !== "off" && !this.hasAttribute("data-direct-stale") && this.dataset.theme === "technika" && !reduce && this.wires
                && Object.values(this.wires).some(wire => (wire === null || wire === void 0 ? void 0 : wire.dataset.flow) !== "off");
            if (this.hasAttribute('data-lab') && window.TehnikaLinza) {
                window.TehnikaLinza.sync(this, active);
                return;
            }
            if (active && !this.flowFrame) {
                this.flowLast = performance.now();
                this.flowFrame = requestAnimationFrame(now => this.flowTick(now));
            }
            else if (!active && this.flowFrame) {
                cancelAnimationFrame(this.flowFrame);
                this.flowFrame = 0;
            }
            if (!active && this.wires)
                for (const wire of Object.values(this.wires))
                    clearFlowLayer(wire === null || wire === void 0 ? void 0 : wire.querySelector(".flow-layer"));
        }
        flowTick(now) {
            var _a, _b, _c, _d, _e;
            var _f;
            this.flowFrame = 0;
            const dt = Math.min(.1, Math.max(0, (now - this.flowLast) / 1000));
            this.flowLast = now;
            const appearance = this.dataset.appearance;
            const svg = "http://www.w3.org/2000/svg";
            const make = (tag, attrs) => { const node = document.createElementNS(svg, tag); for (const [k, v] of Object.entries(attrs))
                node.setAttribute(k, v); return node; };
            // Speed and the number of particles follow the power on each line: a quiet line crawls, a busy one streams.
            for (const [name, wire] of Object.entries((_a = this.wires) !== null && _a !== void 0 ? _a : {})) {
                const layer = wire === null || wire === void 0 ? void 0 : wire.querySelector(".flow-layer");
                if (!layer)
                    continue;
                const direction = wire.dataset.flow;
                if (direction === "off") {
                    if (layer.firstChild || layer.dataset.key)
                        clearFlowLayer(layer);
                    continue;
                }
                const state = (_c = (_f = ((_b = this.flowState) !== null && _b !== void 0 ? _b : (this.flowState = {})))[name]) !== null && _c !== void 0 ? _c : (_f[name] = { phase: Math.random(), sparks: [] });
                const track = wire.querySelector(".wire-track");
                if (!state.length || state.track !== track) {
                    state.track = track;
                    state.length = track.getTotalLength();
                }
                const share = Math.min(1, Math.max(.05, ((_e = (_d = this.flowPower) === null || _d === void 0 ? void 0 : _d[name]) !== null && _e !== void 0 ? _e : 0) / Math.max(1, (this.scale || 1) * 1000)));
                const duration = 3.4 - 2.2 * share;
                const count = Math.max(1, Math.round(1 + share * 3));
                state.phase = (state.phase + dt / duration) % 1;
                const key = `${count}|${appearance}`;
                if (layer.dataset.key !== key) {
                    layer.dataset.key = key;
                    layer.dataset.level = String(Math.min(4, count));
                    layer.replaceChildren();
                    state.sparks = [];
                    for (let index = 0; index < count; index++) {
                        const group = make("g", { class: "technika-particle" });
                        group.innerHTML = '<circle r="3.7" class="particle-halo" opacity=".22"/><circle r="2.5" class="particle-edge"/><circle r="1.9" class="particle-body"/><circle r=".85" cx="-.52" cy="-.58" fill="#f6fcea"/>';
                        layer.append(group);
                    }
                }
                const sign = direction === "forward" ? 1 : -1;
                const at = (distance) => track.getPointAtLength(Math.min(state.length, Math.max(0, distance)));
                for (let index = 0; index < count; index++) {
                    const node = layer.children[index];
                    const t = (state.phase + index / count) % 1;
                    const distance = state.length * (sign > 0 ? t : 1 - t);
                    const point = at(distance);
                    const alpha = Math.min(1, t * 7, (1 - t) * 7).toFixed(3);
                    node.setAttribute("opacity", alpha);
                    node.setAttribute("transform", `translate(${point.x.toFixed(2)} ${point.y.toFixed(2)})`);
                }
            }
            this.syncFlowEngine();
        }
        setPaused(paused) { var _a; this.directPaused = !!paused; (_a = this.micro) === null || _a === void 0 ? void 0 : _a.stale(); this.toggleAttribute('data-direct-paused', !!paused); this.syncFlowEngine(); }
        setStale(stale) { var _a; this.screen.dataset.stale = String(!!stale); this.toggleAttribute('data-direct-stale', !!stale); (_a = this.micro) === null || _a === void 0 ? void 0 : _a.stale(); this.syncFlowEngine(); }
        update3d() {
            if (!this.screen || this.dataset.look !== '3d')
                return;
            const night = this.dataset.appearance === 'dark', scene = this.prefs.scene === 'scene', outage = this.hasAttribute('data-grid-off');
            this.toggleAttribute('data-night', night);
            for (const image of this.screen.querySelectorAll('[data-obj3d],[data-scene3d]')) {
                const bg = image.hasAttribute('data-scene3d'), inGauge = !!image.closest('.sep3d');
                if (bg && !scene || inGauge && scene) {
                    image.removeAttribute('href');
                    continue;
                }
                const name = bg ? 'scene' : image.dataset.obj3d;
                const file = bg ? 'scene_' + (night ? 'night' : 'day') + '_summer' + (outage ? '_outage' : '') : name === 'grid' && outage ? 'grid_' + (night ? 'night' : 'day') + '_summer_outage' : null;
                const href = file ? A.asset3d(file) : A.picture3d(name, night);
                if (image.getAttribute('href') !== href)
                    image.setAttribute('href', href);
            }
        }
        // Keep the dials round. A wider viewport moves the stations apart and
        // lengthens only the horizontal sections of the paths between them.
        fitPicture() {
            var _a, _b, _c;
            const svg = this.screen;
            if (!this.menu.hidden || this.id !== 'lcd')
                return;
            const box = svg.getBoundingClientRect();
            if (!box.width || !box.height)
                return;
            const fixed = this.dataset.look === '3d' && this.dataset.scene === 'scene';
            const half = fixed || !((_a = this.wideView) === null || _a === void 0 ? void 0 : _a.matches) ? 0 : Math.max(0, Math.floor((box.width * 268 / box.height - 400) / 2));
            const glass = this.hasAttribute('data-lab');
            if (half === this.pictureHalf && glass === this.pictureGlass)
                return;
            this.pictureHalf = half;
            this.pictureGlass = glass;
            const offset = this.wideOffset = Math.round(half * .78);
            const translate = (node, x, y) => node.setAttribute('transform', 'translate(' + x + ' ' + y + ')');
            svg.setAttribute('viewBox', [-half, 0, 400 + 2 * half, 268].join(' '));
            translate(this.appearanceTrigger, 25 - half, 24);
            translate(this.gear, 373 + half, 24);
            (_b = this.micro) === null || _b === void 0 ? void 0 : _b.place();
            for (const { key, x, y } of A.gaugeLayout) {
                const cx = x + (x < 200 ? -offset : offset);
                translate(svg.querySelector('[data-gauge="' + key + '"]'), cx, y);
                // The SOC/voltage toggle is a sibling with its own touch target.
                if (key === 'battery_power')
                    translate(svg.querySelector('[data-battery-reading]'), cx, y);
            }
            if (glass) {
                this.syncFlowEngine();
                return;
            }
            for (const { name, from, bendX, to } of A.wireLayout) {
                const line = this.wires[name], track = line === null || line === void 0 ? void 0 : line.querySelector('.wire-track');
                if (!track)
                    continue;
                const dx = bendX < 200 ? -offset : offset, turn = Math.round(dx / 2);
                const start = from[0] < 130 || from[0] > 270 ? dx : 0, end = dx - start;
                const path = 'M' + (from[0] + start) + ' ' + from[1] + 'H' + (bendX + turn) + 'V' + to[1] + 'H' + (to[0] + end);
                track.setAttribute('d', path);
                for (const motion of line.querySelectorAll('animateMotion'))
                    motion.setAttribute('path', path);
                for (const a of line.querySelectorAll('path.forward,path.backward'))
                    translate(a, a.classList.contains('forward') ? end : start, 0);
                const outage = line.querySelector('.grid-outage');
                if (outage)
                    translate(outage, turn, 0);
                if ((_c = this.flowState) === null || _c === void 0 ? void 0 : _c[name])
                    this.flowState[name].length = 0;
            }
        }
        compatibility() {
            var _a;
            const legacy = !window.CSS || !CSS.supports || !CSS.supports('width', '1cqi');
            this.wideView = (_a = window.matchMedia) === null || _a === void 0 ? void 0 : _a.call(window, '(orientation:landscape) and (max-height:600px)');
            const resize = () => { this.fitPicture(); const width = this.getBoundingClientRect().width; if (width > 0) {
                this.style.setProperty('--lcd-cqi', width / 100 + 'px');
                if (legacy) {
                    const surface = this.menu.querySelector('.lcd-surface');
                    surface.style.height = width * 268 / 400 + 'px';
                }
            } };
            if (legacy) {
                const style = this.shadowRoot.querySelector('style');
                style.textContent = style.textContent.replace(/(-?(?:\d+\.?\d*|\.\d+))cqi\b/g, (_, n) => 'calc(' + n + ' * var(--lcd-cqi))');
            }
            if (window.ResizeObserver) {
                this.observer = new ResizeObserver(resize);
                this.observer.observe(this);
                this.observer.observe(this.screen);
            }
            else {
                this.resizeHandler = resize;
                window.addEventListener('resize', resize);
            }
            resize();
        }
    }
    customElements.define('tehnika-lcd', TehnikaLcd);
})();
