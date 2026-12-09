/* Public, local monitoring preferences. Android persists them and verifies both PIN transitions. */
(() => {
    'use strict';
    const $ = id => document.getElementById(id), t = (key, args) => I18n.t(key, args);
    const sections = { home: 'Конфігурація', info: 'Інформація', interval: 'Інтервал опитування', simple: 'Спрощений режим', panel: 'Панель керування' };
    const sectionId = { home: 'configHome', info: 'configInfo', interval: 'configInterval', simple: 'configSimple', panel: 'configPanel' };
    const key = c => c ? c.serial + ':' + c.unit : 'default';
    function create({ open, hide, native, indicators, context, applySimple }) {
        const dialog = $('configurationDialog'), trigger = $('configurationButton'), panel = $('configPanel');
        let prefs = { poll: {}, counts: {}, simple: false }, page = 'home', scope = null, pending = '', panelPicker = false;
        function keys() {
            var _a, _b;
            const { members } = context();
            return { tiles: key((_a = members[0]) === null || _a === void 0 ? void 0 : _a.connection), poll: members.length === 2 ? members.map(m => key(m.connection)).sort().join('|') : key((_b = members[0]) === null || _b === void 0 ? void 0 : _b.connection) };
        }
        function seconds() { var _a, _b; return (_b = (_a = prefs.poll[keys().poll]) !== null && _a !== void 0 ? _a : prefs.poll.default) !== null && _b !== void 0 ? _b : 8; }
        function count() { var _a, _b; return (_b = (_a = prefs.counts[keys().tiles]) !== null && _a !== void 0 ? _a : prefs.counts.default) !== null && _b !== void 0 ? _b : 6; }
        function applyTiles() { const n = count(); indicators.setCount(n); $('groupTileSource').hidden = context().members.length !== 2 || n === 0; }
        function feedback(message = '') {
            $('configFeedback').hidden = !message;
            $('configFeedback').textContent = message ? t(message) : '';
        }
        function close(focus = true) {
            $('simplePin').value = '';
            panelPicker = false;
            pending = '';
            hide('configurationDialog');
            trigger.setAttribute('aria-expanded', 'false');
            if (focus)
                trigger.focus({ preventScroll: true });
        }
        function duration() { const value = t('{seconds} с', { seconds: $('pollSeconds').value }); $('pollValue').textContent = value; $('pollSeconds').setAttribute('aria-valuetext', value); }
        function renderInfo() {
            const box = $('configInfo');
            box.replaceChildren();
            const { members, demo } = context();
            if (!members.length) {
                const p = document.createElement('p');
                p.textContent = t(demo ? 'Демонстраційний інвертор' : 'Інвертор не додано');
                box.append(p);
                return;
            }
            for (const { connection: c, sample, name } of members) {
                if (members.length > 1) {
                    const h = document.createElement('h3');
                    h.textContent = name;
                    box.append(h);
                }
                const dl = document.createElement('dl');
                const fields = [['IP-адреса', c.host], ['Порт', c.port], ['Unit ID', c.unit]];
                if (c.transport !== 'modbus-tcp')
                    fields.push(['SN логера', c.serial]);
                fields.push(['SN інвертора', sample === null || sample === void 0 ? void 0 : sample.inverterSerial], ['Профіль інвертора', (sample === null || sample === void 0 ? void 0 : sample.profileLabel) ? t(sample.profileLabel) : c.profile === 'auto' ? t('Авто') : c.profile]);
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
        function buildPanel() {
            panel.replaceChildren();
            const row = document.createElement('div'), label = document.createElement('label'), select = document.createElement('select');
            row.className = 'tile-count-row';
            select.id = 'tileCount';
            label.htmlFor = select.id;
            label.textContent = t('Кількість плиток');
            for (let i = 0; i <= 6; i++) {
                const option = document.createElement('option');
                option.value = String(i);
                option.textContent = String(i);
                select.append(option);
            }
            select.value = String(count());
            select.onchange = () => { select.disabled = true; send('panel', 'setDisplayNumber', 'panel', scope.tiles, Number(select.value)); };
            row.append(label, select);
            panel.append(row);
            for (let i = 0; i < count(); i++) {
                const b = document.createElement('button'), title = document.createElement('span'), name = document.createElement('strong');
                b.type = 'button';
                b.className = 'config-tile';
                b.dataset.slot = i;
                title.textContent = t('Плитка {number}', { number: i + 1 });
                name.textContent = indicators.slotName(i);
                b.append(title, name);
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
                panel.append(b);
            }
        }
        function updateTiles() {
            if (!dialog.open || page !== 'panel')
                return;
            for (const b of panel.querySelectorAll('[data-slot]'))
                b.querySelector('strong').textContent = indicators.slotName(Number(b.dataset.slot));
        }
        function heading() {
            const caption = prefs.simple ? 'Вийти зі спрощеного режиму' : 'Конфігурація';
            trigger.textContent = t(prefs.simple ? 'Вийти' : caption);
            trigger.setAttribute('aria-label', t(caption));
        }
        function render() {
            $('configTitle').textContent = t(sections[page]);
            $('configBack').hidden = page === 'home' || prefs.simple;
            for (const name of Object.keys(sectionId))
                $(sectionId[name]).hidden = name !== page;
            const ctx = context();
            $('configTarget').textContent = ctx.members.map(m => m.name).join(' + ');
            $('configTarget').hidden = !ctx.members.length;
            if (page === 'info')
                renderInfo();
            if (page === 'interval') {
                $('pollSeconds').value = String(seconds());
                duration();
            }
            if (page === 'simple') {
                $('simpleHint').textContent = t(prefs.simple ? 'Введи пароль для виходу зі спрощеного режиму.' : 'Введи пароль, щоб увімкнути спрощений режим.');
                $('simpleSubmit').textContent = t(prefs.simple ? 'Вийти' : 'Увімкнути');
            }
            if (page === 'panel')
                buildPanel();
        }
        function show(name) {
            page = prefs.simple ? 'simple' : name;
            scope = keys();
            pending = '';
            feedback();
            $('simplePin').value = '';
            $('simpleSubmit').disabled = false;
            $('configInterval').querySelector('button').disabled = false;
            render();
            open('configurationDialog', false);
            trigger.setAttribute('aria-expanded', 'true');
            (page === 'simple' ? $('simplePin') : page === 'home' ? $('configHome').querySelector('button') : $('configBack')).focus({ preventScroll: true });
        }
        function back() {
            if (!dialog.open)
                return false;
            if (page === 'home' || prefs.simple)
                close();
            else {
                const from = page;
                show('home');
                $('configHome').querySelector('[data-config="' + from + '"]').focus();
            }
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
                feedback(state.error === 'pin' ? 'Неправильний пароль.' : 'Інвертор змінився. Відкрий конфігурацію ще раз.');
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
        return { back, close, receive, sync, updateTiles, seconds, get simple() { return prefs.simple; },
            language() { heading(); if (dialog.open)
                render(); } };
    }
    window.InverterConfiguration = { create };
})();
