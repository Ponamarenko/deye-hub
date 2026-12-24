/* Detail pages use the same per-device catalogue and serialized preview reader as settings. */
window.StationDetails = (() => {
    const titles = { port: ['Порт GEN', 'GEN Port'], pv: ['Сонячна генерація', 'Solar'], grid: ['Мережа', 'Grid'], load: ['Споживання', 'Load'], battery: ['Акумулятор', 'Battery'], bms: ['Li-BMS', 'Li-BMS'] };
    const fields = {
        port: [['Потужність', 'Power', 'generator_power'], ['Стан порту', 'Port state', 'generator_binary'], ['Частота', 'Frequency', 'generator_frequency'], ['Сьогодні', 'Today', 'generator_energy_today'], ['Загалом', 'Total', 'generator_energy']],
        pv: [['Мережева потужність', 'Grid Tie Power', 'grid_tie_power'], ['Сьогодні', 'Today', 'today_production'], ['Загалом', 'Total', 'total_production']],
        load: [['Сьогодні', 'Today', 'today_load_consumption'], ['Загалом', 'Total', 'total_load_consumption']],
        grid: [['Частота', 'Frequency', 'grid_frequency'], ['CT', 'CT', 'external_power'], ['LD', 'LD', 'internal_power'], ['Імпорт сьогодні', 'Import today', 'today_energy_import'], ['Імпорт загалом', 'Import total', 'total_energy_import'], ['Експорт сьогодні', 'Export today', 'today_energy_export'], ['Експорт загалом', 'Export total', 'total_energy_export']],
        battery: [['Стан', 'State', 'battery_state'], ['Напруга', 'Voltage', 'battery_voltage'], ['Струм', 'Current', 'battery_current'], ['Температура', 'Temperature', 'battery_temperature']],
        bms: [['Напруга', 'Voltage', 'battery_bms_voltage'], ['Струм', 'Current', 'battery_bms_current'], ['SOC', 'SOC', 'battery_bms_soc'], ['SOH', 'SOH', 'battery_soh'], ['Температура BMS', 'BMS temperature', 'battery_bms_temperature'], ['Напруга заряду', 'Charge voltage', 'battery_bms_charging_voltage'], ['Ліміт заряду', 'Charge limit', 'battery_bms_charging_current'], ['Ліміт розряду', 'Discharge limit', 'battery_bms_discharging_current'], ['Тривоги BMS', 'BMS alarms', 'battery_alarm_binary'], ['Помилки BMS', 'BMS faults', 'battery_fault_binary'], ['Версія BMS', 'BMS version', 'battery_bms_version']]
    };
    function create({ native, sameEndpoint, lcd, staleMillis = () => 60000 }) {
        const ns = 'http://www.w3.org/2000/svg';
        function element(tag, attrs, parent) {
            const node = document.createElementNS(ns, tag);
            for (const [key, value] of Object.entries(attrs))
                node.setAttribute(key, value);
            parent.append(node);
            return node;
        }
        const svg = element('svg', { viewBox: '0 0 400 268', 'data-station': '', role: 'region', hidden: '', style: 'display:block;width:100%;height:auto;border-radius:5px' }, lcd.container);
        const defs = element('defs', {}, svg);
        function gradient(id, colors, x2) {
            const gradient = element('linearGradient', { id, x1: '0%', y1: '0%', x2, y2: '100%' }, defs);
            return colors.map(([offset, color]) => element('stop', { offset, 'stop-color': color }, gradient));
        }
        const fill = gradient('stationFace', [['0%', '#3c0795'], ['56%', '#373dd2'], ['100%', '#24d1f1']], '12%');
        const bar = gradient('stationBar', [['0%', '#00bcec'], ['100%', '#489cfe']], '100%');
        element('rect', { width: 400, height: 268, fill: 'url(#stationFace)' }, svg);
        element('rect', { width: 400, height: 30, fill: 'url(#stationBar)' }, svg);
        const rule = element('path', { d: 'M0 30H400', stroke: 'white', 'stroke-width': 2 }, svg);
        const textLayer = element('g', {}, svg);
        function control(name, label, path, hit, action) {
            const button = element('g', { 'data-action': name, role: 'button', tabindex: 0, 'aria-label': label, style: 'cursor:pointer' }, svg);
            element('path', { d: hit, class: 'station-hit', fill: '#000', 'fill-opacity': 0 }, button);
            element('path', { d: path, stroke: 'currentColor', 'stroke-width': 2.4, fill: 'none' }, button);
            button.addEventListener('click', e => action(e.detail === 0));
            button.addEventListener('keydown', e => { if ([' ', 'Enter'].includes(e.key)) {
                e.preventDefault();
                action(true);
            } });
            return button;
        }
        const home = control('back', I18n.t('Назад'), 'M382 7l-8 8 8 8', 'M350 0h50v42h-50z', back);
        const corner = control('corner', 'Li-BMS', 'M327 268a73 73 0 0 1 73-73', 'M322 268a78 78 0 0 1 78-78v78z', keyboard => { if (page === 'battery')
            navigate('bms', keyboard); });
        const cornerLabel = element('text', { x: 368, y: 249, 'text-anchor': 'middle', 'font-size': 16, 'font-weight': 700, fill: 'currentColor' }, corner);
        let page = '', data = null, demo = false, catalog = new Map(), samples = {}, key = null, profile = '', request = '', next = 0, sequence = 0;
        const local = (uk, en) => I18n.language === 'uk' ? uk : en;
        lcd.addEventListener('batterydisplaychange', () => { if (page === 'battery')
            render(); });
        function stop() { if (request)
            native('stopIndicatorPreview', request); request = ''; }
        function close(keyboard = false) {
            var _a;
            if (!page)
                return;
            stop();
            const source = page === 'bms' ? 'battery' : page;
            page = '';
            svg.setAttribute('hidden', '');
            lcd.screen.removeAttribute('hidden');
            lcd.syncFlowEngine();
            if (keyboard)
                (_a = lcd.screen.querySelector('[data-gauge="' + source + '_power"]')) === null || _a === void 0 ? void 0 : _a.focus();
        }
        function navigate(target, keyboard = false) { stop(); comparison = {}; page = target; next = 0; svg.toggleAttribute('data-keyboard', keyboard); render(); collect(); if (keyboard)
            home.focus(); }
        function back(keyboard = false) { if (!page)
            return false; if (page === 'bms')
            navigate('battery', keyboard);
        else
            close(keyboard); return true; }
        lcd.stationBack = back;
        lcd.addEventListener('appearance', () => render());
        function valid(e) { return e && sameEndpoint(e.connection, key) && e.profile === profile; }
        function subfields() {
            if (page === 'pv')
                return Array.from({ length: Math.min(8, (data === null || data === void 0 ? void 0 : data.mppts) || 0) }, (_, i) => ['voltage', 'current', 'power'].map(t => 'pv' + (i + 1) + '_' + t));
            if (page === 'port')
                return (profile === null || profile === void 0 ? void 0 : profile.startsWith('p3')) ? [1, 2, 3].map(n => ['generator_l' + n + '_voltage']) : [['generator_voltage']];
            if (page === 'grid' || page === 'load') {
                const phases = (profile === null || profile === void 0 ? void 0 : profile.startsWith('p3')) ? 3 : 1;
                return Array.from({ length: phases }, (_, i) => ['voltage', ...(page === 'grid' ? ['current'] : [])].map(t => {
                    const phased = page + '_l' + (i + 1) + '_' + t, plain = page + '_' + t;
                    return phases === 1 && !catalog.has(phased + '_sensor') && catalog.has(plain + '_sensor') ? plain : phased;
                }));
            }
            return [];
        }
        function sourceId(field) {
            var _a, _b;
            // LD is internal grid-port power, distinct from external CT and selected grid power.
            // LP1 exposes it as signed L1 (167). The profile decoder already applies its scale.
            if (field === 'internal_power' && ['p1-0', 'p1-1', 'p1-2'].includes(profile)) {
                const ld = catalog.get('grid_l1_power_sensor');
                if ((ld === null || ld === void 0 ? void 0 : ld.selectable) && ld.unit === 'W' && ((_a = ld.registers) === null || _a === void 0 ? void 0 : _a.length) === 1 && ld.registers[0] === 167)
                    return ld.id;
            }
            const id = field + '_sensor';
            return field === 'battery_bms_temperature' && !((_b = catalog.get(id)) === null || _b === void 0 ? void 0 : _b.selectable) ? 'battery_temperature_sensor' : id;
        }
        // Keep this pair separate from the background tiles and previous requests.
        const pair = { load_ups_power_sensor: [643, 699], load_consumption_power_sensor: [653, 659] };
        let comparison = {};
        function splitLoad() { return page === 'load' && !demo && ['p3-0', 'p3-1'].includes(profile); }
        function supported(id) {
            var _a;
            const f = catalog.get(id);
            return (f === null || f === void 0 ? void 0 : f.selectable) && f.unit === 'W' && ((_a = f.registers) === null || _a === void 0 ? void 0 : _a.length) === 2 && pair[id].every(r => f.registers.includes(r));
        }
        function collect() {
            var _a;
            if (demo || !page || !key || request || Date.now() < next)
                return;
            const ids = [...fields[page].map(r => r[2]), ...subfields().reduce((all, row) => all.concat(row), [])].map(sourceId).filter(id => { var _a; return (_a = catalog.get(id)) === null || _a === void 0 ? void 0 : _a.selectable; });
            if (splitLoad())
                ids.push(...Object.keys(pair).filter(supported));
            if (page === 'port' && ((_a = catalog.get('io_mode_select')) === null || _a === void 0 ? void 0 : _a.selectable))
                ids.push('io_mode_select');
            if (!ids.length)
                return;
            if (splitLoad()) {
                comparison = {};
                render();
            }
            request = 's' + String(Date.now()) + String(++sequence % 100);
            next = Date.now() + 10000;
            native('startSettingsPreview', String(key.serial) + ':' + key.unit, profile, request, ids.join(','));
        }
        function print(v, unit) { if (v == null)
            return '—'; if (typeof v === 'boolean')
            return v ? local('Так', 'Yes') : local('Ні', 'No'); return (typeof v === 'number' ? v.toLocaleString(I18n.locale, { maximumFractionDigits: 3 }) : String(v)) + (unit ? ' ' + unit : ''); }
        function reading(field) {
            var _a, _b, _c;
            if (demo) {
                const s = (_a = window.demoReadings()) === null || _a === void 0 ? void 0 : _a[field + '_sensor'];
                return s ? print(s.value, s.unit) : '—';
            }
            const id = sourceId(field), v = pair[id] ? comparison[id] : samples[id];
            if (pair[id] && (!supported(id) || !Number.isFinite(v === null || v === void 0 ? void 0 : v.value)))
                return '—';
            if (catalog.size && !((_b = catalog.get(id)) === null || _b === void 0 ? void 0 : _b.selectable))
                return local('н/д', 'n/a');
            if (!v || !Number.isFinite(v.at) || v.at > Date.now() + 2000 || Date.now() - v.at > staleMillis())
                return '—';
            return print(v.value, (_c = catalog.get(id)) === null || _c === void 0 ? void 0 : _c.unit);
        }
        function render() {
            if (!page)
                return;
            const classic = lcd.dataset.theme === 'classic', dark = lcd.dataset.appearance === 'dark';
            const graphite = lcd.prefs.palette === 'graphite', ice = lcd.prefs.palette === 'ice';
            const accent = ice ? '#426582' : graphite ? '#4c5759' : '#536b42';
            const face = dark ? (ice ? '#24323c' : graphite ? '#2b2f31' : '#293427') : (ice ? '#dce6ed' : graphite ? '#e3e7e6' : '#e3eadb');
            const ink = classic || dark ? '#ffffff' : '#203027';
            const colors = classic ? ['#3c0795', '#373dd2', '#24d1f1'] : [face, face, dark ? '#19201f' : '#f5f7f1'];
            fill.forEach((stop, i) => stop.setAttribute('stop-color', colors[i]));
            bar[0].setAttribute('stop-color', classic ? '#00bcec' : accent);
            bar[1].setAttribute('stop-color', classic ? '#489cfe' : accent);
            rule.setAttribute('stroke', classic ? 'white' : accent);
            svg.style.fontFamily = classic ? 'Arial, sans-serif' : 'Roboto, system-ui, sans-serif';
            svg.style.color = ink;
            home.style.color = 'white';
            const tr = (uk, en) => classic ? en : local(uk, en);
            const values = (data === null || data === void 0 ? void 0 : data.values) || {}, blocks = subfields();
            const power = print(values[page], 'W');
            const btitle = profile === 'p3-1' ? 'Batt-HV' : (profile === null || profile === void 0 ? void 0 : profile.startsWith('p1')) || profile === 'p3-0' || demo ? 'Batt-48V' : 'Battery';
            const modes = { Generator: ['Генератор', 'Generator'], SmartLoad: ['Smart Load', 'Smart Load'], Microinverter: ['Мікроінвертор', 'Microinverter'] };
            const mode = samples.io_mode_select;
            const portTitle = mode && Date.now() - mode.at <= 90000 ? modes[mode.value] : null;
            const title = page === 'port' && portTitle ? tr(...portTitle) : page === 'battery' && classic ? btitle : tr(...titles[page]);
            svg.setAttribute('aria-label', title);
            svg.dataset.page = page;
            home.setAttribute('aria-label', I18n.t('Назад'));
            textLayer.replaceChildren();
            function text(x, y, value, size = 17, anchor = 'start', color = ink) {
                var _a;
                const node = element('text', { x, y, 'font-size': size, 'font-weight': classic ? 700 : 600, 'text-anchor': anchor, fill: color }, textLayer);
                node.textContent = value;
                // Preserve both columns even with long meter totals and translated labels.
                const rightEdge = (page === 'bms' && x === 12 && y < 210) ? 201 :
                    page === 'load' && x === 30 ? 222 : page === 'pv' && y === 61 && x === 9 ? 168 : 395;
                const width = anchor === 'start' ? rightEdge - x : anchor === 'end' ? x : 2 * Math.min(x, 400 - x);
                if (width > 0 && ((_a = node.getComputedTextLength) === null || _a === void 0 ? void 0 : _a.call(node)) > width) {
                    node.setAttribute('textLength', width);
                    node.setAttribute('lengthAdjust', 'spacingAndGlyphs');
                }
                return node;
            }
            function lines(x, y, items, step = 29, size = 17, anchor = 'start') { items.forEach((item, i) => text(x, y + i * step, item, size, anchor)); }
            text(8, 23, title, 22, 'start', 'white');
            cornerLabel.textContent = 'Li-BMS';
            corner.setAttribute('aria-label', cornerLabel.textContent);
            const linked = page === 'battery' && (demo || !lcd.dataset.batteryMode || lcd.dataset.batteryMode === 'lithium');
            corner.setAttribute('role', linked ? 'button' : 'presentation');
            corner.setAttribute('tabindex', linked ? '0' : '-1');
            corner.style.display = linked ? '' : 'none';
            corner.style.pointerEvents = linked ? 'auto' : 'none';
            const item = (i) => reading(fields[page][i][2]);
            if (page === 'battery') {
                const raw = values.battery;
                const state = !['—', 'н/д', 'n/a'].includes(item(0)) ? item(0) : raw == null ? '—' : raw > 0 ? tr('Розряджання', 'Discharge') : raw < 0 ? tr('Заряджання', 'Charge') : tr('Очікування', 'Stand by');
                lines(54, 63, [state, 'SOC: ' + print(!demo && ['unknown', 'none', 'voltage'].includes(lcd.dataset.batteryMode) ? null : values.soc, '%'), 'U: ' + item(1), 'I: ' + item(2), tr('Потужність: ', 'Power: ') + power, tr('Темп.: ', 'Temp: ') + item(3)], 33, 18);
            }
            else if (page === 'port') {
                lines(20, 66, [tr('Потужність: ', 'Power: ') + item(0), tr('Стан порту: ', 'Port state: ') + item(1), tr('Частота: ', 'Frequency: ') + item(2), tr('Енергія сьогодні: ', 'Energy today: ') + item(3), tr('Енергія загалом: ', 'Energy total: ') + item(4)], 31, 17);
                blocks.forEach((row, i) => text(20 + i * 125, 241, (blocks.length > 1 ? 'L' + (i + 1) + ': ' : 'U: ') + reading(row[0]), 16));
            }
            else if (splitLoad()) {
                lines(20, 66, [tr('Вихід UPS: ', 'UPS output: ') + reading('load_ups_power'),
                    tr('Загальне споживання: ', 'Total consumption: ') + reading('load_consumption_power')], 32, 18);
                lines(30, 139, blocks.map((row, i) => 'L' + (i + 1) + ': ' + reading(row[0])), 33, 16);
                lines(231, 139, [tr('Сьогодні: ', 'Today: ') + item(0), tr('Загалом: ', 'Total: ') + item(1)], 33, 16);
            }
            else if (page === 'load') {
                lines(30, 73, [tr('Потужність: ', 'Power: ') + power, ...blocks.map((row, i) => (blocks.length === 1 ? 'L' : 'L' + (i + 1)) + ': ' + reading(row[0]))], 37, 17);
                lines(231, 73, [tr('Сьогодні=', 'Today=') + item(0), tr('Загалом =', 'Total =') + item(1)], 37, 16);
            }
            else if (page === 'grid') {
                const state = values.gridConnected == null ? '—' : values.grid == null ? '—' : !values.gridConnected || values.grid === 0 ? tr('Очікування', 'Stand by') : values.grid > 0 ? tr('Імпорт', 'BUY') : tr('Експорт', 'SELL');
                lines(103, 62, [state, power, item(0), ...blocks.map((row, i) => (blocks.length > 1 ? 'L' + (i + 1) + '   ' : '') + row.map(reading).join('     ')), 'CT:  ' + item(1), 'LD:  ' + item(2)], 24, 16, 'middle');
                lines(226, 62, [tr('Імпорт', 'BUY'), tr('Сьогодні=', 'Today=') + item(3), tr('Загалом =', 'Total =') + item(4), tr('Експорт', 'SELL'), tr('Сьогодні=', 'Today=') + item(5), tr('Загалом =', 'Total =') + item(6)], 25, 16);
            }
            else if (page === 'pv') {
                text(9, 61, tr('Потужність:  ', 'Power:  ') + power);
                text(181, 61, tr(fields.pv[0][0], fields.pv[0][1]) + '  ' + item(0), 15);
                if (blocks.length <= 2) {
                    blocks.forEach((row, i) => { const n = i + 1; lines(12 + 132 * i, 95, ['PV' + n + '-V:  ' + reading(row[0]), 'PV' + n + '-I:  ' + reading(row[1]), 'P' + n + ':  ' + reading(row[2])], 32); });
                    if (!blocks.length)
                        text(12, 102, 'MPPT: —');
                }
                else {
                    const columns = Math.ceil(blocks.length / 2), width = 386 / columns;
                    blocks.forEach((row, i) => {
                        const col = i % columns, line = Math.floor(i / columns), n = i + 1;
                        lines(10 + col * width, 84 + line * 64, ['PV' + n, reading(row[0]), reading(row[1]), reading(row[2])], 15, 14);
                    });
                }
                lines(116, 218, [tr('Сьогодні=', 'Today=') + item(1), tr('Загалом =', 'Total =') + item(2)], 32, 17);
            }
            else {
                text(250, 59, 'LiBms: ' + tr('н/д', 'n/a'), 15);
                lines(12, 99, [tr('Напруга: ', 'Battery Voltage: ') + item(0), tr('Струм: ', 'Battery Current: ') + item(1), tr('Темп. АКБ: ', 'Battery Temp.: ') + item(4), 'SOC: ' + item(2) + '   SOH: ' + item(3)], 29, 15);
                lines(206, 128, [tr('Напруга заряду: ', 'Battery Charge Voltage: ') + item(5), tr('Ліміт заряду: ', 'Charge Current limit: ') + item(6), tr('Ліміт розряду: ', 'Discharge Current limit: ') + item(7)], 29, 13.5);
                text(12, 216, tr('Тривоги: ', 'Alarms: ') + item(8) + '     ' + tr('Помилки: ', 'Faults: ') + item(9), 15);
                text(390, 242, tr('Версія BMS ', 'BMS Ver: ') + item(10), 15, 'end');
            }
        }
        return {
            show(type, sample, isDemo, keyboard) {
                if (!fields[type])
                    return;
                stop();
                demo = isDemo;
                data = sample;
                if (demo || !valid(sample)) {
                    catalog.clear();
                    samples = {};
                    key = sample === null || sample === void 0 ? void 0 : sample.connection;
                    profile = sample === null || sample === void 0 ? void 0 : sample.profile;
                }
                lcd.screen.setAttribute('hidden', '');
                svg.removeAttribute('hidden');
                lcd.syncFlowEngine();
                navigate(type, keyboard);
            },
            close,
            demoUpdate(values) { if (page && demo) {
                data = { values, mppts: 2 };
                render();
            } },
            update(sample) {
                if (!valid(sample)) {
                    if (page)
                        close();
                    key = sample.connection;
                    profile = sample.profile;
                    catalog.clear();
                    samples = {};
                }
                data = sample;
                render();
                collect();
            },
            snapshot(e, current, detected) {
                if (!sameEndpoint(current, e === null || e === void 0 ? void 0 : e.connection) || detected !== e.profile || !valid(e))
                    return;
                if (Array.isArray(e.catalog))
                    catalog = new Map(e.catalog.map(item => [item.id, item]));
                Object.assign(samples, e.values);
                render();
                collect();
            },
            preview(e) {
                var _a;
                if (!request || e.id !== request || !valid(e))
                    return;
                if (splitLoad())
                    for (const id of Object.keys(pair))
                        if (supported(id) && ((_a = e.values) === null || _a === void 0 ? void 0 : _a[id]))
                            comparison[id] = e.values[id];
                Object.assign(samples, e.values);
                if (e.done)
                    request = '';
                render();
            }
        };
    }
    return { create };
})();
