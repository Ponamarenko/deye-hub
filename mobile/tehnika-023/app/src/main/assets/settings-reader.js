/* Profile-scoped, read-only LCD pages. The monitor owns all FC03 requests. */
(() => {
    'use strict';
    const layouts = window.SettingsLayouts;
    const tr = (uk, en) => I18n.language === 'uk' ? uk : en;
    const translate = label => tr(label.uk, label.en);
    const idsByField = {
        battery_float: 'battery_float_number', battery_absorption: 'battery_absorption_number',
        battery_equalization: 'battery_equalization_number', battery_equalization_cycle: 'battery_equalization_cycle_number',
        battery_equalization_time: 'battery_equalization_time_number', battery_temperature_compensation: 'battery_temperature_compensation_number',
        battery_resistance: 'battery_resistance_number',
        battery_capacity: 'battery_capacity_number',
        gen_port_mode: 'io_mode_select', gen_grid_input: 'generator_grid_side_switch',
        gen_always_on: 'generator_on_grid_switch', gen_peak_shaving: 'generator_peak_shaving_switch',
        gen_peak_power: 'generator_peak_shaving_number', gen_ac_grid: 'ac_coupling_select', gen_ac_load: 'ac_coupling_select',
        battery_max_charging_current: 'battery_max_charging_current_number',
        battery_max_discharging_current: 'battery_max_discharging_current_number',
        battery_activate: 'battery_wake_up_switch', battery_disable_float_charge: 'battery_disable_float_charge_switch',
        battery_lithium_mode: 'battery_bms_type_select', battery_lithium_profile: 'battery_bms_type_select',
        generator_charge_current: 'battery_generator_charging_current_number', grid_charge_current: 'battery_grid_charging_current_number',
        generator_charge: 'battery_generator_charging_switch', grid_charge: 'battery_grid_charging_switch',
        generator_signal: 'charging_signal_select', grid_signal: 'charging_signal_select', generator_force: 'generator_force_switch',
        work_mode: 'work_mode_select', energy_pattern: 'energy_pattern_select', max_solar_power: 'pv_power_number',
        solar_sell: 'export_surplus_switch', max_sell_power: 'export_surplus_power_number', zero_export_power: 'zero_export_power_number',
        grid_peak_shaving: 'grid_peak_shaving_switch', grid_peak_shaving_power: 'grid_peak_shaving_number',
        time_of_use: 'time_of_use_select'
    };
    const modeIds = ['battery_control_mode_select', 'battery_operation_mode_select'];
    const days = ['mon', 'tue', 'wed', 'thu', 'fri', 'sat', 'sun'];
    function sources(name) {
        if (!name)
            return [];
        if (name === 'gen_on_threshold' || name === 'gen_off_threshold') {
            const side = name === 'gen_on_threshold' ? 'on' : 'off';
            return [...modeIds, 'io_mode_select', 'smartload_' + side + '_number', 'smartload_' + side + '_voltage_number'];
        }
        if (name === 'battery_mode')
            return modeIds;
        if (name === 'generator_start' || name === 'grid_start') {
            const base = 'battery_' + name.split('_')[0] + '_charging_start';
            return [...modeIds, base + '_number', base + '_voltage_number'];
        }
        if (['battery_shutdown', 'battery_low', 'battery_restart'].includes(name))
            return [...modeIds, name + '_soc_number', name + '_voltage_number'];
        const slot = /^tou_([1-6])_(.*)$/.exec(name);
        if (slot) {
            const prefix = 'program_' + slot[1] + '_';
            if (slot[2] === 'battery')
                return [...modeIds, prefix + 'soc_number', prefix + 'voltage_number'];
            const suffix = { start: 'time_time', power: 'power_number', grid_charge: 'charging_select', gen_charge: 'charging_select' }[slot[2]];
            return [prefix + suffix];
        }
        if (days.includes(name.slice(4)) && name.startsWith('tou_'))
            return ['time_of_use_select'];
        return idsByField[name] ? [idsByField[name]] : [];
    }
    const workModes = { 'Export First': 'sell', 'Selling First': 'sell', 'Zero Export To Load': 'load', 'Zero Export To CT': 'ct' };
    function fieldValue(name, read) {
        var _a, _b;
        const ids = sources(name), base = read(ids[ids.length - 1]), value = base === null || base === void 0 ? void 0 : base.value;
        if (name === 'gen_ac_grid' || name === 'gen_ac_load') {
            const known = ['Disabled', 'Grid', 'Load'];
            return Object.assign(Object.assign({}, base), { value: known.includes(value) ? value === (name === 'gen_ac_grid' ? 'Grid' : 'Load') : null });
        }
        if (name === 'gen_on_threshold' || name === 'gen_off_threshold') {
            // SmartLoad's profile names do not prove Microinverter LCD ON/OFF ordering.
            if (!['Generator', 'SmartLoad'].includes((_a = read('io_mode_select')) === null || _a === void 0 ? void 0 : _a.value))
                return {};
            const control = read(modeIds[0]), op = read(modeIds[1]);
            const mode = EnergyExtras.batteryMode(control === null || control === void 0 ? void 0 : control.value, op === null || op === void 0 ? void 0 : op.value);
            if (!['lithium', 'soc', 'voltage'].includes(mode))
                return {};
            const sample = read(ids[mode === 'voltage' ? 4 : 3]);
            return Object.assign(Object.assign({}, sample), { stale: (sample === null || sample === void 0 ? void 0 : sample.stale) || (control === null || control === void 0 ? void 0 : control.stale) || (op === null || op === void 0 ? void 0 : op.stale) });
        }
        if (name === 'battery_mode' || ids.length > 1) {
            const control = read(modeIds[0]), operation = read(modeIds[1]);
            const mode = EnergyExtras.batteryMode(control === null || control === void 0 ? void 0 : control.value, operation === null || operation === void 0 ? void 0 : operation.value);
            const stale = !!((control === null || control === void 0 ? void 0 : control.stale) || (operation === null || operation === void 0 ? void 0 : operation.stale));
            if (name === 'battery_mode')
                return Object.assign(Object.assign({}, operation), { value: mode === 'unknown' ? null : mode, stale });
            if (['unknown', 'none'].includes(mode))
                return {};
            const threshold = read(ids[mode === 'voltage' ? 3 : 2]);
            return Object.assign(Object.assign({}, threshold), { stale: (threshold === null || threshold === void 0 ? void 0 : threshold.stale) || stale });
        }
        if (name === 'battery_lithium_mode')
            return Object.assign(Object.assign({}, base), { value: base === null || base === void 0 ? void 0 : base.word, unit: '' });
        if (name === 'work_mode')
            return Object.assign(Object.assign({}, base), { value: workModes[value] });
        if (name === 'energy_pattern')
            return Object.assign(Object.assign({}, base), { value: ({ 'Battery First': 'battery', 'Load First': 'load' })[value] });
        if (name === 'generator_signal' || name === 'grid_signal' || /^tou_\d+_(gen|grid)_charge$/.test(name)) {
            const known = ['Disabled', 'No Charge', 'Normal', 'Grid', 'Generator', 'Both', 'Grid, Generator'];
            const source = name.includes('grid') ? 'Grid' : 'Generator';
            return Object.assign(Object.assign({}, base), { value: known.includes(value) ? value === source || value === 'Both' || value === 'Grid, Generator' : null });
        }
        if (Number.isInteger(base === null || base === void 0 ? void 0 : base.word) && base.word >= 0 && base.word <= 511 && (name === 'time_of_use' || days.includes(name.slice(4)))) {
            return Object.assign(Object.assign({}, base), { value: !!(base.word & (name === 'time_of_use' ? 1 : 2 << days.indexOf(name.slice(4)))) });
        }
        if (name === 'time_of_use')
            return Object.assign(Object.assign({}, base), { value: value === 'Disabled' ? false : value === 'Enabled' ? true : null });
        if (name.startsWith('tou_') && days.includes(name.slice(4)))
            return {};
        if ((_b = ids[0]) === null || _b === void 0 ? void 0 : _b.endsWith('_switch'))
            return Object.assign(Object.assign({}, base), { value: [true, 1].includes(value) ? true : [false, 0].includes(value) ? false : null });
        return base || {};
    }
    const touFieldNames = ['time_of_use', 'battery_mode', ...Array.from({ length: 6 }, (_, i) => ['start', 'power', 'battery', 'grid_charge', 'gen_charge'].map(name => 'tou_' + (i + 1) + '_' + name)).flat()];
    const touIds = [...new Set(touFieldNames.flatMap(sources))];
    const batteryFields = { charge: 'battery_max_charging_current', discharge: 'battery_max_discharging_current', grid: 'grid_charge_current', gen: 'generator_charge_current', gridOn: 'grid_charge', genOn: 'generator_charge' };
    const batteryIds = [...new Set(['battery_mode', ...Object.values(batteryFields)].flatMap(sources))];
    function batteryResult(read, catalog) {
        var _a;
        const result = { mode: fieldValue('battery_mode', read).value || null, ranges: {} };
        for (const [key, name] of Object.entries(batteryFields)) {
            const sample = fieldValue(name, read), v = sample.value;
            result[key] = key.endsWith('On') ? (typeof v === 'boolean' ? v : null) : (sample.unit === 'A' && Number.isFinite(v) && v >= 0 ? v : null);
            if (!key.endsWith('On')) {
                const range = (_a = catalog.get(sources(name)[0])) === null || _a === void 0 ? void 0 : _a.range;
                if (Number.isInteger(range === null || range === void 0 ? void 0 : range.min) && Number.isInteger(range === null || range === void 0 ? void 0 : range.max) && range.min >= 0 && range.max >= range.min && range.max - range.min <= 2000) {
                    result.ranges[key] = { min: range.min, max: range.max };
                    if (result[key] != null && (result[key] < range.min || result[key] > range.max))
                        result[key] = null;
                }
            }
        }
        return result;
    }
    function touResult(read) {
        const v = name => fieldValue(name, read);
        const enabled = v('time_of_use').value, mode = v('battery_mode').value;
        const slots = [];
        for (let id = 0; id < 6; id++) {
            const prefix = 'tou_' + (id + 1) + '_';
            const time = v(prefix + 'start').value, power = v(prefix + 'power'), battery = v(prefix + 'battery');
            const grid = v(prefix + 'grid_charge').value, gen = v(prefix + 'gen_charge').value;
            const hhmm = typeof time === 'string' && /^(?:[01]\d|2[0-3]):[0-5]\d(?::00)?$/.test(time) ? time.split(':').map(Number) : time === '24:00' ? [0, 0] : null;
            const kw = Number.isFinite(power.value) ? (power.unit === 'W' ? power.value / 1000 : power.unit === 'kW' ? power.value : null) : null;
            slots.push({ id, start: hhmm ? hhmm[0] * 60 + hhmm[1] : null, kw: kw != null && kw >= 0 && kw <= 200 ? kw : null,
                soc: battery.unit === '%' && Number.isInteger(battery.value) && battery.value >= 0 && battery.value <= 100 ? battery.value : null,
                voltage: mode === 'voltage' && battery.unit === 'V' && Number.isFinite(battery.value) ? battery.value : null,
                grid: typeof grid === 'boolean' ? grid : null, gen: typeof gen === 'boolean' ? gen : null });
        }
        return { enabled: typeof enabled === 'boolean' ? enabled : null, slots };
    }
    const storageKey = c => 'tehnika-read-settings:' + String(c.serial) + ':' + Number(c.unit);
    function load(key) { try {
        return JSON.parse(localStorage.getItem(key)) || {};
    }
    catch (_a) {
        return {};
    } }
    function create({ lcd, native, sameEndpoint }) {
        const menu = lcd.menu, tiles = menu.querySelector('.settings-menu'), home = menu.querySelector('.settings-home');
        const body = document.createElement('div');
        body.className = 'settings-body';
        body.hidden = true;
        const paths = { apply: 'M4 12l5 5L21 5', up: 'M12 2 22 13h-6v9H8v-9H2Z', down: 'M8 2h8v9h6L12 22 2 11h6Z', cancel: 'M6 3l6 6 6-6 3 3-6 6 6 6-3 3-6-6-6 6-3-3 6-6-6-6Z' };
        const button = name => '<button class="settings-button" type="button" data-settings-button="' + name + '"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="' + paths[name] + '"/></svg></button>';
        body.innerHTML = '<div class="settings-main"><section class="settings-page"></section></div><div class="settings-controls"><div class="settings-nav">' + button('up') + '<span class="settings-page-name"></span>' + button('down') + '</div><div class="settings-actions">' + button('cancel') + '</div></div>';
        tiles.parentNode.append(body);
        const panel = body.querySelector('.settings-page');
        const up = body.querySelector('[data-settings-button=up]'), down = body.querySelector('[data-settings-button=down]'), back = body.querySelector('[data-settings-button=cancel]');
        up.onclick = () => showPage(page - 1);
        down.onclick = () => showPage(page + 1);
        back.onclick = () => close();
        lcd.settingsBack = () => section ? (close(), true) : false;
        let config = null, profile = '', catalog = null, section = '', page = 0, seq = 0, request = '', started = 0, done = false, paused = false, seen = new Set(), book = {}, tou = null;
        function stopTou() { if (tou)
            native('stopIndicatorPreview', tou.id); tou = null; }
        function startSettings(connection, callback, ids, decode) {
            if (paused || section || !catalog || !profile || !sameEndpoint(config, connection))
                return false;
            stopTou();
            const wanted = ids.filter(id => { var _a; return (_a = catalog.get(id)) === null || _a === void 0 ? void 0 : _a.selectable; });
            if (!wanted.length)
                return false;
            const id = 's' + String(++seq);
            tou = { id, started: Date.now(), samples: {}, wanted, callback, decode };
            if (native('startSettingsPreview', String(config.serial) + ':' + config.unit, profile, id, wanted.join(',')))
                return true;
            tou = null;
            return false;
        }
        function startTou(connection, callback) { return startSettings(connection, callback, touIds, read => touResult(read)); }
        function startBattery(connection, callback) { return startSettings(connection, callback, batteryIds, read => batteryResult(read, catalog)); }
        function stop() { if (request)
            native('stopIndicatorPreview', request); request = ''; }
        function cache() { var _a; return ((_a = book.profiles) === null || _a === void 0 ? void 0 : _a[profile]) || {}; }
        function save() { try {
            localStorage.setItem(storageKey(config), JSON.stringify(book));
        }
        catch (_a) { } }
        function context(next, detected) {
            if (!next || !config || !sameEndpoint(next, config)) {
                stopTou();
                if (section)
                    close();
                config = next;
                book = next ? load(storageKey(next)) : {};
                catalog = null;
                profile = detected || ((next === null || next === void 0 ? void 0 : next.profile) === 'auto' ? book.lastProfile : next === null || next === void 0 ? void 0 : next.profile) || '';
                return;
            }
            if (detected && profile !== detected) {
                stopTou();
                stop();
                profile = detected;
                catalog = null;
                seen.clear();
                done = false;
                render();
            }
        }
        function ids() {
            const current = layouts[section].pages[page];
            return [...new Set([...current.controls, ...(current.staged || [])].flatMap(control => sources(control.name)).concat(modeIds))];
        }
        function start() {
            if (paused || !section || !catalog || !config || request || done)
                return;
            const wanted = ids().filter(id => { var _a; return (_a = catalog.get(id)) === null || _a === void 0 ? void 0 : _a.selectable; });
            if (!wanted.length) {
                done = true;
                render();
                return;
            }
            request = 's' + String(++seq);
            started = Date.now();
            if (!native('startSettingsPreview', String(config.serial) + ':' + config.unit, profile, request, wanted.join(','))) {
                request = '';
                done = true;
            }
            render();
        }
        function read(id) {
            var _a, _b, _c, _d;
            if ((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window))
                return ((_c = (_b = window.demoReadings) === null || _b === void 0 ? void 0 : _b.call(window)) === null || _c === void 0 ? void 0 : _c[id]) || null;
            const sample = cache()[id];
            if (!sample || (catalog && !((_d = catalog.get(id)) === null || _d === void 0 ? void 0 : _d.selectable)))
                return null;
            return Object.assign(Object.assign({}, sample), { stale: !seen.has(id) });
        }
        function controlNode(control) {
            const { name, kind, x, y, w, h } = control;
            const check = kind === 'checkbox' || kind === 'radio';
            const node = document.createElement(check ? 'label' : kind === 'label' ? 'span' : 'div');
            node.style.cssText = '--x:' + x + ';--y:' + (y - 34) + ';--w:' + w + ';--h:' + h + ';text-align:' + (control.align || 'start');
            const label = translate(control.label);
            if (kind === 'label') {
                node.className = 'native-caption';
                node.textContent = label;
                node.style.setProperty('--caption-font', control.font + 'cqi');
                return node;
            }
            const sample = fieldValue(name, read);
            const unmapped = catalog && sources(name).every(id => { var _a; return !((_a = catalog.get(id)) === null || _a === void 0 ? void 0 : _a.selectable); });
            const experimental = name === 'generator_force' && profile === 'p3-1' && !unmapped;
            const inactive = control.forMode && fieldValue('work_mode', read).value !== control.forMode;
            const v = inactive ? null : sample.value;
            node.dataset.setting = name;
            node.toggleAttribute('data-inactive', !!inactive);
            node.toggleAttribute('data-unmapped', !!unmapped);
            node.toggleAttribute('data-experimental', !!experimental);
            node.toggleAttribute('data-cache', !!sample.stale);
            node.title = label + ' · ' + (sample.at ? new Date(sample.at).toLocaleString(I18n.locale) : tr('Немає даних', 'No data'));
            if (unmapped)
                node.title = label + ' · ' + tr('Джерело показника ще не підтверджено', 'The data source is not yet confirmed');
            if (experimental)
                node.title = label + ' · ' + tr('Експериментальний показник · лише читання', 'Experimental reading · read only');
            if (check) {
                node.className = 'lcd-setting lcd-check native-check';
                node.toggleAttribute('data-compact', !!control.compact);
                const input = document.createElement('input');
                input.type = kind;
                input.disabled = true;
                if (kind === 'radio') {
                    input.name = name;
                    input.value = control.option;
                    input.checked = v === control.option;
                }
                else {
                    input.checked = v === true;
                    input.indeterminate = v == null;
                }
                node.toggleAttribute('data-unknown', v == null);
                input.setAttribute('aria-label', label + (v == null ? ' · ' + tr('Немає даних', 'No data') : ''));
                node.append(input);
                if (!control.compact) {
                    const caption = document.createElement('span');
                    caption.textContent = label;
                    node.append(caption);
                }
            }
            else {
                node.className = kind === 'readout' ? 'native-readout' : 'lcd-setting lcd-number native-number';
                const output = document.createElement('output');
                output.className = kind === 'readout' ? '' : 'lcd-number-value';
                output.setAttribute('aria-label', label);
                const value = typeof v === 'number' ? new Intl.NumberFormat(I18n.locale, { minimumFractionDigits: sample.unit === 'V' ? 1 : control.decimals || 0, maximumFractionDigits: 3, useGrouping: false }).format(v) : v;
                output.textContent = value == null ? (unmapped ? tr('н/д', 'n/a') : '—') : String(value) + (typeof v === 'number' && sample.unit && (!control.compact || control.unit) ? (control.compact ? '' : ' ') + sample.unit : '');
                node.append(output);
            }
            return node;
        }
        function render() {
            if (!section)
                return;
            const layout = layouts[section], current = layout.pages[page];
            menu.querySelector('h2').textContent = translate(layout.title);
            body.querySelector('.settings-page-name').textContent = translate(current.caption);
            panel.dataset.settingsPage = section + ':' + page;
            const mode = fieldValue('battery_mode', read).value;
            panel.dataset.batteryMode = mode || 'unknown';
            // Read both variants in the same FC03 preview. A later mode result can never
            // leave the staged fields absent from the request or reuse a BMS label.
            const controls = current.staged && ['voltage', 'soc'].includes(mode) ? current.staged :
                current.staged && mode !== 'lithium' ? current.controls.filter(c => { var _a; return !['battery_lithium_mode', 'battery_lithium_profile'].includes(c.name) && ((_a = c.label) === null || _a === void 0 ? void 0 : _a.en) !== 'Lithium Mode'; }) : current.controls;
            panel.replaceChildren(...controls.map(controlNode));
            up.disabled = page === 0;
            down.disabled = page === layout.pages.length - 1;
            up.setAttribute('aria-label', tr('Попередня сторінка', 'Previous page'));
            down.setAttribute('aria-label', tr('Наступна сторінка', 'Next page'));
            back.setAttribute('aria-label', tr('До меню налаштувань', 'Back to settings'));
        }
        function showPage(index) {
            if (!section || !layouts[section].pages[index])
                return;
            stop();
            page = index;
            seen.clear();
            done = false;
            render();
            start();
        }
        function close() {
            var _a;
            stop();
            (_a = body.querySelector('[data-settings-button=apply]')) === null || _a === void 0 ? void 0 : _a.remove();
            section = '';
            body.hidden = true;
            tiles.hidden = home.hidden = false;
            menu.querySelector('h2').textContent = tr('Налаштування системи', 'System settings');
        }
        return {
            context, close, render, startTou, startBattery, stopTou,
            show(type) {
                var _a;
                if (!layouts[type])
                    return;
                stopTou();
                section = type;
                tiles.hidden = home.hidden = true;
                body.hidden = false;
                (_a = body.querySelector('[data-settings-button=apply]')) === null || _a === void 0 ? void 0 : _a.remove();
                if (['gen', 'battery', 'work'].includes(type)) {
                    const tick = document.createElement('button');
                    tick.type = 'button';
                    tick.className = 'settings-button';
                    tick.dataset.settingsButton = 'apply';
                    tick.disabled = true;
                    tick.setAttribute('aria-label', tr('Лише читання', 'Read only'));
                    tick.title = tr('Лише читання', 'Read only');
                    tick.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 12l5 5L21 5" fill="none" stroke="currentColor" stroke-width="3"/></svg>';
                    body.querySelector('.settings-actions').append(tick);
                }
                showPage(0);
            },
            snapshot(e) {
                if (!config || !e || !sameEndpoint(config, e.connection) || e.profile !== profile)
                    return;
                if (Array.isArray(e.catalog))
                    catalog = new Map(e.catalog.map(r => [r.id, r]));
                start();
            },
            preview(e) {
                var _a, _b, _c, _d, _e;
                if (tou && e && e.id === tou.id && e.profile === profile && sameEndpoint(config, e.connection)) {
                    const job = tou;
                    for (const id of job.wanted) {
                        const v = (_a = e.values) === null || _a === void 0 ? void 0 : _a[id], meta = catalog === null || catalog === void 0 ? void 0 : catalog.get(id);
                        if (!v || v.value == null || !(meta === null || meta === void 0 ? void 0 : meta.selectable) || !Number.isFinite(v.at) || v.at < job.started || ((_c = (_b = job.samples[id]) === null || _b === void 0 ? void 0 : _b.at) !== null && _c !== void 0 ? _c : 0) > v.at)
                            continue;
                        job.samples[id] = { value: v.value, at: v.at, unit: meta.unit, word: v.settingWord };
                    }
                    if (e.done) {
                        tou = null;
                        job.callback(job.decode(id => job.samples[id]));
                    }
                    return;
                }
                if (!section || !e || !request || e.id !== request || e.profile !== profile || !sameEndpoint(config, e.connection))
                    return;
                let dirty = false;
                const samples = e.values || {};
                for (const id of ids()) {
                    const v = samples[id];
                    if (!v || !Number.isFinite(v.at) || v.at < started || v.value == null || !((_d = catalog === null || catalog === void 0 ? void 0 : catalog.get(id)) === null || _d === void 0 ? void 0 : _d.selectable))
                        continue;
                    seen.add(id);
                    if (((_e = cache()[id]) === null || _e === void 0 ? void 0 : _e.at) >= v.at)
                        continue;
                    if (!book.profiles)
                        book.profiles = {};
                    if (!book.profiles[profile])
                        book.profiles[profile] = {};
                    book.profiles[profile][id] = { value: v.value, at: v.at, unit: catalog.get(id).unit, word: v.settingWord };
                    dirty = true;
                }
                if (dirty) {
                    book.lastProfile = profile;
                    save();
                }
                if (e.done) {
                    done = true;
                    request = '';
                }
                render();
            },
            forget(c) { localStorage.removeItem(storageKey(c)); if (config && storageKey(c) === storageKey(config))
                book = {}; },
            markStale() { if (section && seen.size) {
                seen.clear();
                render();
            } },
            pause() { paused = true; stopTou(); stop(); seen.clear(); done = false; render(); },
            resume() { paused = false; }
        };
    }
    window.SettingsReader = { create };
})();
