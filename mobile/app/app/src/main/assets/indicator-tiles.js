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
    const { title, unitUk, textValue, spec, geometry, describe } = window.IndicatorModel;
    const batteryTime = { id: 'calculated_battery_time', name: 'Estimated battery time', selectable: true };
    const empty = () => Array(9).fill('');
    const defaults = () => empty();
    function label(item, short = false) {
        if (item === batteryTime)
            return T(short ? 'Час АКБ' : 'Розрахунковий час АКБ');
        if (I18n.language === 'uk') {
            const uk = title(item, short);
            if (uk)
                return uk;
        }
        if (!item.name && ['_switch', '_binary_sensor'].includes(item.id))
            return 'Register ' + ((item.registers || []).join(', ') || '—');
        return item.name || item.id;
    }
    function normalize(query) {
        return query.toLocaleLowerCase().replace(/[’ʼ']/g, '').replace(/\s+/g, ' ').trim();
    }
    function keywords(item) {
        const id = item.id;
        const words = [title(item), title(item, true)];
        if (/battery|_soc_/.test(id))
            words.push('АКБ акумулятор батарея');
        if (/^pv|production/.test(id))
            words.push('сонце панелі');
        if (/^grid_/.test(id))
            words.push('мережа');
        if (/^load_/.test(id))
            words.push('навантаження');
        if (/^output_/.test(id))
            words.push('вихід');
        if (/_temperature|^temperature/.test(id))
            words.push('температура');
        if (/_power|^power/.test(id))
            words.push('потужність');
        return words.join(' ');
    }
    function group(item) {
        if (item.unit === '°C' && /temperature_sensor$/.test(item.id))
            return T('Температури');
        if (!item.group)
            return T('Інші показники');
        const pack = item.group.match(/^Battery (\d+)$/);
        if (pack)
            return T('Акумулятор {number}', { number: pack[1] });
        return groups[item.group] ? T(groups[item.group]) : item.group;
    }
    function format(sample, item, offline) {
        if (offline || !sample || /^(?:today_|generator_energy_today)/.test(item.id) && new Date(sample.at).toDateString() !== new Date(Date.now()).toDateString() || (Number.isFinite(sample.expiresMono) ? performance.now() >= sample.expiresMono : Date.now() >= sample.expires) || sample.value == null || !Number.isFinite(sample.at))
            return ['—', ''];
        let value = sample.value, unit = item.unit || '';
        if (I18n.language === 'uk')
            value = textValue(item.id, value);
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
    function create({ reference, open, hide, native, moreButton, deviceName }) {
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
        const preferences = {};
        function restoreLook() {
            for (const id of ['tileIcons', 'tileCompact', ...Array.from({ length: 9 }, (_, i) => 'slotScale' + i)]) {
                try {
                    preferences[id] = (window.TehnikaLook || localStorage).getItem('tehnika-' + id) !== 'false';
                }
                catch (_) {
                    preferences[id] = true;
                }
            }
            document.documentElement.classList.toggle('compact-panel', preferences.tileCompact);
        }
        restoreLook();
        window.addEventListener('tehnika-look-change', () => { restoreLook(); update(); });
        window.addEventListener('demochange', () => {
            var _b;
            if (!((_b = window.isDemoMode) === null || _b === void 0 ? void 0 : _b.call(window))) {
                restoreLook();
                update();
            }
        });
        function preference(id, v) {
            if (typeof v === 'boolean') {
                preferences[id] = v;
                try {
                    (window.TehnikaLook || localStorage).setItem('tehnika-' + id, String(v));
                }
                catch (_b) { }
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
        function scaleFor(item) {
            if (!item)
                return null;
            const source = reference(target, profile, item.id);
            function read(id) {
                const x = values[id];
                if (!x || offline || source.group || !Number.isFinite(x.at) || x.priorCycle)
                    return null;
                if (Number.isFinite(x.expiresMono) ? performance.now() >= x.expiresMono : Date.now() >= x.expires)
                    return null;
                return x.value;
            }
            return spec(item, Object.assign(Object.assign({}, source), { read }));
        }
        function paintScale(bar, scale, value, enabled) {
            const g = enabled ? geometry(scale, value) : null;
            bar.hidden = !g;
            bar.classList.toggle('two-way', !!g && !!scale.signed);
            bar.classList.toggle('giving', !!g && !!scale.signed && g.positive);
            bar.classList.toggle('voltageMark', !!g && (scale.center !== undefined || g.marker != null));
            // Tiles are reused when bindings, devices or freshness change.
            const tile = bar.parentElement;
            if (g && scale.kind === 'gridVoltage') {
                tile.dataset.gridVoltage = g.state;
                bar.style.setProperty('--grid-mark', g.marker == null ? '' : g.marker + '%');
            }
            else if (tile.hasAttribute('data-grid-voltage')) {
                delete tile.dataset.gridVoltage;
                bar.style.removeProperty('--grid-mark');
            }
            const fill = bar.firstChild.style;
            fill.width = (g ? g.width : 0) + '%';
            fill.left = (g ? g.left : 0) + '%';
            fill.background = !g ? '' : scale.kind === 'temperature' ? 'hsl(' + Math.round(120 * (1 - g.level)) + ',58%,46%)' :
                scale.center !== undefined ? 'var(--accent)' : '';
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
                    (_a = window.showTileMetric) === null || _a === void 0 ? void 0 : _a.call(window, tile.title, () => pick(i, tile), scaleDescription(i));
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
            if ((target === null || target === void 0 ? void 0 : target.transport) === 'ble') {
                preview.done = true;
                return;
            }
            if (!native('startIndicatorPreview', key(target), profile, preview.id))
                preview.done = true;
        }
        function update() {
            tiles.forEach(({ tile, value, unit, name, more, art, bar }, i) => {
                var _b, _c, _d, _e, _f, _g;
                const id = demo ? '' : slots[i], item = id === batteryTime.id ? batteryTime : items.get(id), lbl = item ? label(item, true) : id ? T('Обраний показник') : T('Плитка {number}', { number: i + 1 });
                const [reading, measure] = item === batteryTime ? EnergyExtras.tileReading(offline ? null : batteryResult) : item ? format(values[id], item, offline || item.id === 'battery_sensor' && !((_b = values[id]) === null || _b === void 0 ? void 0 : _b.aggregate) && !['lithium', 'soc'].includes(batteryResult === null || batteryResult === void 0 ? void 0 : batteryResult.mode)) : ['—', ''];
                tile.classList.toggle("readingDelayed", reading !== "—" && (Number.isFinite((_c = values[id]) === null || _c === void 0 ? void 0 : _c.delayMono) ? performance.now() > values[id].delayMono : Date.now() > ((_d = values[id]) === null || _d === void 0 ? void 0 : _d.delayAt)));
                const raw = reading === '—' ? null : (_e = values[id]) === null || _e === void 0 ? void 0 : _e.value;
                const manual = custom(i), icon = preferences.tileIcons && item ? (manual || symbol(item, raw)) : '';
                if (art.dataset.icon !== icon) {
                    art.dataset.icon = icon;
                    art.innerHTML = icon ? MenuIcons.svg(icon, 'tile-svg') : '';
                }
                art.hidden = !icon;
                const scale = scaleFor(item);
                paintScale(bar, scale, raw, preferences['slotScale' + i]);
                tile.toggleAttribute('data-calculated', item === batteryTime);
                tile.classList.toggle('is-empty', !id);
                tile.title = (item ? label(item) : lbl) + (reading === '—' ? '' : ' · ' + reading + (measure ? ' ' + measure : ''));
                if ((scale === null || scale === void 0 ? void 0 : scale.kind) === 'gridVoltage' && reading === '—')
                    tile.title += I18n.language === 'uk' ? ' · Немає даних' : ' · No data';
                tile.setAttribute('aria-label', (((_f = values[id]) === null || _f === void 0 ? void 0 : _f.first) ? '№1 · ' : '') + tile.title);
                if (value.textContent !== reading)
                    value.style.fontSize = '';
                value.textContent = reading;
                unit.textContent = measure;
                name.textContent = ((_g = values[id]) === null || _g === void 0 ? void 0 : _g.first) ? '№1 · ' + lbl : item === batteryTime && (batteryResult === null || batteryResult === void 0 ? void 0 : batteryResult.basis) === 'load' ? T('Резерв АКБ') : lbl;
                more.setAttribute('aria-label', T('Обрати показник для плитки {number}', { number: i + 1 }));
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
            if ((target === null || target === void 0 ? void 0 : target.transport) === 'ble') {
                const next = slots.slice();
                next[picker] = id;
                try {
                    localStorage.setItem('tehnika-ble-tiles:' + target.serial, JSON.stringify(next));
                }
                catch (_c) {
                    return;
                }
                window.onIndicatorBindings({ connection: target, profile, slots: next });
                close();
                return;
            }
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
            hint.textContent = T(!found ? 'За цим пошуком нічого не знайдено.' : preview && !preview.done ? 'Разове зчитування. Сутність можна обрати вже зараз.' : 'Натисни на показник, щоб додати його до плитки.');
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
                hint.textContent = T(!target || demo ? 'Підключи інвертор, щоб обирати показники.' : 'Чекаю на каталог поточного інвертора.');
                return;
            }
            const query = normalize(search.value), tokens = query ? query.split(/\s+/) : [];
            const sectionMap = new Map();
            for (const item of items.values()) {
                const groupLabel = item === batteryTime ? T('Розрахункові показники') : group(item), registerList = (item.registers || []).map(reg => reg + ' 0x' + reg.toString(16));
                const index = normalize([label(item), label(item, true), keywords(item), item.name, item.id, item.group, groupLabel, ...registerList].join(' '));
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
        function scaleDescription(index) {
            const item = items.get(slots[index]);
            return item ? describe(scaleFor(item), item, I18n.language === 'uk') : '';
        }
        return {
            close, setCount, pick, preference,
            hasReading(index) { return items.has(slots[index]); },
            scaleAvailable(index) { return !!scaleFor(items.get(slots[index])); },
            slotName(index) { const item = slots[index] === batteryTime.id ? batteryTime : items.get(slots[index]); return item ? label(item) : slots[index] ? T('Обраний показник') : T('Не обрано'); },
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
