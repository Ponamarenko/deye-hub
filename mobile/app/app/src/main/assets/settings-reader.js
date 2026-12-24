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
        grid_start_enabled: 'battery_grid_charging_switch',
        generator_charge: 'battery_generator_charging_switch', grid_charge: 'battery_grid_charging_switch',
        generator_signal: 'charging_signal_select', grid_signal: 'charging_signal_select', generator_force: 'generator_force_switch',
        work_mode: 'work_mode_select', energy_pattern: 'energy_pattern_select', max_solar_power: 'pv_power_number',
        solar_sell: 'export_surplus_switch', max_sell_power: 'export_surplus_power_number', zero_export_power: 'zero_export_power_number',
        grid_peak_shaving: 'grid_peak_shaving_switch', grid_peak_shaving_power: 'grid_peak_shaving_number',
        time_of_use: 'time_of_use_select',
        smart_ac: 'ac_coupling_select', micro_cutoff: 'microinverter_export_cut_off_switch',
        smart_pv_min: 'generator_min_pv_power_number',
        grid_frequency: 'grid_frequency_select', grid_output_voltage: 'grid_voltage_select',
        grid_phases: 'device_phases_sensor', grid_present: 'grid_binary_sensor', grid_live_frequency: 'grid_frequency_sensor',
        grid_reconnect_time: 'grid_reconnection_time_number', grid_power_factor: 'grid_power_factor_sensor',
        grid_live_current: 'grid_l1_current_sensor', grid_live_power: 'grid_power_sensor', grid_live_l1: 'grid_l1_voltage_sensor',
        grid_live_l2: 'grid_l2_voltage_sensor', grid_live_l3: 'grid_l3_voltage_sensor',
        grid_low_v: 'grid_voltage_protection_low_number', grid_high_v: 'grid_voltage_protection_high_number',
        grid_low_hz: 'grid_frequency_protection_low_number', grid_high_hz: 'grid_frequency_protection_high_number',
        basic_check: 'self_check_time_number', adv_selfcheck: 'device_self_check_sensor', adv_off_grid: 'off_grid_switch',
        adv_gen_run: 'generator_operating_time_number', adv_gen_cool: 'generator_cooling_time_number',
        adv_modbus_sn: 'device_modbus_address_sensor', adv_meter: 'meter_switch',
        adv_ct1: 'external_ct1_power_sensor', adv_ct2: 'external_ct2_power_sensor', adv_ct3: 'external_ct3_power_sensor',
        adv_internal: 'internal_power_sensor', adv_ct_current: 'external_ct1_current_sensor',
        adv_external: 'external_power_sensor', adv_export_limit: 'grid_max_export_power_number',
        adv_import_limit: 'grid_max_import_power_number', adv_asymmetry: 'export_asymmetry_switch',
        adv_mppt_scan: 'mppt_multi_point_scanning_switch', adv_pv_power: 'pv_power_sensor',
        device_serial: 'device_serial_number_sensor', device_main: 'device_control_board_firmware_version_sensor',
        device_comm: 'device_communication_board_firmware_version_sensor', device_alarm: 'device_alarm_sensor',
        device_fault: 'device_fault_sensor', device_state: 'device_state_sensor', device_power: 'device_rated_power_sensor',
        device_mppts: 'device_mppts_sensor', device_protocol: 'device_protocol_version_sensor'
    };
    const hasExtended = c => { var _a; return ((_a = c === null || c === void 0 ? void 0 : c.get("time_of_use_select")) === null || _a === void 0 ? void 0 : _a.extendedTou) === true; };
    const stopIds = { gen_stop_pct: 'charging_signal_select', grid_stop_pct: 'battery_grid_charging_switch' };
    function upper(base) {
        const word = base === null || base === void 0 ? void 0 : base.word;
        return Object.assign(Object.assign({}, base), { unit: '%', value: Number.isInteger(word) && word >= 0 && word <= 65535 && (word >>> 8) <= 100 ? word >>> 8 : null });
    }
    const modeIds = ['battery_control_mode_select', 'battery_operation_mode_select'];
    const days = ['mon', 'tue', 'wed', 'thu', 'fri', 'sat', 'sun'];
    const clockParts = ['year', 'month', 'day', 'hour', 'minute', 'second'];
    function sources(name) {
        if ((name === null || name === void 0 ? void 0 : name.startsWith('basic_')) && clockParts.includes(name.slice(6)))
            return ['date_time_datetime'];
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
        if (stopIds[name])
            return [stopIds[name]];
        const slot = /^tou_([1-6])_(.*)$/.exec(name);
        if (slot) {
            const prefix = 'program_' + slot[1] + '_';
            if (slot[2] === 'sell')
                return [prefix + 'charging_select'];
            if (slot[2] === 'gen_pct')
                return [prefix + 'soc_number'];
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
        var _a, _b, _c;
        const ids = sources(name), base = read(ids[ids.length - 1]), value = base === null || base === void 0 ? void 0 : base.value;
        if (ids[0] === 'date_time_datetime') {
            const raw = EnergyExtras.clockStamp(value);
            if (raw == null)
                return {};
            const t = new Date(raw);
            const n = [t.getUTCFullYear(), t.getUTCMonth() + 1, t.getUTCDate(), t.getUTCHours(), t.getUTCMinutes(), t.getUTCSeconds()][clockParts.indexOf(name.slice(6))];
            return Object.assign(Object.assign({}, base), { value: String(n).padStart(2, '0') });
        }
        if (name === 'grid_start_enabled' || /^tou_[1-6]_sell$/.test(name)) {
            const flag = name === 'grid_start_enabled' ? base === null || base === void 0 ? void 0 : base.gridStartEnabled : base === null || base === void 0 ? void 0 : base.sell;
            return Object.assign(Object.assign({}, base), { value: typeof flag === 'boolean' ? flag : null });
        }
        if (stopIds[name] || (name === null || name === void 0 ? void 0 : name.endsWith('_gen_pct')))
            return upper(base);
        if (name === 'device_serial') {
            const serial = typeof value === 'string' ? value.trim() : '';
            return Object.assign(Object.assign({}, base), { value: serial.length > 4 ? '••••••' + serial.slice(-4) : serial ? '••••' : null });
        }
        if (name === 'device_mppts' && (!Number.isInteger(value) || value < 1 || value > 12))
            return {};
        if (name === 'grid_phases' && ![1, 2, 3].includes(value))
            return {};
        if (name === 'adv_selfcheck')
            return Object.assign(Object.assign({}, base), { value: value === 'Enabled' ? true : value === 'Disabled' ? false : null });
        if (name === 'grid_present') {
            return Object.assign(Object.assign({}, base), { value: [true, 1].includes(value) ? tr('Є мережа', 'Connected') :
                    [false, 0].includes(value) ? tr('Немає мережі', 'Disconnected') : null });
        }
        if (name === 'grid_frequency' && !['50 Hz', '60 Hz'].includes(value))
            return {};
        if (name === 'smart_pv_min' && !['SmartLoad', 'Generator'].includes((_a = read('io_mode_select')) === null || _a === void 0 ? void 0 : _a.value))
            return {};
        if (name === 'gen_ac_grid' || name === 'gen_ac_load') {
            const known = ['Disabled', 'Grid', 'Load'];
            return Object.assign(Object.assign({}, base), { value: known.includes(value) ? value === (name === 'gen_ac_grid' ? 'Grid' : 'Load') : null });
        }
        if (name === 'gen_on_threshold' || name === 'gen_off_threshold') {
            // SmartLoad's profile names do not prove Microinverter LCD ON/OFF ordering.
            if (!['Generator', 'SmartLoad'].includes((_b = read('io_mode_select')) === null || _b === void 0 ? void 0 : _b.value))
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
        if ((_c = ids[0]) === null || _c === void 0 ? void 0 : _c.endsWith('_switch'))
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
        if (hasExtended(catalog))
            result.extended = { gridStartEnabled: fieldValue("grid_start_enabled", read).value, gen: upper(read(stopIds.gen_stop_pct)).value, grid: upper(read(stopIds.grid_stop_pct)).value };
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
    function touResult(read, extended) {
        const v = name => fieldValue(name, read);
        const enabled = v('time_of_use').value, mode = v('battery_mode').value;
        const slots = [];
        for (let id = 0; id < 6; id++) {
            const prefix = 'tou_' + (id + 1) + '_';
            const time = v(prefix + 'start').value, power = v(prefix + 'power'), battery = v(prefix + 'battery');
            const grid = v(prefix + 'grid_charge').value, gen = v(prefix + 'gen_charge').value;
            const hhmm = typeof time === 'string' && /^(?:[01]\d|2[0-3]):[0-5]\d(?::00)?$/.test(time) ? time.split(':').map(Number) : time === '24:00' ? [0, 0] : null;
            const kw = Number.isFinite(power.value) ? (power.unit === 'W' ? power.value / 1000 : power.unit === 'kW' ? power.value : null) : null;
            slots.push(Object.assign(Object.assign({ id }, (extended ? { sell: v(prefix + "sell").value, genPct: ['lithium', 'soc'].includes(mode) ? v(prefix + "gen_pct").value : null } : {})), { start: hhmm ? hhmm[0] * 60 + hhmm[1] : null, kw: kw != null && kw >= 0 && kw <= 200 ? kw : null, soc: battery.unit === '%' && Number.isInteger(battery.value) && battery.value >= 0 && battery.value <= 100 ? battery.value : null, voltage: mode === 'voltage' && battery.unit === 'V' && Number.isFinite(battery.value) ? battery.value : null, grid: typeof grid === 'boolean' ? grid : null, gen: typeof gen === 'boolean' ? gen : null }));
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
    function create({ lcd, native, sameEndpoint, getSample }) {
        const menu = lcd.menu, tiles = menu.querySelector('.settings-menu'), home = menu.querySelector('.settings-home');
        // Current-page values only. Never persist identifiers, clocks or alarms in the settings cache.
        const fresh = new Map();
        const live = () => { var _a; return summary || !!((_a = layouts[section]) === null || _a === void 0 ? void 0 : _a.live); };
        let summary = false, returnPage = 0;
        const photo = () => { var _a; return !summary && (section === 'smart' || (section !== 'gen' && !!((_a = layouts[section]) === null || _a === void 0 ? void 0 : _a.readings))); };
        const pages = () => summary ? layouts[section].readings : layouts[section].pages;
        const illustrated = () => { var _a; return photo() && (((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window)) || window.isLcdPreview === true); };
        const readings = document.createElement('button');
        readings.type = 'button';
        readings.className = 'lcd-readings';
        readings.hidden = true;
        readings.onclick = () => toggleReadings();
        home.before(readings);
        const status = document.createElement('span');
        status.className = 'lcd-view-only';
        status.hidden = true;
        status.setAttribute('role', 'status');
        readings.before(status);
        const body = document.createElement('div');
        body.className = 'settings-body';
        body.hidden = true;
        const switchName = document.createElement('span');
        switchName.className = 'sd-name';
        switchName.hidden = true;
        const switchValue = document.createElement('output');
        home.before(switchName);
        const switchPages = ['UP', 'DOWN'].map((title, i) => {
            const b = document.createElement('button');
            b.type = 'button';
            b.className = 'settings-button sd-page';
            b.disabled = true;
            b.textContent = title;
            b.style.setProperty('--sx', i ? '88cqi' : '73cqi');
            return b;
        });
        const paths = { apply: 'M4 12l5 5L21 5', up: 'M12 2 22 13h-6v9H8v-9H2Z', down: 'M8 2h8v9h6L12 22 2 11h6Z', cancel: 'M6 3l6 6 6-6 3 3-6 6 6 6-3 3-6-6-6 6-3-3 6-6-6-6Z' };
        const button = name => '<button class="settings-button" type="button" data-settings-button="' + name + '"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="' + paths[name] + '"/></svg></button>';
        body.innerHTML = '<div class="settings-main"><section class="settings-page"></section></div><div class="settings-controls"><div class="settings-nav">' + button('up') + '<span class="settings-page-name"></span>' + button('down') + '</div><div class="settings-actions">' + button('cancel') + '</div></div>';
        tiles.parentNode.append(body);
        const panel = body.querySelector('.settings-page');
        const up = body.querySelector('[data-settings-button=up]'), down = body.querySelector('[data-settings-button=down]'), back = body.querySelector('[data-settings-button=cancel]');
        const refresh = document.createElement('button');
        refresh.type = 'button';
        refresh.className = 'settings-button';
        refresh.dataset.settingsButton = 'refresh';
        refresh.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M20 6v6h-6M20 12a8 8 0 1 0-2 5" fill="none" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round" style="fill:none"/></svg>';
        refresh.onclick = () => { if (live() && !request)
            showPage(page); };
        const tick = document.createElement('button');
        tick.type = 'button';
        tick.className = 'settings-button';
        tick.dataset.settingsButton = 'apply';
        tick.disabled = true;
        tick.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="' + paths.apply + '" style="fill:none" stroke="currentColor" stroke-width="3.5"/></svg>';
        function toggleReadings() {
            var _a;
            if (!((_a = layouts[section]) === null || _a === void 0 ? void 0 : _a.readings))
                return;
            if (!summary)
                returnPage = page;
            summary = !summary;
            showPage(summary ? 0 : returnPage);
            readings.focus({ preventScroll: true });
        }
        up.onclick = () => showPage(page - 1);
        down.onclick = () => showPage(page + 1);
        back.onclick = () => {
            if (section === 'smart' && page) {
                const target = page;
                showPage(0);
                panel.querySelector('[data-smart-target="' + target + '"]').focus({ preventScroll: true });
            }
            else if (summary)
                toggleReadings();
            else
                close();
        };
        lcd.settingsBack = () => section ? (back.click(), true) : false;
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
        function startTou(connection, callback) { return startSettings(connection, callback, touIds, read => touResult(read, hasExtended(catalog))); }
        function startBattery(connection, callback) { return startSettings(connection, callback, hasExtended(catalog) ? [...batteryIds, stopIds.gen_stop_pct] : batteryIds, read => batteryResult(read, catalog)); }
        let readTimer;
        function stop() {
            const id = request;
            request = '';
            clearTimeout(readTimer);
            if (id)
                native('stopIndicatorPreview', id);
        }
        function cacheId() { return hasExtended(catalog) ? profile + '-extended' : profile; }
        function cache() { var _a; return ((_a = book.profiles) === null || _a === void 0 ? void 0 : _a[cacheId()]) || {}; }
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
                fresh.clear();
                seen.clear();
                done = false;
                render();
            }
        }
        // Select the same variant for display and for the actual read request.
        function pageControls(current) {
            var _a, _b;
            if (current.extended && hasExtended(catalog) && profile === 'p1-0' && !((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window)))
                return current.extended;
            if (current.single && (((_b = window.isDemoMode) === null || _b === void 0 ? void 0 : _b.call(window)) || profile.startsWith('p1-')))
                return current.single;
            if (photo())
                return current.controls.filter(c => c.demoOnly == null || c.demoOnly === !!illustrated());
            return current.controls;
        }
        function ids() {
            const current = pages()[page];
            return [...new Set([...pageControls(current), ...(current.staged || [])].flatMap(control => sources(control.name)).concat(live() ? [] : modeIds))];
        }
        function start() {
            var _a;
            if (section === 'smart' || paused || !section || !catalog || !config || request || done || illustrated() || ((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window)))
                return;
            const wanted = ids().filter(id => { var _a; return (_a = catalog.get(id)) === null || _a === void 0 ? void 0 : _a.selectable; });
            if (!wanted.length) {
                done = true;
                render();
                return;
            }
            request = 's' + String(++seq);
            started = Date.now();
            const id = request;
            if (!native('startSettingsPreview', String(config.serial) + ':' + config.unit, profile, id, wanted.join(','))) {
                request = '';
                done = true;
            }
            else if (live() && request === id) {
                // Android can drop a request during reconnect. Allow retry without leaving the page.
                readTimer = setTimeout(() => { if (request === id) {
                    stop();
                    done = true;
                    render();
                } }, 30000);
            }
            render();
        }
        function read(id) {
            var _a, _b, _c, _d, _e;
            if ((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window))
                return ((_c = (_b = window.demoReadings) === null || _b === void 0 ? void 0 : _b.call(window)) === null || _c === void 0 ? void 0 : _c[id]) || null;
            if (live()) {
                const entry = fresh.get(id);
                if (!entry || !((_d = catalog === null || catalog === void 0 ? void 0 : catalog.get(id)) === null || _d === void 0 ? void 0 : _d.selectable) || !seen.has(id))
                    return null;
                if (id === 'device_mppts_sensor' || id === 'device_rated_power_sensor') {
                    const sample = getSample === null || getSample === void 0 ? void 0 : getSample();
                    if (sample && sameEndpoint(config, sample.connection) && sample.profile === profile) {
                        const known = id === 'device_mppts_sensor' ? sample.mppts : sample.nominal;
                        if (Number.isFinite(known))
                            return known > 0 ? Object.assign(Object.assign({}, entry), { value: known }) : null;
                    }
                }
                if (id === 'device_phases_sensor' && ((profile.startsWith('p1-') && entry.value !== 1) || (profile.startsWith('p3-') && entry.value !== 3)))
                    return null;
                return entry;
            }
            const sample = cache()[id];
            if (hasExtended(catalog) && !seen.has(id))
                return null;
            if (!sample || (catalog && !((_e = catalog.get(id)) === null || _e === void 0 ? void 0 : _e.selectable)))
                return null;
            return Object.assign(Object.assign({}, sample), { stale: !seen.has(id) });
        }
        // P1 values are decoded in register order for the catalog. The LCD uses
        // a different order for these two version strings. Keep all other views intact.
        function displaySample(control) {
            var _a;
            if (illustrated())
                return { value: control.demo };
            if (!sources(control.name).length)
                return {};
            if (((_a = control.name) === null || _a === void 0 ? void 0 : _a.endsWith('_gen_pct')) && !['lithium', 'soc'].includes(fieldValue('battery_mode', read).value))
                return {};
            const sample = fieldValue(control.name, read);
            if (!photo() || !profile.startsWith('p1-') || typeof sample.value !== 'string')
                return sample;
            const parts = sample.value.split('-');
            if (!parts.every(part => /^[0-9a-f]{4}$/i.test(part)))
                return sample;
            if (control.name === 'device_comm' && parts.length === 2)
                return Object.assign(Object.assign({}, sample), { value: parts[1] + '-' + parts[0] });
            if (control.name === 'device_main' && parts.length === 3)
                return Object.assign(Object.assign({}, sample), { value: [parts[1].replace(/^0+(?=.)/, ''), parts[0], parts[2]].join('-') });
            return sample;
        }
        function controlNode(control) {
            const { name, kind, x, y, w, h } = control;
            if (kind === 'accessory') {
                const b = document.createElement('button');
                b.type = 'button';
                b.className = 'sd-link';
                b.dataset.smartTarget = control.target;
                b.textContent = translate(control.label);
                b.style.setProperty('--sx', 'calc(' + x + ' * var(--lcd-cqi) / 4)');
                b.style.setProperty('--sy', 'calc(' + (y - 34) + ' * var(--lcd-cqi) / 4)');
                b.onclick = () => { showPage(control.target); back.focus({ preventScroll: true }); };
                return b;
            }
            const check = kind === 'checkbox' || kind === 'radio';
            const node = document.createElement(check ? 'label' : kind === 'label' ? 'span' : 'div');
            node.style.cssText = '--x:' + x + ';--y:' + (y - 34) + ';--w:' + w + ';--h:' + h + ';text-align:' + (control.align || 'start');
            if (control.font)
                node.style.setProperty('--caption-font', 'calc(' + control.font + ' * var(--lcd-cqi, 1cqi))');
            if (kind === 'line' || kind === 'box') {
                node.toggleAttribute('data-wire', !!control.wire);
                node.className = kind === 'line' ? 'native-rule' : 'native-outline';
                node.setAttribute('aria-hidden', 'true');
                return node;
            }
            const label = translate(control.label);
            if (kind === 'label') {
                node.className = 'native-caption';
                node.textContent = label;
                return node;
            }
            const sample = displaySample(control);
            const unmapped = !illustrated() && (!sources(name).length || catalog && sources(name).every(id => { var _a; return !((_a = catalog.get(id)) === null || _a === void 0 ? void 0 : _a.selectable); }));
            const experimental = name === 'grid_start_enabled' || !!stopIds[name] || !!(name === null || name === void 0 ? void 0 : name.endsWith('_gen_pct')) || name === 'generator_force' && profile === 'p3-1' && !unmapped;
            const inactive = control.forMode && fieldValue('work_mode', read).value !== control.forMode;
            let v = inactive ? null : sample.value;
            if (live() && !check && !illustrated()) {
                if (Array.isArray(v) && !v.length)
                    v = null;
                if (v != null && I18n.language === 'uk') {
                    if (name === 'gen_port_mode' && v === 'SmartLoad')
                        v = 'Smart Load';
                    else
                        v = IndicatorModel.textValue(sources(name)[0], v);
                }
                if (Array.isArray(v))
                    v = v.join(' · ');
                if (typeof v === 'string' && !v.trim())
                    v = null;
            }
            node.dataset.setting = name;
            node.toggleAttribute('data-inactive', !!inactive);
            node.toggleAttribute('data-unmapped', !!unmapped);
            node.toggleAttribute('data-experimental', !!experimental);
            node.toggleAttribute('data-cache', !!sample.stale);
            node.title = label + ' · ' + (sample.at ? new Date(sample.at).toLocaleString(I18n.locale) : tr('Немає даних', 'No data'));
            if (illustrated())
                node.title = label + ' · ' + tr('Демо', 'Demo');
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
                output.textContent = value == null ? (unmapped && !photo() ? tr('н/д', 'n/a') : '—') : String(value) + (typeof v === 'number' && sample.unit && (!control.compact || control.unit) ? (control.compact ? '' : ' ') + sample.unit : '');
                if (control.multiline) {
                    node.setAttribute('data-lines', '');
                    node.tabIndex = 0;
                }
                if (live() && v == null)
                    output.setAttribute('aria-label', label + ' · ' + tr('Немає даних', 'No data'));
                if (control.prefix)
                    output.prepend(typeof control.prefix === 'string' ? control.prefix : translate(control.prefix));
                if (control.off && v === 'OFF')
                    node.setAttribute('data-off', '');
                if (control.plain)
                    node.setAttribute('data-plain', '');
                if (control.stepper) {
                    node.setAttribute('data-stepper', '');
                    const sign = text => { const n = document.createElement('span'); n.textContent = text; n.setAttribute('aria-hidden', 'true'); return n; };
                    node.append(sign('+'), output, sign('−'));
                }
                else
                    node.append(output);
            }
            return node;
        }
        function render() {
            var _a, _b;
            if (!section)
                return;
            const layout = layouts[section], current = pages()[page];
            if (section === 'smart')
                menu.dataset.smart = String(page);
            else
                menu.removeAttribute('data-smart');
            switchName.hidden = section !== 'smart' || page !== 2;
            switchPages.forEach(b => b.remove());
            if (!switchName.hidden) {
                switchValue.textContent = illustrated() ? 'switch1' : '—';
                switchName.replaceChildren(tr('Назва', 'Edit name'), switchValue);
                body.querySelector('.settings-actions').append(...switchPages);
            }
            menu.setAttribute('data-inner', '');
            menu.toggleAttribute('data-photo', photo());
            menu.toggleAttribute('data-summary', summary);
            menu.toggleAttribute('data-illustration', illustrated());
            readings.hidden = !layout.readings || !!((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window));
            readings.textContent = summary ? tr('До LCD', 'Back to LCD') : tr('Показники', 'Readings');
            const action = live() && !photo() ? refresh : tick;
            if (!action.isConnected) {
                refresh.remove();
                tick.remove();
                body.querySelector('.settings-actions').append(action);
            }
            tick.setAttribute('aria-label', tr('Лише читання', 'Read only'));
            tick.title = tr('Лише читання', 'Read only');
            menu.querySelector('h2').textContent = translate(current.title || layout.title);
            panel.toggleAttribute('data-live', live());
            status.hidden = !live();
            if (live()) {
                const demo = window.isLcdPreview === true || ((_b = window.isDemoMode) === null || _b === void 0 ? void 0 : _b.call(window));
                status.textContent = demo ? tr('Демо', 'Demo') : request ? tr('Читання…', 'Reading…') :
                    photo() && !fresh.size ? tr('— немає даних', '— no data') :
                        !fresh.size ? tr('Немає даних', 'No data') : tr('Лише перегляд', 'Read only');
                refresh.disabled = !!request || paused || (!demo && !catalog);
                refresh.setAttribute('aria-label', tr('Оновити показники', 'Refresh readings'));
            }
            body.querySelector('.settings-page-name').textContent = translate(current.caption);
            panel.dataset.settingsPage = section + (summary ? '-readings:' : ':') + page;
            const mode = fieldValue('battery_mode', read).value;
            panel.dataset.batteryMode = mode || 'unknown';
            // Read both variants in the same FC03 preview. A later mode result can never
            // leave the staged fields absent from the request or reuse a BMS label.
            const controls = current.staged && ['voltage', 'soc'].includes(mode) ? current.staged :
                current.staged && mode !== 'lithium' ? current.controls.filter(c => !c.lithiumOnly) : pageControls(current);
            panel.replaceChildren(...controls.map(controlNode));
            up.disabled = page === 0;
            down.disabled = page === pages().length - 1;
            up.setAttribute('aria-label', tr('Попередня сторінка', 'Previous page'));
            down.setAttribute('aria-label', tr('Наступна сторінка', 'Next page'));
            back.setAttribute('aria-label', section === 'smart' && page ? translate(layout.title) : summary ? readings.textContent : tr('До меню налаштувань', 'Back to settings'));
        }
        function showPage(index) {
            if (!section || !pages()[index])
                return;
            stop();
            page = index;
            fresh.clear();
            seen.clear();
            done = false;
            render();
            start();
        }
        function close() {
            var _a, _b;
            const previous = section;
            stop();
            fresh.clear();
            status.hidden = readings.hidden = true;
            refresh.remove();
            menu.removeAttribute('data-smart');
            switchName.hidden = true;
            switchPages.forEach(b => b.remove());
            menu.removeAttribute('data-inner');
            menu.removeAttribute('data-photo');
            menu.removeAttribute('data-summary');
            menu.removeAttribute('data-illustration');
            summary = false;
            if (live())
                panel.replaceChildren();
            (_a = body.querySelector('[data-settings-button=apply]')) === null || _a === void 0 ? void 0 : _a.remove();
            section = '';
            body.hidden = true;
            tiles.hidden = home.hidden = false;
            menu.querySelector('h2').textContent = tr('Налаштування системи', 'System Setup');
            if (previous && !menu.hidden)
                (_b = tiles.querySelector('[data-settings-menu="' + previous + '"]')) === null || _b === void 0 ? void 0 : _b.focus({ preventScroll: true });
        }
        return {
            context, close, render, startTou, startBattery, stopTou,
            show(type) {
                if (!layouts[type])
                    return;
                stopTou();
                summary = false;
                section = type;
                tiles.hidden = home.hidden = true;
                body.hidden = false;
                showPage(0);
                back.focus({ preventScroll: true });
            },
            snapshot(e) {
                if (!config || !e || !sameEndpoint(config, e.connection) || e.profile !== profile)
                    return;
                if (Array.isArray(e.catalog))
                    catalog = new Map(e.catalog.map(r => [r.id, r]));
                start();
            },
            preview(e) {
                var _a, _b, _c, _d, _e, _f;
                if (tou && e && e.id === tou.id && e.profile === profile && sameEndpoint(config, e.connection)) {
                    const job = tou;
                    for (const id of job.wanted) {
                        const v = (_a = e.values) === null || _a === void 0 ? void 0 : _a[id], meta = catalog === null || catalog === void 0 ? void 0 : catalog.get(id);
                        if (!v || v.priorCycle || v.value == null || !(meta === null || meta === void 0 ? void 0 : meta.selectable) || !Number.isFinite(v.at) || v.at < job.started || v.at > Date.now() + 2000 || ((_c = (_b = job.samples[id]) === null || _b === void 0 ? void 0 : _b.at) !== null && _c !== void 0 ? _c : 0) > v.at)
                            continue;
                        job.samples[id] = { value: v.value, at: v.at, unit: meta.unit, word: v.settingWord, sell: v.sell, gridStartEnabled: v.gridStartEnabled };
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
                    if (!v || v.priorCycle || !Number.isFinite(v.at) || v.at < started || v.at > Date.now() + 2000 || v.value == null || !((_d = catalog === null || catalog === void 0 ? void 0 : catalog.get(id)) === null || _d === void 0 ? void 0 : _d.selectable))
                        continue;
                    if (live()) {
                        if (v.at > Date.now() + 2000 || v.priorCycle || ((_e = fresh.get(id)) === null || _e === void 0 ? void 0 : _e.at) > v.at)
                            continue;
                        seen.add(id);
                        fresh.set(id, { value: v.value, at: v.at, unit: catalog.get(id).unit, word: v.settingWord, sell: v.sell, gridStartEnabled: v.gridStartEnabled });
                        continue;
                    }
                    if ((seen.has(id) || !hasExtended(catalog)) && ((_f = cache()[id]) === null || _f === void 0 ? void 0 : _f.at) > v.at)
                        continue;
                    seen.add(id);
                    if (!book.profiles)
                        book.profiles = {};
                    if (!book.profiles[cacheId()])
                        book.profiles[cacheId()] = {};
                    book.profiles[cacheId()][id] = { value: v.value, at: v.at, unit: catalog.get(id).unit, word: v.settingWord, sell: v.sell, gridStartEnabled: v.gridStartEnabled };
                    dirty = true;
                }
                if (dirty) {
                    book.lastProfile = profile;
                    save();
                }
                if (e.done) {
                    clearTimeout(readTimer);
                    done = true;
                    request = '';
                }
                render();
            },
            forget(c) { localStorage.removeItem(storageKey(c)); if (config && storageKey(c) === storageKey(config))
                book = {}; },
            markStale() {
                if (live() && (seen.size || request)) {
                    stop();
                    fresh.clear();
                    seen.clear();
                    done = false;
                    render();
                }
                else if (section && seen.size) {
                    seen.clear();
                    render();
                }
            },
            pause() { paused = true; stopTou(); stop(); fresh.clear(); seen.clear(); done = false; render(); },
            resume() { paused = false; if (live())
                render(); }
        };
    }
    window.SettingsReader = { create };
})();
