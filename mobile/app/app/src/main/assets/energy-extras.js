/* Native GEN port marks and local battery estimates. No transport, commands or stored telemetry. */
window.EnergyExtras = (() => {
    'use strict';
    const tr = (uk, en) => I18n.language === 'uk' ? uk : en;
    const endpoint = c => c ? JSON.stringify([c.serial, c.unit, c.host, c.port, c.profile, c.transport]) : '';
    const finite = x => typeof x === 'number' && Number.isFinite(x);
    // The operating mode chooses the unit; the profile's legacy 'Lead-Battery'
    // name is not a declaration of the physical battery chemistry.
    function batteryMode(control, operation) {
        if (operation === 'No Battery')
            return 'none';
        if (!['Voltage', 'Capacity'].includes(operation))
            return 'unknown';
        if (control === 'Lithium')
            return 'lithium';
        if (control === 'Lead-Battery, four-stage charging method')
            return operation === 'Voltage' ? 'voltage' : 'soc';
        return 'unknown';
    }
    // Mean of two reported SOC values; not an energy-weighted pack SOC.
    function aggregateSoc(records, now, ttl) {
        var _a;
        if (records.length !== 2)
            return { mode: 'unknown' };
        const fresh = (s, age) => s && finite(s.at) && s.at <= now + 2000 && now - s.at <= age;
        const [a, b] = records.map(r => r.telemetry);
        if (!a || !b || a.cycle !== b.cycle || !a.inCycle || !b.inCycle)
            return { mode: 'unknown' };
        let total = 0;
        for (const r of records) {
            const t = r.telemetry, v = r.values || {}, control = v.battery_control_mode_select, op = v.battery_operation_mode_select;
            if (!fresh(t, ttl) || !fresh(control, r.adaptive ? 1020000 : 600000) || !fresh(op, r.adaptive ? 1020000 : 600000) ||
                !['soc', 'lithium'].includes(batteryMode(control.value, op.value)) ||
                !finite((_a = t.values) === null || _a === void 0 ? void 0 : _a.soc) || t.values.soc < 0 || t.values.soc > 100)
                return { mode: 'unknown' };
            total += t.values.soc;
        }
        return { mode: 'soc', soc: total / 2, aggregate: true };
    }
    const portFields = new Set(['io_mode_select', 'generator_power_sensor', 'generator_binary_sensor']);
    // A TOU SOC is a grid-charge goal, not a universal ceiling for PV charging.
    // Use only a complete native schedule, the inverter clock, an enabled day,
    // an enabled grid source, and live evidence that charging comes from the grid.
    function clockStamp(value) {
        const m = /^(\d{1,4})\/(\d{1,2})\/(\d{1,2}) (\d{1,2}):(\d{1,2}):(\d{1,2})$/.exec(String(value));
        if (!m)
            return null;
        const parts = m.slice(1).map(Number);
        if (parts[0] < 100)
            parts[0] += 2000;
        const [year, month, day, hour, minute, second] = parts;
        if (year < 2000 || year > 2199 || month < 1 || month > 12 || day < 1 || day > 31 || hour > 23 || minute > 59 || second > 59)
            return null;
        const raw = Date.UTC(year, month - 1, day, hour, minute, second), check = new Date(raw);
        if (check.getUTCFullYear() !== year || check.getUTCMonth() !== month - 1 || check.getUTCDate() !== day)
            return null;
        return raw;
    }
    function gridChargeTarget(v, now, ttl, soc, power, load, gridPower, pv, grid) {
        if (grid !== 1 || !finite(power) || power >= -30 || !finite(load) || !finite(gridPower) || !finite(pv) || pv < 0 ||
            pv > Math.max(30, -power * .1) || gridPower < load - power * .9)
            return null;
        for (const id of ['load_power_snapshot', 'grid_power_snapshot', 'pv_power_snapshot', 'grid_connected_snapshot']) {
            const a = v[id], b = v.battery_power_sensor;
            if (!a || !b || Math.abs(a.at - b.at) > Math.min(ttl, 15000))
                return null;
        }
        const selected = activePeriod(v, now);
        return selected && ['Grid', 'Both'].includes(selected.source) && soc < selected.goal ? { target: selected.goal, slot: selected.id } : null;
    }
    // One inverter-clock schedule for the ETA and read-only flow notice.
    function activePeriod(v, now) {
        const get = id => { const a = v[id]; return a && finite(a.at) && a.at <= now + 2000 && now - a.at <= 1020000 ? a : null; };
        const master = get('time_of_use_select'), clock = get('date_time_datetime');
        const word = master === null || master === void 0 ? void 0 : master.settingWord;
        if (!Number.isInteger(word) || word < 0 || word > 255 || !(word & 1) || !clock || now - clock.at > 90000)
            return null;
        const raw = clockStamp(clock.value);
        if (raw == null)
            return null;
        const tick = new Date(raw + Math.max(0, now - clock.at)), weekday = (tick.getUTCDay() + 6) % 7;
        if (!(word & (2 << weekday)))
            return null;
        const mins = tick.getUTCHours() * 60 + tick.getUTCMinutes(), slots = [], times = [];
        for (let i = 1; i <= 6; i++) {
            const prefix = 'program_' + i + '_', start = get(prefix + 'time_time'), goal = get(prefix + 'soc_number'), source = get(prefix + 'charging_select');
            const match = /^([01]\d|2[0-3]):([0-5]\d)(?::00)?$/.exec(String(start === null || start === void 0 ? void 0 : start.value));
            if (!match || !goal || !Number.isInteger(goal.value) || goal.value < 0 || goal.value > 100 || !source || !['Disabled', 'Grid', 'Generator', 'Both'].includes(source.value))
                return null;
            slots.push({ id: i, start: Number(match[1]) * 60 + Number(match[2]), goal: goal.value, source: source.value, sell: source.sell });
            times.push(start.at, goal.at, source.at);
        }
        if (Math.max(...times, master.at) - Math.min(...times, master.at) > 15000)
            return null;
        if (new Set(slots.map(s => s.start)).size !== 6)
            return null;
        let wraps = 0;
        for (let i = 0; i < 6; i++)
            if (slots[(i + 1) % 6].start < slots[i].start)
                wraps++;
        if (wraps !== 1)
            return null;
        let selected = null;
        for (let i = 0; i < 6; i++) {
            const a = slots[i], end = slots[(i + 1) % 6].start;
            if (a.start < end ? mins >= a.start && mins < end : mins >= a.start || mins < end)
                selected = a;
        }
        return selected;
    }
    function gridOutflow(v, now, live) {
        // The Grid port is not a revenue meter. Show only an observed direction.
        if ((live === null || live === void 0 ? void 0 : live.gridConnected) !== 1 || !finite(live.grid) || live.grid >= 0 ||
            !finite(live.battery) || live.battery <= 0 || live.pv !== 0)
            return null;
        const slot = activePeriod(v, now);
        return (slot === null || slot === void 0 ? void 0 : slot.sell) === true ? slot.id : null;
    }
    // Each complete current reading produces an estimate immediately. No history.
    function project(input, capacity, soc, voltage) {
        if (!finite(input.rate) || input.rate <= 0)
            return { status: 'unknown' };
        const delta = input.charge ? input.target - soc : soc - input.target;
        const remainingAh = capacity * Math.max(0, delta) / 100;
        const hours = remainingAh / input.rate;
        // Approximate DC energy at the same measured voltage used for this estimate.
        const kWh = remainingAh * voltage / 1000;
        return finite(hours) && hours >= 0 ? Object.assign(Object.assign({}, input), { status: 'estimate', hours, kWh }) : { status: 'unknown' };
    }
    function estimate(v, now, ttl) {
        var _a;
        const get = (id, age = ttl) => { const s = v[id]; return s && finite(s.at) && s.at <= now + 2000 && now - s.at <= age ? s.value : null; };
        const soc = get('battery_sensor'), capacity = get('battery_capacity_number', 1020000), shutdown = get('battery_shutdown_soc_number', 1020000);
        const control = get('battery_control_mode_select', 1020000), operation = get('battery_operation_mode_select', 1020000);
        const measured = get('battery_current_sensor'), voltage = get('battery_voltage_sensor'), power = get('battery_power_sensor');
        const mode = batteryMode(control, operation);
        if (mode === 'voltage')
            return { status: 'voltage' };
        if (!['lithium', 'soc'].includes(mode))
            return { status: 'unknown' };
        if (!finite(soc) || soc < 0 || soc > 100 || !finite(capacity) || capacity <= 0 || !finite(voltage) || voltage <= 0 || !finite(power))
            return { status: 'unknown' };
        if (Math.round(voltage * 100) === 65535 || Math.round(voltage * 10) === 65535)
            return { status: 'unknown' };
        const at = Math.min(v.battery_voltage_sensor.at, v.battery_power_sensor.at);
        if (Math.abs(v.battery_voltage_sensor.at - v.battery_power_sensor.at) > Math.min(ttl, 15000))
            return { status: 'unknown' };
        const computed = power / voltage, idle = Math.abs(power) < 30 || Math.abs(computed) < .1, charge = power < 0;
        const simultaneous = finite(measured) && Math.abs(v.battery_current_sensor.at - at) <= Math.min(ttl, 15000);
        if (!idle && simultaneous && Math.abs(measured) >= .1 && (measured < 0) !== charge)
            return { status: 'inconsistent' };
        const current = simultaneous && Math.abs(measured) >= .1 && Math.abs(power - voltage * measured) <= Math.max(12, Math.abs(power) * .2) ? measured : computed;
        // Standby/full on the grid is a separate reserve scenario, using AC LOAD,
        // not grid import or the battery's small maintenance charge. Never show its
        // equivalent discharge current as a measured battery current.
        const load = get('load_power_snapshot'), grid = get('grid_connected_snapshot'), gridPower = get('grid_power_snapshot');
        // Stateless maintenance heuristic: actual import, at most 5% LOAD, bounded at 30–150 W.
        const quietLimit = finite(load) && load >= 30 ? Math.max(30, Math.min(150, load * .05)) : 30;
        const gridCarriesLoad = finite(load) && finite(gridPower) && gridPower >= load * .8 &&
            Math.abs(v.grid_power_snapshot.at - v.battery_power_sensor.at) <= Math.min(ttl, 15000) &&
            Math.abs(v.load_power_snapshot.at - v.battery_power_sensor.at) <= Math.min(ttl, 15000);
        const maintenance = grid === 1 && gridCarriesLoad && Math.abs(power) <= quietLimit;
        if (maintenance && (!finite(shutdown) || shutdown < 0 || shutdown > 100))
            return { status: 'unknown' };
        if ((idle || charge && soc >= 100 || maintenance) && grid === 1 && finite(load) && load >= 30 && finite(shutdown) && shutdown >= 0 && shutdown <= 100 &&
            Math.abs(v.load_power_snapshot.at - v.battery_voltage_sensor.at) <= Math.min(ttl, 15000)) {
            const reserve = { basis: 'load', reason: maintenance ? 'maintenance' : 'standby', maintenanceLimitW: quietLimit, charge: false, current, rate: load / voltage, loadW: load, target: shutdown,
                at: Math.min(v.load_power_snapshot.at, v.battery_voltage_sensor.at, v.grid_connected_snapshot.at, v.battery_sensor.at) };
            if (soc <= shutdown)
                return Object.assign(Object.assign({}, reserve), { status: 'threshold' });
            return project(reserve, capacity, soc, voltage);
        }
        if (idle)
            return { status: 'idle', current };
        if (charge && soc >= 100)
            return { status: 'full', current };
        if (!charge && (!finite(shutdown) || shutdown < 0 || shutdown > 100))
            return { status: 'unknown' };
        if (!charge && soc <= shutdown)
            return { status: 'threshold', target: shutdown, current };
        const goal = charge ? gridChargeTarget(v, now, ttl, soc, power, load, gridPower, get('pv_power_snapshot'), grid) : null;
        return project({ basis: 'battery', charge, current, rate: Math.abs(current), at, target: charge ? ((_a = goal === null || goal === void 0 ? void 0 : goal.target) !== null && _a !== void 0 ? _a : 100) : shutdown, targetSource: goal ? 'tou-grid' : 'default', slot: goal === null || goal === void 0 ? void 0 : goal.slot }, capacity, soc, voltage);
    }
    const stateLabel = status => ({
        voltage: tr('Режим напруги', 'Voltage mode'), unknown: tr('Немає даних', 'No data'), inconsistent: tr('Перевірка даних', 'Checking data'),
        idle: tr('Очікування', 'Standby'),
        full: tr('Заряджено', 'Charged'), threshold: tr('Поріг досягнуто', 'Threshold reached')
    })[status];
    function durationLabel(minutes) {
        return String(Math.floor(minutes / 60)).padStart(2, '0') + ':' + String(minutes % 60).padStart(2, '0');
    }
    function tileReading(result) {
        if (!result)
            return ['—', ''];
        if (['full', 'threshold'].includes(result.status))
            return ['00:00', ''];
        if (result.status !== 'estimate' || !finite(result.hours) || result.hours < 0)
            return ['—', ''];
        return [durationLabel(Math.max(0, Math.ceil(result.hours * 60 - 1e-9))), ''];
    }
    function create({ lcd, staleMillis = () => 60000, onPort = () => { }, onTime = () => { } }) {
        const ns = 'http://www.w3.org/2000/svg', root = lcd.screen;
        const make = (tag, attrs, parent = root) => { const n = document.createElementNS(ns, tag); for (const [k, v] of Object.entries(attrs))
            n.setAttribute(k, v); parent.append(n); return n; };
        const style = document.createElement('style');
        style.textContent = `
   .native-port{cursor:pointer;color:#101618}.native-port text{fill:currentColor;text-anchor:middle;font-family:Arial,sans-serif}
   :host([data-theme=technika]) .native-port{color:#52683f}:host([data-appearance=dark]) .native-port{color:var(--dark-display-ink,#e6eddd)}
   .native-port:focus-visible .port-hit{stroke:currentColor;stroke-width:1;stroke-dasharray:2 2}
   .battery-time-text{font:8.4px Arial,sans-serif;text-anchor:middle;fill:#185b3c}
   .battery-time-text.battery-time-duration{font-size:10px;font-weight:700}
   :host([data-appearance=dark]) .battery-time-text,:host([data-look="3d"]) .battery-time-text{fill:#eff7e9;paint-order:stroke;stroke:#18251b;stroke-width:1.2px}
   :host([data-battery-time]) [data-gauge=battery_power] .scale{visibility:hidden}
  `;
        lcd.shadowRoot.append(style);
        const gen = make('g', { 'data-native-gen': '', class: 'native-port generator', role: 'button', tabindex: 0, hidden: '' });
        gen.innerHTML = '<title></title><rect class="port-hit" x="148" y="169" width="107" height="94" fill="transparent"/><path class="generator-connector" d="M202 168v30"/><text x="174" y="182" font-size="9" data-signal-label></text><text x="174" y="194" font-size="10" data-signal-value>—</text><text x="229" y="184" font-size="14" font-weight="700" data-gen-power>—</text><text x="229" y="198" font-size="8">kW</text><g transform="translate(175 214)" fill="currentColor"><path d="M4 3h33l8 8v27H1V11zM15 0h15v4H15zM8 39h6v5H8z"/><rect x="6" y="13" width="16" height="7" rx="1" fill="var(--gen-cut,#fff)"/><circle cx="29" cy="17" r="3" fill="var(--gen-cut,#fff)"/><circle cx="39" cy="17" r="3" fill="var(--gen-cut,#fff)"/><path d="M7 27h15m-15 5h15" fill="none" stroke="var(--gen-cut,#fff)" stroke-width="2"/><circle cx="44" cy="36" r="10"/><circle cx="44" cy="36" r="6" fill="var(--gen-cut,#fff)"/></g>';
        const micro = make('g', { 'data-native-micro': '', class: 'native-port', role: 'button', tabindex: 0, hidden: '' });
        micro.innerHTML = '<title></title><rect class="port-hit" x="171" y="32" width="65" height="84" fill="transparent"/><text x="202" y="44" font-size="10" font-weight="700" fill="#229d56" data-micro-power>—</text><g fill="none" stroke="currentColor" stroke-width="1.5"><rect x="191" y="52" width="29" height="30" stroke="#98555d"/><path d="M191 67h29M198 58h15m-15 4h15m-16 13q4-9 8 0t8 0" stroke="#98555d"/><path d="M178 53h11v8h-11zM183 53v8m-5-4h11m0 0h2M178 75h13m29 0h5"/><path d="M202 85v29" stroke-dasharray="2 3"/><path d="m198 109 4 6 4-6"/></g>';
        const smart = make('g', { 'data-native-smart': '', role: 'button', tabindex: 0, hidden: '', style: 'cursor:pointer' });
        smart.innerHTML = '<rect x="237" y="204" width="49" height="24" fill="transparent"/><text x="283" y="218" text-anchor="end" fill="#bd2727" font-size="11" font-weight="700">Smart</text>';
        const battery = make('g', { 'data-battery-estimate': '', hidden: '' });
        const eta = make('text', { class: 'battery-time-text battery-time-duration', x: 70, y: 237 }, battery);
        const batteryTitle = make('title', {}, battery);
        for (const node of [gen, micro, smart]) {
            node.addEventListener('click', () => { if (!lcd.hasAttribute('data-locked'))
                onPort(); });
            node.addEventListener('keydown', e => { if (['Enter', ' '].includes(e.key)) {
                e.preventDefault();
                if (!lcd.hasAttribute('data-locked'))
                    onPort();
            } });
        }
        let connection = null, profile = '', samples = {}, blocked = false, paused = false, lastResult = null;
        let aggregate = [];
        // An older packet cannot reset the cache. Only a wall-clock rollback can.
        let lastWall = 0;
        function checkClock() {
            var _a;
            const now = Date.now();
            if (now + 2000 < lastWall) {
                const expire = values => { for (const [id, s] of Object.entries(values))
                    if (s.at > now + 2000)
                        delete values[id]; };
                expire(samples);
                for (const member of aggregate) {
                    if (((_a = member.telemetry) === null || _a === void 0 ? void 0 : _a.at) > now + 2000)
                        member.telemetry = null;
                    expire(member.values);
                }
            }
            lastWall = now;
        }
        function enabled() { return false; }
        function hide() { gen.setAttribute('hidden', ''); micro.setAttribute('hidden', ''); smart.setAttribute('hidden', ''); battery.setAttribute('hidden', ''); lcd.removeAttribute('data-battery-time'); }
        function reset() { var _a; samples = {}; lastResult = null; onTime(null); (_a = lcd.setBatteryDisplay) === null || _a === void 0 ? void 0 : _a.call(lcd, { mode: 'unknown' }); hide(); }
        function read(id, age = staleMillis()) { const s = samples[id], now = Date.now(); return s && finite(s.at) && s.at <= now + 2000 && now - s.at <= age ? s.value : null; }
        function render() {
            var _a, _b, _c, _d, _e;
            if (paused) {
                (_a = lcd.setBatteryDisplay) === null || _a === void 0 ? void 0 : _a.call(lcd, { mode: 'unknown' });
                hide();
                return;
            }
            if (blocked) {
                (_b = lcd.setBatteryDisplay) === null || _b === void 0 ? void 0 : _b.call(lcd, aggregateSoc(aggregate, Date.now(), staleMillis()));
                lastResult = { status: 'unknown', mode: batteryMode(read('battery_control_mode_select', 1020000), read('battery_operation_mode_select', 1020000)) };
                onTime(lastResult);
                hide();
                return;
            }
            if (!connection) {
                (_c = lcd.setBatteryDisplay) === null || _c === void 0 ? void 0 : _c.call(lcd, null);
                hide();
                return;
            }
            // BLE exposes measured SOC and voltage, not the battery control settings.
            if (connection.transport === 'ble') {
                const soc = read('battery_sensor'), voltage = read('battery_voltage_sensor');
                const mode = finite(soc) ? 'soc' : finite(voltage) ? 'voltage' : 'unknown';
                (_d = lcd.setBatteryDisplay) === null || _d === void 0 ? void 0 : _d.call(lcd, { mode, voltage });
                lastResult = { mode, status: 'unknown', socNow: soc };
                onTime(lastResult);
                hide();
                return;
            }
            const displayMode = batteryMode(read('battery_control_mode_select', 1020000), read('battery_operation_mode_select', 1020000));
            (_e = lcd.setBatteryDisplay) === null || _e === void 0 ? void 0 : _e.call(lcd, { mode: displayMode, voltage: read('battery_voltage_sensor') });
            const now = Date.now(), result = Object.assign(Object.assign({}, estimate(samples, now, staleMillis())), { mode: displayMode, socNow: read('battery_sensor'), cutoff: read('battery_shutdown_soc_number', 1020000), ah: read('battery_capacity_number', 1020000), volts: read('battery_voltage_sensor'), gridConnected: read('grid_connected_snapshot') });
            lastResult = result;
            onTime(result);
            if (blocked) {
                hide();
                return;
            }
            const mode = read('io_mode_select', 420000), power = read('generator_power_sensor'), ready = read('generator_binary_sensor');
            const showGen = mode === 'Generator' && (ready === true || finite(power) && Math.abs(power) >= 200);
            gen.toggleAttribute('hidden', !showGen);
            micro.toggleAttribute('hidden', mode !== 'Microinverter');
            smart.toggleAttribute('hidden', mode !== 'SmartLoad');
            gen.style.setProperty('--gen-cut', lcd.dataset.appearance === 'dark' ? '#1e2820' : '#fff');
            // Signal on the physical LCD has no proven source. The port-ready bit is not substituted.
            gen.querySelector('[data-signal-label]').textContent = tr('Сигнал', 'Signal');
            gen.querySelector('[data-gen-power]').textContent = finite(power) ? (power / 1000).toFixed(2) : '—';
            gen.querySelector('title').textContent = tr('Генератор · сигнал ще не підтверджено', 'Generator · signal source unconfirmed');
            gen.setAttribute('aria-label', tr('Генератор', 'Generator'));
            micro.querySelector('[data-micro-power]').textContent = finite(power) ? Math.abs(power) < 1000 ? Math.round(power) + 'W' : (power / 1000).toFixed(2) + 'kW' : '—';
            micro.querySelector('title').textContent = tr('Мікроінвертор', 'Microinverter');
            micro.setAttribute('aria-label', tr('Мікроінвертор', 'Microinverter'));
            const showTime = enabled();
            battery.toggleAttribute('hidden', !showTime);
            lcd.toggleAttribute('data-battery-time', showTime);
            if (!showTime)
                return;
            eta.textContent = tileReading(result)[0];
            batteryTitle.textContent = result.status === 'estimate' ?
                (result.basis === 'load' ? tr('Орієнтовний резерв за поточним LOAD', 'Estimated reserve at current LOAD') :
                    result.charge ? tr('Орієнтовний час до 100%', 'Estimated time until 100%') : tr('Орієнтовний час до Shutdown', 'Estimated time until Shutdown')) :
                stateLabel(result.status) || tr('Немає даних', 'No data');
        }
        window.addEventListener('batterytimechange', render);
        lcd.addEventListener('appearance', render);
        return {
            update(sample) {
                var _a;
                checkClock();
                const next = endpoint(sample === null || sample === void 0 ? void 0 : sample.connection);
                if (next !== endpoint(connection) || profile !== (sample === null || sample === void 0 ? void 0 : sample.profile)) {
                    reset();
                    connection = (sample === null || sample === void 0 ? void 0 : sample.connection) || null;
                    profile = (sample === null || sample === void 0 ? void 0 : sample.profile) || '';
                }
                if (sample && finite(sample.at) && sample.at <= Date.now() + 2000) {
                    for (const [name, key] of [['load', 'load_power_snapshot'], ['gridConnected', 'grid_connected_snapshot'], ['grid', 'grid_power_snapshot'], ['pv', 'pv_power_snapshot']]) {
                        const value = (_a = sample.values) === null || _a === void 0 ? void 0 : _a[name];
                        if (!samples[key] || samples[key].at < sample.at) {
                            if (finite(value))
                                samples[key] = { value, at: sample.at };
                            else
                                delete samples[key];
                        }
                    }
                }
                paused = false;
                render();
            },
            receive(e, preview = false) {
                if (paused || !connection || endpoint(e === null || e === void 0 ? void 0 : e.connection) !== endpoint(connection) || e.profile !== profile)
                    return;
                if (connection.transport === 'ble' && !preview)
                    samples = {};
                for (const [id, s] of Object.entries(e.values || {}))
                    if ((!preview || portFields.has(id)) && s && finite(s.at) && s.at <= Date.now() + 2000 && (!samples[id] || samples[id].at < s.at))
                        samples[id] = s;
                render();
            },
            sumMembers(members) { aggregate = members.map(connection => ({ connection, telemetry: null, values: {}, adaptive: true })); render(); },
            sumTelemetry(t) {
                checkClock();
                const r = aggregate[t.member];
                if (!r || endpoint(t.connection) !== endpoint(r.connection))
                    return;
                if (r.telemetry && (t.profile !== r.telemetry.profile))
                    r.values = {};
                if (!r.telemetry || t.at >= r.telemetry.at)
                    r.telemetry = t;
                paused = false;
                render();
            },
            sumEnergy(e) {
                var _a;
                const r = aggregate[e.member];
                if (!r || !r.telemetry || endpoint(e.connection) !== endpoint(r.connection) || e.profile !== r.telemetry.profile)
                    return;
                for (const id of ['battery_control_mode_select', 'battery_operation_mode_select']) {
                    const v = (_a = e.values) === null || _a === void 0 ? void 0 : _a[id];
                    if (v && finite(v.at) && v.at <= Date.now() + 2000 && (!r.values[id] || v.at >= r.values[id].at))
                        r.values[id] = v;
                }
                render();
            },
            block(value) { blocked = !!value; aggregate = []; reset(); }, pause() { paused = true; aggregate = []; reset(); }, render, reset,
            destroy() { window.removeEventListener('batterytimechange', render); lcd.removeEventListener('appearance', render); reset(); },
            get result() { return lastResult; }
        };
    }
    return { create, estimate, gridOutflow, tileReading, batteryMode, aggregateSoc, gridChargeTarget, clockStamp };
})();
