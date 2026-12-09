/* Six local display preferences, with no write path to the inverter. */
(() => {
    'use strict';
    const $ = id => document.getElementById(id), T = (key, args) => I18n.t(key, args);
    const groups = {
        PV: 'Сонячні панелі', Grid: 'Мережа', Battery: 'Акумулятор', BMS: 'BMS', Load: 'Навантаження',
        Meter: 'Енергія', Info: 'Інформація', Control: 'Стан і параметри', State: 'Стан і параметри',
        Settings: 'Параметри', Parameters: 'Параметри', 'Work Mode': 'Режим роботи',
        Output: 'Вихід', UPS: 'ДБЖ', 'Grid Parameters': 'Параметри мережі',
        'Generator/SmartLoad/Microinverter': 'Генератор / Smart Load / мікроінвертор'
    };
    const names = {
        grid_l1_voltage_sensor: ['Напруга мережі L1', 'Мережа L1'],
        grid_l2_voltage_sensor: ['Напруга мережі L2', 'Мережа L2'],
        grid_l3_voltage_sensor: ['Напруга мережі L3', 'Мережа L3'],
        grid_voltage_sensor: ['Напруга мережі', 'Напруга мережі'],
        grid_power_sensor: ['Потужність мережі', 'Мережа'],
        grid_frequency_sensor: ['Частота мережі', 'Частота мережі'],
        temperature_sensor: ['Температура радіатора', 'Темп. радіатора'],
        dc_temperature_sensor: ['Температура DC', 'Темп. DC'],
        ac_temperature_sensor: ['Температура радіатора', 'Темп. радіатора'],
        battery_temperature_sensor: ['Температура акумулятора', 'Темп. АКБ'],
        battery_sensor: ['Заряд акумулятора', 'Заряд АКБ'],
        battery_voltage_sensor: ['Напруга акумулятора', 'Напруга АКБ'],
        battery_current_sensor: ['Струм акумулятора', 'Струм АКБ'],
        battery_power_sensor: ['Потужність акумулятора', 'Потужність АКБ'],
        load_power_sensor: ['Потужність навантаження', 'Навантаження'],
        pv_power_sensor: ['Загальна потужність PV', 'Потужність PV'],
        today_production_sensor: ['Генерація за сьогодні', 'Генерація за день'],
        total_production_sensor: ['Загальна генерація', 'Уся генерація']
    };
    const unitUk = { V: 'В', A: 'А', W: 'Вт', kW: 'кВт', kWh: 'кВт·год', Hz: 'Гц', Ah: 'А·год', s: 'с', min: 'хв', h: 'год' };
    const empty = () => Array(6).fill('');
    function label(item, short = false) {
        var _a;
        if (I18n.language === 'en')
            return item.name || item.id;
        if (names[item.id])
            return names[item.id][Number(short)];
        const pv = item.id.match(/^pv(\d+)_(power|voltage|current)_sensor$/);
        if (pv)
            return ({ power: 'Потужність', voltage: 'Напруга', current: 'Струм' })[pv[2]] + ' PV' + pv[1];
        const pack = (_a = item.group) === null || _a === void 0 ? void 0 : _a.match(/^Battery (\d+)$/);
        if (pack && item.name === item.group)
            return 'Акумулятор ' + pack[1];
        return item.name || item.id;
    }
    function group(item) {
        if (item.unit === '°C' && /temperature_sensor$/.test(item.id))
            return T('Температури');
        if (!item.group)
            return T('Інші сутності');
        const pack = item.group.match(/^Battery (\d+)$/);
        if (pack)
            return T('Акумулятор {number}', { number: pack[1] });
        return groups[item.group] ? T(groups[item.group]) : item.group;
    }
    function format(sample, item, offline) {
        if (offline || !sample || sample.value == null || !Number.isFinite(sample.at))
            return ['—', ''];
        let value = sample.value, unit = item.unit || '';
        if (typeof value === 'number' && Number.isFinite(value)) {
            if (unit === 'W' && Math.abs(value) >= 1000) {
                unit = 'kW';
                value /= 1000;
            }
            const precision = unit === 'V' && Math.abs(value) < 10 ? 3 : 2;
            value = new Intl.NumberFormat(I18n.locale, { useGrouping: false, maximumFractionDigits: precision }).format(value);
        }
        else if (typeof value === 'boolean') {
            value = T(value ? 'Так' : 'Ні');
        }
        else if (Array.isArray(value)) {
            value = value.join(' · ');
        }
        else if (typeof value !== 'string') {
            return ['—', ''];
        }
        return [value || '—', I18n.language === 'uk' ? (unitUk[unit] || unit) : unit];
    }
    function create({ open, hide, native, moreButton, deviceName }) {
        const rail = $('indicatorRail'), dialog = $('indicatorDialog'), search = $('indicatorSearch'), results = $('indicatorResults'), hint = $('indicatorHint'), clear = $('indicatorClear');
        let target = null, profile = '', items = new Map(), slots = empty(), values = {}, demo = false, offline = true, picker = -1, anchor = null;
        let sequence = 0, preview = null, visibleCount = 6, returnToPanel = null;
        const tiles = empty().map((_, i) => {
            const tile = document.createElement('div'), line = document.createElement('div'), value = document.createElement('strong'), unit = document.createElement('span'), name = document.createElement('div'), more = moreButton('indicator-more');
            tile.className = 'indicator-tile';
            line.className = 'indicator-number';
            unit.className = 'indicator-unit';
            name.className = 'indicator-name';
            more.onclick = () => pick(i, more);
            line.append(value, unit);
            tile.append(line, name, more);
            rail.append(tile);
            return { tile, value, unit, name, more };
        });
        function pick(index, opener, afterClose = null) {
            if (index < 0 || index >= visibleCount)
                return;
            anchor = opener;
            returnToPanel = afterClose;
            picker = index;
            search.value = '';
            preview = { id: String(++sequence), started: false, done: false, values: offline ? {} : Object.assign({}, values) };
            open('indicatorDialog', false);
            startPreview();
            renderPicker();
            $('indicatorClose').focus({ preventScroll: true });
        }
        function setCount(count) {
            if (visibleCount === count)
                return;
            visibleCount = count;
            rail.dataset.count = count;
            rail.hidden = count === 0;
            tiles.forEach(({ tile }, index) => { tile.hidden = index >= count; });
            if (picker >= count)
                close(false);
            fitValues();
        }
        // Fit numeric readings in their own column. A long unit may wrap underneath.
        let scheduledFit = false;
        function fitValues() {
            if (scheduledFit)
                return;
            scheduledFit = true;
            requestAnimationFrame(() => {
                scheduledFit = false;
                if (!rail.clientWidth)
                    return;
                for (const { value } of tiles) {
                    if (!/^-?[0-9]+([.,][0-9]+)?$/.test(value.textContent))
                        continue;
                    value.style.fontSize = '';
                    if (value.clientWidth > 0 && value.scrollWidth > value.clientWidth) {
                        const size = parseFloat(getComputedStyle(value).fontSize);
                        value.style.fontSize = (size * value.clientWidth / value.scrollWidth * .98) + 'px';
                    }
                }
            });
        }
        if (window.ResizeObserver)
            new ResizeObserver(fitValues).observe(rail);
        window.addEventListener('resize', fitValues);
        const key = c => c ? String(c.serial) + ':' + Number(c.unit) : '';
        const matches = (a, b) => !!a && !!b && key(a) === key(b) && ['host', 'port', 'profile'].every(k => String(a[k]) === String(b[k]));
        const ready = () => !!target && !demo && !!profile && items.size > 0;
        function startPreview() {
            if (!preview || preview.started || !ready())
                return;
            preview.started = true;
            if (!native('startIndicatorPreview', key(target), profile, preview.id))
                preview.done = true;
        }
        function update() {
            tiles.forEach(({ tile, value, unit, name, more }, i) => {
                const id = demo ? '' : slots[i], item = items.get(id), lbl = item ? label(item, true) : id ? T('Обрана сутність') : T('Плитка {number}', { number: i + 1 });
                const [reading, measure] = item ? format(values[id], item, offline) : ['—', ''];
                tile.classList.toggle('is-empty', !id);
                tile.title = (item ? label(item) : lbl) + (reading === '—' ? '' : ' · ' + reading + (measure ? ' ' + measure : ''));
                if (value.textContent !== reading)
                    value.style.fontSize = '';
                value.textContent = reading;
                unit.textContent = measure;
                name.textContent = lbl;
                more.setAttribute('aria-label', T('Обрати сутність для плитки {number}', { number: i + 1 }));
            });
            fitValues();
        }
        function close(focus = true) {
            if ((preview === null || preview === void 0 ? void 0 : preview.started) && !preview.done)
                native('stopIndicatorPreview', preview.id);
            preview = null;
            hide('indicatorDialog');
            picker = -1;
            const back = returnToPanel, opener = anchor;
            returnToPanel = null;
            anchor = null;
            if (focus) {
                if (back)
                    back();
                else
                    opener === null || opener === void 0 ? void 0 : opener.focus({ preventScroll: true });
            }
        }
        function bind(id) {
            var _a;
            if (picker < 0 || !ready() || id && !((_a = items.get(id)) === null || _a === void 0 ? void 0 : _a.selectable))
                return;
            if (native('setIndicatorTile', key(target), profile, picker, id))
                close();
        }
        function paintReading(row, item) {
            const [value, unit] = format(preview === null || preview === void 0 ? void 0 : preview.values[item.id], item, false);
            const regs = (item.registers || []).join(', '), sample = row.disabled ? T('Недоступно для цього профілю') : value === '—' ? T((preview === null || preview === void 0 ? void 0 : preview.done) ? 'Не вдалося отримати значення' : 'Зчитую значення…') : '';
            const meta = [regs && T('Рег. {registers}', { registers: regs }), sample].filter(Boolean).join(' · '), display = value + (unit ? ' ' + unit : '');
            const labelNode = row.querySelector('small'), valueNode = row.querySelector('.indicator-option-value');
            if (labelNode.textContent !== meta)
                labelNode.textContent = meta;
            if (valueNode.textContent !== display)
                valueNode.textContent = display;
        }
        function paintHint(found) {
            hint.hidden = false;
            hint.textContent = T(!found ? 'За цим пошуком нічого не знайдено.' : preview && !preview.done ? 'Разове зчитування. Сутність можна обрати вже зараз.' : 'Натисни на сутність, щоб додати її до плитки.');
        }
        function renderPicker() {
            if (picker < 0)
                return;
            $('indicatorContext').textContent = (target && !demo ? deviceName() + ' · ' : '') + T('Плитка {number}', { number: picker + 1 });
            clear.hidden = !ready() || !slots[picker];
            search.disabled = !ready();
            results.replaceChildren();
            if (!ready()) {
                hint.hidden = false;
                hint.textContent = T(!target || demo ? 'Підключи інвертор, щоб обирати сутності.' : 'Чекаю на каталог поточного інвертора.');
                return;
            }
            const query = search.value.trim().toLocaleLowerCase(), tokens = query ? query.split(/\s+/) : [];
            const sectionMap = new Map();
            for (const item of items.values()) {
                const groupLabel = group(item), registerList = (item.registers || []).map(reg => reg + ' 0x' + reg.toString(16));
                const index = [label(item), label(item, true), item.name, item.id, groupLabel, ...registerList].join(' ').toLocaleLowerCase();
                if (tokens.some(token => !index.includes(token)))
                    continue;
                const subset = sectionMap.get(groupLabel) || [];
                subset.push(item);
                sectionMap.set(groupLabel, subset);
            }
            const result = document.createDocumentFragment();
            for (const [title, list] of sectionMap) {
                const section = document.createElement('section'), heading = document.createElement('h3');
                heading.textContent = title;
                section.append(heading);
                for (const item of list) {
                    const b = document.createElement('button'), text = document.createElement('div'), name = document.createElement('strong'), meta = document.createElement('small'), reading = document.createElement('span');
                    b.type = 'button';
                    b.className = 'indicator-option';
                    b.dataset.entity = item.id;
                    b.disabled = !item.selectable;
                    b.setAttribute('aria-pressed', String(slots[picker] === item.id));
                    name.textContent = label(item);
                    reading.className = 'indicator-option-value';
                    text.append(name, meta);
                    b.append(text, reading);
                    paintReading(b, item);
                    b.onclick = () => bind(item.id);
                    section.append(b);
                }
                result.append(section);
            }
            results.append(result);
            paintHint(sectionMap.size > 0);
        }
        function renderPickerPreservingFocus() {
            var _a, _b;
            if (!dialog.open)
                return;
            const current = (_a = document.activeElement) === null || _a === void 0 ? void 0 : _a.dataset.entity, y = results.scrollTop;
            renderPicker();
            results.scrollTop = y;
            if (current)
                (_b = [...results.querySelectorAll('button')].find(b => b.dataset.entity === current)) === null || _b === void 0 ? void 0 : _b.focus({ preventScroll: true });
        }
        search.addEventListener('input', () => { renderPicker(); results.scrollTop = 0; });
        clear.onclick = () => bind('');
        return {
            close, setCount, pick,
            slotName(index) { const item = items.get(slots[index]); return item ? label(item) : slots[index] ? T('Обрана сутність') : T('Не обрано'); },
            context(next, nextProfile) {
                if ((target || next) && !matches(target, next) || nextProfile && profile && nextProfile !== profile) {
                    close(false);
                    items = new Map();
                    slots = empty();
                    values = {};
                    offline = true;
                }
                target = next;
                profile = nextProfile || '';
                update();
            },
            snapshot(event) {
                if (demo || !event || !matches(target, event.connection) || event.profile !== profile)
                    return;
                if (Array.isArray(event.catalog))
                    items = new Map(event.catalog.map(row => [row.id, row]));
                if (Array.isArray(event.slots) && event.slots.length === tiles.length)
                    slots = event.slots.slice();
                values = event.values || {};
                update();
                if (preview && !preview.started) {
                    if (!offline)
                        Object.assign(preview.values, values);
                    startPreview();
                    renderPickerPreservingFocus();
                }
            },
            preview(event) {
                if (!(preview === null || preview === void 0 ? void 0 : preview.started) || preview.done || !event || event.id !== preview.id || demo || !matches(target, event.connection) || event.profile !== profile)
                    return;
                const changed = new Set();
                for (const [id, sample] of Object.entries(event.values || {})) {
                    if (items.has(id) && (!preview.values[id] || sample.at > preview.values[id].at)) {
                        preview.values[id] = sample;
                        changed.add(id);
                    }
                }
                preview.done = event.done === true;
                const rows = results.querySelectorAll('.indicator-option');
                for (const row of rows) {
                    const id = row.dataset.entity;
                    if (preview.done || changed.has(id))
                        paintReading(row, items.get(id));
                }
                if (preview.done)
                    paintHint(rows.length > 0);
            },
            bindings(event) {
                if (demo || !event || !matches(target, event.connection) || event.profile !== profile || !Array.isArray(event.slots) || event.slots.length !== tiles.length)
                    return;
                slots = event.slots.slice();
                update();
                renderPickerPreservingFocus();
            },
            mode(isDemo) { demo = isDemo; if (demo)
                close(false); update(); },
            freshness(stale) { if (offline !== stale) {
                offline = stale;
                update();
                renderPickerPreservingFocus();
            } },
            language() { update(); renderPickerPreservingFocus(); }
        };
    }
    window.IndicatorTiles = { create };
})();
