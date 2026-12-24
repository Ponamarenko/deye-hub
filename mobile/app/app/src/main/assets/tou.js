(() => {
    'use strict';
    const initial = { enabled: true, slots: [
            { id: 0, start: 0, kw: 6, soc: 80, grid: true, gen: false },
            { id: 1, start: 300, kw: 5, soc: 40, grid: false, gen: false },
            { id: 2, start: 480, kw: 6, soc: 65, grid: true, gen: false },
            { id: 3, start: 660, kw: 6, soc: 55, grid: false, gen: false },
            { id: 4, start: 900, kw: 5, soc: 35, grid: false, gen: true },
            { id: 5, start: 1200, kw: 6, soc: 45, grid: false, gen: false }
        ] };
    const exampleBattery = () => ({ mode: 'lithium', charge: 50, discharge: 100, grid: 40, gen: 20, gridOn: true, genOn: false, ranges: ['charge', 'discharge', 'grid', 'gen'].reduce((r, k) => { r[k] = { min: 0, max: 240 }; return r; }, {}) });
    function attach({ lcd: card, context, reader }) {
        const alphaRender = card.renderAppearance.bind(card);
        const alphaClose = card.closeAppearance.bind(card);
        const alphaOpen = card.openAppearance.bind(card);
        const alphaBack = card.back.bind(card);
        const stylesheet = document.createElement('link');
        stylesheet.rel = 'stylesheet';
        stylesheet.href = 'tou.css';
        card.shadowRoot.append(stylesheet);
        const BRAND = 'brand.svg';
        const icons = {
            bolt: '<path d="m13.5 2.5-8 11H11l-.5 8 8-11H13z"/>',
            battery: '<rect x="3" y="7" width="17" height="10" rx="2"/><path d="M22 10v4M8 12h7"/>',
            grid: '<path d="M3 5h18M6 5l6 16 6-16M8 11h8M10 16h4"/>',
            gen: '<rect x="3" y="5" width="18" height="14" rx="2"/><path d="M7 13c2.4-5 3.5-5 5 0s2.6 5 5 0"/>',
            palette: '<path d="M12 3a9 9 0 1 0 0 18h1.3a1.7 1.7 0 0 0 1.2-2.9 1.5 1.5 0 0 1 1.1-2.6H18a3 3 0 0 0 3-3A9 9 0 0 0 12 3Z"/><circle cx="7.7" cy="12" r=".7"/><circle cx="10" cy="7.9" r=".7"/><circle cx="14.5" cy="7.9" r=".7"/><circle cx="17.2" cy="11.3" r=".7"/>',
            sliders: '<path d="M5 3v4m0 4v10m7-18v10m0 4v4m7-18v4m0 4v10M2.5 9h5m2 6h5m2-6h5"/>',
            clock: '<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/>',
            down: '<path d="m10 6-6 6 6 6M4 12h16"/>', right: '<path d="m9.5 6 6 6-6 6"/>',
            close: '<path d="m7 7 10 10M17 7 7 17"/>',
            edit: '<path d="M4 20h4l11-11-4-4L4 16v4ZM13 7l4 4m-2-6 1-1a2.1 2.1 0 0 1 3-0l1 1a2.1 2.1 0 0 1 0 3l-1 1"/>'
        };
        function icon(n) { const art = MenuIcons.svg(n); if (art)
            return art; return '<svg class="t-icon" aria-hidden="true" viewBox="0 0 24 24">' + icons[n] + '</svg>'; }
        const en = () => I18n.language === 'en';
        card.appearanceDialog = card.popup;
        const tr = (u, e) => en() ? e : u;
        const B = (cmd, n, label, extra = '') => '<button type="button" class="t-iconBtn" data-do="' + cmd + '" aria-label="' + label + '" ' + extra + '>' + icon(n) + '</button>';
        let maxKW = 16;
        const total = 1440, baseKey = 'tehnika-tou-local-v1';
        const emptySchedule = () => ({ enabled: null, slots: initial.slots.map(({ id }) => ({ id, start: null, kw: null, soc: null, voltage: null, grid: null, gen: null })) });
        const emptyBattery = () => ({ mode: null, charge: null, discharge: null, grid: null, gen: null, gridOn: null, genOn: null, ranges: {} });
        const clone = x => JSON.parse(JSON.stringify(x));
        // Version 0.1.20 stored test schedules on disk. They are never device readings.
        try {
            for (const key of Object.keys(localStorage)) {
                if (key.startsWith(baseKey + ':'))
                    localStorage.removeItem(key);
            }
        }
        catch (_a) { }
        let demoMode = false, scope = '', baseline = clone(initial), model = clone(initial), selected = 2, tab = 'looks', page = 'menu';
        let editField = null, pointer = null, dialogState = null, selectedPiece = null, metricWheel = null;
        let batteryBaseline = emptyBattery(), batteryModel = emptyBattery(), batterySource = 'example', batteryEdit = null, batteryWheel = null;
        const batteryDirty = () => JSON.stringify(batteryModel) !== JSON.stringify(batteryBaseline);
        function discardBattery() { batteryModel = clone(batteryBaseline); batteryEdit = null; batteryWheel = null; }
        function discardEdits() {
            model = clone(baseline);
            editField = null;
            pointer = null;
            metricWheel = null;
            selectedPiece = null;
        }
        const $q = (r, s) => r.querySelector(s);
        const mod = v => (v % total + total) % total;
        const fmt = v => String(Math.floor(v / 60)).padStart(2, '0') + ':' + String(v % 60).padStart(2, '0');
        const num = v => new Intl.NumberFormat(en() ? 'en' : 'uk', { maximumFractionDigits: 3 }).format(v);
        const hasTimeline = () => model.slots.every(s => Number.isInteger(s.start)) && new Set(model.slots.map(s => s.start)).size === 6;
        const order = () => hasTimeline() ? model.slots.slice().sort((a, b) => a.start - b.start) : model.slots;
        const current = () => { const list = order(), n = list.findIndex(s => s.id === selected); return { list, n, slot: list[n], next: list[(n + 1) % 6] }; };
        const bound = (u, p, n) => { const left = p.start < u.start ? p.start : p.start - total, right = n.start > u.start ? n.start : n.start + total; return [left + 1, right - 1]; };
        const dirty = () => JSON.stringify(model) !== JSON.stringify(baseline);
        let content;
        let readEpoch = 0, readStarted = false, readPending = false, readKind = '', source = 'example', labelNominal = null;
        function stopRead() { readEpoch++; reader.stopTou(); readStarted = false; readPending = false; readKind = ''; }
        function syncContext() {
            var _a, _b;
            const c = context(), member = c.members.length === 1 && !c.demo ? c.members[0] : null;
            demoMode = c.demo;
            const con = member === null || member === void 0 ? void 0 : member.connection;
            const next = con ? JSON.stringify([con.serial, con.unit, con.host, con.port, con.profile, (_a = member.sample) === null || _a === void 0 ? void 0 : _a.profile]) : (demoMode ? 'demo' : 'unavailable');
            const nominal = Number((_b = member === null || member === void 0 ? void 0 : member.sample) === null || _b === void 0 ? void 0 : _b.nominal) / 1000;
            labelNominal = Number.isFinite(nominal) && nominal > 0 && nominal <= 200 ? nominal : null;
            const changed = scope !== next;
            if (changed) {
                stopRead();
                dialogState === null || dialogState === void 0 ? void 0 : dialogState.close();
                scope = next;
                baseline = demoMode ? clone(initial) : emptySchedule();
                batteryBaseline = demoMode ? exampleBattery() : emptyBattery();
                batterySource = 'example';
                discardBattery();
                if (demoMode && labelNominal)
                    for (const slot of baseline.slots)
                        slot.kw = Math.min(slot.kw, labelNominal);
                source = 'example';
                selected = 2;
                discardEdits();
            }
            const newMax = Math.min(200, Math.max(Math.ceil((labelNominal || 16) * 10) / 10, ...baseline.slots.map(s => Math.ceil(s.kw * 10) / 10), ...model.slots.map(s => Math.ceil(s.kw * 10) / 10)));
            if (newMax !== maxKW) {
                maxKW = newMax;
                metricWheel = null;
            }
            if (changed && content && !card.appearanceDialog.hidden)
                update();
            const kind = page === 'battery' ? 'battery' : 'tou';
            if (readKind && readKind !== kind)
                stopRead();
            if (tab === 'settings' && !card.appearanceDialog.hidden && (member === null || member === void 0 ? void 0 : member.sample) && !readStarted) {
                const ticket = ++readEpoch;
                readPending = true;
                readKind = kind;
                readStarted = reader[kind === 'battery' ? 'startBattery' : 'startTou'](con, result => {
                    if (ticket !== readEpoch)
                        return;
                    readPending = false;
                    if (!result) {
                        update();
                        return;
                    }
                    if (kind === 'battery') {
                        const editing = batteryDirty() || batteryEdit;
                        batteryBaseline = clone(result);
                        if (['charge', 'discharge', 'grid', 'gen', 'gridOn', 'genOn'].some(k => result[k] != null))
                            batterySource = 'device';
                        if (!editing)
                            batteryModel = clone(batteryBaseline);
                        update();
                        return;
                    }
                    const editing = dirty() || dialogState || editField || pointer;
                    if (result.enabled == null && !result.slots.some(s => Object.entries(s).some(([k, v]) => k !== 'id' && v != null))) {
                        update();
                        return;
                    }
                    baseline = clone(result);
                    source = 'device';
                    if (!editing)
                        model = clone(baseline);
                    maxKW = Math.min(200, Math.max(maxKW, ...baseline.slots.map(s => Math.ceil(s.kw * 10) / 10)));
                    update();
                });
                if (!readStarted)
                    readPending = false;
                update();
            }
        }
        function note() {
            if (!demoMode && source !== 'device')
                return readPending ? tr('Зчитування розкладу з інвертора…', 'Reading the inverter schedule…') : tr('Дані ще не зчитано · — немає значення', 'No readings yet · — unavailable');
            if (dirty())
                return tr('Локальні зміни · буде скинуто при виході', 'Local edits · discarded on exit');
            if (source === 'device' && (baseline.enabled == null || baseline.slots.some(s => s.start == null || s.kw == null || (s.soc == null && s.voltage == null) || s.grid == null || s.gen == null)))
                return tr('Зчитано частково · — немає значення', 'Partially read · — unavailable');
            return source === 'device' ? tr('Зчитано з інвертора', 'Read from inverter') : tr('Приклад розкладу · деморежим', 'Example schedule · demo mode');
        }
        function overview() {
            return '<div class="t-tou-entry"><button class="t-rowBtn" type="button" data-do="open-tou" aria-expanded="false"><span class="t-badge">' + icon('clock') + '</span><span><strong>Time of Use</strong><small>' + tr('Перегляд · 6 періодів', 'Preview · 6 periods') + '</small></span>' + icon('right') + '</button>' +
                '<div class="t-tou-quick"><button type="button" class="t-switch" data-do="quick-enabled" role="switch" aria-checked="' + String(model.enabled) + '" aria-label="' + tr('Швидкий перемикач Time of Use', 'Quick Time of Use switch') + '"></button></div></div>' +
                '<div class="t-tou-entry t-battery-entry"><button class="t-rowBtn" type="button" data-do="open-battery"><span class="t-badge">' + icon('battery') + '</span><span><strong>' + tr('Струми й заряд АКБ', 'Battery currents and charging') + '</strong><small>' + tr('Мережа · Генератор', 'Grid · Generator') + '</small></span>' + icon('right') + '</button></div>' +
                '<p class="t-quick-status" role="status" data-quick-status></p>';
        }
        function chart() {
            const ticks = [0, 240, 480, 720, 960, 1200, 1440];
            return '<div class="t-timeline"><div class="t-ruler" aria-hidden="true">' + ticks.map(v => '<span style="left:' + v / 14.4 + '%">' + fmt(v) + '</span>').join('') + '</div><div class="t-rail" aria-label="' + tr('Шкала добового графіка', 'Daily schedule timeline') + '"><div class="t-bars"></div><i class="t-period-link" aria-hidden="true"></i>' + model.slots.map(s => '<button type="button" class="t-handle" data-handle="' + s.id + '"><i></i></button>').join('') + '</div><p class="t-hint" data-sync="hint"></p></div>';
        }
        const kinds = {
            power: { label: ['Потужність TOU', 'TOU power'], short: ['кВт', 'kW'] },
            soc: { label: ['Цільовий заряд АКБ', 'Target battery charge'], short: ['%', '%'] },
            grid: { label: ['Заряд від мережі', 'Charge from grid'], short: ['GRID', 'GRID'] },
            gen: { label: ['Заряд від генератора', 'Charge from generator'], short: ['GEN', 'GEN'] },
            time: { label: ['Межі періоду', 'Period boundaries'] }
        };
        const interval = (start, end) => (start == null ? '—' : fmt(start)) + '–' + (end == null ? '—' : end === 0 ? '24:00' : fmt(end));
        const periodName = id => tr('Період ', 'Period ') + (id + 1);
        const metricConfig = {
            power: { key: 'kw', min: 0, max: maxKW, step: .1, name: ['Потужність', 'Power'], unit: ['кВт', 'kW'], icon: 'bolt' },
            soc: { key: 'soc', min: 0, max: 100, step: 5, name: ['Заряд АКБ', 'Battery charge'], unit: ['%', '%'], icon: 'battery' }
        };
        function value(kind) {
            const d = metricConfig[kind], name = tr(...d.name), unit = tr(...d.unit);
            return '<button class="t-compact-value" type="button" data-do="' + kind + '" data-field="' + kind + '" aria-expanded="false" aria-controls="t-value-editor"><span class="t-compact-icon">' + icon(d.icon) + '</span><span class="t-compact-copy"><small>' + name + '</small><strong><output></output><span> ' + unit + '</span></strong></span></button>';
        }
        function charge(kind) {
            const name = tr(...kinds[kind].label);
            return '<label class="t-compact-source" data-field="' + kind + '" title="' + name + '"><span class="t-compact-icon">' + icon(kind) + '</span><b>' + kind.toUpperCase() + '</b><input type="checkbox" role="switch" name="' + kind + '"><i aria-hidden="true"></i></label>';
        }
        function flag(name, key = '') {
            return '<label><input type="checkbox" disabled data-flag="' + key + '" aria-label="' + name + '"> ' + name + '</label>';
        }
        function extraInformation(node, data) {
            node.hidden = !data;
            if (!data)
                return;
            node.querySelectorAll('input').forEach(i => {
                const v = data[i.dataset.flag];
                i.indeterminate = typeof v !== 'boolean';
                i.checked = v === true;
                i.setAttribute('aria-checked', i.indeterminate ? 'mixed' : String(i.checked));
                i.setAttribute('aria-label', i.parentNode.textContent.trim() + (i.indeterminate ? tr(' · Немає даних', ' · No data') : ''));
            });
            node.querySelectorAll('output').forEach(o => {
                const value = data[o.dataset.stop];
                o.textContent = value == null ? '—' : num(value) + '%';
            });
        }
        function compactPanel() {
            return '<section class="t-compact" aria-label="' + tr('Параметри вибраного періоду', 'Selected period settings') + '">' +
                '<div class="t-compact-head"><button type="button" class="t-compact-time" data-do="time" data-field="time"><span data-nr></span><strong data-time-caption></strong></button>' +
                '<div class="t-compact-sources" role="group" aria-label="' + tr('Джерела заряду', 'Charging sources') + '">' + charge('grid') + charge('gen') + '</div></div>' +
                '<div class="t-compact-values">' + value('power') + value('soc') + '</div>' +
                '<div class="t-new-flags" data-sg-tou hidden>' + flag('Sell', 'sell') + '<span>Gen · <output data-stop="genPct"></output></span><small>' + tr('Тестове читання · риска означає, що даних немає', 'Experimental reading · dash means unavailable') + '</small></div>' +
                '<div class="t-inline-editor" id="t-value-editor" hidden><div class="t-inline-title"><span data-ed-name></span><span data-ed-step></span></div><div data-metric-wheel></div></div></section>';
        }
        function editor() {
            return '<div class="t-instr">' + B('back', 'down', tr('Згорнути Time of Use', 'Collapse Time of Use'), 'aria-expanded="true"') + '<div><h3>Time of Use</h3><span class="t-meta" data-tou-nominal>' + (labelNominal ? num(labelNominal) + ' ' + tr('кВт · ', 'kW · ') : '') + tr('Добовий графік', 'Daily schedule') + '</span></div><button type="button" class="t-switch" data-do="enabled" role="switch" aria-label="' + tr('Увімкнути Time of Use', 'Enable Time of Use') + '"></button></div>' +
                '<section class="t-editor t-editor-demo" aria-label="' + tr('Редактор розкладу', 'Schedule editor') + '">' + chart() + compactPanel() + '</section>' +
                '<div class="t-actions"><button type="button" class="t-secondary" data-do="undo">' + tr('Скинути зміни', 'Discard edits') + '</button></div>' +
                '<p class="t-note" role="status" data-sync="note"></p><p class="t-note" id="t-test-note">' + tr('Зміни видно лише тут. Вони скидаються при виході та не записуються в інвертор.', 'Edits are local, discarded on exit and never written to the inverter.') + '</p>';
        }
        const batteryLabels = { charge: ['Струм заряду', 'Charge current'], discharge: ['Струм розряду', 'Discharge current'], grid: ['Струм заряду від мережі', 'Grid charge current'], gen: ['Струм заряду від генератора', 'Generator charge current'] };
        const batteryUnit = () => tr('А', 'A');
        function batteryValue(key) {
            const glyph = key === 'charge' ? 'charge' : key === 'discharge' ? 'discharge' : key;
            const short = key === 'grid' || key === 'gen' ? '' : key === 'discharge' ? tr('Струм розряду', 'Discharge current') : tr('Струм заряду', 'Charge current');
            return '<button type="button" class="t-compact-value t-battery-value" data-do="battery-current" data-battery-field="' + key + '" aria-controls="t-battery-editor" aria-expanded="false"><span class="t-compact-icon">' + icon(glyph) + '</span><span class="t-compact-copy"><small>' + short + '</small><strong><output data-battery-value="' + key + '"></output><span> ' + batteryUnit() + '</span></strong></span></button>';
        }
        function batteryCharge(key) {
            return '<label class="t-compact-source" data-battery-source="' + key + '"><b>' + tr(key === 'grid' ? 'Мережа' : 'Генератор', key === 'grid' ? 'Grid' : 'Generator') + '</b><input type="checkbox" role="switch" name="battery-' + key + '" aria-label="' + tr(key === 'grid' ? 'Заряд від мережі' : 'Заряд від генератора', key === 'grid' ? 'Charge from grid' : 'Charge from generator') + '"><i aria-hidden="true"></i></label>';
        }
        function batteryEditor() {
            return '<div class="t-instr">' + B('battery-back', 'down', tr('Згорнути АКБ', 'Collapse battery settings')) + '<div><h3>' + tr('Струми й заряд АКБ', 'Battery currents and charging') + '</h3><span class="t-meta">' + tr('Ліміти та джерела заряду', 'Current limits and charging sources') + '</span></div></div>' +
                '<section class="t-compact t-battery-panel" aria-label="' + tr('Загальні ліміти', 'General limits') + '"><h4 class="t-group-title">' + tr('Загальні ліміти', 'General limits') + '</h4><div class="t-compact-values">' + batteryValue('charge') + batteryValue('discharge') + '</div></section>' +
                '<section class="t-compact t-battery-panel t-source-panel" aria-label="' + tr('Заряд від мережі та генератора', 'Charging from grid and generator') + '"><h4 class="t-group-title">' + tr('Заряд від мережі та генератора', 'Charging from grid and generator') + '</h4><div class="t-source-cards">' + ['grid', 'gen'].map(key => '<div class="t-source-card">' + batteryCharge(key) + batteryValue(key) + '</div>').join('') + '</div></section>' +
                '<div class="t-new-flags" data-sg-battery hidden>' + flag(tr('Вимикати TOU без мережі', 'Disable TOU when grid is off')) + flag(tr('АКБ без мережі', 'Batt Supply @ Grid Cut')) + flag(tr('Поріг пуску мережі', 'Enable grid start value'), 'gridStartEnabled') +
                '<span>' + tr('Стоп заряду GEN', 'Gen charge stop') + ' · <output data-stop="gen"></output></span><span>' + tr('Стоп заряду мережі', 'Grid charge stop') + ' · <output data-stop="grid"></output></span><small>' + tr('Тестове читання · риска означає, що даних немає', 'Experimental reading · dash means unavailable') + '</small></div>' +
                '<div class="t-inline-editor" id="t-battery-editor" hidden><div class="t-inline-title"><span data-battery-editor-name></span><span>' + tr('Крок 1 А', 'Step 1 A') + '</span></div><div data-battery-wheel></div></div>' +
                '<div class="t-actions"><button type="button" class="t-secondary" data-do="battery-undo">' + tr('Скинути зміни', 'Discard edits') + '</button></div>' +
                '<p class="t-note" role="status" data-battery-note></p><p class="t-note">' + tr('Зміни скидаються при виході без запису в інвертор. Струми на стороні АКБ.', 'Edits are discarded on exit without writing to the inverter. Currents on the battery side.') + '</p>';
        }
        function batteryCanEdit(key) {
            const r = batteryModel.ranges[key], v = batteryModel[key];
            return batteryModel.mode !== 'none' && r && Number.isInteger(v) && v >= r.min && v <= r.max;
        }
        function updateBattery() {
            extraInformation($q(content, '[data-sg-battery]'), batteryModel.extended);
            for (const key of Object.keys(batteryLabels)) {
                const button = $q(content, '[data-battery-field=' + key + ']'), v = batteryModel[key];
                $q(button, 'output').textContent = v == null ? '—' : num(v);
                button.disabled = !batteryCanEdit(key);
                button.setAttribute('aria-expanded', String(batteryEdit === key));
                button.setAttribute('aria-label', tr(...batteryLabels[key]) + ': ' + (v == null ? tr('Немає даних', 'No data') : num(v) + ' ' + batteryUnit()));
            }
            for (const key of ['grid', 'gen']) {
                const el = $q(content, '[data-battery-source=' + key + ']'), input = $q(el, 'input'), v = batteryModel[key + 'On'];
                el.toggleAttribute('data-on', v === true);
                el.toggleAttribute('data-unknown', v == null);
                input.checked = v === true;
                input.indeterminate = v == null;
                input.disabled = v == null || batteryModel.mode === 'none';
            }
            $q(content, '[data-do=battery-undo]').disabled = !batteryDirty();
            $q(content, '[data-battery-note]').textContent = batteryModel.mode === 'none' ? tr('АКБ вимкнена в налаштуваннях інвертора', 'Battery is disabled in the inverter settings') : readPending ? tr('Зчитування налаштувань АКБ…', 'Reading battery settings…') : batteryDirty() ? tr('Локальні зміни · буде скинуто при виході', 'Local edits · discarded on exit') : demoMode ? tr('Приклад налаштувань · деморежим', 'Example settings · demo mode') : batterySource === 'device' ? (['charge', 'discharge', 'grid', 'gen', 'gridOn', 'genOn'].every(k => batteryModel[k] != null) ? tr('Зчитано з інвертора', 'Read from inverter') : tr('Зчитано частково · — немає значення', 'Partially read · — unavailable')) : tr('Дані ще не зчитано · — немає значення', 'No readings yet · — unavailable');
            const expanded = $q(content, '#t-battery-editor'), holder = $q(expanded, '[data-battery-wheel]');
            expanded.hidden = !batteryEdit;
            if (!batteryEdit) {
                if (batteryWheel) {
                    holder.replaceChildren();
                    batteryWheel = null;
                }
                return;
            }
            if (!batteryCanEdit(batteryEdit)) {
                batteryEdit = null;
                expanded.hidden = true;
                holder.replaceChildren();
                batteryWheel = null;
                return;
            }
            if (!batteryWheel || batteryWheel.holder !== holder || batteryWheel.key !== batteryEdit) {
                holder.replaceChildren();
                const key = batteryEdit, r = batteryModel.ranges[key], label = tr(...batteryLabels[key]);
                $q(expanded, '[data-battery-editor-name]').textContent = label;
                const roller = buildWheel(holder, seq(r.max - r.min + 1, r.min), batteryModel[key], label, v => num(v) + ' ' + batteryUnit(), v => { if (batteryEdit === key) {
                    batteryModel[key] = v;
                    updateBattery();
                } });
                batteryWheel = { holder, key, roller };
            }
        }
        const select = id => { if (id !== selected) {
            editField = null;
            selectedPiece = null;
        } selected = id; };
        const pad = v => String(v).padStart(2, '0');
        const seq = (size, start = 0) => Array.from({ length: size }, (_, i) => i + start);
        function buildWheel(parent, values, initial, label, format, onPick) {
            const root = document.createElement('div');
            root.className = 't-wheel';
            const view = document.createElement('div');
            view.className = 't-wheel-scroll';
            view.tabIndex = 0;
            view.setAttribute('role', 'spinbutton');
            view.setAttribute('aria-label', label);
            view.setAttribute('aria-valuemin', values[0]);
            view.setAttribute('aria-valuemax', values.at(-1));
            const high = document.createElement('span');
            high.className = 't-wheel-focus';
            high.setAttribute('aria-hidden', 'true');
            const nodes = values.map((v, i) => { const cell = document.createElement('div'); cell.className = 't-wheel-option'; cell.textContent = format(v); cell.dataset.index = i; cell.setAttribute('aria-hidden', 'true'); return cell; });
            view.append(...nodes);
            root.append(high, view);
            parent.append(root);
            let index = -1, locked = false, mouse = null, suppressClick = false;
            const row = () => nodes[0].getBoundingClientRect().height || 34;
            const atScroll = () => Math.max(0, Math.min(values.length - 1, Math.round(view.scrollTop / row())));
            function mark(i, notify) {
                if (i === index)
                    return;
                index = i;
                nodes.forEach((cell, k) => { cell.toggleAttribute('data-current', k === i); cell.toggleAttribute('data-near', Math.abs(k - i) === 1); });
                view.setAttribute('aria-valuenow', values[i]);
                view.setAttribute('aria-valuetext', format(values[i]));
                if (notify && !locked)
                    onPick(values[i]);
            }
            function go(i, notify = true) {
                if (locked)
                    return;
                i = Math.max(0, Math.min(values.length - 1, i));
                view.scrollTop = i * row();
                mark(i, notify);
            }
            function set(value, notify = false) {
                let near = values.findIndex(v => v === value);
                if (near < 0)
                    near = values.reduce((best, v, i) => Math.abs(v - value) < Math.abs(values[best] - value) ? i : best, 0);
                go(near, notify);
            }
            view.addEventListener('scroll', () => { if (!locked && root.isConnected)
                mark(atScroll(), true); }, { passive: true });
            view.addEventListener('pointerdown', e => {
                if (e.pointerType !== 'mouse' || !e.isPrimary || e.button !== 0 || locked)
                    return;
                suppressClick = false;
                mouse = { id: e.pointerId, y: e.clientY, top: view.scrollTop, moved: false };
            });
            view.addEventListener('pointermove', e => {
                if (!mouse || e.pointerId !== mouse.id || locked)
                    return;
                const shift = mouse.y - e.clientY;
                if (!mouse.moved) {
                    if (Math.abs(shift) < 4)
                        return;
                    mouse.moved = true;
                    view.dataset.grabbing = 'true';
                    view.setPointerCapture(e.pointerId);
                }
                e.preventDefault();
                view.scrollTop = mouse.top + shift;
                mark(atScroll(), true);
            });
            function stopMouse(e) {
                if (!mouse || e.pointerId !== mouse.id)
                    return;
                const moved = mouse.moved;
                mouse = null;
                if (!moved)
                    return;
                const i = atScroll();
                delete view.dataset.grabbing;
                if (view.hasPointerCapture(e.pointerId))
                    view.releasePointerCapture(e.pointerId);
                suppressClick = true;
                go(i);
            }
            view.addEventListener('pointerup', stopMouse);
            view.addEventListener('pointercancel', stopMouse);
            view.addEventListener('lostpointercapture', stopMouse);
            view.addEventListener('pointerleave', e => { if (mouse && !mouse.moved)
                stopMouse(e); });
            view.addEventListener('click', e => {
                if (suppressClick && e.pointerType === 'mouse') {
                    suppressClick = false;
                    e.preventDefault();
                    return;
                }
                const option = e.target.closest('[data-index]');
                if (option)
                    go(Number(option.dataset.index));
            });
            view.addEventListener('keydown', e => {
                const keys = { ArrowUp: index + 1, ArrowDown: index - 1, PageUp: index + 5, PageDown: index - 5, Home: 0, End: values.length - 1 };
                if (Object.hasOwn(keys, e.key)) {
                    e.preventDefault();
                    go(keys[e.key]);
                }
            });
            set(initial);
            return { root, view, set, get: () => values[index], read: () => values[locked ? index : atScroll()],
                lock(on) { locked = on; root.toggleAttribute('data-locked', on); view.setAttribute('aria-disabled', String(on)); view.tabIndex = on ? -1 : 0; }
            };
        }
        function paintMetric(expanded, slot) {
            const well = $q(expanded, '[data-metric-wheel]');
            expanded.hidden = !editField;
            if (!editField) {
                if (metricWheel) {
                    well.replaceChildren();
                    metricWheel = null;
                }
                return;
            }
            const c = metricConfig[editField], unit = tr(...c.unit), name = tr(...c.name);
            if (!metricWheel || metricWheel.holder !== well || metricWheel.field !== editField || metricWheel.id !== selected) {
                well.replaceChildren();
                const key = editField, id = selected, watts = key === 'power';
                const display = v => watts ? num(v / 1000) + ' ' + unit : v + ' ' + unit;
                const values = watts ? seq(Math.round(maxKW * 10) + 1).map(x => x * 100) : seq(21).map(x => x * 5);
                // Retain a non-step device reading (e.g. 7960 W) when opening the local wheel.
                const actual = watts ? Math.round(slot[c.key] * 1000) : slot[c.key];
                if (watts && !values.includes(actual)) {
                    values.push(actual);
                    values.sort((a, b) => a - b);
                }
                $q(expanded, '[data-ed-name]').textContent = name;
                $q(expanded, '[data-ed-step]').textContent = tr('Крок ', 'Step ') + (watts ? tr('100 Вт', '100 W') : '5 %');
                const roller = buildWheel(well, values, watts ? Math.round(slot[c.key] * 1000) : slot[c.key], name, display, v => {
                    if (editField !== key || selected !== id)
                        return;
                    model.slots[id][c.key] = watts ? v / 1000 : v;
                    update();
                });
                metricWheel = { holder: well, field: key, id, roller };
            }
        }
        function masterSwitch(button) {
            const unknown = model.enabled == null;
            button.disabled = unknown;
            button.toggleAttribute('data-unknown', unknown);
            button.setAttribute('aria-checked', String(model.enabled === true));
            button.setAttribute('aria-label', unknown ? tr('Time of Use · стан невідомий', 'Time of Use · state unknown') : 'Time of Use');
        }
        function update() {
            if (tab !== 'settings' || !content)
                return;
            if (page === 'battery') {
                updateBattery();
                return;
            }
            if (page !== 'tou') {
                const q = $q(content, '[data-do=quick-enabled]'), status = $q(content, '[data-quick-status]');
                if (q)
                    masterSwitch(q);
                if (status)
                    status.textContent = note();
                return;
            }
            const { list, slot, next } = current(), span = interval(slot.start, next.start);
            extraInformation($q(content, '[data-sg-tou]'), 'genPct' in slot ? slot : null);
            const subtitle = $q(content, '[data-tou-nominal]');
            if (subtitle)
                subtitle.textContent = (labelNominal ? num(labelNominal) + ' ' + tr('кВт · ', 'kW · ') : '') + tr('Добовий графік', 'Daily schedule');
            function w(key, value) { $q(content, '[data-sync=' + key + ']').textContent = value; }
            w('hint', pointer ? tr('Межа · ', 'Boundary · ') + fmt(model.slots[pointer.id].start) : tr('Торкнись відрізка або перетягни межу', 'Tap a period or drag a handle'));
            w('note', note());
            masterSwitch($q(content, '[data-do=enabled]'));
            $q(content, '[data-do=undo]').disabled = !dirty();
            const t = $q(content, '[data-field=time]');
            $q(t, '[data-nr]').textContent = periodName(selected);
            $q(t, '[data-time-caption]').textContent = span;
            t.setAttribute('aria-label', tr('Змінити час · ', 'Edit time · ') + periodName(selected) + ' · ' + span);
            for (const kind of ['power', 'soc']) {
                const c = metricConfig[kind], cell = $q(content, '[data-field=' + kind + ']');
                const volts = kind === 'soc' && slot.voltage != null;
                const reading = volts ? slot.voltage : slot[c.key];
                const unit = volts ? tr('В', 'V') : tr(...c.unit);
                const output = reading == null ? '—' : num(reading);
                cell.disabled = reading == null || volts;
                $q(cell, 'strong span').textContent = ' ' + unit;
                $q(cell, 'small').textContent = volts ? tr('Напруга АКБ', 'Battery voltage') : tr(...c.name);
                $q(cell, 'output').textContent = output;
                cell.setAttribute('aria-expanded', String(editField === kind));
                cell.setAttribute('aria-label', $q(cell, 'small').textContent + ' · ' + output + ' ' + unit);
            }
            for (const kind of ['grid', 'gen']) {
                const cell = $q(content, '[data-field=' + kind + ']'), input = $q(cell, 'input');
                input.disabled = slot[kind] == null;
                input.indeterminate = input.disabled;
                cell.toggleAttribute('data-unknown', input.disabled);
                input.checked = slot[kind] === true;
                cell.toggleAttribute('data-on', slot[kind]);
                input.setAttribute('aria-label', tr(...kinds[kind].label) + ' · ' + periodName(selected));
            }
            const expanded = $q(content, '#t-value-editor');
            paintMetric(expanded, slot);
            const timed = hasTimeline();
            t.disabled = slot.start == null || next.start == null;
            const timeline = $q(content, '.t-timeline');
            timeline.toggleAttribute('data-unscaled', !timed);
            if (!timed)
                w('hint', tr('Вибери період, щоб переглянути зчитані дані', 'Select a period to view its readings'));
            const parts = [], pieces = [];
            list.forEach((s, i) => {
                const e = list[(i + 1) % 6].start;
                const add = (left, right) => {
                    if (left >= right)
                        return;
                    const active = s.id === selected;
                    if (active)
                        pieces.push([left, right]);
                    parts.push('<button type="button" tabindex="-1" class="t-part" style="left:' + left / 14.4 + '%;width:' + (right - left) / 14.4 + '%" data-part="' + s.id + '" data-piece="' + left + '" aria-pressed="' + active + '" aria-label="' + tr('Період ', 'Period ') + (s.id + 1) + ' · ' + interval(s.start, e) + '">' + (right - left >= 62 ? s.id + 1 : '') + '</button>');
                };
                if (!timed)
                    add(i * 240, (i + 1) * 240);
                else if (e > s.start)
                    add(s.start, e);
                else {
                    add(s.start, total);
                    add(0, e);
                }
            });
            const rail = $q(content, '.t-rail');
            const piece = pieces.find(([left]) => left === selectedPiece) || pieces.reduce((largest, p) => !largest || p[1] - p[0] > largest[1] - largest[0] ? p : largest, null);
            rail.style.setProperty('--link-at', ((piece[0] + piece[1]) / 28.8) + '%');
            rail.toggleAttribute('data-dragging', !!pointer);
            const bars = $q(content, '.t-bars');
            if (bars._markup !== parts.join('')) {
                bars._markup = parts.join('');
                bars.innerHTML = bars._markup;
            }
            for (const s of list) {
                const b = $q(content, '[data-handle="' + s.id + '"]');
                b.style.left = s.start / 14.4 + '%';
                b.dataset.edge = s.start === 0 ? 'start' : '';
                b.setAttribute('aria-label', tr('Межа ', 'Boundary ') + fmt(s.start));
                b.title = fmt(s.start);
                b.toggleAttribute('data-active', !!pointer && pointer.id === s.id);
            }
        }
        function showPanel(nextTab, nextPage, focus) {
            var _a;
            if (page === 'tou' || nextTab !== 'settings')
                discardEdits();
            if (page === 'battery' || nextTab !== 'settings')
                discardBattery();
            const nextKind = nextPage === 'battery' ? 'battery' : 'tou';
            if (nextTab !== 'settings' || readKind && readKind !== nextKind)
                stopRead();
            else if ((nextPage === 'tou' || nextPage === 'battery') && !readPending)
                readStarted = false;
            tab = nextTab;
            page = nextPage;
            card.renderAppearance();
            syncContext();
            if (focus) {
                const d = card.appearanceDialog;
                (_a = ($q(d, focus) || $q(d, '[data-tab][aria-selected=true]'))) === null || _a === void 0 ? void 0 : _a.focus({ preventScroll: true });
            }
        }
        function startDrag(e) {
            const b = e.target.closest('[data-handle]');
            if (!b || !e.isPrimary || e.button !== 0)
                return;
            const id = Number(b.dataset.handle), list = order(), i = list.findIndex(s => s.id === id), s = list[i];
            if (!s)
                return;
            const rail = b.closest('.t-rail'), [min, max] = bound(s, list[(i + 5) % 6], list[(i + 1) % 6]);
            selectedPiece = null;
            pointer = { id, pid: e.pointerId, x: e.clientX, start: s.start, min, max, width: rail.getBoundingClientRect().width, moved: false };
            rail.setPointerCapture(e.pointerId);
            e.preventDefault();
            select(id);
            update();
        }
        function moveDrag(e) {
            if (!pointer || pointer.pid !== e.pointerId)
                return;
            const delta = e.clientX - pointer.x;
            if (Math.abs(delta) < 3 && !pointer.moved)
                return;
            pointer.moved = true;
            const snapped = Math.round((pointer.start + delta / pointer.width * total) / 5) * 5;
            model.slots[pointer.id].start = mod(Math.max(pointer.min, Math.min(pointer.max, snapped)));
            update();
        }
        function endDrag(e) { if ((pointer === null || pointer === void 0 ? void 0 : pointer.pid) === e.pointerId) {
            if (e.type === 'pointercancel')
                model.slots[pointer.id].start = pointer.start;
            pointer = null;
            update();
        } }
        function keyboardBoundary(e) {
            const h = e.target.closest('[data-handle]');
            if (!h)
                return;
            const id = Number(h.dataset.handle);
            if (e.key === 'Enter' || e.key === ' ') {
                e.preventDefault();
                select(id);
                update();
                sheet();
                return;
            }
            if (!['ArrowLeft', 'ArrowRight'].includes(e.key))
                return;
            e.preventDefault();
            const list = order(), i = list.findIndex(s => s.id === id), s = list[i], b = bound(s, list[(i + 5) % 6], list[(i + 1) % 6]);
            s.start = mod(Math.max(b[0], Math.min(b[1], s.start + (e.key === 'ArrowRight' ? 5 : -5))));
            select(id);
            update();
        }
        function sheet() {
            const d = card.appearanceDialog, { list, n, slot, next } = current(), previousFocus = card.shadowRoot.activeElement;
            const title = tr('Межі періоду', 'Period boundaries'), span = interval(slot.start, next.start);
            const cover = document.createElement('div');
            cover.className = 't-sheetCover';
            const el = document.createElement('section');
            el.className = 't-sheet t-window t-boundary-sheet';
            el.setAttribute('role', 'dialog');
            el.setAttribute('aria-modal', 'true');
            el.setAttribute('aria-label', title);
            const draft = { start: slot.start, end: next.start === 0 ? 1440 : next.start };
            const fields = [['start', tr('Початок', 'Start')], ['end', tr('Кінець', 'End')]];
            el.tabIndex = -1;
            el.innerHTML = '<div class="t-instr"><div><h3>' + title + '</h3><span class="t-meta">' + periodName(slot.id) + ' · ' + span + '</span></div>' + B('sheet-close', 'close', tr('Закрити редактор', 'Close editor')) + '</div>' +
                '<div class="t-boundary-fields">' + fields.map(([k, label]) => '<section class="t-clock-pair" data-time-field="' + k + '" aria-labelledby="t-clock-' + k + '">' +
                '<h4 id="t-clock-' + k + '">' + label + '</h4><div class="t-clock-columns">' +
                '<div><span aria-hidden="true">' + tr('Год', 'Hr') + '</span><div data-clock-roll="hours"></div></div>' +
                '<div><span aria-hidden="true">' + tr('Хв', 'Min') + '</span><div data-clock-roll="minutes"></div></div></div></section>').join('') + '</div>' +
                '<p class="t-error" role="status" data-error></p>' +
                '<div class="t-actions"><button type="button" class="t-secondary" data-do="sheet-close">' + tr('Скасувати', 'Cancel') + '</button><button type="button" class="t-primary" data-do="sheet-apply">' + tr('Готово', 'Done') + '</button></div>';
            d.after(cover, el);
            // Palette roles remain live CSS variables, including while the system switches
            // day/night with this clock editor open. Do not freeze computed colors inline.
            d.inert = true;
            const close = () => { el.remove(); cover.remove(); d.inert = false; dialogState = null; if (previousFocus === null || previousFocus === void 0 ? void 0 : previousFocus.isConnected)
                previousFocus.focus({ preventScroll: true }); };
            dialogState = { close, el, cover };
            const err = $q(el, '[data-error]'), rolls = {};
            for (const [k, label] of fields) {
                const pair = $q(el, '[data-time-field=' + k + ']'), hour = Math.floor(draft[k] / 60);
                const h = $q(pair, '[data-clock-roll=hours]'), m = $q(pair, '[data-clock-roll=minutes]');
                let minutes;
                const hours = buildWheel(h, seq(k === 'end' ? 25 : 24), hour, label + ' · ' + tr('години', 'hours'), pad, v => {
                    if (v === 24) {
                        minutes.lock(false);
                        minutes.set(0);
                        minutes.lock(true);
                    }
                    else
                        minutes.lock(false);
                    err.textContent = '';
                });
                minutes = buildWheel(m, seq(60), draft[k] % 60, label + ' · ' + tr('хвилини', 'minutes'), pad, () => { err.textContent = ''; });
                minutes.lock(hour === 24);
                rolls[k] = { hours, minutes };
            }
            el.focus({ preventScroll: true });
            cover.onclick = close;
            el.addEventListener('keydown', event => {
                var _a;
                if (event.key === 'Escape') {
                    event.preventDefault();
                    event.stopPropagation();
                    close();
                }
                if (event.key === 'Tab') {
                    const items = [...el.querySelectorAll('button,[tabindex="0"]')].filter(x => x.getClientRects().length);
                    const i = items.indexOf(card.shadowRoot.activeElement);
                    if ((event.shiftKey && i === 0) || (!event.shiftKey && i === items.length - 1)) {
                        event.preventDefault();
                        (_a = items[event.shiftKey ? items.length - 1 : 0]) === null || _a === void 0 ? void 0 : _a.focus();
                    }
                }
            });
            el.onclick = e => {
                var _a;
                const cmd = (_a = e.target.closest('[data-do]')) === null || _a === void 0 ? void 0 : _a.dataset.do;
                if (cmd === 'sheet-close') {
                    close();
                    return;
                }
                if (cmd !== 'sheet-apply')
                    return;
                const read = ({ hours, minutes }) => { const h = hours.read(); return mod(h * 60 + (h === 24 ? 0 : minutes.read())); };
                const newStart = read(rolls.start), newEnd = read(rolls.end);
                const prev = list[(n + 5) % 6].start, following = list[(n + 2) % 6].start;
                const span = mod(following - prev), s = mod(newStart - prev), f = mod(newEnd - prev);
                if (hasTimeline() && !(s > 0 && s < f && f < span)) {
                    err.textContent = tr('Межі мають залишатися між сусідніми періодами.', 'Keep the boundaries between the adjacent periods.');
                    return;
                }
                slot.start = newStart;
                next.start = newEnd;
                selectedPiece = null;
                close();
                update();
            };
            return el;
        }
        card.closeAppearance = function (focus) { stopRead(); dialogState === null || dialogState === void 0 ? void 0 : dialogState.close(); discardEdits(); discardBattery(); page = 'menu'; alphaClose(focus); if (this._touScrim)
            this._touScrim.hidden = true; };
        card.renderAppearance = function () {
            var _a;
            alphaRender();
            const d = this.appearanceDialog;
            d.classList.add('t-window');
            d.classList.toggle('t-compare', tab === 'settings' && page === 'tou');
            if (!this._touScrim) {
                const e = document.createElement('div');
                e.className = 't-scrim';
                e.hidden = true;
                d.before(e);
                this._touScrim = e;
                e.onclick = () => this.closeAppearance(true);
            }
            const original = document.createElement('section');
            original.className = 't-original';
            original.id = 't-looks-panel';
            original.setAttribute('role', 'tabpanel');
            original.setAttribute('aria-labelledby', 't-looks-tab');
            while (d.firstChild)
                original.append(d.firstChild);
            original.hidden = tab !== 'looks';
            const oldHeading = $q(original, '.ap-heading');
            if (oldHeading) {
                oldHeading.hidden = true;
                (_a = oldHeading.querySelector('button')) === null || _a === void 0 ? void 0 : _a.remove();
            }
            d.setAttribute('aria-labelledby', 't-popup-title');
            const header = document.createElement('div');
            header.innerHTML = '<div class="t-head"><img alt="" src="' + BRAND + '"><b id="t-popup-title">ТЕХНіКА</b>' + B('close', 'close', tr('Закрити меню', 'Close menu'), 'data-close') + '</div>' +
                '<div class="t-tabs" role="tablist" aria-label="' + tr('Меню ТЕХНіКА', 'TECHNIKA menu') + '"><button id="t-looks-tab" type="button" role="tab" aria-controls="t-looks-panel" aria-selected="' + (tab === 'looks') + '" data-tab="looks">' + icon('palette') + tr('Оформлення', 'Appearance') + '</button><button id="t-settings-tab" type="button" role="tab" aria-controls="t-settings-panel" aria-selected="' + (tab === 'settings') + '" data-tab="settings">' + icon('sliders') + tr('Спробувати зміни', 'Try changes') + '</button></div>';
            content = document.createElement('section');
            content.id = 't-settings-panel';
            content.className = 't-setup';
            content.hidden = tab !== 'settings';
            content.setAttribute('role', 'tabpanel');
            content.setAttribute('aria-labelledby', 't-settings-tab');
            content.innerHTML = page === 'tou' ? editor() : page === 'battery' ? batteryEditor() : overview();
            d.replaceChildren(...header.children, original, content);
            update();
            if (!d.dataset.touEvents) {
                d.dataset.touEvents = 'yes';
                d.addEventListener('click', e => {
                    const t = e.target.closest('[data-tab]'), control = e.target.closest('[data-do]'), cmd = control === null || control === void 0 ? void 0 : control.dataset.do, p = e.target.closest('[data-part]');
                    if (t) {
                        showPanel(t.dataset.tab, 'menu', '[data-tab="' + t.dataset.tab + '"]');
                        return;
                    }
                    if (p) {
                        select(Number(p.dataset.part));
                        selectedPiece = Number(p.dataset.piece);
                        update();
                        return;
                    }
                    if (!cmd)
                        return;
                    if (cmd === 'close')
                        return;
                    if (cmd === 'open-tou') {
                        showPanel('settings', 'tou', '[data-do=enabled]');
                        return;
                    }
                    if (cmd === 'open-battery') {
                        showPanel('settings', 'battery', '[data-do=battery-back]');
                        return;
                    }
                    if (cmd === 'battery-back') {
                        showPanel('settings', 'menu', '[data-do=open-battery]');
                        return;
                    }
                    if (cmd === 'battery-current') {
                        const key = control.dataset.batteryField;
                        if (!batteryCanEdit(key))
                            return;
                        batteryEdit = batteryEdit === key ? null : key;
                        batteryWheel = null;
                        updateBattery();
                        return;
                    }
                    if (cmd === 'battery-undo') {
                        discardBattery();
                        updateBattery();
                        return;
                    }
                    if (cmd === 'back') {
                        showPanel('settings', 'menu', '[data-do=open-tou]');
                        return;
                    }
                    if (cmd === 'enabled' || cmd === 'quick-enabled') {
                        model.enabled = !model.enabled;
                        update();
                    }
                    if (cmd === 'time') {
                        sheet();
                    }
                    if (cmd === 'power' || cmd === 'soc') {
                        editField = editField === cmd ? null : cmd;
                        update();
                    }
                    if (cmd === 'undo') {
                        discardEdits();
                        update();
                    }
                });
                d.addEventListener('change', e => {
                    if (page === 'battery' && ['battery-grid', 'battery-gen'].includes(e.target.name)) {
                        const key = e.target.name.slice(8) + 'On';
                        if (typeof batteryModel[key] === 'boolean' && batteryModel.mode !== 'none') {
                            batteryModel[key] = e.target.checked;
                            updateBattery();
                        }
                        return;
                    }
                    if (['grid', 'gen'].includes(e.target.name)) {
                        model.slots[selected][e.target.name] = e.target.checked;
                        update();
                    }
                });
                d.addEventListener('pointerdown', startDrag);
                d.addEventListener('pointermove', moveDrag);
                d.addEventListener('pointerup', endDrag);
                d.addEventListener('pointercancel', endDrag);
                d.addEventListener('keydown', e => { keyboardBoundary(e); if (e.target.dataset.tab && ['ArrowLeft', 'ArrowRight'].includes(e.key)) {
                    e.preventDefault();
                    const next = e.target.dataset.tab === 'looks' ? 'settings' : 'looks';
                    showPanel(next, 'menu', '[data-tab="' + next + '"]');
                } });
            }
        };
        card.openAppearance = function (preferred) {
            if (card.hasAttribute('data-locked'))
                return;
            if (preferred === 'looks') {
                tab = 'looks';
                page = 'menu';
            }
            syncContext();
            alphaOpen();
            syncContext();
            if (!card.appearanceDialog.hidden) {
                card._touScrim.hidden = false;
                card.appearanceDialog.style.removeProperty('max-height');
            }
        };
        const outside = card.outside;
        document.removeEventListener('pointerdown', outside, true);
        card.outside = e => { const path = e.composedPath(); if (dialogState && path.some(x => x === dialogState.el || x === dialogState.cover))
            return; outside(e); };
        document.addEventListener('pointerdown', card.outside, true);
        card.shadowRoot.addEventListener('keydown', e => { if (e.key === 'Escape' && !card.appearanceDialog.hidden && card.back()) {
            e.preventDefault();
            e.stopImmediatePropagation();
        } }, true);
        card.back = function () {
            if (dialogState) {
                dialogState.close();
                return true;
            }
            if (!card.appearanceDialog.hidden && tab === 'settings' && page === 'battery') {
                showPanel('settings', 'menu', '[data-do=open-battery]');
                return true;
            }
            if (!card.appearanceDialog.hidden && tab === 'settings' && page === 'tou') {
                showPanel('settings', 'menu', '[data-do=open-tou]');
                return true;
            }
            return alphaBack();
        };
        return { contextChanged: syncContext, close: () => card.closeAppearance(false), forget() { stopRead(); scope = ''; syncContext(); } };
    }
    window.TehnikaTou = { attach, example: () => ({ slots: initial.slots.map(s => (Object.assign({}, s))), battery: exampleBattery() }) };
})();
