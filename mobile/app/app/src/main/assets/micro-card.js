/* The same presentation for a verified 2250 W, 4 MPPT passport over either transport.
 * Nothing here starts a poll, writes settings or infers the state of a missing panel. */
window.MicroCard = (() => {
    'use strict';
    const tr = (uk, en) => I18n.language === 'uk' ? uk : en;
    const f = (v, n = 1) => Number.isFinite(v) ? v.toFixed(n).replace('.', tr(',', '.')) : '—';
    const val = (v, u, n = 1) => Number.isFinite(v) ? f(v, n) + ' ' + u : '—';
    const watts = v => val(v, tr('Вт', 'W'), v > 0 && v < 10 ? 1 : 0);
    const unit = () => tr('кВт·год', 'kWh');
    const byId = id => document.getElementById(id), root = document.documentElement;
    const panels = [1, 2, 3, 4];
    const ns = 'http://www.w3.org/2000/svg';
    const paths = ['M108 84H126Q138 84 138 96V116Q138 128 150 128H153',
        'M292 84H274Q262 84 262 96V116Q262 128 250 128H247',
        'M108 201H126Q138 201 138 189V169Q138 157 150 157H153',
        'M292 201H274Q262 201 262 189V169Q262 157 250 157H247'];
    const style = [
        ':host([data-mi]) .screen>:is(.wire,.gauge,.scene3d,.ring3d,.parallel,.status,.status-ring,.status-text,[data-battery-reading],[data-gear]){display:none!important}',
        ':host([data-mi]) .screen{--miInk:#172c35;--miAccent:#116480;--miPlate:#f3fbff;--miGrid:#7b97a5;--miWarn:#91410b}',
        ':host([data-mi][data-theme="technika"][data-palette="olive"]) .screen{--miInk:#1b3223;--miAccent:#326b43;--miPlate:#f2f9e9;--miGrid:#819783}',
        ':host([data-mi][data-lab]) .screen{--miInk:var(--lz-ink,#192533);--miAccent:#095679;--miGrid:#7896ab;--miPlate:#eaf7ff}',
        ':host([data-mi][data-lab][data-olive]) .screen{--miAccent:#31542c;--miPlate:#f8ffed;--miGrid:#729765}',
        ':host([data-mi][data-theme][data-appearance="dark"]) .screen,:host([data-mi][data-theme][data-look="3d"]) .screen{--miInk:#eefaff;--miAccent:#8ee8ff;--miGrid:#7d9baa;--miWarn:#ffbd79;--miPlate:#142e40}',
        ':host([data-mi][data-look="3d"]) .screen{background:radial-gradient(ellipse at 50% 38%,#305269,#0b1a2c)!important}',
        ':host([data-mi][data-look="3d"]) .screen .top{fill:#f5fbff!important}',
        ':host([data-mi][data-look="3d"]) .miFace .symbol{display:none!important}',
        ':host(:not([data-look="3d"])) .miFace image{display:none}',
        ':host(:not([data-mi])) .miFace{display:none!important}',
        '.miFace{font-variant-numeric:tabular-nums;color:var(--miInk);text-anchor:middle}',
        '.screen .miFace text{font-family:inherit;font-weight:600;fill:var(--miInk);font-size:12px;text-anchor:middle}',
        '.screen .miFace .miTag{font-size:12px;font-weight:700;fill:var(--miAccent);letter-spacing:.65px}',
        '.screen .miFace .miPower{font-size:19px;font-weight:740}',
        '.screen .miFace .miReading{font-size:12.5px;font-weight:550}',
        '.screen .miFace .miLine{stroke:var(--miGrid);stroke-width:1.65;fill:none;opacity:.65}',
        '.screen .miFace .generating .miLine{stroke:var(--miAccent);opacity:.9}',
        '.screen .miFace .miFlow{fill:var(--miAccent);stroke:var(--miPlate);stroke-width:.9}',
        '.screen .miFace .miTotal{font-size:28px;font-weight:750;letter-spacing:-.6px}',
        '.screen .miFace .miMode{font-size:12px;font-weight:700;fill:var(--miAccent)}',
        '.screen .miFace .miMode.warn{fill:var(--miWarn)}',
        '.miFace [role=button]{cursor:pointer}.miFace [role=button]:focus-visible{outline:1.5px solid var(--miAccent)}',
        ':host([data-direct-stale]) .miFace .miLive{opacity:.58}',
        ':host([data-direct-stale]) .miFace .miFlow,:host([data-direct-paused]) .miFace .miFlow,:host([data-motion="off"]) .miFace .miFlow{display:none}',
        '@media(prefers-reduced-motion:reduce){.miFace .miFlow{display:none}}'
    ].join('\n');
    const glyphs = {
        dc: 'M4 8h16M4 16h3m4 0h3m4 0h2', temp: 'M9 14a5 5 0 1 0 6 0V5a3 3 0 1 0-6 0zM12 9v8',
        today: 'M3 20h18M5 15a7 7 0 0 1 14 0M2 9l2 1m16 0 2-1M12 2v2M5 4l1.5 1.6M19 4l-1.5 1.6',
        total: 'M4 19V5M4 19h17M9 15v-3m5 3V8m5 7V4'
    };
    const glyph = k => '<svg aria-hidden="true" viewBox="0 0 24 24"><path d="' + glyphs[k] + '"/></svg>';
    function mini(k, label, v) {
        return '<div class="miTile" data-metric="' + k + '"><span>' + glyph(k) + label + '</span><strong>' + v + '</strong></div>';
    }
    function state(code, ac) {
        return [tr('Очікування', 'Standby'), tr('Самотест', 'Self-test'), ac > 0 ? tr('Генерація', 'Generating') : tr('У нормі', 'Normal'),
            tr('Код стану 3', 'State code 3'), tr('Код стану 4', 'State code 4')][code] || tr('Стан невідомий', 'Unknown state');
    }
    function grid(d) {
        const cells = [[tr('Мережа', 'Grid'), val(d.gridVoltage, tr('В', 'V'))], [tr('Струм AC', 'AC current'), val(d.gridCurrent, tr('А', 'A'))],
            [tr('Частота', 'Frequency'), val(d.frequency, tr('Гц', 'Hz'), 2)]];
        return '<div class="miGrid">' + cells.map(row => '<div><span>' + row[0] + '</span><strong>' + row[1] + '</strong></div>').join('') + '</div>';
    }
    function readBlock(regs, n) {
        return Number.isInteger(regs === null || regs === void 0 ? void 0 : regs['r' + n]) && regs['r' + n] >= 0 && regs['r' + n] < 65535 ? regs['r' + n] : null;
    }
    // Independent local counters. No assumed link between individual DC and station AC totals.
    function energyRows(words) {
        const rows = panels.map(i => {
            const addr = [69, 71, 74, 77][i - 1], lo = readBlock(words, addr), hi = readBlock(words, addr + 1);
            const total = lo === null || hi === null ? null : (lo + hi * 65536) / 10;
            const today = readBlock(words, 64 + i);
            return '<tr><th scope="row">PV' + i + '</th><td>' + f(today !== null && today <= 600 ? today / 10 : null) + '</td><td>' + f(total !== null && total <= 1000000 ? total : null) + '</td></tr>';
        });
        return '<table><thead><tr><th>' + unit() + '</th><th>' + tr('Сьогодні', 'Today') + '</th><th>' + tr('Загалом', 'Lifetime') + '</th></tr></thead><tbody>' + rows.join('') + '</tbody></table>';
    }
    function attach(lcd) {
        const svg = lcd.screen, scope = lcd.shadowRoot;
        const sheet = document.createElement('style');
        sheet.textContent = style;
        scope.append(sheet);
        const face = document.createElementNS(ns, 'g');
        face.setAttribute('class', 'miFace');
        svg.append(face);
        const text = (x, y, cls, content = '') => '<text class="' + cls + '" x="' + x + '" y="' + y + '">' + content + '</text>';
        const fill = 'var(--miPlate)', rim = 'var(--miGrid)';
        const line = i => '<g class="miCable"><path class="miLine" d="' + paths[i] + '"/></g>';
        function station(n) {
            const x = n % 2 ? 68 : 332, y = n <= 2 ? 84 : 201;
            return '<g class="miPV" transform="translate(' + x + ' ' + y + ')">' +
                '<circle r="31" fill="' + fill + '" fill-opacity=".36" stroke="' + rim + '" stroke-opacity=".56"/>' +
                '<g class="miArt" transform="translate(0 1) scale(.91)"></g><image x="-30" y="-30" width="60" height="60"/>' +
                text(0, -35, 'miTag', 'PV' + n) + text(0, 44, 'miPower') + text(0, 59, 'miReading') + '</g>';
        }
        face.innerHTML = '<g class="miLive">' + paths.map((_, i) => line(i)).join('') + panels.map(station).join('') +
            '<g transform="translate(200 142)"><circle r="45" fill="' + fill + '" fill-opacity=".86" stroke="' + rim + '" stroke-width="1.3"/>' +
            '<circle r="41" fill="none" stroke="var(--miAccent)" stroke-opacity=".42" stroke-width="1"/>' +
            text(0, -18, 'miTag miOut') + text(0, 10, 'miTotal') + text(0, 28, 'miAcUnit') + '</g>' +
            text(200, 69, 'miTag', '4 MPPT') + text(200, 225, 'miReading miVoltage') + text(200, 242, 'miReading miHz') + '</g>' +
            text(200, 206, 'miMode') +
            '<g class="miInfo" role="button" tabindex="0"><circle r="21" fill="transparent"/><circle r="12" stroke="var(--miInk)" fill="' + fill + '" fill-opacity=".5" stroke-width="1.6"/><path d="M0-6v.2M-1 0h1v6m-2 0h4" stroke="var(--miInk)" stroke-width="2.2" stroke-linecap="round"/></g>';
        const q = s => face.querySelector(s), node = (s, content) => { const el = q(s); if (el.textContent !== content)
            el.textContent = content; };
        const info = q('.miInfo');
        function place() { info.setAttribute('transform', lcd.gear.getAttribute('transform') || 'translate(373 24)'); }
        const overview = byId('miOverview'), details = byId('miDetails'), modal = byId('miBody');
        let detail = null, cache = '', view = null, timer;
        function look() {
            if (!view)
                return;
            const mark = svg.querySelector('[data-gauge="pv_power"] .symbol');
            for (const image of face.querySelectorAll('.miPV image')) {
                if (lcd.dataset.look === '3d')
                    image.setAttribute('href', LcdArt.picture3d('sun', lcd.dataset.appearance === 'dark'));
                else
                    image.removeAttribute('href');
            }
            for (const art of face.querySelectorAll('.miArt'))
                art.replaceChildren(mark.cloneNode(true));
            place();
        }
        function flow(i, active) {
            var _a;
            const cable = face.querySelectorAll('.miCable')[i];
            if (cable.classList.contains('generating') === active)
                return;
            cable.classList.toggle('generating', active);
            (_a = cable.querySelector('.miFlow')) === null || _a === void 0 ? void 0 : _a.remove();
            if (!active || window.matchMedia('(prefers-reduced-motion: reduce)').matches)
                return;
            const ball = document.createElementNS(ns, 'circle'), motion = document.createElementNS(ns, 'animateMotion');
            ball.setAttribute('r', 3);
            ball.setAttribute('class', 'miFlow');
            motion.setAttribute('path', paths[i]);
            motion.setAttribute('dur', '2.8s');
            motion.setAttribute('begin', String(-i * .61) + 's');
            motion.setAttribute('repeatCount', 'indefinite');
            ball.append(motion);
            cable.append(ball);
        }
        function clearDetail() { clearTimeout(timer); detail = null; }
        function stale() {
            if (!view)
                return;
            const old = lcd.hasAttribute('data-direct-stale'), d = view.values;
            root.toggleAttribute('data-mi-stale', old);
            node('.miMode', old ? tr('Застарілі дані', 'Stale data') : state(d.stateCode, d.ac));
            q('.miMode').classList.toggle('warn', !old && d.stateCode >= 3);
            for (const [i, k] of panels.entries())
                flow(i, !old && d['pv' + k] > 0 && !lcd.directPaused && !document.hidden && lcd.dataset.motion !== 'off');
            if (old && detail) {
                clearDetail();
                blocks();
            }
        }
        function blocks() {
            if (!view)
                return;
            const d = view.values, lan = view.connection.transport !== 'ble' && view.connection.transport !== 'modbus-tcp';
            const badge = tr('Мікроінвертор', 'Microinverter') + ' · 4 MPPT';
            const summary = grid(d) + '<div class="miTiles">' + mini('today', tr('Сьогодні', 'Today'), val(d.today, unit())) +
                mini('total', tr('Загалом', 'Lifetime'), val(d.total, unit())) + mini('temp', tr('Температура', 'Temperature'), val(d.temperature, '°C')) +
                mini('dc', tr('Вхід DC', 'DC input'), watts(d.dc)) + '</div>';
            const code = d.stateCode, warning = code >= 3 ? '<p class="miWarning">' + tr('Код стану ' + code + '. Причину слід перевірити в журналі аварій інвертора.', 'State code ' + code + '. Check the inverter event log for the cause.') + '</p>' : '';
            const panelsView = lan ? '<section class="miPanel"><div class="miPanelTitle">' + tr('Лічильники панелей', 'Panel counters') + ' <small>' + tr('Бета', 'Beta') + '</small></div>' + energyRows(detail) +
                '<p>' + tr('Окремі лічильники потребують звірки. Загальний виробіток читається з інвертора.', 'Verify the individual counters. The lifetime total comes directly from the inverter.') + '</p></section>' : '';
            const mode = view.connection.transport === 'ble' ? 'Bluetooth LE' : lan ? 'SolarMan V5' : 'Modbus TCP';
            const id = '<div class="miName"><span>' + badge + '</span><small>' + mode + '</small></div>';
            const raw = lan ? '<div class="miRaw">' + [101, 102, 103, 104, 105, 106].map(n => 'R' + n + ' · ' + (Number.isInteger(detail === null || detail === void 0 ? void 0 : detail['r' + n]) ? detail['r' + n] : '—')).join('   ') + '</div>' : '';
            const diag = '<section class="miPanel"><div class="miPanelTitle">' + tr('Стан інвертора', 'Inverter state') + '<small>R59 · ' + f(code, 0) + '</small></div>' + warning + raw + '</section>';
            const html = [id + summary, summary + panelsView + diag, id + summary + diag + panelsView];
            [overview, details, modal].forEach((el, i) => { if (el._mi !== html[i]) {
                el.innerHTML = el._mi = html[i];
            } });
            byId('miTitle').textContent = tr('Дані інвертора', 'Inverter data');
        }
        function render(sample) {
            if (!sample) {
                if (view) {
                    clearDetail();
                    view = null;
                    cache = '';
                    panels.forEach((_, i) => flow(i, false));
                    lcd.removeAttribute('data-mi');
                    root.removeAttribute('data-micro');
                    root.removeAttribute('data-mi-stale');
                    for (const el of [overview, details, modal]) {
                        el.textContent = '';
                        el._mi = '';
                    }
                    lcd.dispatchEvent(new Event('mi-exit'));
                }
                return;
            }
            const key = JSON.stringify([sample.connection.serial, sample.connection.host, sample.connection.unit, sample.generation]);
            const mount = !view;
            if (cache !== key) {
                clearDetail();
                cache = key;
            }
            view = sample;
            lcd.setAttribute('data-mi', '');
            root.setAttribute('data-micro', '');
            if (mount) {
                if (!lcd.menu.hidden)
                    lcd.closeMenu();
                look();
            }
            const d = sample.values;
            for (const [i, dial] of face.querySelectorAll('.miPV').entries()) {
                const k = 'pv' + (i + 1), w = d[k];
                dial.querySelector('.miPower').textContent = watts(w);
                dial.querySelector('.miReading').textContent = val(d[k + 'V'], tr('В', 'V')) + ' · ' + val(d[k + 'A'], tr('А', 'A'));
            }
            const kw = d.ac >= 1000;
            node('.miOut', tr('ВИХІД AC', 'AC OUT'));
            node('.miTotal', f(kw ? d.ac / 1000 : d.ac, kw ? 2 : d.ac > 0 && d.ac < 10 ? 1 : 0));
            node('.miAcUnit', Number.isFinite(d.ac) ? (kw ? tr('кВт', 'kW') : tr('Вт', 'W')) : '');
            node('.miVoltage', val(d.gridVoltage, tr('В', 'V')));
            node('.miHz', val(d.frequency, tr('Гц', 'Hz'), 2));
            info.setAttribute('aria-label', tr('Дані інвертора', 'Inverter data'));
            stale();
            blocks();
        }
        info.addEventListener('click', () => lcd.dispatchEvent(new Event('mi-info')));
        info.addEventListener('keydown', e => { if (e.key === ' ' || e.key === 'Enter') {
            e.preventDefault();
            lcd.dispatchEvent(new Event('mi-info'));
        } });
        lcd.addEventListener('appearance', look);
        function extra(words, age) {
            if (!view || lcd.hasAttribute('data-direct-stale'))
                return;
            clearDetail();
            detail = words;
            blocks();
            timer = setTimeout(() => { detail = null; blocks(); }, 90000 - age);
        }
        return { render, stale, place, extra };
    }
    return { attach };
})();
