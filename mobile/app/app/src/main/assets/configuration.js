/* Public, local monitoring preferences. Android persists them and verifies both PIN transitions. */
(() => {
    'use strict';
    const $ = id => document.getElementById(id), t = (key, args) => I18n.t(key, args);
    const sections = { home: 'Конфігурація', info: 'Інформація', interval: 'Інтервал опитування', simple: 'Спрощений режим', panel: 'Панель керування', energy: 'АКБ на екрані', keepScreen: 'Не вимикати екран' };
    const sectionId = { home: 'configHome', info: 'configInfo', interval: 'configInterval', simple: 'configSimple', panel: 'configPanel', energy: 'configEnergy', keepScreen: 'configScreen' };
    const key = c => c ? c.serial + ':' + c.unit : 'default';
    function create({ open, hide, native, indicators, context, applySimple, onTileCount, renderBatteryReadings }) {
        const dialog = $('configurationDialog'), trigger = $('configurationButton'), panel = $('configPanel');
        let prefs = { poll: {}, counts: {}, simple: false }, page = 'home', scope = null, pending = '', panelPicker = false;
        let inspection = null;
        function infoContext() { return inspection ? inspection.read() : context(); }
        function inspect(read, opener) {
            var _a;
            if (prefs.simple || dialog.open || !((_a = read()) === null || _a === void 0 ? void 0 : _a.members.length))
                return;
            inspection = { read, opener };
            show('info');
        }
        function keys() {
            var _a, _b;
            const { members } = context();
            return { tiles: key((_a = members[0]) === null || _a === void 0 ? void 0 : _a.connection), poll: members.length === 2 ? members.map(m => key(m.connection)).sort().join('|') : key((_b = members[0]) === null || _b === void 0 ? void 0 : _b.connection) };
        }
        function bluetooth() { var _a, _b, _c, _d; return ((_d = (_c = (_b = (_a = context()) === null || _a === void 0 ? void 0 : _a.members) === null || _b === void 0 ? void 0 : _b[0]) === null || _c === void 0 ? void 0 : _c.connection) === null || _d === void 0 ? void 0 : _d.transport) === 'ble'; }
        function seconds() { var _a, _b; return bluetooth() ? 30 : (_b = (_a = prefs.poll[keys().poll]) !== null && _a !== void 0 ? _a : prefs.poll.default) !== null && _b !== void 0 ? _b : 8; }
        function count() { var _a, _b; const n = (_b = (_a = prefs.counts[keys().tiles]) !== null && _a !== void 0 ? _a : prefs.counts.default) !== null && _b !== void 0 ? _b : 3; return Number.isInteger(n) && n >= 0 && n <= 9 ? n : 3; }
        function applyTiles() { const n = count(); indicators.setCount(n); onTileCount === null || onTileCount === void 0 ? void 0 : onTileCount(n); $('groupTileSource').hidden = context().members.length !== 2 || n === 0; }
        function feedback(message = '') {
            $('configFeedback').hidden = !message;
            $('configFeedback').textContent = message ? t(message) : '';
        }
        function close(focus = true) {
            const opener = inspection === null || inspection === void 0 ? void 0 : inspection.opener;
            inspection = null;
            if (opener) {
                $('configInfo').replaceChildren();
                $('configTarget').textContent = '';
            }
            $('simplePin').value = '';
            panelPicker = false;
            pending = '';
            hide('configurationDialog');
            trigger.setAttribute('aria-expanded', 'false');
            if (focus)
                ((opener === null || opener === void 0 ? void 0 : opener.isConnected) ? opener : trigger).focus({ preventScroll: true });
        }
        function duration() { const value = t('{seconds} с', { seconds: $('pollSeconds').value }); $('pollValue').textContent = value; $('pollSeconds').setAttribute('aria-valuetext', value); }
        function renderInfo() {
            var _a;
            const box = $('configInfo');
            box.replaceChildren();
            const current = infoContext();
            if (!current) {
                close(false);
                return;
            }
            const { members, demo } = current;
            if (inspection) {
                $('configTitle').textContent = members.length > 1 ? tr('Про групу', 'Group information') : tr('Про пристрій', 'Device information');
                $('configTarget').textContent = members.length === 1 ? members[0].name : '';
                $('configTarget').hidden = members.length !== 1;
            }
            if (!members.length) {
                const p = document.createElement('p');
                p.textContent = t(demo ? 'Демонстраційний інвертор' : 'Інвертор не додано');
                box.append(p);
                return;
            }
            for (const [index, { connection: c, sample, name }] of members.entries()) {
                if (members.length > 1) {
                    const h = document.createElement('h3');
                    h.textContent = (inspection ? '№' + (index + 1) + ' · ' : '') + name;
                    box.append(h);
                }
                const dl = document.createElement('dl');
                const fields = c.transport === 'ble' ? [['Bluetooth', t('{seconds} с', { seconds: 30 })]] : [['IP-адреса', c.host], ['Порт', c.port], ['Unit ID', c.unit]];
                if (c.transport !== 'esp32-http' && c.transport !== 'modbus-tcp' && c.transport !== 'ble')
                    fields.push(['SN логера', c.serial]);
                fields.push(['SN інвертора', c.transport === 'ble' && (sample === null || sample === void 0 ? void 0 : sample.profile) === 'micro-2250-4' ? null : sample === null || sample === void 0 ? void 0 : sample.inverterSerial], ['Профіль інвертора', (sample === null || sample === void 0 ? void 0 : sample.profileLabel) ? t(sample.profileLabel) : c.profile === 'auto' ? t('Авто') : c.profile]);
                const model = sample === null || sample === void 0 ? void 0 : sample.modelInfo;
                if (model) {
                    if (model.confidence === 'CONFLICT')
                        fields.push([tr('Модель', 'Model'), tr('Звір номінал з етикеткою', 'Check rating on nameplate')]);
                    else if (model.selected)
                        fields.push([tr('Обрана модель', 'Selected model'), model.selected]);
                    else if (model.likely)
                        fields.push([tr('Ймовірна модель', 'Likely model'), model.likely]);
                    else if ((_a = model.candidates) === null || _a === void 0 ? void 0 : _a.length)
                        fields.push([tr('Можливі моделі', 'Possible models'), model.candidates.join(' · ')]);
                    const fw = { LAYOUT: tr('Відомий формат', 'Known layout'), FIELD: tr('Є в паспортах', 'Seen in reports'), EXTERNAL: tr('Зовнішнє джерело', 'External source'), SHARED: tr('Кілька моделей', 'Shared by models') };
                    fields.push([tr('Прошивка', 'Firmware'), fw[model.firmware] || tr('Ще не перевірена', 'Unverified')]);
                    if (model.mppt)
                        fields.push(['MPPT', model.mppt + ' · ' + (model.origin === 'DEVICE' ? tr('з інвертора', 'device') : tr('з каталогу', 'catalogue'))]);
                }
                if ((sample === null || sample === void 0 ? void 0 : sample.nominal) > 0)
                    fields.push(['Номінальна потужність', new Intl.NumberFormat(I18n.locale, { maximumFractionDigits: 3 }).format(sample.nominal / 1000) + ' ' + t('кВт')]);
                for (const [title, value] of fields) {
                    const dt = document.createElement('dt'), dd = document.createElement('dd');
                    dt.textContent = t(title);
                    dd.textContent = value == null || value === '' ? '—' : value;
                    dl.append(dt, dd);
                }
                box.append(dl);
            }
        }
        let tileTab = 'wide';
        const tr = (uk, en) => I18n.language === 'uk' ? uk : en;
        const sectionTitle = () => tr('Плитки та шкали', 'Tiles and scales');
        const glyph = path => '<svg width="18" height="18" viewBox="0 0 24 24" fill="none" aria-hidden="true" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="' + path + '"/></svg>';
        const arrow = glyph('M9 6l6 6-6 6'), check = glyph('M4 12l5 5L20 6');
        function node(tag, cls, text) {
            const el = document.createElement(tag);
            el.className = cls;
            if (text !== undefined)
                el.textContent = text;
            if (tag === 'button')
                el.type = 'button';
            return el;
        }
        function toggle(id, text, value, action) {
            const line = node('label', 'prefLine'), box = node('input', 'tSwitch');
            box.type = 'checkbox';
            box.id = id;
            box.checked = value;
            box.onchange = () => action(box.checked);
            line.append(node('span', '', text), box);
            return line;
        }
        function quantity(id, n, max, action) {
            const line = node('div', 'qtyLine'), group = node('div', 'stepper'), sel = node('select', 'amount');
            const caption = node('label', '', t('Кількість плиток'));
            caption.htmlFor = id;
            sel.id = id;
            for (let k = 0; k <= max; k++)
                sel.add(new Option(String(k), String(k)));
            sel.value = String(n);
            sel.onchange = () => action(Number(sel.value));
            function step(delta) {
                const b = node('button', 'stepButton');
                b.innerHTML = glyph(delta > 0 ? 'M5 12h14M12 5v14' : 'M5 12h14');
                b.setAttribute('aria-label', delta > 0 ? tr('Додати плитку', 'Add tile') : tr('Прибрати плитку', 'Remove tile'));
                b.disabled = n + delta < 0 || n + delta > max;
                b.onclick = () => { if (sel.disabled)
                    return; sel.value = String(n + delta); sel.onchange(); };
                return b;
            }
            group.append(step(-1), sel, step(1));
            line.append(caption, group);
            return line;
        }
        const empty = () => node('p', 'sectionHint', tr('Блок вимкнено. Додай плитку кнопкою «+».', 'Block hidden. Tap + to add a tile.'));
        window.tileControls = { toggle, quantity, arrow, check, empty };
        function buildPanel() {
            const wide = node('div', 'tilePage'), small = node('div', 'tilePage');
            wide.id = 'wideOptions';
            small.id = 'smallOptions';
            const tabs = node('div', 'tileTabs'), layout = window.tileLayout;
            tabs.setAttribute('role', 'group');
            tabs.setAttribute('aria-label', sectionTitle());
            function setTab(key) {
                tileTab = key;
                wide.hidden = key !== 'wide';
                small.hidden = key !== 'small';
                $('wideTab').setAttribute('aria-pressed', String(!wide.hidden));
                $('smallTab').setAttribute('aria-pressed', String(!small.hidden));
            }
            for (const [key, name, n] of [['wide', tr('Розширені', 'Expanded'), layout.count()], ['small', tr('Звичайні', 'Standard'), count()]]) {
                const tab = node('button', 'tileTab'), num = node('span', 'tabCount', String(n));
                tab.id = key + 'Tab';
                num.id = key + 'CountBadge';
                tab.append(document.createTextNode(name), num);
                tab.setAttribute('aria-controls', key + 'Options');
                tab.onclick = () => setTab(key);
                tabs.append(tab);
            }
            const order = toggle('tileOrder', tr('Розширені зверху', 'Expanded first'), layout.first(), v => layout.setFirst(v));
            order.classList.add('blockOrder');
            panel.replaceChildren(tabs, wide, small, order);
            window.wideOptions();
            small.append(quantity('tileCount', count(), 9, n => {
                if (pending)
                    return;
                $('tileCount').disabled = true;
                send('panel', 'setDisplayNumber', 'panel', scope.tiles, n);
            }));
            const options = node('div', 'optGroup');
            for (const [id, title] of [['tileIcons', 'Значки на плитках'], ['tileCompact', 'Компактний вигляд']]) {
                options.append(toggle(id, t(title), indicators.preference(id), x => indicators.preference(id, x)));
            }
            small.append(options);
            if (!count())
                small.append(empty());
            else {
                const keys = node('div', 'slotHead');
                keys.append(node('span', '', tr('Показник', 'Reading')), node('span', '', t('Шкала')));
                small.append(keys);
            }
            const slots = node('div', 'regularSlots');
            for (let i = 0; i < count(); i++) {
                const b = node('button', 'config-tile'), title = node('span', 'slotIndex', String(i + 1)), name = node('strong', '', indicators.slotName(i));
                b.dataset.slot = i;
                b.append(title, name);
                b.insertAdjacentHTML('beforeend', arrow);
                b.onclick = () => {
                    panelPicker = true;
                    hide('configurationDialog');
                    indicators.pick(i, b, () => {
                        var _a;
                        if (!panelPicker)
                            return;
                        panelPicker = false;
                        show('panel');
                        (_a = panel.querySelector('[data-slot="' + i + '"]')) === null || _a === void 0 ? void 0 : _a.focus();
                    });
                };
                const line = node('div', 'slot-line'), label = node('label', ''), box = node('input', 'tSwitch');
                box.type = 'checkbox';
                box.id = 'slotScale' + i;
                label.append(box, node('span', 'noScale', tr('Без шкали', 'No scale')));
                syncScale(i, box, label);
                box.onchange = () => indicators.preference(box.id, box.checked);
                line.append(b, label);
                slots.append(line);
            }
            small.append(slots);
            setTab(tileTab);
        }
        function syncScale(index, box, label) {
            const available = indicators.scaleAvailable(index);
            const explanation = available ? '' : tr('Шкала недоступна без визначеного діапазону.', 'A scale requires a known range.');
            box.disabled = !available;
            box.hidden = !available && indicators.hasReading(index);
            label.lastElementChild.hidden = !box.hidden;
            box.checked = available && indicators.preference(box.id);
            label.title = explanation;
            box.setAttribute('aria-label', [t('Плитка {number}', { number: index + 1 }), t('Шкала'), explanation].filter(Boolean).join(' · '));
        }
        function updateTiles() {
            if (!dialog.open || page !== 'panel')
                return;
            for (const b of panel.querySelectorAll('[data-slot]')) {
                const i = Number(b.dataset.slot), label = b.nextElementSibling;
                b.querySelector('strong').textContent = indicators.slotName(i);
                syncScale(i, label.querySelector('input'), label);
            }
        }
        // Android owns the deadline and stays authoritative across WebView reloads.
        const screenChoices = Array.from($('configScreen').querySelectorAll('[data-minutes]'));
        let screenMinutes = 0, remaining = 0;
        function renderScreen() {
            for (const b of screenChoices) {
                const n = Number(b.dataset.minutes);
                if (n > 0)
                    b.textContent = n + tr(' хв', ' min');
                b.setAttribute('aria-pressed', String(n === screenMinutes));
            }
            $('screenRun').hidden = screenMinutes <= 0;
            $('screenExplanation').textContent = screenMinutes === 0 ?
                tr('Екран гасне через час, заданий у налаштуваннях пристрою.', 'Your device controls when the screen turns off.') :
                screenMinutes === -1 ?
                    tr('Екран не гасне, поки застосунок відкритий. Після повернення або нового запуску режим відновиться.', 'The screen stays on while the app is in the foreground. This setting resumes when you return or reopen the app.') :
                    tr('Згортання застосунку або блокування екрана зупинить таймер.', 'Leaving the app or locking the screen will stop the timer.');
            updateRemaining();
        }
        function updateRemaining() {
            const digits = n => String(n).padStart(2, '0');
            $('screenRemaining').textContent = screenMinutes > 0 ? digits(Math.floor(remaining / 60)) + ':' + digits(remaining % 60) : '';
        }
        window.onScreenState = state => {
            if (!state || !screenChoices.some(b => Number(b.dataset.minutes) === state.minutes))
                return;
            const change = screenMinutes !== state.minutes;
            screenMinutes = state.minutes;
            remaining = state.remainingSeconds;
            if (page !== 'keepScreen' || !dialog.open)
                return;
            if (change)
                renderScreen();
            else
                updateRemaining();
        };
        function selectScreen(minutes) {
            if (!dialog.open || page !== 'keepScreen' || prefs.simple)
                return;
            feedback(native('setScreenMinutes', minutes) ? '' : 'Дія доступна у встановленому застосунку.');
        }
        for (const b of screenChoices)
            b.onclick = () => selectScreen(Number(b.dataset.minutes));
        $('screenStop').onclick = () => selectScreen(0);
        function heading() {
            const caption = prefs.simple ? 'Вийти зі спрощеного режиму' : 'Параметри';
            trigger.textContent = t(prefs.simple ? 'Вийти' : caption);
            trigger.setAttribute('aria-label', t(caption));
        }
        function render() {
            dialog.classList.toggle('tileStudio', page === 'panel');
            $('configTitle').textContent = page === 'panel' ? sectionTitle() : page === 'home' ? t('Параметри') : t(sections[page]);
            $('configBack').hidden = page === 'home' || page === 'panel' || prefs.simple;
            for (const name of Object.keys(sectionId))
                $(sectionId[name]).hidden = name !== 'home' && name !== page;
            const ctx = context();
            document.querySelector('[data-config="simple"]').hidden = !prefs.simple && (ctx.demo || !ctx.members.length || bluetooth());
            document.querySelector('[data-config="interval"]').hidden = bluetooth();
            $('configTarget').textContent = ctx.members.map(m => m.name).join(' + ');
            $('configTarget').hidden = page === 'keepScreen' || !ctx.members.length;
            if (page === 'keepScreen')
                renderScreen();
            if (page === 'info')
                renderInfo();
            if (page === 'interval') {
                $('pollSeconds').value = String(seconds());
                duration();
            }
            if (page === 'simple') {
                $('simpleHint').textContent = t(prefs.simple ? 'Введи код, з яким увімкнули спрощений режим.' : 'Введи 5555, щоб увімкнути спрощений режим. Для виходу використай той самий код.');
                $('simpleSubmit').textContent = t(prefs.simple ? 'Вийти' : 'Увімкнути');
            }
            if (page === 'panel') {
                $('configTitle').insertAdjacentHTML('afterbegin', MenuIcons.svg('tiles', 'entryArt'));
                buildPanel();
            }
            if (page === 'energy') {
                renderBatteryReadings();
                try {
                    $('batteryTimeEnabled').checked = (window.TehnikaLook || localStorage).getItem('tehnika-battery-strip-enabled') !== 'false';
                    $('batteryDischargeOffGridOnly').checked = (window.TehnikaLook || localStorage).getItem('tehnika-battery-discharge-offgrid-only') === 'true';
                }
                catch (_a) {
                    $('batteryTimeEnabled').checked = true;
                    $('batteryDischargeOffGridOnly').checked = false;
                }
            }
        }
        function show(name) {
            if (bluetooth() && ['simple', 'interval'].includes(name))
                return;
            if (name === 'simple' && !prefs.simple && (context().demo || !context().members.length))
                return;
            page = prefs.simple ? 'simple' : name;
            scope = keys();
            pending = '';
            feedback();
            $('simplePin').value = '';
            $('simpleSubmit').disabled = false;
            $('configInterval').querySelector('button').disabled = false;
            render();
            open('configurationDialog', false);
            dialog.scrollTop = 0;
            if (!inspection)
                trigger.setAttribute('aria-expanded', 'true');
            (page === 'panel' ? $(tileTab + 'Tab') : page === 'simple' ? $('simplePin') : page === 'home' ? $('configHome').querySelector('button') : $('configBack')).focus({ preventScroll: true });
        }
        function back() {
            if (!dialog.open)
                return false;
            close();
            return true;
        }
        function send(action, method, ...args) {
            pending = action;
            if (!native(method, ...args)) {
                pending = '';
                feedback('Дія доступна у встановленому застосунку.');
                $('simpleSubmit').disabled = false;
                $('configInterval').querySelector('button').disabled = false;
                if ($('tileCount'))
                    $('tileCount').disabled = false;
            }
        }
        function receive(state) {
            if (!state)
                return;
            const previous = prefs.simple;
            prefs = { poll: state.poll || {}, counts: state.counts || {}, simple: state.simple === true };
            if (previous !== prefs.simple) {
                close(false);
                applySimple(prefs.simple);
                if (state.action === 'simple')
                    trigger.focus();
            }
            heading();
            applyTiles();
            if (!dialog.open || !pending || state.action !== pending)
                return;
            pending = '';
            if (state.error) {
                render();
                feedback(state.error === 'pin' ? 'Неправильний код.' : 'Інвертор змінився. Відкрий конфігурацію ще раз.');
                $('simpleSubmit').disabled = false;
                $('configInterval').querySelector('button').disabled = false;
                if (page === 'simple') {
                    $('simplePin').value = '';
                    $('simplePin').focus();
                }
                return;
            }
            if (state.action === 'interval')
                back();
            if (state.action === 'panel') {
                buildPanel();
                $('tileCount').focus();
            }
        }
        function sync() {
            const next = keys();
            if (scope && (scope.poll !== next.poll || scope.tiles !== next.tiles) && (dialog.open || panelPicker)) {
                if (panelPicker)
                    indicators.close(false);
                close(false);
            }
            applyTiles();
            if (dialog.open && page === 'info')
                renderInfo();
        }
        trigger.onclick = () => show('home');
        $('configClose').onclick = () => close();
        $('configBack').onclick = back;
        for (const button of $('configHome').querySelectorAll('[data-config]'))
            button.onclick = () => show(button.dataset.config);
        $('batteryTimeEnabled').onchange = () => {
            try {
                (window.TehnikaLook || localStorage).setItem('tehnika-battery-strip-enabled', String($('batteryTimeEnabled').checked));
            }
            catch (_a) { }
            window.dispatchEvent(new Event('batterytimechange'));
        };
        $('batteryDischargeOffGridOnly').onchange = () => { try {
            (window.TehnikaLook || localStorage).setItem('tehnika-battery-discharge-offgrid-only', String($('batteryDischargeOffGridOnly').checked));
        }
        catch (_a) { } window.dispatchEvent(new Event('batterytimechange')); };
        $('pollSeconds').oninput = duration;
        $('configInterval').onsubmit = e => { e.preventDefault(); if (pending)
            return; $('configInterval').querySelector('button').disabled = true; send('interval', 'setDisplayNumber', 'interval', scope.poll, Number($('pollSeconds').value)); };
        $('configSimple').onsubmit = e => {
            e.preventDefault();
            if (pending)
                return;
            const pin = $('simplePin').value;
            $('simplePin').value = '';
            $('simpleSubmit').disabled = true;
            send('simple', 'setSimpleMode', !prefs.simple, pin);
        };
        return { back, close, receive, sync, updateTiles, seconds, inspect, get inspecting() { return !!inspection && dialog.open; }, get simple() { return prefs.simple; },
            language() { heading(); if (dialog.open)
                render(); } };
    }
    window.InverterConfiguration = { create };
})();
