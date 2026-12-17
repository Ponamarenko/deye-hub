/* Nine local display preferences, with no write path to the inverter. */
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
    const batteryTime = { id: 'calculated_battery_time', name: 'Estimated battery time', selectable: true };
    const empty = () => Array(9).fill('');
    const defaults = () => empty();
    function label(item, short = false) {
        var _b;
        if (item === batteryTime)
            return T(short ? 'Час АКБ' : 'Розрахунковий час АКБ');
        if (I18n.language === 'en')
            return item.name || item.id;
        if (names[item.id])
            return names[item.id][Number(short)];
        const pv = item.id.match(/^pv(\d+)_(power|voltage|current)_sensor$/);
        if (pv)
            return ({ power: 'Потужність', voltage: 'Напруга', current: 'Струм' })[pv[2]] + ' PV' + pv[1];
        const pack = (_b = item.group) === null || _b === void 0 ? void 0 : _b.match(/^Battery (\d+)$/);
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
        if (offline || !sample || Date.now() >= sample.expires || sample.value == null || !Number.isFinite(sample.at))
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
    const iconNames = { "battery": "Заряд АКБ", "charge": "Заряджання", "discharge": "Розряджання", "health": "Стан АКБ", "bms": "BMS", "grid": "Мережа", "power": "Потужність", "gen": "Генератор", "house": "Будинок", "smart": "Smart Load", "temperature": "Температура", "temp-bat": "Темп. АКБ", "temp-dc": "Темп. DC", "radiator": "Радіатор", "fan": "Вентилятор", "pv": "Панелі PV", "sun": "Сонце", "inverter": "Інвертор", "micro": "Мікроінвертор", "energy": "Енергія за день", "voltage": "Напруга", "current": "Струм", "frequency": "Частота", "import": "Імпорт", "export": "Експорт", "clock": "Час АКБ", "cycles": "Цикли", "loss": "Втрати", "alarm": "Попередження", "signal": "Зв’язок" };
    function create({ nominal = () => 0, open, hide, native, moreButton, deviceName }) {
        const rail = $('indicatorRail'), dialog = $('indicatorDialog'), search = $('indicatorSearch'), results = $('indicatorResults'), hint = $('indicatorHint'), clear = $('indicatorClear');
        let target = null, profile = '', items = new Map(), slots = defaults(), values = {}, demo = false, offline = true, picker = -1, anchor = null, batteryResult = null;
        let sequence = 0, preview = null, visibleCount = 9, returnToPanel = null;
        const read = k => { try {
            return localStorage.getItem(k);
        }
        catch (_b) {
            return null;
        } };
        const save = (k, v) => { try {
            if (v)
                localStorage.setItem(k, v);
            else
                localStorage.removeItem(k);
        }
        catch (_b) { } };
        const preferences = { tileIcons: read('tehnika-tileIcons') !== 'false', tileCompact: read('tehnika-tileCompact') !== 'false' };
        document.documentElement.classList.toggle('compact-panel', preferences.tileCompact);
        for (let i = 0; i < 9; i++)
            preferences['slotScale' + i] = read('tehnika-slotScale' + i) !== 'false';
        function preference(id, v) {
            if (typeof v === 'boolean') {
                preferences[id] = v;
                save('tehnika-' + id, String(v));
                document.documentElement.classList.toggle('compact-panel', preferences.tileCompact);
                update();
            }
            return preferences[id];
        }
        function symbol(item, v) {
            const id = item.id, u = item.unit;
            if (/temperature/.test(id) || u === '°C')
                return /battery|bms/.test(id) ? 'temp-bat' : /^dc_/.test(id) ? 'temp-dc' : /^(ac_)?temperature_sensor$/.test(id) ? 'radiator' : 'temperature';
            if (/alarm|fault|warning/.test(id))
                return 'alarm';
            if (/soh/.test(id))
                return 'health';
            if (/cycles/.test(id))
                return 'cycles';
            if (/loss/.test(id))
                return 'loss';
            if (/import/.test(id))
                return 'import';
            if (/export/.test(id))
                return 'export';
            if (/frequency/.test(id) || u === 'Hz')
                return 'frequency';
            if (/micro_?inv/.test(id))
                return 'micro';
            if (/smart_?load/.test(id))
                return 'smart';
            if (/generator|^gen_/.test(id))
                return 'gen';
            if (/bms/.test(id))
                return 'bms';
            if (id === 'battery_power_sensor')
                return Number.isFinite(v) && v !== 0 ? (v < 0 ? 'charge' : 'discharge') : 'battery';
            if (/discharg/.test(id))
                return 'discharge';
            if (/charg/.test(id))
                return 'charge';
            if (/battery|soc/.test(id))
                return 'battery';
            if (/grid/.test(id))
                return 'grid';
            if (/load|ups/.test(id))
                return 'house';
            if (/today/.test(id))
                return 'energy';
            if (/pv|solar|production/.test(id))
                return 'pv';
            if (/fan/.test(id))
                return 'fan';
            if (/time|hours/.test(id))
                return 'clock';
            if (/signal|wifi/.test(id))
                return 'signal';
            return u === 'V' ? 'voltage' : u === 'A' ? 'current' : /^(k?W|kWh)$/.test(u) ? 'power' : 'inverter';
        }
        function scale(item, v) {
            if (!Number.isFinite(v))
                return null;
            const { id, unit } = item, clip = n => Math.min(1, Math.max(0, n));
            if (unit === '%' || id === 'battery_sensor')
                return clip(v / 100);
            if (unit === '°C')
                return clip(v / (/battery/.test(id) ? 60 : 90));
            if (unit === 'V' && /^grid_(l[123]_)?voltage_sensor$/.test(id))
                return clip((v - 180) / 90);
            if (/^(grid|battery|load|pv)_power_sensor$/.test(id) && ['W', 'kW'].includes(unit)) {
                const rated = nominal(target) || Math.max(1000, Math.ceil(Math.abs(v) * (unit === 'kW' ? 1000 : 1) / 1000) * 1000);
                if (rated > 0)
                    return clip(Math.abs(v) * (unit === 'kW' ? 1000 : 1) / rated);
            }
            return null;
        }
        const iconKey = i => 'tehnika-art:' + key(target) + ':' + profile + ':' + i + ':' + slots[i];
        function custom(i) {
            if (!target || !slots[i])
                return '';
            const id = read(iconKey(i));
            return Object.prototype.hasOwnProperty.call(iconNames, id) ? id : '';
        }
        const choices = document.createElement('div');
        choices.className = 'icon-choices';
        search.after(choices);
        function drawChoices() {
            choices.replaceChildren();
            choices.hidden = !preferences.tileIcons || !ready() || !items.has(slots[picker]);
            if (choices.hidden)
                return;
            const current = custom(picker), en = I18n.language === 'en';
            for (const id of ['', ...Object.keys(iconNames)]) {
                const b = document.createElement('button');
                b.type = 'button';
                b.dataset.artChoice = id;
                b.setAttribute('aria-pressed', String(current === id));
                if (id) {
                    b.innerHTML = MenuIcons.svg(id, 'tile-svg');
                    b.title = en ? id.replace(/-/g, ' ') : iconNames[id];
                    b.setAttribute('aria-label', b.title);
                }
                else
                    b.textContent = en ? 'Auto' : 'Авто';
                const original = iconKey(picker);
                b.onclick = () => { if (picker < 0 || original !== iconKey(picker))
                    return; save(original, id); update(); close(); };
                choices.append(b);
            }
        }
        const tiles = empty().map((_, i) => {
            const tile = document.createElement('div'), line = document.createElement('div'), value = document.createElement('strong'), unit = document.createElement('span'), name = document.createElement('div'), more = moreButton('indicator-more');
            tile.className = 'indicator-tile';
            line.className = 'indicator-number';
            unit.className = 'indicator-unit';
            name.className = 'indicator-name';
            more.onclick = () => pick(i, more);
            tile.tabIndex = 0;
            tile.setAttribute('role', 'button');
            let timer, held = false, startX, startY;
            tile.onpointerdown = e => { tile.classList.add('holding'); held = false; startX = e.clientX; startY = e.clientY; clearTimeout(timer); timer = setTimeout(() => { held = true; tile.classList.remove('holding'); pick(i, tile); }, 560); };
            tile.onpointermove = e => {
                if (Math.hypot(startX - e.clientX, startY - e.clientY) > 9) {
                    clearTimeout(timer);
                    tile.classList.remove('holding');
                }
            };
            tile.onpointerup = tile.onpointercancel = () => { clearTimeout(timer); tile.classList.remove('holding'); };
            tile.oncontextmenu = e => e.preventDefault();
            tile.onclick = e => {
                var _a;
                if (held || more.contains(e.target))
                    return;
                if (!slots[i])
                    pick(i, tile);
                else
                    (_a = window.showTileMetric) === null || _a === void 0 ? void 0 : _a.call(window, tile.title, () => pick(i, tile), slots[i]);
            };
            tile.onkeydown = e => {
                if (e.target === tile && e.key === 'Enter') {
                    held = false;
                    tile.click();
                }
            };
            const art = document.createElement('span'), bar = document.createElement('span');
            art.className = 'reading-icon';
            bar.className = 'reading-bar';
            bar.setAttribute('aria-hidden', 'true');
            bar.append(document.createElement('i'));
            line.append(art, value, unit);
            tile.append(line, name, bar, more);
            rail.append(tile);
            return { tile, value, unit, name, more, art, bar };
        });
        function pick(index, opener, afterClose = null) {
            if (index < 0 || index >= visibleCount)
                return;
            anchor = opener;
            returnToPanel = afterClose;
            picker = index;
            drawChoices();
            search.value = '';
            preview = { id: String(++sequence), started: false, done: false, values: offline ? {} : Object.assign({}, values) };
            open('indicatorDialog', false);
            startPreview();
            renderPicker();
            $('indicatorClose').focus({ preventScroll: true });
        }
        function setCount(count) {
            if (!Number.isInteger(count) || count < 0 || count > 9)
                return;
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
            tiles.forEach(({ tile, value, unit, name, more, art, bar }, i) => {
                var _b, _c, _d, _e;
                const id = demo ? '' : slots[i], item = id === batteryTime.id ? batteryTime : items.get(id), lbl = item ? label(item, true) : id ? T('Обрана сутність') : T('Плитка {number}', { number: i + 1 });
                const [reading, measure] = item === batteryTime ? EnergyExtras.tileReading(offline ? null : batteryResult) : item ? format(values[id], item, offline || item.id === 'battery_sensor' && !((_b = values[id]) === null || _b === void 0 ? void 0 : _b.aggregate) && !['lithium', 'soc'].includes(batteryResult === null || batteryResult === void 0 ? void 0 : batteryResult.mode)) : ['—', ''];
                tile.classList.toggle("readingDelayed", reading !== "—" && Date.now() > ((_c = values[id]) === null || _c === void 0 ? void 0 : _c.delayAt));
                const raw = reading === '—' ? null : (_d = values[id]) === null || _d === void 0 ? void 0 : _d.value;
                const manual = custom(i), icon = preferences.tileIcons && item ? (manual || symbol(item, raw)) : '';
                if (art.dataset.icon !== icon) {
                    art.dataset.icon = icon;
                    art.innerHTML = icon ? MenuIcons.svg(icon, 'tile-svg') : '';
                }
                art.hidden = !icon;
                const level = item ? scale(item, raw) : null;
                bar.hidden = level === null || !preferences['slotScale' + i];
                if (level !== null) {
                    const signed = id === 'battery_power_sensor' || id === 'grid_power_sensor', pct = level ? Math.max(2, level * (signed ? 50 : 100)) : 0;
                    bar.classList.toggle('two-way', signed);
                    bar.classList.toggle('giving', signed && raw > 0);
                    bar.firstChild.style.background = item.unit === '°C' ? 'hsl(' + Math.round(120 * (1 - level)) + ',58%,46%)' : '';
                    bar.firstChild.style.width = pct + '%';
                    bar.firstChild.style.left = (signed ? (raw < 0 ? 50 - pct : 50) : 0) + '%';
                }
                bar.classList.toggle('voltageMark', level !== null && item.unit === 'V');
                if (level !== null && item.unit === 'V') {
                    const diff = Math.min(50, Math.abs(raw - 230) * 1.25);
                    bar.firstChild.style.width = diff + '%';
                    bar.firstChild.style.left = (raw < 230 ? 50 - diff : 50) + '%';
                    bar.firstChild.style.background = 'var(--accent)';
                }
                tile.toggleAttribute('data-calculated', item === batteryTime);
                tile.classList.toggle('is-empty', !id);
                tile.title = (item ? label(item) : lbl) + (reading === '—' ? '' : ' · ' + reading + (measure ? ' ' + measure : ''));
                if (value.textContent !== reading)
                    value.style.fontSize = '';
                value.textContent = reading;
                unit.textContent = measure;
                name.textContent = ((_e = values[id]) === null || _e === void 0 ? void 0 : _e.first) ? '№1 · ' + lbl : item === batteryTime && (batteryResult === null || batteryResult === void 0 ? void 0 : batteryResult.basis) === 'load' ? T('Резерв АКБ') : lbl;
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
            var _b;
            if (picker < 0 || !ready() || id && id !== batteryTime.id && !((_b = items.get(id)) === null || _b === void 0 ? void 0 : _b.selectable))
                return;
            if (native('setIndicatorTile', key(target), profile, picker, id))
                close();
        }
        function paintReading(row, item) {
            const [value, unit] = item === batteryTime ? EnergyExtras.tileReading(offline ? null : batteryResult) : format(preview === null || preview === void 0 ? void 0 : preview.values[item.id], item, item.id === 'battery_sensor' && !['lithium', 'soc'].includes(batteryResult === null || batteryResult === void 0 ? void 0 : batteryResult.mode));
            const regs = (item.registers || []).join(', '), sample = row.disabled ? T('Недоступно для цього профілю') : value === '—' ? T((preview === null || preview === void 0 ? void 0 : preview.done) ? 'Не вдалося отримати значення' : 'Зчитую значення…') : '';
            const meta = item === batteryTime ? T('Розрахунок у застосунку') : [regs && T('Рег. {registers}', { registers: regs }), sample].filter(Boolean).join(' · '), display = value + (unit ? ' ' + unit : '');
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
                const groupLabel = item === batteryTime ? T('Розрахункові показники') : group(item), registerList = (item.registers || []).map(reg => reg + ' 0x' + reg.toString(16));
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
                    b.toggleAttribute('data-calculated', item === batteryTime);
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
            var _b, _c;
            if (!dialog.open)
                return;
            const current = (_b = document.activeElement) === null || _b === void 0 ? void 0 : _b.dataset.entity, y = results.scrollTop;
            renderPicker();
            results.scrollTop = y;
            if (current)
                (_c = [...results.querySelectorAll('button')].find(b => b.dataset.entity === current)) === null || _c === void 0 ? void 0 : _c.focus({ preventScroll: true });
        }
        search.addEventListener('input', () => { renderPicker(); results.scrollTop = 0; });
        clear.onclick = () => bind('');
        return {
            close, setCount, pick, preference,
            slotName(index) { const item = slots[index] === batteryTime.id ? batteryTime : items.get(slots[index]); return item ? label(item) : slots[index] ? T('Обрана сутність') : T('Не обрано'); },
            batteryTime(result) {
                const before = JSON.stringify([EnergyExtras.tileReading(batteryResult)[0], batteryResult === null || batteryResult === void 0 ? void 0 : batteryResult.basis, batteryResult === null || batteryResult === void 0 ? void 0 : batteryResult.mode]);
                batteryResult = result;
                if (before === JSON.stringify([EnergyExtras.tileReading(result)[0], result === null || result === void 0 ? void 0 : result.basis, result === null || result === void 0 ? void 0 : result.mode]))
                    return;
                if (slots.includes(batteryTime.id) || slots.includes('battery_sensor'))
                    update();
                const row = results.querySelector('[data-calculated]');
                if (row)
                    paintReading(row, batteryTime);
            },
            context(next, nextProfile) {
                if ((target || next) && !matches(target, next) || nextProfile && profile && nextProfile !== profile) {
                    close(false);
                    items = new Map();
                    slots = next ? empty() : defaults();
                    values = {};
                    batteryResult = null;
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
                if (Array.isArray(event.slots) && [6, 9].includes(event.slots.length))
                    slots = empty().map((_, i) => event.slots[i] && event.slots[i] !== batteryTime.id ? event.slots[i] : '');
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
                    if (id !== batteryTime.id && (preview.done || changed.has(id)))
                        paintReading(row, items.get(id));
                }
                if (preview.done)
                    paintHint(rows.length > 0);
            },
            bindings(event) {
                if (demo || !event || !matches(target, event.connection) || event.profile !== profile || !Array.isArray(event.slots) || ![6, 9].includes(event.slots.length))
                    return;
                slots = empty().map((_, i) => event.slots[i] && event.slots[i] !== batteryTime.id ? event.slots[i] : '');
                update();
                renderPickerPreservingFocus();
            },
            mode(isDemo) { demo = isDemo; if (demo)
                close(false); update(); },
            refreshAge() { update(); },
            invalidateLoad() { delete values.load_l1_current_sensor; update(); },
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
