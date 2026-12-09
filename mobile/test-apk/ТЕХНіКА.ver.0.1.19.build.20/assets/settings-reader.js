/* Profile-scoped, read-only LCD pages. The monitor owns all FC03 requests. */
(() => {
    'use strict';
    const layouts = window.SettingsLayouts;
    const tr = (uk, en) => I18n.language === 'uk' ? uk : en;
    const translate = label => tr(label.uk, label.en);
    const idsByField = {
        battery_capacity: 'battery_capacity_number',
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
        return [idsByField[name]];
    }
    const workModes = { 'Export First': 'sell', 'Selling First': 'sell', 'Zero Export To Load': 'load', 'Zero Export To CT': 'ct' };
    function fieldValue(name, read) {
        var _a, _b;
        const ids = sources(name), base = read(ids[ids.length - 1]), value = base === null || base === void 0 ? void 0 : base.value;
        if (name === 'battery_mode' || ids.length > 1) {
            const control = read(modeIds[0]), operation = read(modeIds[1]);
            let mode;
            if ((control === null || control === void 0 ? void 0 : control.value) === 'Lithium')
                mode = 'lithium';
            if ((control === null || control === void 0 ? void 0 : control.value) === 'Lead-Battery, four-stage charging method')
                mode = ({ 'No Battery': 'none', Voltage: 'voltage', Capacity: 'soc' })[operation === null || operation === void 0 ? void 0 : operation.value];
            if (name === 'battery_mode')
                return Object.assign(Object.assign({}, (mode === 'lithium' ? control : operation)), { value: mode });
            if (!mode || mode === 'none')
                return {};
            const threshold = read(ids[mode === 'voltage' ? 3 : 2]);
            return Object.assign(Object.assign({}, threshold), { stale: (threshold === null || threshold === void 0 ? void 0 : threshold.stale) || ((_a = (mode === 'lithium' ? control : operation)) === null || _a === void 0 ? void 0 : _a.stale) });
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
        if (Number.isInteger(base === null || base === void 0 ? void 0 : base.word) && base.word >= 0 && base.word <= 255 && (name === 'time_of_use' || days.includes(name.slice(4)))) {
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
        const paths = { up: 'M12 2 22 13h-6v9H8v-9H2Z', down: 'M8 2h8v9h6L12 22 2 11h6Z', cancel: 'M6 3l6 6 6-6 3 3-6 6 6 6-3 3-6-6-6 6-3-3 6-6-6-6Z' };
        const button = name => '<button class="settings-button" type="button" data-settings-button="' + name + '"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="' + paths[name] + '"/></svg></button>';
        body.innerHTML = '<div class="settings-main"><section class="settings-page"></section></div><div class="settings-controls"><div class="settings-nav">' + button('up') + '<span class="settings-page-name"></span>' + button('down') + '</div><div class="settings-actions">' + button('cancel') + '</div></div>';
        tiles.parentNode.append(body);
        const panel = body.querySelector('.settings-page');
        const up = body.querySelector('[data-settings-button=up]'), down = body.querySelector('[data-settings-button=down]'), back = body.querySelector('[data-settings-button=cancel]');
        up.onclick = () => showPage(page - 1);
        down.onclick = () => showPage(page + 1);
        back.onclick = () => close();
        lcd.settingsBack = () => section ? (close(), true) : false;
        let config = null, profile = '', catalog = null, section = '', page = 0, seq = 0, request = '', started = 0, done = false, paused = false, seen = new Set(), book = {};
        function stop() { if (request)
            native('stopIndicatorPreview', request); request = ''; }
        function cache() { var _a; return ((_a = book.profiles) === null || _a === void 0 ? void 0 : _a[profile]) || {}; }
        function save() { try {
            localStorage.setItem(storageKey(config), JSON.stringify(book));
        }
        catch (_a) { } }
        function context(next, detected) {
            if (!next || !config || !sameEndpoint(next, config)) {
                if (section)
                    close();
                config = next;
                book = next ? load(storageKey(next)) : {};
                catalog = null;
                profile = detected || ((next === null || next === void 0 ? void 0 : next.profile) === 'auto' ? book.lastProfile : next === null || next === void 0 ? void 0 : next.profile) || '';
                return;
            }
            if (detected && profile !== detected) {
                stop();
                profile = detected;
                catalog = null;
                seen.clear();
                done = false;
                render();
            }
        }
        function ids() {
            return [...new Set(layouts[section].pages[page].controls.flatMap(control => sources(control.name)))];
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
            var _a;
            const sample = cache()[id];
            if (!sample || (catalog && !((_a = catalog.get(id)) === null || _a === void 0 ? void 0 : _a.selectable)))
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
            const inactive = control.forMode && fieldValue('work_mode', read).value !== control.forMode;
            const v = inactive ? null : sample.value;
            node.dataset.setting = name;
            node.toggleAttribute('data-inactive', !!inactive);
            node.toggleAttribute('data-cache', !!sample.stale);
            node.title = label + ' · ' + (sample.at ? new Date(sample.at).toLocaleString(I18n.locale) : tr('Немає даних', 'No data'));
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
                const value = typeof v === 'number' ? new Intl.NumberFormat(I18n.locale, { maximumFractionDigits: 3, useGrouping: false }).format(v) : v;
                output.textContent = value == null ? '—' : String(value) + (typeof v === 'number' && sample.unit && (!control.compact || control.unit) ? (control.compact ? '' : ' ') + sample.unit : '');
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
            panel.replaceChildren(...current.controls.map(controlNode));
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
            stop();
            section = '';
            body.hidden = true;
            tiles.hidden = home.hidden = false;
            menu.querySelector('h2').textContent = tr('Налаштування системи', 'System settings');
        }
        return {
            context, close, render,
            show(type) {
                if (!layouts[type])
                    return;
                section = type;
                tiles.hidden = home.hidden = true;
                body.hidden = false;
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
                var _a, _b;
                if (!section || !e || !request || e.id !== request || e.profile !== profile || !sameEndpoint(config, e.connection))
                    return;
                let dirty = false;
                const samples = e.values || {};
                for (const id of ids()) {
                    const v = samples[id];
                    if (!v || !Number.isFinite(v.at) || v.at < started || v.value == null || !((_a = catalog === null || catalog === void 0 ? void 0 : catalog.get(id)) === null || _a === void 0 ? void 0 : _a.selectable))
                        continue;
                    seen.add(id);
                    if (((_b = cache()[id]) === null || _b === void 0 ? void 0 : _b.at) >= v.at)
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
            pause() { paused = true; stop(); seen.clear(); done = false; render(); },
            resume() { paused = false; }
        };
    }
    window.SettingsReader = { create };
})();
