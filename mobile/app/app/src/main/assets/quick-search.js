/* Add-device flow. Native owns all radio and network leases. Only explicit picks leave the dialog. */
window.QuickSearchUI = function (api) {
    'use strict';
    const $ = key => document.getElementById(key), panel = $('quickPanel'), box = $('connectionDialog');
    const tr = (uk, en) => I18n.language === 'uk' ? uk : en;
    const methods = () => ['SolarMan V5', 'Modbus TCP', 'Bluetooth', tr('Wi-Fi логера', 'Logger Wi-Fi')];
    let id = '', mode = -1, state = null, chosen = 0, connecting = false, error = '', ageTimer = null, stamp = 0;
    const labels = {
        retryIdentify: ['Повторно перевіряю інвертор…', 'Checking the inverter again…'],
        retryRead: ['Повторюю читання показників…', 'Retrying the first reading…'],
        missingSn: ['Логер відповів, потрібен SN', 'Logger responded, SN required'],
        SN_MISSING: ['Порт 8899 відкритий. Вкажи SN логера', 'Port 8899 is open. Enter the logger SN'],
        PASSPORT_CHANGED: ['Паспорт змінився. Повтори пошук', 'Identity changed. Search again'],
        SN_CONFLICT: ['Підказки SN не збігаються. Перевір номер', 'Conflicting serials. Check the logger SN'],
        prepare: ['Перевіряю доступ…', 'Checking access…'], wifi: ['Пошук у Wi-Fi', 'Searching Wi-Fi'], vpn: ['Пошук через VPN', 'Searching via VPN'],
        identity: ['Визначаю пристрій…', 'Identifying device…'], retry: ['Повторна перевірка', 'Checking again'], names: ['Уточнюю назви…', 'Checking names…'],
        firstWalk: ['Шукаю логери у Wi-Fi', 'Checking Wi-Fi loggers'], fast: ['Швидкий пошук', 'Quick search'], deep: ['Поглиблений пошук', 'In-depth search'],
        probe: ['Перевіряю інвертор', 'Checking inverter'], reading: ['Читаю показники', 'Reading measurements'],
        noBle: ['Цей пристрій не підтримує Bluetooth LE', 'This device does not support Bluetooth LE'],
        blePermission: ['Доступ до Bluetooth', 'Bluetooth access'], bleScan: ['Шукаю поруч · 15 с', 'Looking nearby · 15 s'],
        bleCooling: ['Чекаю між читаннями Bluetooth', 'Waiting between Bluetooth reads'],
        bleConnect: ['Підключаю Bluetooth…', 'Connecting via Bluetooth…'], read: ['Отримую дані', 'Reading data'], ap: ['Перевіряю Wi-Fi логера…', 'Checking logger Wi-Fi…'],
        choose: ['Обери свій логер', 'Choose your logger'], serial: ['Вкажи SN з наклейки логера', 'Enter the SN on the logger label'],
        route: ['Не вдалося перевірити локальну мережу', 'Could not check the local network'], noRoute: ['Немає доступного маршруту', 'No available route'],
        vpnLocal: ['Немає маршруту до Wi-Fi. Перевір доступ до локальної мережі у VPN.', 'No Wi-Fi route. Check local network access in your VPN.'],
        lanDenied: ['Доступ до Wi-Fi заблоковано. Перевір дозволи застосунку й налаштування VPN.', 'Wi-Fi access denied. Check app permissions and VPN settings.'],
        vpnPartial: ['VPN перевірено частково', 'VPN search incomplete'], partial: ['Перевірено частину адрес', 'Only some addresses were checked'],
        NOT_RUN: ['Перевірку пропущено', 'Not checked'], CANCELLED: ['Перевірку скасовано', 'Cancelled'], noSerial: ['Вкажи SN логера', 'Enter the logger SN'], noPort: ['Перевір порт', 'Check the port'],
        permission: ['Доступ не надано', 'Permission not granted'], off: ['Увімкни Bluetooth', 'Turn on Bluetooth'], location: ['Увімкни геолокацію для BLE', 'Turn on location for BLE'],
        paused: ['Пошук призупинено', 'Search paused'], skipped: ['Пропущено', 'Skipped'], none: ['Нічого не знайдено', 'Nothing found'],
        TIMEOUT: ['Час очікування минув', 'Timed out'], changed: ['Мережа або пристрій змінилися. Повтори пошук', 'Network or device changed. Search again'],
        profile: ['Через BLE доступні лише однофазні профілі', 'BLE is limited to single-phase profiles'],
        unknown_profile: ['Невідомий профіль', 'Unknown profile'], micro_variant: ['Інша модель мікроінвертора', 'Unsupported microinverter'],
        unknown_GATT: ['Несумісний Bluetooth-логер', 'Incompatible Bluetooth logger'], bleFailed: ['Помилка Bluetooth', 'Bluetooth error'],
        noData: ['Немає вимірів', 'No measurements'], empty: ['Немає вимірів', 'No measurements'], direct: ['Телефон у Wi-Fi логера', 'Using logger Wi-Fi'],
        stopped: ['Пошук зупинено', 'Search stopped'], found: ['Отримано показники', 'Readings received'], cancelled: ['Не перевірено', 'Not checked'],
        PROFILE: ['Уточни профіль', 'Check profile'], SN_MISMATCH: ['SN не збігається', 'SN mismatch'], NO_ROUTE: ['Немає маршруту', 'No route'],
        INVALID_FRAME: ['Не підтверджено протокол', 'Protocol not confirmed'], NO_ID_OR_PORT: ['Потрібен SN або доступний порт', 'SN or open port required']
    };
    const msg = k => tr(...(labels[k] || ['Не вдалося отримати дані', 'No data received']));
    const el = (tag, cls, text) => { const n = document.createElement(tag); if (cls)
        n.className = cls; if (text != null)
        n.textContent = text; return n; };
    const btn = (txt, fun, cls = '') => { const b = el('button', 'qButton ' + cls, txt); b.type = 'button'; b.onclick = fun; return b; };
    const send = (cmd, arg = '') => id && api.run(cmd, id, arg);
    const auto = () => tr('АВТО', 'AUTO');
    const fmt = (n, places = 3) => Number(n).toLocaleString(I18n.locale, { maximumFractionDigits: places });
    function localize() {
        $('quickTitle').textContent = auto();
        $('quickHint').textContent = tr('Знайти інвертор', 'Find inverter');
        $('quickApText').textContent = methods()[3];
        $('quickManual').textContent = tr('Вибрати спосіб вручну', 'Choose a method');
        if (id)
            render();
    }
    function title(r) {
        if (!r.identified)
            return tr('Логер', 'Logger') + ' ' + r.id;
        const name = r.micro ? 'Deye Micro' : 'Deye';
        const power = r.watts > 0 ? ' ' + fmt(r.watts / 1000) + ' ' + tr('кВт', 'kW') : '';
        return name + power + (r.phases === 1 ? tr(' · 1 фаза', ' · 1 phase') : r.phases === 3 ? tr(' · 3 фази', ' · 3 phases') : '');
    }
    function reset(consumed = false) {
        if (id && !consumed)
            send('dismiss');
        clearInterval(ageTimer);
        id = '';
        state = null;
        chosen = 0;
        error = '';
        connecting = false;
        panel.hidden = true;
        panel.replaceChildren();
        box.classList.remove('qActive');
        box.scrollTop = 0;
    }
    function start(which) {
        reset();
        api.prepare();
        id = api.nextId();
        mode = which;
        box.classList.add('qActive');
        panel.hidden = false;
        state = { state: 'running', method: Math.max(0, which), status: 'prepare', steps: [], rows: [] };
        render();
        if (!send('start', mode)) {
            failed(tr('Потрібен застосунок Android', 'Android app required'));
        }
    }
    function failed(text) { error = text || msg('changed'); connecting = false; state = Object.assign(Object.assign({}, state), { state: 'failure', canContinue: false, rows: [], prompt: '' }); render(); }
    function back() {
        if (state === null || state === void 0 ? void 0 : state.view) {
            send('results');
            return;
        }
        reset();
        api.returnHome();
        $('quickAuto').focus({ preventScroll: true });
    }
    function card(r) {
        const route = r.side === 'vpn' ? 'VPN' : r.side === 'wifi' ? 'Wi-Fi' : r.side === 'ap' ? 'AP' : '';
        const b = el(r.ok || r.manualHost || r.profileTarget ? 'button' : 'div', 'qDevice' + (r.ok ? '' : ' qPending'));
        const heading = el('strong', '', title(r));
        b.append(heading);
        if (r.ok) {
            b.type = 'button';
            b.dataset.quickRow = r.id;
            b.disabled = connecting;
            b.setAttribute('aria-pressed', String(r.id === chosen));
            b.onclick = () => { chosen = r.id; render(); };
        }
        const desc = [r.method === 3 && r.target ? methods()[r.target.transport === 'modbus-tcp' ? 1 : 0] : methods()[r.method], route, r.mppts > 0 ? r.mppts + ' MPPT' : ''].filter(Boolean).join(' · ');
        b.append(el('small', '', desc), el('small', 'qHost', r.hint + (r.tail ? ' · SN …' + r.tail : '')));
        if (!r.ok) {
            if (r.profileTarget && r.code === 'PROFILE') {
                b.append(el('small', 'qReason', tr('SN логера отримано · Вибрати профіль ›', 'Logger SN received · Choose profile ›')));
                b.type = 'button';
                b.disabled = connecting;
                b.onclick = () => api.chooseProfile(r, profile => {
                    if (connecting || !(state === null || state === void 0 ? void 0 : state.rows.includes(r)))
                        return;
                    connecting = true;
                    render();
                    api.pick(Object.assign(Object.assign({}, r), { target: Object.assign(Object.assign({}, r.profileTarget), { profile }) }), id);
                });
                return b;
            }
            const info = r.knownTimeout && !r.identified ? tr('SN логера отримано. Інвертор не відповів вчасно. Натисни «Повторити».', 'Logger SN received. Inverter timed out. Tap Retry.') :
                r.identified && r.code !== 'PASSPORT_CHANGED' && r.code !== 'SN_MISMATCH' && r.code !== 'PROFILE' ? tr('Розпізнано без вимірів', 'Identified without readings') : msg(r.code);
            b.append(el('small', 'qReason', info + (r.manualHost ? tr(' · Ввести вручну', ' · Enter manually') : '')));
            if (r.manualHost) {
                b.type = 'button';
                b.disabled = connecting;
                b.onclick = () => { reset(); api.returnHome(true); api.manual(r); };
            }
        }
        else if (r.expected && r.fields < r.expected)
            b.append(el('small', 'qReason', tr('Частина показників', 'Partial data') + ' · ' + r.fields + '/' + r.expected));
        return b;
    }
    function viewer(s) {
        const r = s.rows.find(x => x.id === s.bleId);
        if (!r)
            return;
        const age = el('small', 'qAge');
        function tick() {
            const sec = Math.floor(((s.age || 0) + Math.max(0, performance.now() - stamp)) / 1000);
            age.textContent = (s.stale || sec >= 65 ? tr('Застарілі дані · ', 'Stale data · ') : '') + sec + tr(' с тому', ' s ago');
            age.classList.toggle('qReason', s.stale || sec >= 65);
        }
        tick();
        ageTimer = setInterval(tick, 1000);
        panel.append(el('h3', '', title(r)), el('small', 'qMuted', tr('Bluetooth · Лише перегляд', 'Bluetooth · Read only')), age);
        const grid = el('div', 'qMetrics'), v = s.sample || {};
        const w = tr('Вт', 'W'), volt = tr('В', 'V'), amp = tr('А', 'A'), kwh = tr('кВт·год', 'kWh');
        const fields = r.micro ? [['ac', 'Вихід AC', 'AC output', w], ['dc', 'Панелі', 'PV total', w], ['today', 'За день', 'Today', kwh], ['total', 'Усього', 'Total', kwh], ['gridVoltage', 'Напруга', 'Voltage', volt], ['gridCurrent', 'Струм', 'Current', amp], ['frequency', 'Частота', 'Frequency', tr('Гц', 'Hz')], ['temperature', 'Температура', 'Temperature', '°C']] :
            [['pv', 'Панелі', 'Solar', w], ['load', 'Будинок', 'Load', w], ['grid', 'Мережа', 'Grid', w], ['battery', 'АКБ', 'Battery', w], ['soc', 'Заряд', 'Charge', '%'], ['batteryVoltage', 'Напруга АКБ', 'Battery voltage', volt], ['gridVoltage', 'Напруга мережі', 'Grid voltage', volt], ['gridConnected', 'Стан мережі', 'Grid status', '']];
        if (r.micro)
            for (let n = 1; n <= 4; n++)
                for (const [suffix, unit] of [['', w], ['V', volt], ['A', amp]])
                    fields.push(['pv' + n + suffix, 'PV' + n, 'PV' + n, unit]);
        fields.push(['stateCode', 'Код стану', 'State code', '']);
        for (const [k, uk, en, unit] of fields) {
            const tile = el('div', '');
            const value = v[k];
            tile.append(el('small', '', tr(uk, en)), el('strong', '', !Number.isFinite(value) ? '—' : k === 'gridConnected' ? (value === 1 ? tr('Є', 'On') : tr('Немає', 'Off')) : fmt(value) + ' ' + unit));
            grid.append(tile);
        }
        panel.append(grid);
        if (s.stale || s.refresh)
            panel.append(el('small', 'qMuted', msg(s.status)));
        const refresh = btn(s.refresh ? tr('Оновлюю…', 'Refreshing…') : tr('Оновити', 'Refresh'), () => send('refresh'), 'primary');
        refresh.disabled = s.refresh;
        panel.append(refresh, btn(tr('До результатів', 'Back to results'), back), btn(tr('Звіт', 'Report'), api.report));
    }
    function prompt(s) {
        if (s.prompt === 'wifi') {
            panel.append(el('p', 'qMuted', tr('Вибери в Android мережу AP_… свого логера. Потім повернися в застосунок.', 'Select the AP_… network of your logger in Android, then return to the app.')), btn(tr('Відкрити Wi-Fi', 'Open Wi-Fi'), () => send('settings'), 'primary'), btn(tr('Я вже підключився', 'Already connected'), () => send('check')));
            if (mode < 0)
                panel.append(el('small', 'qMuted', tr('Без вибору за 10 с пошук завершиться.', 'Search ends after 10 s without a choice.')));
        }
        else if (s.prompt === 'serial') {
            const field = el('input');
            field.inputMode = 'numeric';
            field.maxLength = 32;
            field.placeholder = tr('SN або AP_…', 'SN or AP_…');
            field.setAttribute('aria-label', msg('serial'));
            panel.append(field, btn(tr('Перевірити SN', 'Check SN'), () => {
                const v = field.value.trim();
                if (!/^(?:AP_[1-9]\d{7,9}|[1-9]\d{0,9})$/i.test(v) || Number(v.replace(/^AP_/i, '')) > 4294967295) {
                    field.setCustomValidity(tr('Перевір SN логера', 'Check logger SN'));
                    field.reportValidity();
                    return;
                }
                send('serial', v);
            }, 'primary'));
            field.oninput = () => field.setCustomValidity('');
            if (mode < 0)
                panel.append(el('small', 'qMuted', tr('Без номера через 20 с перевіримо Modbus TCP.', 'Without a serial number, Modbus TCP will be tried in 20 s.')));
        }
        else if (s.prompt === 'choose') {
            s.options.forEach((name, i) => panel.append(btn('BLE ' + (i + 1) + ' · ' + name, () => send('choose', i))));
        }
        if (s.prompt || s.method === 2 && s.status !== 'blePermission')
            panel.append(btn(s.prompt === 'serial' ? tr('Спробувати Modbus TCP', 'Try Modbus TCP') : tr('Пропустити', 'Skip'), () => send('skip')));
    }
    function subnet(s) {
        const details = el('details'), field = el('input');
        field.value = s.subnet || '';
        field.placeholder = '192.168.7.0/24';
        field.maxLength = 18;
        field.setAttribute('aria-label', tr('Підмережа VPN', 'VPN subnet'));
        details.append(el('summary', '', tr('Підмережа VPN', 'VPN subnet')), field, btn(tr('Зберегти й повторити пошук', 'Save and search again'), () => {
            const v = field.value.trim(), x = v.split('/'), ip = x[0].split('.'), bits = Number(x[1]);
            const valid = x.length === 2 && /^(2[2-9]|3[0-2])$/.test(x[1]) && ip.length === 4 && ip.every(n => /^(0|[1-9]\d{0,2})$/.test(n) && +n < 256) &&
                (+ip[0] === 10 || +ip[0] === 172 && +ip[1] >= 16 && +ip[1] <= 31 || +ip[0] === 192 && +ip[1] === 168) && ip.reduce((n, w) => n * 256 + (+w), 0) % 2 ** (32 - bits) === 0;
            if (v && !valid) {
                field.setCustomValidity(tr('Вкажи приватну підмережу від /22 до /32', 'Enter a private subnet from /22 to /32'));
                field.reportValidity();
                return;
            }
            send('subnet', v);
            start(0);
        }));
        field.oninput = () => field.setCustomValidity('');
        panel.append(details);
    }
    // Collapse only the two unconfirmed protocol attempts on the same local socket.
    function pendingGroups(rows) {
        const groups = [], seen = new Map();
        for (const r of rows) {
            if (r.ok)
                continue;
            const match = r.manualHost && r.port === 8899 && r.side === 'wifi' && !r.tail && !r.identified && !r.knownTimeout &&
                ((r.method === 0 && r.code === 'SN_MISSING') || (r.method === 1 && r.code === 'INVALID_FRAME'));
            const key = match && r.manualHost;
            if (key && seen.has(key) && !seen.get(key).some(x => x.method === r.method))
                seen.get(key).push(r);
            else {
                const group = [r];
                groups.push(group);
                if (key)
                    seen.set(key, group);
            }
        }
        return groups;
    }
    function pendingCard(group) {
        if (group.length === 1)
            return card(group[0]);
        const node = el('div', 'qDevice qPending');
        node.append(el('strong', '', tr('Одна адреса · дві перевірки', 'One address · two checks')), el('small', 'qHost', group[0].manualHost + ' · 8899 · Wi-Fi'));
        for (const row of group) {
            node.append(el('small', 'qReason', methods()[row.method] + ' · ' + msg(row.code)));
            node.append(btn(tr('Ввести вручну', 'Enter manually') + ' · ' + methods()[row.method], () => {
                if (connecting)
                    return;
                reset();
                api.returnHome(true);
                api.manual(row);
            }));
        }
        return node;
    }
    function render() {
        var _a;
        clearInterval(ageTimer);
        const s = state;
        if (!s)
            return;
        const scroll = box.scrollTop;
        panel.replaceChildren();
        if (s.view) {
            viewer(s);
            return;
        }
        const running = s.state === 'running', good = s.rows.filter(r => r.ok), others = pendingGroups(s.rows);
        const head = el('div', 'qHead');
        head.append(btn('‹ ' + tr('Способи', 'Methods'), back, 'qBack'), el('span', '', mode < 0 ? auto() + ' · ' + (s.method + 1) + '/4' : methods()[mode]));
        panel.append(head);
        if (running) {
            panel.append(el('h3', '', methods()[s.method]), el('div', 'qStep', (s.prompt === 'wifi' ? tr('Пряме підключення', 'Direct connection') : msg(s.status)) + (s.total ? ' · ' + s.count + ' / ' + s.total : s.status === 'bleScan' && s.count ? ' · ' + s.count : '')));
            const p = el('progress');
            if (s.total) {
                p.max = s.total;
                p.value = s.count;
            }
            p.setAttribute('aria-label', methods()[s.method]);
            panel.append(p);
            for (const step of s.steps) {
                if (step.method < s.method && step.result === 'fail')
                    panel.append(el('small', 'qMuted', methods()[step.method] + ' · ' + msg(step.reason)));
            }
            if (s.method === 0 && good.length) {
                for (const r of good) {
                    const live = card(r);
                    live.append(el('small', '', tr('Підключити зараз →', 'Connect now →')));
                    live.onclick = () => { if (!connecting) {
                        connecting = true;
                        render();
                        api.pick(r, id);
                    } };
                    panel.append(live);
                }
            }
            prompt(s);
            panel.append(btn(tr('Зупинити пошук', 'Stop search'), () => send('stop')));
            if (good.length)
                panel.append(el('small', 'qMuted', tr('З показниками · ', 'With readings · ') + good.length));
        }
        else {
            const groups = new Map();
            for (const r of good) {
                if (!groups.has(r.group))
                    groups.set(r.group, []);
                groups.get(r.group).push(r);
            }
            if (!good.some(x => x.id === chosen))
                chosen = ((_a = good[0]) === null || _a === void 0 ? void 0 : _a.id) || 0;
            panel.append(el('h3', '', groups.size ? tr('Знайдено інверторів · ', 'Inverters found · ') + groups.size : s.rows.some(r => r.profileTarget) ? tr('Логер знайдено · Вибери профіль', 'Logger found · Choose profile') : tr('Немає підтверджених інверторів', 'No verified inverters')));
            const notice = error ? '' : s.state === 'stopped' ? s.status : s.issue;
            if (error || notice)
                panel.append(el('p', 'qReason', error || msg(notice)));
            for (const group of groups.values()) {
                const wrap = el('div', 'qGroup');
                if (group.length > 1)
                    wrap.append(el('small', 'qMuted', tr('Один інвертор · вибери підключення', 'Same inverter · choose a connection')));
                group.forEach(r => wrap.append(card(r)));
                panel.append(wrap);
            }
            if (good.length) {
                const current = good.find(r => r.id === chosen);
                const pick = btn(connecting ? tr('Перевіряю підключення…', 'Checking connection…') : current.method === 2 ? tr('Підключити й зберегти', 'Connect and save') : tr('Підключити', 'Connect'), () => {
                    if (current.method === 2) {
                        send('view', String(current.id));
                        return;
                    }
                    connecting = true;
                    render();
                    api.pick(current, id);
                }, 'primary');
                pick.id = 'quickConnect';
                pick.disabled = connecting;
                panel.append(pick);
            }
            if (!connecting) {
                if (s.canDeep)
                    panel.append(btn(tr('Шукати ще · поглиблено', 'Find more · in-depth'), () => send('deeper'), 'qContinue'));
                else if (s.canContinue)
                    panel.append(btn(tr('Продовжити пошук', 'Continue search'), () => send('continue'), 'qContinue'));
                if (others.length) {
                    const details = el('details');
                    details.open = !good.length;
                    details.append(el('summary', '', tr('Потребують перевірки · ', 'Needs checking · ') + others.length));
                    for (const r of others)
                        details.append(pendingCard(r));
                    panel.append(details);
                }
                if (!good.length || s.steps.some(x => x.result !== 'ok')) {
                    for (const step of s.steps) {
                        if (step.method === s.method && step.reason === notice)
                            continue;
                        panel.append(el('small', 'qMuted', methods()[step.method] + ' · ' + msg(step.reason)));
                    }
                }
                if (s.vpn && mode <= 0)
                    subnet(s);
                const actions = el('div', 'qActions');
                actions.append(btn(tr('Повторити', 'Retry'), () => start(mode)), btn(tr('Звіт', 'Report'), api.report));
                panel.append(actions);
            }
        }
        box.scrollTop = scroll;
    }
    window.onQuickSearch = s => {
        if (!id || s.id !== id || !box.open || connecting)
            return;
        if ((state === null || state === void 0 ? void 0 : state.view) !== s.view || (state === null || state === void 0 ? void 0 : state.method) !== s.method || (state === null || state === void 0 ? void 0 : state.state) !== s.state)
            box.scrollTop = 0;
        state = s;
        stamp = performance.now();
        render();
    };
    $('quickAuto').onclick = () => start(-1);
    $('quickBle').onclick = () => start(2);
    $('quickAp').onclick = () => start(3);
    window.addEventListener('languagechange', localize);
    localize();
    return { start, failed, reset, back, active: () => !!id, supported: false };
};
