/* Approved 02-B plate and live overlays. Values are normalized W supplied by card.js.
 * This renderer has no inverter transport, entity discovery or storage of its own. */
(() => {
  'use strict';
  const source = document.currentScript?.src || document.baseURI;
  const stylesheet = new URL('stations02b.css', source).href;
  const plate = new URL('stations02b/scene.png', source).href;
  const NS = 'http://www.w3.org/2000/svg';
  const KEYS = ['pv', 'grid', 'battery', 'load'];
  const ROLES = { pv: 'green', grid: 'orange', battery: 'green', load: 'orange' };
  const NAMES = { pv: ['Solar', 'Сонце'], grid: ['Grid', 'Мережа'], battery: ['Battery', 'Акумулятор'], load: ['House', 'Будинок'] };
  const PATHS = {
    pv: { d: 'M350 360 V414 Q350 444 380 444 H682', start: [350, 360], end: [682, 444] },
    grid: { d: 'M854 444 H1156 Q1186 444 1186 414 V360', start: [854, 444], end: [1186, 360] },
    battery: { d: 'M682 525 H380 Q350 525 350 555 V609', start: [682, 525], end: [350, 609] },
    load: { d: 'M854 525 H1156 Q1186 525 1186 555 V609', start: [854, 525], end: [1186, 609] }
  };
  const SHAPES = {
    pv: '<circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5"/>',
    grid: '<path d="M9 3h6l3 18M9 3 6 21M7 9h10M5 15h14M9 21l6-6-6-6h6"/>',
    battery: '<path d="M8 4h8v2h3v15H5V6h3V4m0 7h8m-8 4h8"/>',
    load: '<path d="m3 11 9-8 9 8v10h-6v-7H9v7H3V11"/>',
    energy: '<path d="m14 2-9 12h7l-2 8 9-12h-7l2-8Z"/>',
    appearance: '<circle cx="12" cy="12" r="10" stroke-width="1.7"/><circle cx="12" cy="12" r="7.7" stroke-width=".6" opacity=".6"/><path d="M8.4 8.6h7.2M12 8.6v8" stroke-width="2" stroke-linecap="square"/>',
    settings: '<path d="m9.3 3-.6 2.3-1.4.8-2.3-.6-2.7 4.6 1.7 1.7v1.6l-1.7 1.7 2.7 4.6 2.3-.6 1.4.8.6 2.3h5.4l.6-2.3 1.4-.8 2.3.6 2.7-4.6-1.7-1.7v-1.6l1.7-1.7L19 5.5l-2.3.6-1.4-.8-.6-2.3Z"/><circle cx="12" cy="12" r="3.2"/>'
  };
  const finite = value => typeof value === 'number' && Number.isFinite(value);
  const clamp = (value, min, max) => Math.max(min, Math.min(max, value));
  const fraction = (watts, scale) => finite(watts) && finite(scale) && scale > 0 ? clamp(Math.abs(watts) / (scale * 1000), 0, 1) : 0;
  // 5 W is the existing card flow threshold. It never changes the numeric readout.
  const count = (watts, scale) => finite(watts) && Math.abs(watts) >= 5 && finite(scale) && scale > 0
    ? clamp(Math.ceil(Math.sqrt(Math.abs(watts) / (scale * 1000)) * 4), 1, 5) : 0;
  const endpointOpacity = t => {
    const smooth = x => { const v = clamp(x, 0, 1); return v * v * (3 - 2 * v); };
    return smooth(t / .14) * smooth((1 - t) / .14);
  };
  // The four approved routes consist of lines and quadratic bends. Sampling
  // their coordinates directly is independent of WebView layout: a detached or
  // hidden SVG can report a zero native length and poison every later frame.
  // Build the equal-distance cache once, before the scene is attached.
  function routeGeometry(path) {
    const tokens = path.match(/[MHVLQ]|[-+]?(?:\d*\.)?\d+/g) || [];
    const vertices = [];
    let index = 0, point = { x: 0, y: 0 };
    const number = () => Number(tokens[index++]);
    const add = next => { vertices.push(next); point = next; };
    while (index < tokens.length) {
      const command = tokens[index++];
      if (command === 'M' || command === 'L') add({ x: number(), y: number() });
      else if (command === 'H') add({ x: number(), y: point.y });
      else if (command === 'V') add({ x: point.x, y: number() });
      else if (command === 'Q') {
        const start = point, control = { x: number(), y: number() }, end = { x: number(), y: number() };
        for (let n = 1; n <= 128; n++) {
          const t = n / 128, u = 1 - t;
          add({ x: u * u * start.x + 2 * u * t * control.x + t * t * end.x,
            y: u * u * start.y + 2 * u * t * control.y + t * t * end.y });
        }
      } else throw new Error('Unsupported station route command');
    }
    const distances = [0];
    for (let n = 1; n < vertices.length; n++) distances.push(distances[n - 1] + Math.hypot(vertices[n].x - vertices[n - 1].x, vertices[n].y - vertices[n - 1].y));
    const length = distances[distances.length - 1];
    if (!finite(length) || length <= 0) throw new Error('Invalid station route length');
    let segment = 1;
    const points = Array.from({ length: 257 }, (_, n) => {
      const distance = length * n / 256;
      while (segment < distances.length - 1 && distances[segment] < distance) segment++;
      const a = vertices[segment - 1], b = vertices[segment], span = distances[segment] - distances[segment - 1];
      const mix = span > 0 ? (distance - distances[segment - 1]) / span : 0;
      return { x: a.x + (b.x - a.x) * mix, y: a.y + (b.y - a.y) * mix };
    });
    return { length, points };
  }
  const svgNode = (name, attrs = {}) => {
    const node = document.createElementNS(NS, name);
    for (const [key, value] of Object.entries(attrs)) node.setAttribute(key, String(value));
    return node;
  };
  const icon = key => `<svg viewBox="0 0 24 24" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linejoin="round" stroke-linecap="round">${SHAPES[key] || SHAPES.energy}</svg>`;
  let sequence = 0;

  function create(card) {
    const id = 'stations02b-' + (++sequence);
    let data = { visible: false, motion: true, scale: null, stale: true };
    let destroyed = false, inView = true, raf = 0, previousTime = 0, lastContext, frameRequestedAt = 0, frameCount = 0;
    let width = 360, extrasOpen = false, metrics = [], hold = 0, held = false, holdStart;
    const listeners = [];
    const element = document.createElement('section');
    element.className = 'stations02b';
    element.setAttribute('aria-label', 'Чотири станції · 02-B');
    const link = document.createElement('link');
    link.rel = 'stylesheet'; link.href = stylesheet;
    element.append(link);
    const header = document.createElement('div'); header.className = 'device-header';
    header.innerHTML = `<button class="appearance-button" type="button" aria-haspopup="dialog" aria-expanded="false" data-open-appearance>${icon('appearance')}</button><button class="station-settings-button" type="button" aria-haspopup="dialog" data-gear>${icon('settings')}</button>`;
    element.append(header);
    const appearance = header.querySelector('.appearance-button'), settings = header.querySelector('.station-settings-button');
    const top = document.createElement('div'); top.className = 'metric-grid'; element.append(top);
    const wrap = document.createElement('div'); wrap.className = 'scene-wrap';
    const scene = svgNode('svg', { viewBox: '0 0 1536 1024', role: 'img', 'aria-labelledby': id + '-title' });
    scene.innerHTML = `<title id="${id}-title">Енергетичні потоки</title><defs><filter id="${id}-stream-glow" x="-60%" y="-100%" width="220%" height="300%"><feGaussianBlur stdDeviation="7"/></filter><filter id="${id}-led-glow" x="-50%" y="-100%" width="200%" height="300%"><feGaussianBlur stdDeviation="3"/></filter><radialGradient id="${id}-ball-green"><stop stop-color="#f6fff5"/><stop offset=".25" stop-color="#c6ffd5"/><stop offset=".48" stop-color="#3fff87" stop-opacity=".9"/><stop offset="1" stop-color="#24ed69" stop-opacity="0"/></radialGradient><radialGradient id="${id}-ball-orange"><stop stop-color="#fffaf1"/><stop offset=".25" stop-color="#ffe5b5"/><stop offset=".48" stop-color="#ffa93c" stop-opacity=".9"/><stop offset="1" stop-color="#ff982f" stop-opacity="0"/></radialGradient></defs>`;
    const image = svgNode('image', { href: plate, width: 1536, height: 1024 }); image.dataset.stationsPlate = ''; scene.append(image);
    const defs = scene.querySelector('defs'), streams = svgNode('g', { 'aria-hidden': 'true' }), leds = svgNode('g', { 'aria-hidden': 'true' }), particles = svgNode('g', { 'aria-hidden': 'true' });
    scene.append(streams, leds, particles);
    // A compact marker belongs to the grid miniature, not a text banner above the card.
    const gridMarker = svgNode('g', { class: 'grid-status-marker', transform: 'translate(1294 390)', role: 'img', 'data-grid-status': 'unknown' });
    const gridMarkerTitle = svgNode('title'); gridMarker.append(gridMarkerTitle);
    gridMarker.append(svgNode('circle', { r: 40, class: 'grid-status-disc' }));
    const gridOfflineSymbol = svgNode('g', { class: 'grid-status-offline', fill: 'none', stroke: 'currentColor', 'stroke-width': 5, 'stroke-linecap': 'round', 'stroke-linejoin': 'round' });
    gridOfflineSymbol.append(svgNode('path', { d: 'M-8-20v11M8-20v11M-15-9H15V-1A15 15 0 0 1 0 14V24M-24-24L24 24' }));
    const gridUnknownSymbol = svgNode('g', { class: 'grid-status-unknown', fill: 'none', stroke: 'currentColor', 'stroke-width': 5, 'stroke-linecap': 'round' });
    gridUnknownSymbol.append(svgNode('path', { d: 'M-9-12A10 10 0 1 1 4-2C0 0 0 3 0 6' }), svgNode('circle', { cx: 0, cy: 17, r: 2.5, fill: 'currentColor', stroke: 'none' }));
    gridMarker.append(gridOfflineSymbol, gridUnknownSymbol); scene.append(gridMarker); wrap.append(scene); element.append(wrap);
    const bottom = document.createElement('div'); bottom.className = 'metric-grid'; element.append(bottom);
    const toggle = document.createElement('button'); toggle.type = 'button'; toggle.className = 'disclosure'; toggle.setAttribute('aria-expanded', 'false'); toggle.setAttribute('aria-controls', id + '-extras');
    toggle.innerHTML = '<span class="grid-icon" aria-hidden="true"><i></i><i></i><i></i><i></i></span><span class="disclosure-label"></span><span class="chevron" aria-hidden="true"></span>'; element.append(toggle);
    const extras = document.createElement('div'); extras.id = id + '-extras'; extras.hidden = true;
    const extraGrid = document.createElement('div'); extraGrid.className = 'extra-grid'; extras.append(extraGrid); element.append(extras);
    const cards = {}, pools = {}, extraCards = [];

    function on(target, event, callback, options) { target.addEventListener(event, callback, options); listeners.push(() => target.removeEventListener(event, callback, options)); }
    function emit(name, detail) { element.dispatchEvent(new CustomEvent('stations02b-' + name, { detail, bubbles: true, composed: true })); }
    function tr(en, uk) { return typeof data.t === 'function' ? data.t(en, uk) : uk; }
    function activeValue(key) { return data.stale || card.hasAttribute?.('data-direct-stale') || key === 'pv' && data.pvInstalled === false ? null : finite(data[key]) ? data[key] : null; }
    function motionBlockReason() {
      if (destroyed || !element.isConnected) return 'detached';
      if (data.stale || card.hasAttribute?.('data-direct-stale')) return 'stale';
      if (document.hidden || card.directPaused) return 'paused';
      if (element.hidden || card.closest?.('[hidden]') || data.visible === false) return 'hidden';
      if (card.settingsScreen?.hidden === false || card.appearanceDialog?.hidden === false || card.detailsScreen?.hidden === false || card.hasAttribute?.('data-control-details') || document.querySelector('dialog[open]')) return 'overlay';
      if (data.motion === false) return 'motion-off';
      if (media?.matches) return 'reduced-motion';
      if (!inView) return 'outside-viewport';
      if (!KEYS.some(key => pools[key].count > 0)) return 'idle';
      return '';
    }
    function canAnimate() { return !motionBlockReason(); }
    function stopHold() { if (hold) clearTimeout(hold); hold = 0; }
    for (const key of KEYS) {
      const node = document.createElement('section'); node.className = 'metric-card ' + ROLES[key]; node.dataset.metric = key; node.dataset.station = key; node.setAttribute('role', 'button'); node.tabIndex = 0;
      node.innerHTML = `<div class="metric-header"><span class="metric-icon">${icon(key)}</span><div><div class="metric-name"></div><div class="metric-meta"><span class="metric-state"></span>${key === 'battery' ? '<span class="soc-small"></span>' : ''}</div></div></div><div class="power-row"><span class="power-number">—</span><span class="power-unit"></span></div><div class="meter-labels"><span>0</span><span class="maximum">—</span></div><div class="meter" role="progressbar" aria-valuemin="0"><div class="meter-fill"></div></div>`;
      (key === 'pv' || key === 'grid' ? top : bottom).append(node);
      cards[key] = { element: node, name: node.querySelector('.metric-name'), state: node.querySelector('.metric-state'), number: node.querySelector('.power-number'), unit: node.querySelector('.power-unit'), maximum: node.querySelector('.maximum'), fill: node.querySelector('.meter-fill'), meter: node.querySelector('.meter'), soc: node.querySelector('.soc-small'), row: node.querySelector('.power-row') };
      on(node, 'click', () => { if (!held) emit('details', { key }); held = false; });
      on(node, 'keydown', e => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); emit('details', { key }); } });
      on(node, 'pointerdown', e => { if (e.button && e.button !== 0) return; stopHold(); held = false; holdStart = [e.clientX, e.clientY]; hold = setTimeout(() => { hold = 0; held = true; emit('hold', { key }); }, 5000); });
      on(node, 'pointermove', e => { if (holdStart && Math.hypot(e.clientX - holdStart[0], e.clientY - holdStart[1]) > 10) stopHold(); });
      for (const event of ['pointerup', 'pointercancel', 'pointerleave']) on(node, event, stopHold);
      const spec = PATHS[key], color = ROLES[key] === 'green' ? '#35ee75' : '#ffa13b';
      const gradient = svgNode('linearGradient', { id: id + '-fade-' + key, gradientUnits: 'userSpaceOnUse', x1: spec.start[0], y1: spec.start[1], x2: spec.end[0], y2: spec.end[1] });
      for (const [offset, opacity] of [[0, 0], [.16, 1], [.84, 1], [1, 0]]) gradient.append(svgNode('stop', { offset, 'stop-color': color, 'stop-opacity': opacity }));
      defs.append(gradient);
      const glow = svgNode('path', { d: spec.d, stroke: `url(#${id}-fade-${key})`, class: 'flow-glow', opacity: .035, filter: `url(#${id}-stream-glow)` });
      const core = svgNode('path', { d: spec.d, stroke: `url(#${id}-fade-${key})`, class: 'flow-core', opacity: .12 }); streams.append(glow, core);
      const { length, points } = routeGeometry(spec.d);
      const group = svgNode('g', { 'data-flow': key, 'data-direction': 0, 'data-particles': 0 }); particles.append(group);
      const nodes = Array.from({ length: 5 }, (_, i) => {
        const p = svgNode('g', { class: 'energy-particle', opacity: 0, 'data-particle': i });
        p.append(svgNode('circle', { r: 20, fill: `url(#${id}-ball-${ROLES[key]})` }), svgNode('circle', { r: 4.2, fill: '#fcfff7', opacity: .98 })); group.append(p); return p;
      });
      pools[key] = { length, points, group, core, glow, nodes, count: 0, direction: 0, phase: 0 };
    }
    for (let i = 0; i < 4; i++) {
      const attrs = { x: 276 + i * 20, y: 672, width: 17, height: 11, rx: 2, opacity: 0 };
      leds.append(svgNode('rect', { ...attrs, fill: '#2fff69', filter: `url(#${id}-led-glow)` }), svgNode('rect', { ...attrs, fill: '#49ff78', 'data-soc-segment': i }));
      const node = document.createElement('section'); node.className = 'extra-card'; node.dataset.slot = i;
      node.innerHTML = `<div class="extra-top"><span class="extra-icon">${icon('energy')}</span><span class="extra-name"></span></div><button class="extra-menu" type="button">⋯</button><div class="extra-value"><span class="extra-number">—</span><span class="extra-unit"></span></div><div class="extra-quality"></div>`;
      const button = node.querySelector('button'); on(button, 'click', () => emit('pick', { slot: i })); extraGrid.append(node); extraCards.push(node);
    }
    on(appearance, 'click', () => emit('appearance', {}));
    on(settings, 'click', () => emit('settings', {}));
    on(toggle, 'click', () => { extrasOpen = !extrasOpen; renderMetrics(); emit('toggle', { open: extrasOpen }); });
    function drawParticles() {
      for (const pool of Object.values(pools)) for (let i = 0; i < pool.nodes.length; i++) {
        const node = pool.nodes[i];
        if (i >= pool.count || !pool.direction || data.stale) { node.setAttribute('opacity', '0'); continue; }
        const phase = ((finite(pool.phase) ? pool.phase : 0) + i / pool.count) % 1, t = pool.direction === 1 ? phase : 1 - phase, sample = t * 256;
        const lo = Math.min(255, Math.floor(sample)), mix = sample - lo, a = pool.points[lo], b = pool.points[lo + 1];
        node.setAttribute('transform', `translate(${(a.x + (b.x - a.x) * mix).toFixed(2)} ${(a.y + (b.y - a.y) * mix).toFixed(2)})`);
        node.setAttribute('opacity', endpointOpacity(t).toFixed(3));
      }
    }
    function tick(time) {
      raf = 0;
      if (!canAnimate()) { previousTime = 0; scene.dataset.motion = 'stopped'; return; }
      const dt = previousTime ? Math.min(Math.max(0, (time - previousTime) / 1000), .08) : 0; previousTime = time;
      frameCount++;
      for (const pool of Object.values(pools)) pool.phase = ((finite(pool.phase) ? pool.phase : 0) + dt * 112 / pool.length) % 1;
      drawParticles(); requestFrame();
    }
    function requestFrame() {
      frameRequestedAt = performance.now();
      raf = requestAnimationFrame(tick);
    }
    function syncVisibility() {
      const active = canAnimate(); scene.dataset.motion = active ? 'running' : 'stopped';
      // Android may discard a pending WebView callback while native pause runs
      // before its JS lifecycle event. A truthy, lost RAF id must not block all
      // later telemetry. The existing updates recover it; no timer is added.
      if (active && raf && performance.now() - frameRequestedAt > 750) { cancelAnimationFrame(raf); raf = 0; previousTime = 0; }
      if (active && !raf) { previousTime = 0; requestFrame(); }
      else if (!active) { if (raf) cancelAnimationFrame(raf); raf = 0; previousTime = 0; stopHold(); }
    }
    function resize() {
      const base = clamp(width * .096, 28, 40); element.style.setProperty('--power-size', base + 'px');
      let ratio = 1;
      for (const item of Object.values(cards)) {
        const available = item.row.clientWidth - item.unit.getBoundingClientRect().width - 5;
        const actual = item.number.getBoundingClientRect().width;
        if (available > 0 && actual > available) ratio = Math.min(ratio, available / actual);
      }
      if (ratio < 1) element.style.setProperty('--power-size', Math.max(16, Math.floor(base * ratio)) + 'px');
      // A long split-SOC string or enlarged phone text may wrap a header. Keep
      // the two power baselines in each row aligned without shrinking its text.
      for (const pair of [['pv', 'grid'], ['battery', 'load']]) {
        const headers = pair.map(key => cards[key].name.closest('.metric-header'));
        headers.forEach(node => { node.style.minHeight = ''; });
        const height = Math.max(...headers.map(node => node.getBoundingClientRect().height));
        if (height > 0) headers.forEach(node => { node.style.minHeight = height + 'px'; });
      }
    }
    function renderMetrics() {
      toggle.setAttribute('aria-expanded', String(extrasOpen)); extras.hidden = !extrasOpen;
      toggle.querySelector('.disclosure-label').textContent = tr('Additional readings', 'Додаткові показники');
      for (let i = 0; i < 4; i++) {
        const item = metrics[i] || {}, node = extraCards[i], label = item.label || item.name || tr('Choose reading', 'Обрати показник');
        const value = item.formatted ?? item.value;
        node.querySelector('.extra-name').textContent = label;
        node.querySelector('.extra-number').textContent = value == null ? '—' : String(value);
        node.querySelector('.extra-unit').textContent = item.unit || '';
        node.dataset.quality = item.quality || item.status || 'unavailable';
        node.title = item.title || label;
        node.querySelector('button').setAttribute('aria-label', tr('Choose reading: ', 'Обрати показник: ') + label);
        node.querySelector('.extra-quality').textContent = item.qualityText || (value == null || value === '—' ? tr('No data', 'Немає даних') : '');
      }
    }
    function update(next = {}) {
      if (destroyed) return;
      const contextChanged = lastContext !== undefined && next.context !== undefined && next.context !== lastContext;
      data = { ...data, ...next };
      if (next.context !== undefined) lastContext = next.context;
      if (contextChanged) { metrics = []; extrasOpen = false; for (const pool of Object.values(pools)) pool.phase = 0; renderMetrics(); }
      appearance.setAttribute('aria-label', tr('Appearance', 'Оформлення'));
      settings.setAttribute('aria-label', tr('Inverter settings', 'Налаштування інвертора'));
      scene.querySelector('title').textContent = tr('Energy flows', 'Енергетичні потоки');
      const stale = data.stale || card.hasAttribute?.('data-direct-stale');
      const gridState = stale || data.gridOnline == null ? 'unknown' : data.gridOnline === false ? 'offline' : 'online';
      gridMarker.dataset.gridStatus = gridState;
      gridMarker.setAttribute('visibility', gridState === 'online' ? 'hidden' : 'visible');
      const gridLabel = gridState === 'offline' ? tr('Grid disconnected', 'Мережа відсутня') : tr('Grid status unavailable', 'Стан мережі невідомий');
      gridMarker.setAttribute('aria-label', gridLabel); gridMarkerTitle.textContent = gridLabel;
      for (const key of KEYS) {
        const item = cards[key], pool = pools[key], value = activeValue(key), known = finite(value), name = tr(...NAMES[key]);
        let formatted = known && typeof data.formatPower === 'function' ? data.formatPower(Math.abs(value)) : known ? (Math.abs(value) / 1000).toLocaleString('uk-UA', { minimumFractionDigits: Math.abs(value) < 10 && value !== 0 ? 3 : 2, maximumFractionDigits: 3 }) : '—';
        if (formatted == null) formatted = '—';
        item.number.textContent = known ? String(typeof formatted === 'object' ? formatted.value ?? '—' : formatted) : '—';
        item.unit.textContent = typeof formatted === 'object' && formatted.unit ? formatted.unit : tr('kW', 'кВт');
        item.name.textContent = name; item.element.classList.toggle('unknown', !known); item.element.setAttribute('aria-label', name + ': ' + item.number.textContent + ' ' + item.unit.textContent);
        const scale = finite(data.scale) && data.scale > 0 ? data.scale : null;
        item.maximum.textContent = scale === null ? '—' : scale.toLocaleString('uk-UA', { minimumFractionDigits: 1, maximumFractionDigits: 2 });
        item.fill.style.width = (fraction(value, scale) * 100) + '%';
        item.meter.setAttribute('aria-label', name + ': ' + tr('share of maximum', 'частка від максимуму'));
        item.meter.setAttribute('aria-valuemax', scale === null ? '0' : String(scale));
        if (known && scale !== null) item.meter.setAttribute('aria-valuenow', String(Math.min(scale, Math.abs(value) / 1000))); else item.meter.removeAttribute('aria-valuenow');
        item.meter.setAttribute('aria-valuetext', item.number.textContent + ' ' + item.unit.textContent);
        let state = !known ? key === 'pv' && data.pvInstalled === false && !stale ? tr('Not installed', 'Не встановлено') : tr('No data', 'Немає даних')
          : key === 'grid' && data.gridOnline === false ? tr('Grid disconnected', 'Мережа відсутня')
          : Math.abs(value) < 5 ? key === 'pv' ? tr('Not generating', 'Не виробляє') : tr('Standby', 'Очікування')
          : key === 'pv' ? tr('Generating', 'Виробляє') : key === 'grid' ? value < 0 ? tr('Export', 'Продаж') : tr('Import', 'Імпорт')
          : key === 'battery' ? value < 0 ? tr('Charging', 'Заряд') : tr('Discharging', 'Розряд') : tr('Consumption', 'Споживання');
        item.state.textContent = state;
        let direction = !known || Math.abs(value) < 5 || key === 'grid' && data.gridOnline === false ? 0 : key === 'pv' || key === 'load' ? 1 : value < 0 ? 1 : -1;
        if (direction !== pool.direction) pool.phase = 0;
        pool.direction = direction; pool.count = direction ? count(value, scale) : 0;
        pool.group.dataset.direction = String(direction); pool.group.dataset.particles = String(pool.count);
        pool.glow.setAttribute('opacity', pool.count ? '.21' : '.035'); pool.core.setAttribute('opacity', pool.count ? '.72' : '.12');
      }
      const soc = !stale && finite(data.soc) ? clamp(data.soc, 0, 100) : null;
      cards.battery.soc.textContent = stale ? '—' : data.socText || (soc === null ? '—' : Math.round(soc) + '%');
      for (let i = 0; i < 4; i++) {
        const amount = soc === null ? 0 : clamp(soc / 25 - i, 0, 1);
        for (let j = 0; j < 2; j++) { const node = leds.children[i * 2 + j]; node.setAttribute('width', String(17 * amount)); node.setAttribute('opacity', amount ? j ? '.95' : '.7' : '0'); }
      }
      renderMetrics(); resize(); drawParticles(); syncVisibility();
    }
    const media = typeof matchMedia === 'function' ? matchMedia('(prefers-reduced-motion: reduce)') : null;
    on(document, 'visibilitychange', syncVisibility);
    if (media?.addEventListener) on(media, 'change', syncVisibility);
    const intersection = typeof IntersectionObserver === 'function' ? new IntersectionObserver(entries => { inView = entries[0]?.isIntersecting !== false; syncVisibility(); }, { threshold: .03 }) : null;
    intersection?.observe(scene);
    const observer = typeof ResizeObserver === 'function' ? new ResizeObserver(entries => { if (entries[0]?.contentRect.width > 0) width = entries[0].contentRect.width; resize(); }) : null;
    observer?.observe(element);
    // Observe fixed overlay targets only. Watching scene descendants would create a
    // feedback loop because telemetry changes their labels, widths and attributes.
    const overlays = typeof MutationObserver === 'function' ? new MutationObserver(() => {
      if (destroyed) return;
      if (typeof card.syncStations02b === 'function') card.syncStations02b();
      syncVisibility();
    }) : null;
    for (const target of [card.settingsScreen, card.appearanceDialog, card.detailsScreen]) if (target) overlays?.observe(target, { attributes: true, attributeFilter: ['hidden', 'open'] });
    overlays?.observe(card, { attributes: true, attributeFilter: ['data-control-details', 'data-look', 'data-direct-stale'] });
    const modals = typeof MutationObserver === 'function' ? new MutationObserver(records => {
      if (records.some(record => record.target.tagName === 'DIALOG')) syncVisibility();
    }) : null;
    if (document.body) modals?.observe(document.body, { subtree: true, attributes: true, attributeFilter: ['open'] });
    on(link, 'load', resize);
    update();
    return {
      element, update, syncVisibility,
      setMetrics(value = {}) { if (destroyed) return; if (typeof value.open === 'boolean') extrasOpen = value.open; if (Array.isArray(value.items)) metrics = value.items.slice(0, 4); renderMetrics(); },
      destroy() { if (destroyed) return; destroyed = true; syncVisibility(); listeners.forEach(remove => remove()); intersection?.disconnect(); observer?.disconnect(); overlays?.disconnect(); modals?.disconnect(); element.remove(); },
      debug() { return { raf, destroyed, inView, context: lastContext, frameCount, blockedReason: motionBlockReason(), flows: Object.fromEntries(KEYS.map(key => [key, { direction: pools[key].direction, count: pools[key].count, phase: pools[key].phase, length: pools[key].length }])) }; }
    };
  }
  window.TehnikaStations02b = Object.freeze({ create, fraction, particleCount: count, endpointOpacity });
})();
