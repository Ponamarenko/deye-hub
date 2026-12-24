// Session-only readings. No bridge calls, additional polling, storage or reports.
window.LiveGraph = (() => {
    'use strict';
    const $ = id => document.getElementById(id), lcd = $('lcd'), pane = $('graphPlane'), box = $('powerPlot'), canvas = $('powerTrace'), tip = $('powerTip');
    const buttons = [...$('powerValues').children], enabled = buttons.map(() => true), valid = Number.isFinite;
    let source = null, history = [], micro = false, pair = false, frame = 0, cursor = null, metrics = null;
    const tr = (uk, en) => I18n.language === 'uk' ? uk : en;
    const decimal = (n, d = 2) => n.toFixed(d).replace('.', tr(',', '.')).replace('-', '−');
    function queue() {
        if (!frame && !pane.hidden && !document.hidden)
            frame = requestAnimationFrame(() => { frame = 0; draw(); });
    }
    function reset(key = null) {
        if (source === key && key !== null)
            return;
        source = key;
        history = [];
        micro = pair = false;
        cursor = metrics = null;
        tip.hidden = true;
        enabled.fill(true);
        queue();
    }
    // The battery mode can arrive after core telemetry. Only amend the newest
    // measurement. Never synthesize SOC from voltage or reuse a different group cycle.
    function reconcileBattery() {
        const s = history[history.length - 1];
        if (!s || micro || source === 'demo')
            return;
        const d = lcd.batteryDisplay, mode = d === null || d === void 0 ? void 0 : d.mode;
        const reported = mode === 'soc' || mode === 'lithium' ||
            (mode === 'voltage' && ['soc', 'both'].includes(lcd.readingChoice));
        const soc = s.sum ? ((d === null || d === void 0 ? void 0 : d.aggregate) && d.soc === s.soc ? s.soc : null) : (reported ? s.soc : null);
        const battery = mode === 'none' ? null : s.battery;
        if (s.v[3] === battery && s.v[4] === soc)
            return;
        s.v[3] = battery;
        s.v[4] = soc;
        queue();
    }
    lcd.addEventListener('batterydisplaychange', reconcileBattery);
    function accept(key, at, values, kind = '', interval = 5) {
        if (!values || !valid(at) || at <= 0)
            return;
        reset(key);
        micro = kind === 'micro';
        pair = kind === 'pair';
        const keys = micro ? ['pv1', 'pv2', 'pv3', 'pv4', 'ac'] : ['pv', 'grid', 'load', 'battery', 'soc'];
        const v = keys.map((k, i) => {
            const n = values[k];
            if (!valid(n))
                return null;
            if (!micro && i === 4)
                return n >= 0 && n <= 100 ? n : null;
            return n / 1000;
        });
        const prev = history[history.length - 1];
        if (prev && prev.at === at)
            return;
        if (prev && at < prev.at)
            history = [];
        history.push({ at, v, gap: Math.max(15000, interval * 2500), battery: v[3], soc: v[4], sum: kind === 'sum' });
        reconcileBattery();
        while (history.length > 900 || at - history[0].at > 300000)
            history.shift();
        queue();
    }
    function sync() {
        const h = lcd.getBoundingClientRect().height;
        if (h > 0 && box.style.height !== h + 'px')
            box.style.height = h + 'px';
        queue();
    }
    function draw() {
        var _a;
        if (pane.hidden || !canvas.clientWidth || !canvas.clientHeight)
            return;
        const w = canvas.clientWidth, h = canvas.clientHeight, r = Math.min(devicePixelRatio || 1, 3);
        const dark = lcd.dataset.appearance === 'dark', ink = dark ? '#f5fbff' : '#0b2237', sub = dark ? '#d3e3f2' : '#284056';
        const cols = dark ? ['#ffce53', '#56d4ff', '#50efb8', '#ff8d9f', '#c8aaff'] : ['#9b5200', '#005aa6', '#00664d', '#ac1d42', '#652da0'];
        const label = micro ? ['PV1', 'PV2', 'PV3', 'PV4', 'AC'] : tr(['Сонце', 'Мережа', 'Дім', 'АКБ', 'SOC'], ['Solar', 'Grid', 'Home', 'Battery', 'SOC']);
        const unit = tr('кВт', 'kW');
        function fmt(v, i) {
            if (!valid(v))
                return '—';
            if (!micro && i === 4)
                return decimal(v, 1) + '%';
            return (!micro && (i === 1 || i === 3) && v > 0 ? '+' : '') + decimal(v, micro && Math.abs(v) < .1 ? 3 : 2);
        }
        const last = history[history.length - 1], end = (last === null || last === void 0 ? void 0 : last.at) || 0, age = end - (((_a = history[0]) === null || _a === void 0 ? void 0 : _a.at) || 0);
        const minutes = age < 60000 ? 1 : age < 120000 ? 2 : age < 180000 ? 3 : 5;
        const span = minutes * 60000;
        let peak = 5;
        for (const s of history)
            s.v.forEach((v, i) => { if ((i !== 4 || micro) && valid(v) && enabled[i])
                peak = Math.max(peak, Math.abs(v)); });
        const limit = peak <= 5 ? 5 : Math.ceil(peak / (peak > 50 ? 25 : 5)) * (peak > 50 ? 25 : 5);
        buttons.forEach((b, i) => {
            b.style.setProperty('--series', cols[i]);
            b.setAttribute('aria-pressed', String(enabled[i]));
            b.children[0].textContent = label[i];
            b.children[1].textContent = fmt(last === null || last === void 0 ? void 0 : last.v[i], i);
        });
        box.dataset.mode = dark ? 'dark' : 'light';
        if (lcd.dataset.look === '3d' && box.dataset.scene !== box.dataset.mode) {
            box.dataset.scene = box.dataset.mode;
            box.style.setProperty('--graph-scene', 'url("' + LcdArt.asset3d('scene_' + (dark ? 'night' : 'day') + '_summer') + '")');
        }
        box.dataset.window = String(minutes);
        const L = limit >= 100 ? 37 : 30, R = w - (micro ? 16 : 33), T = 28, B = h - 22;
        const x = at => R - (end - at) * (R - L) / span, y = (v, i) => T + (B - T) * (!micro && i === 4 ? 1 - v / 100 : .5 - v / (limit * 2));
        metrics = { L, R, span, end };
        const W = Math.round(w * r), H = Math.round(h * r);
        if (canvas.width !== W || canvas.height !== H) {
            canvas.width = W;
            canvas.height = H;
        }
        const c = canvas.getContext('2d');
        c.setTransform(r, 0, 0, r, 0, 0);
        c.clearRect(0, 0, w, h);
        c.font = (w < 320 ? '9.5' : '10.5') + 'px Arial';
        c.textBaseline = 'middle';
        function text(msg, xx, yy, color = ink, align = 'center') { c.fillStyle = color; c.textAlign = align; c.fillText(msg, xx, yy); }
        function stroke(x1, y1, x2, y2, zero = false) {
            c.beginPath();
            c.moveTo(x1, y1);
            c.lineTo(x2, y2);
            c.strokeStyle = ink + (zero ? 'a3' : '2b');
            c.lineWidth = zero ? 1.35 : 1;
            c.stroke();
        }
        text(unit, 5, 13, sub, 'left');
        if (!micro)
            text('SOC, %', w - 4, 13, cols[4], 'right');
        c.save();
        c.font = 'bold 12px Arial';
        const stale = last && lcd.hasAttribute('data-direct-stale');
        const title = stale ? tr('Застарілі дані', 'Stale data') : pair ? tr('Інвертор 1', 'Inverter 1') : tr('Графіки', 'Graphs');
        text(title + ' · ' + minutes + tr(' хв', ' min'), w / 2, 13);
        c.restore();
        for (let k = -5; k <= 5; k++) {
            const n = k * limit / 5, yy = y(n, 0);
            stroke(L, yy, R, yy, k === 0);
            if (h < 190 && k % 2 && Math.abs(k) !== 5)
                continue;
            text((n > 0 ? '+' : '') + decimal(n, 0), L - 7, yy, k ? sub : ink, 'right');
            if (!micro)
                text(50 + 10 * k, R + 8, yy, cols[4], 'left');
        }
        const count = minutes === 5 ? 5 : minutes === 3 ? 3 : 4;
        for (let i = 0; i <= count; i++) {
            const s = 60 * minutes * i / count, xx = x(end - s * 1000);
            stroke(xx, T, xx, B);
            text(i ? '−' + Math.floor(s / 60) + ':' + String(s % 60).padStart(2, '0') : stale ? '0:00' : tr('зараз', 'now'), xx, B + 11, sub);
        }
        tip.hidden = true;
        if (!last) {
            text(tr('Очікуємо дані', 'Waiting for data'), w / 2, y(0, 0) - 10);
            return;
        }
        const left = x(history[0].at);
        for (let i = 0; i < 5; i++) {
            if (!enabled[i])
                continue;
            const col = cols[i], paint = c.createLinearGradient(left, 0, Math.max(left + 1, R), 0);
            paint.addColorStop(0, col + '00');
            paint.addColorStop(.1, col);
            paint.addColorStop(1, col);
            let prev = null;
            c.beginPath();
            for (const s of history) {
                const v = s.v[i];
                if (!valid(v)) {
                    prev = null;
                    continue;
                }
                const xx = x(s.at), yy = y(v, i);
                if (!prev || s.at - prev.at > s.gap)
                    c.moveTo(xx, yy);
                else
                    c.lineTo(xx, yy);
                prev = s;
            }
            c.save();
            c.strokeStyle = paint;
            c.lineCap = c.lineJoin = 'round';
            c.globalAlpha = .13;
            c.lineWidth = 5;
            c.stroke();
            c.globalAlpha = 1;
            c.lineWidth = 1.8;
            c.stroke();
            c.restore();
            if (!valid(last.v[i]))
                continue;
            const yy = y(last.v[i], i), glow = c.createRadialGradient(R, yy, 0, R, yy, 13);
            glow.addColorStop(0, col + 'eb');
            glow.addColorStop(1, col + '00');
            c.fillStyle = glow;
            c.fillRect(R - 13, yy - 13, 26, 26);
            c.beginPath();
            c.arc(R, yy, 3.6, 0, 7);
            c.fillStyle = col;
            c.fill();
            c.strokeStyle = 'white';
            c.lineWidth = 1.2;
            c.stroke();
        }
        if (cursor === null)
            return;
        const s = history.reduce((a, b) => Math.abs(b.at - cursor) < Math.abs(a.at - cursor) ? b : a), xx = x(s.at);
        c.save();
        c.setLineDash([4, 3]);
        stroke(xx, T, xx, B, true);
        c.restore();
        tip.innerHTML = '<strong>' + new Date(s.at).toTimeString().slice(0, 8) + '</strong>';
        s.v.forEach((v, i) => {
            if (!enabled[i])
                return;
            if (valid(v)) {
                c.beginPath();
                c.arc(xx, y(v, i), 3, 0, 7);
                c.fillStyle = cols[i];
                c.fill();
            }
            const row = document.createElement('div'), num = document.createElement('b');
            num.style.color = cols[i];
            num.textContent = fmt(v, i) + (valid(v) && (i !== 4 || micro) ? ' ' + unit : '');
            row.append(label[i], num);
            tip.append(row);
        });
        tip.hidden = false;
        tip.style.left = Math.max(1, Math.min(w - tip.offsetWidth - 1, xx > w / 2 ? xx - tip.offsetWidth - 9 : xx + 9)) + 'px';
    }
    buttons.forEach((b, i) => b.onclick = () => { enabled[i] = !enabled[i]; queue(); });
    let hold = null;
    function release() { clearTimeout(hold); hold = null; cursor = null; tip.hidden = true; queue(); }
    function inspect(clientX) {
        if (!metrics || !history.length)
            return;
        const { L, R, span, end } = metrics;
        cursor = end - (R - clientX + canvas.getBoundingClientRect().left) * span / (R - L);
        queue();
    }
    canvas.onpointerdown = e => {
        if (!e.isPrimary || e.button !== 0)
            return;
        release();
        const x = e.clientX, id = e.pointerId;
        hold = setTimeout(() => {
            if (!canvas.hasPointerCapture(id))
                return;
            inspect(x);
        }, 190);
        try {
            canvas.setPointerCapture(id);
        }
        catch (_a) {
            release();
        }
    };
    canvas.onpointermove = e => { if (cursor !== null && canvas.hasPointerCapture(e.pointerId))
        inspect(e.clientX); };
    canvas.onpointerup = canvas.onpointercancel = canvas.onlostpointercapture = release;
    canvas.oncontextmenu = e => e.preventDefault();
    window.addEventListener('blur', release);
    window.addEventListener('languagechange', queue);
    document.addEventListener('visibilitychange', queue);
    lcd.addEventListener('appearance', sync);
    new MutationObserver(queue).observe(lcd, { attributes: true, attributeFilter: ['data-direct-stale'] });
    if (window.ResizeObserver) {
        const observer = new ResizeObserver(sync);
        observer.observe(lcd);
        observer.observe(canvas);
    }
    window.addEventListener('resize', sync);
    return { accept, reset, sync, release, inspecting: () => cursor !== null };
})();
