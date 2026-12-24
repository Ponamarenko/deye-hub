var __rest = (this && this.__rest) || function (s, e) {
    var t = {};
    for (var p in s) if (Object.prototype.hasOwnProperty.call(s, p) && e.indexOf(p) < 0)
        t[p] = s[p];
    if (s != null && typeof Object.getOwnPropertySymbols === "function")
        for (var i = 0, p = Object.getOwnPropertySymbols(s); i < p.length; i++) {
            if (e.indexOf(p[i]) < 0 && Object.prototype.propertyIsEnumerable.call(s, p[i]))
                t[p[i]] = s[p[i]];
        }
    return t;
};
(() => {
    'use strict';
    var _b;
    const T = (key, args) => I18n.t(key, args);
    const $ = id => document.getElementById(id), lcd = $('lcd');
    let config = null, pending = null, lastAt = 0, lastMonotonic = 0, connection = 'idle', foreground = true, licensesLoaded = false, awaitingConnection = false, submittedAt = 0, lastSnapshot = null, demo = false, demoAt = 0, demoMonotonic = 0, statusText = 'Додай пристрій для підключення', formText = null, licenceError = false;
    let welcomeReturn = null, viewer = null;
    let search = null, searchSequence = 0, attemptSequence = 0, activeAttempt = '', selection = null, automaticRecovery = null, savedConnections = [];
    const vpnDevices = new Set();
    const ratedKey = c => 'tehnika-nominal:' + c.serial + ':' + c.unit;
    const ratedWatts = new Map();
    // Keep only verified identity details in memory. Opening an info card never starts a session.
    const knownDevices = new Map();
    const miProfile = 'micro-2250-4';
    function isMicroDevice(c) {
        if (!c)
            return false;
        const rec = knownDevices.get(ratedKey(c));
        if (rec)
            return rec.profile === miProfile;
        try {
            return c.profile === miProfile || localStorage.getItem('mi:' + ratedKey(c)) === '1';
        }
        catch (_b) {
            return c.profile === miProfile;
        }
    }
    function rememberDevice({ connection, inverterSerial, profileLabel, nominal, profile, modelInfo }) {
        const k = 'mi:' + ratedKey(connection);
        try {
            const was = localStorage.getItem(k) === '1';
            if (profile === miProfile && !was)
                localStorage.setItem(k, '1');
            if (profile !== miProfile && was)
                localStorage.removeItem(k);
        }
        catch (_b) { }
        knownDevices.set(ratedKey(connection), { connection, inverterSerial, profileLabel, nominal, profile, modelInfo });
    }
    function pickerContext(targets) {
        const members = [];
        for (const target of targets) {
            const i = savedConnections.findIndex(c => sameDevice(c, target));
            if (i < 0)
                return null;
            const c = savedConnections[i], known = knownDevices.get(ratedKey(c));
            const sample = known && sameEndpoint(c, known.connection) ? known : { nominal: savedNominal(c) };
            members.push({ name: deviceName(i), connection: c, sample });
        }
        return { members, demo: false };
    }
    const wideDeviceKey = c => 'tehnika-wide:' + c.serial + ':' + Number(c.unit);
    const wideGroupKey = g => 'tehnika-wide:sum:' + groupKey(g);
    const aliasKey = c => 'tehnika-device-name:' + c.serial + ':' + c.unit;
    let renameTarget = null;
    function aliasOf(c) { try {
        return localStorage.getItem(aliasKey(c)) || '';
    }
    catch (_b) {
        return '';
    } }
    function rememberNominal(c, watts) {
        if (!Number.isFinite(watts) || watts <= 0)
            return false;
        const key = ratedKey(c);
        if (ratedWatts.get(key) === watts)
            return false;
        ratedWatts.set(key, watts);
        try {
            localStorage.setItem(key, String(watts));
        }
        catch (_b) { }
        return true;
    }
    const routeKey = c => JSON.stringify([c.serial, c.unit, c.host, c.port]);
    // Opening the form is read-only. Search and handoff can temporarily take
    // ownership of the connection, but never persist a new selection until accepted.
    let suspendedGroup = null;
    function suspendForConnection() {
        if (!group)
            return;
        suspendedGroup = group;
        leaveGroup(true);
    }
    function resumeSelection(wasBusy = true) {
        if (demo || group)
            return;
        const prior = suspendedGroup;
        suspendedGroup = null;
        if (prior && groups.includes(prior) && prior.members.every(m => savedConnections.some(c => sameDevice(c, m)))) {
            selectGroup(prior);
            return;
        }
        native('resumeMonitoring', '');
        if (wasBusy)
            resumeStatus();
    }
    let savedAttempt = false, manualAttempt = false, returnToSaved = false, deleteTarget = null, deleting = false, deleteError = '';
    let groups = [], group = null, restoreGroup = '', groupToken = '', groupSeq = Date.now(), groupCycle = [-1, -1], groupLatest = [null, null], groupIssue = ['', ''], groupTotal = null;
    let secondLcd = null, secondExtras = null;
    let sumContextReady = false;
    const groupStore = 'tehnika-groups-v1';
    try {
        const state = JSON.parse(localStorage.getItem(groupStore) || '{}');
        if (Array.isArray(state.groups))
            groups = state.groups.filter(g => g && ['sum', 'separate'].includes(g.mode) && Array.isArray(g.members) && g.members.length === 2 && g.members.every(m => m && typeof m.serial === 'string' && Number.isInteger(m.unit)));
        restoreGroup = state.active || '';
    }
    catch (_c) { }
    const TCP = 'modbus-tcp', TCP_PORT = 8899, TCP_UNIT = 1;
    let simpleMode = false, homeNavigation = null;
    let connectionMode = 'v5', actionTarget = null, profileTarget = null, profileReason = '', tcpText = '';
    const isBle = c => (c === null || c === void 0 ? void 0 : c.transport) === 'ble';
    const groupable = () => savedConnections.filter(c => !isBle(c) && !isMicroDevice(c));
    const isTcp = c => (c === null || c === void 0 ? void 0 : c.transport) === TCP;
    const tcpToken = (host, port) => 'tcp:' + host + ':' + port;
    const sameDevice = (a, b) => !!a && !!b && String(a.serial) === String(b.serial) && Number(a.unit) === Number(b.unit);
    const sameEndpoint = (a, b) => sameDevice(a, b) && ['host', 'port', 'profile'].every(key => String(a[key]) === String(b[key]));
    const native = (name, ...args) => { if (window.Native && typeof Native[name] === 'function') {
        Native[name](...args);
        return true;
    } return false; };
    const openedDialogs = [];
    function open(id, focus = true) { var _b; if (simpleMode && !['configurationDialog', 'permissionDialog', 'wifiOffDialog'].includes(id))
        return; const d = $(id); if (d.open)
        return; openedDialogs.push(id); if (typeof d.showModal === 'function')
        d.showModal();
    else {
        d.setAttribute('open', '');
        $('shade').hidden = false;
    } if (focus)
        (_b = d.querySelector('input,button,select')) === null || _b === void 0 ? void 0 : _b.focus(); }
    function hideDialog(id) { const d = $(id); if (!d.open)
        return; const i = openedDialogs.lastIndexOf(id); if (i !== -1)
        openedDialogs.splice(i, 1); if (typeof d.close === 'function')
        d.close();
    else {
        d.removeAttribute('open');
        $('shade').hidden = !document.querySelector('dialog[open]');
    } }
    function moreButton(className) {
        const button = $('moreButton').content.firstElementChild.cloneNode(true);
        button.classList.add(className);
        return button;
    }
    // Match the reference to the origin of this reading, including a selected
    // member for grid/load and the existing №1 fallback for uncombined values.
    function tileReference(c, profile, id) {
        const phaseCount = p => (p === null || p === void 0 ? void 0 : p.startsWith('p3-')) ? 3 : (p === null || p === void 0 ? void 0 : p.startsWith('p1-')) ? 1 : 0;
        const ref = (watts, p, group = false) => {
            const phases = phaseCount(p);
            return { watts, phaseWatts: phases && watts > 0 ? watts / phases : 0, group };
        };
        if (!summing())
            return ref(c ? savedNominal(c) : 0, profile);
        const pair = groupTotal === null || groupTotal === void 0 ? void 0 : groupTotal.pair;
        if (!pair)
            return ref(0, null, true);
        const idx = metricRule(id) === 'first' ? 0 : sourceFor(metricSource(id));
        if (idx >= 0)
            return ref(pair[idx].nominal, pair[idx].profile, true);
        const both = phaseCount(pair[0].profile) === phaseCount(pair[1].profile);
        return ref(groupTotal.nominal, both ? pair[0].profile : null, true);
    }
    const indicators = IndicatorTiles.create({ reference: tileReference, open, hide: hideDialog, native, moreButton, deviceName: () => group ? groupMemberName(group.members[0]) : $('device').textContent });
    let systemFontPercent = 100;
    function showFontPercent(percent) {
        document.documentElement.toggleAttribute('data-large-text', percent >= 145);
        $('fontCurrent').textContent = percent + '%';
        $('fontSlider').value = percent;
        $('fontSlider').setAttribute('aria-valuetext', percent + '%');
        // WebView scales text only. Reserve additional room for larger glyphs in the two shelves.
        document.documentElement.style.setProperty('--reading-height', Math.max(60, Math.ceil(60 * percent / 100)) + 'px');
    }
    window.onAppFontSize = info => {
        systemFontPercent = info.system;
        showFontPercent(info.custom || systemFontPercent);
    };
    $('fontSlider').oninput = () => {
        const percent = Number($('fontSlider').value);
        showFontPercent(percent);
        native('setAppFontSize', percent);
    };
    $('fontReset').onclick = () => {
        showFontPercent(systemFontPercent);
        native('setAppFontSize', 0);
    };
    const settings = SettingsReader.create({ lcd, native, sameEndpoint, getSample: () => lastSnapshot });
    const tou = TehnikaTou.attach({ lcd, context: displayContext, reader: settings });
    const station = StationDetails.create({ native, sameEndpoint, lcd, staleMillis: () => staleSeconds() * 1000 });
    const batteryStrip = BatteryStrip.create(document.getElementById('batteryStrip'));
    lcd.addEventListener('stripstylechange', event => batteryStrip.setDesign(event.detail));
    const extras = EnergyExtras.create({ lcd, staleMillis: () => Math.max(30000, configuration.seconds() * 2000 + 10000), onTime: result => { indicators.batteryTime(result); batteryStrip.update(result); }, onPort: () => { if (!simpleMode && !group && !demo)
            station.show('port', lastSnapshot, false, false); } });
    // Keep tile choices intact while suspending optional reads.
    function createTileFold() {
        const button = $('tilesToggle'), band = $('tileBand'), body = $('tileBlocks');
        const caption = button.querySelector('.foldCaption');
        const key = 'tehnika-tiles-collapsed';
        let collapsed = false, regular = 0, wide = 0, rendered = '';
        try {
            collapsed = (window.TehnikaLook || localStorage).getItem(key) === 'true';
        }
        catch (_b) { }
        button.querySelector('.foldGlyph').insertAdjacentHTML('afterbegin', MenuIcons.svg('tiles', 'foldIcon'));
        function render() {
            const available = !simpleMode && !!(config || group || demo) && regular + wide > 0;
            const state = [available, collapsed, regular > 0, I18n.language].join('/');
            if (rendered === state)
                return;
            rendered = state;
            const uk = I18n.language === 'uk';
            const action = collapsed ? (uk ? 'Розгорнути всі плитки' : 'Expand all tiles') : (uk ? 'Згорнути всі плитки' : 'Collapse all tiles');
            caption.textContent = uk ? 'Плитки' : 'Tiles';
            button.title = action;
            button.setAttribute('aria-label', action);
            button.setAttribute('aria-expanded', String(!collapsed));
            button.hidden = !available;
            band.classList.toggle('hasTiles', available);
            body.classList.toggle('noRegular', regular === 0);
            body.hidden = !available || collapsed;
        }
        button.onclick = () => {
            if (button.hidden || simpleMode)
                return;
            collapsed = !collapsed;
            try {
                if (!demo)
                    (window.TehnikaLook || localStorage).setItem(key, String(collapsed));
            }
            catch (_b) { }
            render();
            if (!collapsed && typeof body.animate === 'function' &&
                !(window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches)) {
                body.animate([{ opacity: 0, transform: 'translateY(-4px)' }, { opacity: 1, transform: 'translateY(0)' }], { duration: 155, easing: 'ease-out' });
            }
        };
        window.addEventListener('languagechange', render);
        return {
            restore() { try {
                collapsed = (window.TehnikaLook || localStorage).getItem(key) === 'true';
            }
            catch (_b) { } render(); },
            regular(n) { regular = n; render(); },
            wide(n) { wide = n; render(); }
        };
    }
    const tileFold = createTileFold();
    // Store only the choice, never measurements. A logger can serve multiple Modbus units.
    const readingKey = c => 'tehnika-battery-reading:' + c.serial + ':' + Number(c.unit);
    const readingModes = new Map([['auto', 'Автоматично'], ['soc', 'Заряд (%)'], ['voltage', 'Напруга (В)'], ['both', 'Заряд + напруга']]);
    const readingPrefs = new Map();
    function readingChoice(key) {
        if (!readingPrefs.has(key)) {
            let saved;
            if (key !== 'demo')
                try {
                    saved = localStorage.getItem(key);
                }
                catch (_b) { }
            readingPrefs.set(key, readingModes.has(saved) ? saved : 'auto');
        }
        return readingPrefs.get(key);
    }
    function readingTargets() {
        if (demo)
            return [{ card: lcd, key: 'demo' }];
        if ((group === null || group === void 0 ? void 0 : group.mode) === 'sum')
            return [];
        const devices = group ? group.members : config ? [config] : [];
        return devices.map((c, i) => ({ card: i ? secondLcd : lcd, key: readingKey(c) }));
    }
    function syncBatteryReadings() {
        const targets = readingTargets();
        for (const card of [lcd, secondLcd]) {
            if (!card)
                continue;
            const target = targets.find(t => t.card === card);
            const choice = target ? readingChoice(target.key) : null;
            card.setBatteryReading(choice, choice ? T(readingModes.get(choice)) : '');
        }
    }
    // One unobtrusive hint per local installation. Demo and missing data never consume it.
    const batteryTipKey = 'tehnika-battery-tap-seen-v1';
    let batteryTipSeen = false, batteryTipCard = null;
    try {
        batteryTipSeen = localStorage.getItem(batteryTipKey) === '1';
    }
    catch (_e) { }
    function markBatteryTipSeen() {
        if (batteryTipSeen)
            return;
        batteryTipSeen = true;
        try {
            localStorage.setItem(batteryTipKey, '1');
        }
        catch (_b) { }
    }
    function hideBatteryTip() {
        const tip = batteryTipCard === null || batteryTipCard === void 0 ? void 0 : batteryTipCard.shadowRoot.querySelector('.lcd-toast[data-tip]');
        if (tip)
            tip.hidden = true;
        batteryTipCard = null;
    }
    function offerBatteryTip() {
        var _b;
        if (lcd.microSample)
            return;
        if (batteryTipSeen || !foreground || document.hidden || demo || simpleMode || awaitingConnection || wifiOff ||
            $('mainPanel').hidden || document.querySelector('dialog[open]') || (!group && connection !== 'connected'))
            return;
        for (const { card, key } of readingTargets()) {
            if (!card || !card.menu.hidden || !card.popup.hidden || card.hasAttribute('data-direct-stale') ||
                card.hasAttribute('data-direct-paused') || card.screen.hasAttribute('hidden') ||
                !['soc', 'voltage', 'lithium'].includes((_b = card.batteryDisplay) === null || _b === void 0 ? void 0 : _b.mode))
                continue;
            const digits = card.shadowRoot.querySelector('[data-battery-reading][role=button] [data-soc]');
            if (!digits || !/[0-9]/.test(digits.textContent))
                continue;
            const box = digits.getBoundingClientRect();
            if (!box.width || !box.height || box.top < 0 || box.bottom > innerHeight || box.left < 0 || box.right > innerWidth)
                continue;
            if (readingChoice(key) === 'auto') {
                batteryTipCard = card;
                card.notice(T('Торкнися цифр над АКБ, щоб змінити показник.'), true);
            }
            markBatteryTipSeen();
            return;
        }
    }
    document.addEventListener('pointerdown', hideBatteryTip, true);
    document.addEventListener('keydown', hideBatteryTip, true);
    window.addEventListener('languagechange', hideBatteryTip);
    function chooseReading({ card, key }, choice) {
        if (simpleMode || !readingModes.has(choice) || !readingTargets().some(t => t.card === card && t.key === key))
            return;
        if (!demo) {
            hideBatteryTip();
            markBatteryTipSeen();
        }
        readingPrefs.set(key, choice);
        homeWidget.schedule();
        if (key !== 'demo')
            try {
                localStorage.setItem(key, choice);
            }
            catch (_b) { }
        syncBatteryReadings();
    }
    document.addEventListener('cyclebatteryreading', event => {
        const target = readingTargets().find(t => t.card === event.target);
        if (!target || simpleMode)
            return;
        const modes = [...readingModes.keys()], next = modes[(modes.indexOf(readingChoice(target.key)) + 1) % modes.length];
        chooseReading(target, next);
        target.card.notice(T(readingModes.get(next)));
    });
    function renderBatteryReadings() {
        const targets = readingTargets(), members = displayContext().members;
        $('batteryReadings').hidden = !targets.length && !group;
        $('batteryReadingHint').textContent = T((group === null || group === void 0 ? void 0 : group.mode) === 'sum' ?
            'У режимі «Сума» показуємо середній заряд, якщо обидва інвертори передають доступний SOC.' :
            'Торкнися цифр над АКБ, щоб змінити показник.') + ' ' + T('Відсоток заряду (SOC) передає інвертор. Без зв’язку з BMS це може бути його оцінка. Застосунок не розраховує заряд за напругою.');
        $('batteryChoices').replaceChildren();
        targets.forEach((target, index) => {
            const field = document.createElement('fieldset'), grid = document.createElement('div');
            if (targets.length > 1) {
                const legend = document.createElement('legend');
                legend.textContent = (index + 1) + '. ' + members[index].name;
                field.append(legend);
            }
            else
                field.setAttribute('aria-label', T('Показник на картці'));
            grid.className = 'reading-grid';
            const update = () => { for (const b of grid.children)
                b.setAttribute('aria-pressed', String(b.dataset.reading === readingChoice(target.key))); };
            for (const [mode, title] of readingModes) {
                const button = document.createElement('button');
                button.type = 'button';
                button.dataset.reading = mode;
                button.textContent = T(title);
                button.onclick = () => { chooseReading(target, mode); update(); };
                grid.append(button);
            }
            update();
            field.append(grid);
            $('batteryChoices').append(field);
        });
    }
    const configuration = InverterConfiguration.create({ open, hide: hideDialog, native, indicators, context: displayContext, applySimple, onTileCount: tileFold.regular, renderBatteryReadings });
    function displayContext() {
        const members = demo ? [] : group ? group.members : config ? [config] : [];
        return { demo, members: members.map((entry, index) => {
                const full = savedConnections.find(c => sameDevice(c, entry)) || entry;
                const sample = group ? groupLatest[index] : sameEndpoint(lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.connection, full) ? lastSnapshot : null;
                const order = savedConnections.findIndex(c => sameDevice(c, full));
                return { connection: full, sample, name: order >= 0 ? deviceName(order) : full.host };
            }) };
    }
    function applySimple(enabled) {
        simpleMode = enabled;
        syncPassport();
        homeNavigation === null || homeNavigation === void 0 ? void 0 : homeNavigation.setSimple(enabled);
        const dock = document.querySelector(enabled ? '.brand' : '.tabs'), button = $('configurationButton');
        if (button.parentElement !== dock)
            dock.append(button);
        document.body.classList.toggle('simple-mode', enabled);
        if (enabled) {
            if (awaitingConnection) {
                clearAttempt();
                renderSaved();
                resumeStatus();
            }
            station.close();
            settings.close();
            lcd.closeAppearance(false);
            lcd.back();
            for (const d of document.querySelectorAll('dialog[open]'))
                hideDialog(d.id);
            tab('main');
        }
        for (const card of [lcd, secondLcd].filter(Boolean))
            lockCard(card, enabled);
        $('simpleReconnect').hidden = !enabled;
        $('simpleReconnect').disabled = (!config && !group) || demo;
    }
    function lockCard(card, locked) {
        // Keep live readings accessible to screen readers while disabling the dashboard controls.
        card.toggleAttribute('data-locked', locked);
        card.renderBatteryDisplay();
        for (const button of card.shadowRoot.querySelectorAll('[data-gauge],[data-gear],[data-open-appearance]')) {
            button.setAttribute('tabindex', locked ? '-1' : '0');
        }
    }
    $('simpleReconnect').onclick = () => { if (simpleMode && native('repairSimpleConnection'))
        resumeStatus(); };
    window.onDisplayPreferences = configuration.receive;
    function delayedSeconds() { return !demo && !group && isBle(config) ? 40 : Math.max(30, configuration.seconds() + 10); }
    // Display-only cache. Never feed retained readings back into ETA, TOU or settings.
    let tileEvent = null, periods = new Map();
    let lastGeneration = -1, lastSequence = -1, lastNativeElapsed = null, resumedElapsed = 0;
    // Only legacy preview bridges lack Android elapsedRealtime. Their wall-time
    // fallback still detects sleep if the browser clock was suspended.
    const sampleAgeMs = () => Math.max(0, performance.now() - lastMonotonic, lastGeneration < 0 ? Date.now() - lastAt : 0);
    // Home-screen widgets mirror the accepted dashboard source. No device identifiers,
    // raw sensor map or demo frames leave this WebView through the widget bridge.
    const homeWidget = (() => {
        let enabled = false, accepted = null, awaitingSave = null, pendingTimer = null, lastSent = null, groupBinding = null;
        function send(raw) {
            if (!enabled || lastSent === raw)
                return;
            try {
                if (native('widgetSnapshot', raw))
                    lastSent = raw;
            }
            catch ( /* Widgets cannot interrupt monitoring. */_b) { /* Widgets cannot interrupt monitoring. */ }
        }
        function reset(clear = false) {
            clearTimeout(pendingTimer);
            pendingTimer = null;
            accepted = null;
            awaitingSave = null;
            if (clear) {
                groupBinding = null;
                send('');
            }
        }
        function selectGroupSource() {
            // editGroup mutates the existing object. Snapshot the ordered endpoints and
            // actual source choices so retry and leaving demo keep the last good reading.
            const sum = summing(), grid = sum ? sourceFor('grid') : -1, load = sum ? sourceFor('load') : -1;
            const members = [memberConnection(0), memberConnection(1)], old = groupBinding;
            const same = old && old.sum === sum && old.grid === grid && old.load === load &&
                members.every((m, i) => sameEndpoint(m, old.members[i]));
            reset(!same);
            groupBinding = { sum, grid, load, members };
        }
        function publish() {
            pendingTimer = null;
            if (!enabled || !foreground || demo || awaitingConnection || suspendedGroup || !accepted)
                return;
            const sum = summing(), sample = group ? (sum ? groupTotal : groupLatest[0]) : lastSnapshot;
            if ((sample === null || sample === void 0 ? void 0 : sample.profile) === miProfile || sample !== accepted || !Number.isFinite(sample.at) || sample.at <= 0 || sample.at > Date.now() + 2000)
                return;
            if (group) {
                if (groupAge(sample) >= staleSeconds())
                    return;
                const pair = sum ? sample.pair : [sample];
                if (!pair.every((x, i) => sameEndpoint(x.connection, memberConnection(i)) && x.groupId === groupToken &&
                    (!sum || x.inCycle && x.cycle === sample.cycle)))
                    return;
            }
            else if (!sameEndpoint(config, sample.connection) || !savedConnections.some(c => sameEndpoint(c, config)) ||
                sampleAgeMs() >= staleSeconds() * 1000)
                return;
            const v = sample.values, display = lcd.batteryDisplay, mode = display === null || display === void 0 ? void 0 : display.mode;
            const num = x => Number.isFinite(x) ? x : null;
            const soc = sum ? ((display === null || display === void 0 ? void 0 : display.aggregate) ? display.soc : null) : v.soc;
            const choice = sum ? 'auto' : lcd.readingChoice || 'auto';
            const active = ['soc', 'lithium', 'voltage'].includes(mode);
            const allowSoc = active && (mode !== 'voltage' || choice === 'soc' || choice === 'both');
            let level = allowSoc && Number.isFinite(soc) && soc >= 0 && soc <= 100 ? soc : null;
            const voltage = active && !sum && (choice === 'voltage' || (choice === 'auto' ? mode === 'voltage' : level === null));
            if (voltage) {
                const volts = display.voltage;
                level = Number.isFinite(volts) && volts > 0 && Math.round(volts * 100) !== 65535 && Math.round(volts * 10) !== 65535 ? volts : null;
            }
            send(JSON.stringify(Object.assign(Object.assign({ uk: I18n.language === 'uk', at: sample.at, watts: sample.nominal > 0 ? num(sample.nominal) : null, group: sum ? 'sum' : group ? 'first' : 'single', pv: num(v.pv), grid: num(v.grid), load: num(v.load) }, (sum ? { gridSource: sourceFor('grid'), loadSource: sourceFor('load') } : {})), { battery: mode === 'none' ? null : num(v.battery), level, voltage, choice, connected: [0, 1].includes(v.gridConnected) ? v.gridConnected : null })));
        }
        function schedule() {
            // Coalesce the main sample with early battery-mode and voltage callbacks.
            if (enabled && accepted && foreground && !demo && pendingTimer === null)
                pendingTimer = setTimeout(publish, 100);
        }
        window.onWidgetEnabled = value => {
            if (enabled !== (value === true))
                lastSent = null;
            enabled = value === true;
            schedule();
        };
        lcd.addEventListener('batterydisplaychange', schedule);
        window.addEventListener('languagechange', schedule);
        return { schedule, reset, selectGroupSource,
            accept(sample) { awaitingSave = null; accepted = sample; schedule(); },
            waitForSave(sample) { reset(); awaitingSave = sample; },
            saved() {
                if (!awaitingSave || group || awaitingSave !== lastSnapshot || !savedConnections.some(c => sameEndpoint(c, awaitingSave.connection)))
                    return;
                send('');
                this.accept(awaitingSave);
            }
        };
    })();
    const sameDayReading = (id, at, now) => !/^(?:today_|generator_energy_today)/.test(id) || new Date(at).toDateString() === new Date(now).toDateString();
    let pinCommit = null, appliedRecovery = null;
    function acceptSample(data, validateOnly = false) {
        // Current Android bridge uses monotonic generation + sequence, not an editable calendar.
        if (!Number.isFinite(data.at) || data.at <= 0 || !data.values)
            return false;
        const ordered = data.generation != null || data.sequence != null;
        const wall = Date.now(), mono = performance.now();
        const clockChanged = !!lastAt && Math.abs(wall - lastAt - sampleAgeMs()) > 2000;
        let age;
        if (ordered) {
            if (!Number.isSafeInteger(data.generation) || data.generation < 0 || !Number.isSafeInteger(data.sequence) || data.sequence <= 0 ||
                data.generation < lastGeneration || data.generation === lastGeneration && data.sequence <= lastSequence)
                return false;
            age = data.ageMs;
            if (!Number.isFinite(age) || age < 0)
                return false;
            // An old frame can already be queued in WebView when the CPU goes to sleep.
            // Its Android age at enqueue time alone cannot establish freshness after wake.
            if (Number.isFinite(data.elapsedMs))
                age = Math.max(age, resumedElapsed - data.elapsedMs);
            if (age >= staleSeconds() * 1000)
                return false;
            if (!validateOnly) {
                lastGeneration = data.generation;
                lastSequence = data.sequence;
            }
        }
        else {
            // Old test/preview bridges do not supply the pair. Never mix them with native frames.
            if (lastGeneration >= 0 || data.at > wall + 2000 || (!clockChanged && data.at < (awaitingConnection ? submittedAt : lastAt)))
                return false;
            age = Math.max(0, wall - data.at);
            if (age >= staleSeconds() * 1000)
                return false;
        }
        if (validateOnly)
            return true;
        if (clockChanged)
            tileEvent = null;
        lastNativeElapsed = Number.isFinite(data.elapsedMs) ? data.elapsedMs : null;
        lastAt = data.at;
        lastMonotonic = mono - age;
        return true;
    }
    function tileSnapshot(e) {
        var _b, _c, _e;
        if (!e || demo || !sameEndpoint(e.connection, group ? memberConnection(0) : config))
            return e;
        const active = group ? groupLatest[0] : lastSnapshot;
        if ((active === null || active === void 0 ? void 0 : active.profile) && active.profile !== e.profile)
            return e;
        if (!tileEvent || !sameEndpoint(tileEvent.connection, e.connection) || tileEvent.profile !== e.profile) {
            periods.clear();
            tileEvent = null;
        }
        if (e.catalog)
            periods = new Map(e.catalog.map(x => [x.id, x.period]));
        const now = Date.now(), values = Object.assign({}, e.values);
        for (const [id, old] of Object.entries(isBle(e.connection) ? {} : (tileEvent === null || tileEvent === void 0 ? void 0 : tileEvent.values) || {})) {
            if (!/(?:^|_)(?:power|voltage|current|temperature|frequency)_sensor$|^(?:today_|total_|month_)/.test(id))
                continue;
            if (id === 'load_l1_current_sensor' && ((_b = e.profile) === null || _b === void 0 ? void 0 : _b.startsWith('p1')))
                continue;
            if (/^(?:external_|internal_|pv[1-8]?_power_sensor|(?:grid|load_ups)_l[123]_power_sensor|output_l[123]_current_sensor)/.test(id) && !(id in values))
                continue;
            if (!(id in values) || ((_c = values[id]) === null || _c === void 0 ? void 0 : _c.at) < old.at)
                values[id] = old;
        }
        const poll = configuration.seconds() * 1000;
        for (const [id, x] of Object.entries(values)) {
            const age = Number.isFinite(x === null || x === void 0 ? void 0 : x.sampleMono) ? performance.now() - x.sampleMono : now - (x === null || x === void 0 ? void 0 : x.at), period = (_e = periods.get(id)) !== null && _e !== void 0 ? _e : (id.startsWith('today_') ? 60000 : 0);
            const due = Math.max(poll, Math.ceil(period / poll) * poll), ttl = Math.max(staleSeconds() * 1000, due * 2 + 10000);
            if (!Number.isFinite(age) || age < -2000 || age >= ttl || !sameDayReading(id, x.at, now)) {
                delete values[id];
                continue;
            }
            const delay = due + Math.max(3000, poll / 2);
            values[id] = Object.assign(Object.assign({}, x), { expires: x.at + ttl, delayAt: x.at + delay });
            if (!group && lastGeneration >= 0) {
                const sampleMono = Number.isFinite(x.sampleMono) ? x.sampleMono : performance.now() - Math.max(0, age);
                Object.assign(values[id], { sampleMono, expiresMono: sampleMono + ttl, delayMono: sampleMono + delay });
            }
        }
        tileEvent = Object.assign(Object.assign({}, e), { values });
        return tileEvent;
    }
    function staleSeconds() { return !demo && !group && isBle(config) ? 70 : Math.max(60, configuration.seconds() * 2 + 10); }
    lcd.addEventListener('station', e => {
        if (!simpleMode && !group)
            station.show(e.detail.source, demo ? { values: lcd.data, mppts: 2 } : lastSnapshot, demo, e.detail.keyboard);
    });
    lcd.addEventListener('readsettings', e => { if (!simpleMode)
        settings.show(e.detail); });
    window.onIndicators = e => {
        var _b, _c, _e;
        if ((e === null || e === void 0 ? void 0 : e.pinAttempt) || (pinCommit && sameEndpoint(e === null || e === void 0 ? void 0 : e.connection, pending))) {
            if (pinCommit && pinCommit.attempt === activeAttempt && (!e.pinAttempt || e.pinAttempt === activeAttempt) &&
                sameEndpoint(e.connection, pending) && e.profile === pinCommit.data.profile) {
                // The first packet can own the catalogue while a later packet has newer values.
                pinCommit.tiles = Object.assign(Object.assign({}, e), { catalog: e.catalog || ((_b = pinCommit.tiles) === null || _b === void 0 ? void 0 : _b.catalog) });
            }
            return;
        }
        if (!foreground || demo || !group && (e === null || e === void 0 ? void 0 : e.groupId))
            return;
        if (group) {
            if (!foreground || (e === null || e === void 0 ? void 0 : e.groupId) !== groupToken || e.cycle !== ((_c = groupLatest[0]) === null || _c === void 0 ? void 0 : _c.cycle) || !sameEndpoint(memberConnection(0), e.connection) || e.profile !== ((_e = groupLatest[0]) === null || _e === void 0 ? void 0 : _e.profile))
                return;
            if (summing()) {
                if (e.catalog)
                    periods = new Map(e.catalog.map(x => [x.id, x.period]));
                groupMeta = { connection: e.connection, profile: e.profile, slots: e.slots, catalog: e.catalog };
                paintGroupTiles();
                // Subsequent refreshes carry only readings. Never restore slots over a newer binding.
                groupMeta = { connection: e.connection, profile: e.profile };
                return;
            }
        }
        if (!group)
            extras.receive(e);
        const snapshot = tileSnapshot(e);
        indicators.snapshot(snapshot);
        configuration.updateTiles();
        if (!group) {
            station.snapshot(e, config, lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.profile);
            settings.snapshot(e);
            tou.contextChanged();
        }
        if (snapshot === tileEvent) {
            syncGridNotice();
            return snapshot;
        }
    };
    window.onIndicatorBindings = e => { indicators.bindings(e); configuration.updateTiles(); };
    window.onIndicatorPreview = e => { if (!demo && !group)
        extras.receive(e, true); indicators.preview(e); station.preview(e); if (!demo)
        settings.preview(e); };
    function clearAttempt() { pinCommit = null; if (awaitingConnection && wifiOff)
        clearWifiOff(); automaticRecovery = null; activeAttempt = ''; awaitingConnection = false; pending = null; savedAttempt = false; manualAttempt = false; }
    function idleText() { return savedConnections.length ? 'Обери збережений інвертор' : 'Додай пристрій для підключення'; }
    function resumeStatus() { clearFailure(); status(config ? 'connecting' : 'idle', config ? 'Відновлюю підключення…' : idleText(), false); }
    function cancelAttempt() {
        if (!awaitingConnection)
            return;
        clearAttempt();
        if (!suspendedGroup || !$('connectionDialog').open)
            resumeSelection();
        renderSaved();
    }
    function close(id) {
        var _b;
        if (!$(id).open)
            return;
        if (id === 'indicatorDialog') {
            indicators.close();
            return;
        }
        if (id === 'profileDialog') {
            const failed = !!profileReason;
            profileTarget = null;
            profileReason = '';
            hideDialog(id);
            if (failed)
                cancelAttempt();
            return;
        }
        if (id === 'renameDialog') {
            renameTarget = null;
            hideDialog(id);
            return;
        }
        if (id === 'deviceActionsDialog') {
            actionTarget = null;
            hideDialog(id);
            return;
        }
        if (id === 'deleteDeviceDialog') {
            if (deleting)
                return;
            const target = deleteTarget;
            deleteTarget = null;
            deleteError = '';
            hideDialog(id);
            (_b = [...$('savedPick').querySelectorAll('.entry-more')].find(b => sameDevice(b.dataset, target))) === null || _b === void 0 ? void 0 : _b.focus();
            return;
        }
        if (id === 'connectionDialog') {
            const hadQuick = quick.active();
            quick.reset();
            const wasBusy = hadQuick || awaitingConnection || !!search, back = returnToSaved;
            returnToSaved = false;
            cancelDiscovery();
            search = null;
            selection = null;
            clearAttempt();
            hideDialog(id);
            if (!demo) {
                resumeSelection(wasBusy);
                if (back)
                    $('manageSaved').click();
            }
            renderSaved();
            return;
        }
        if (id === 'savedDialog' && $(id).dataset.origin === 'menu')
            cancelAttempt();
        if (id === 'groupDialog')
            previousGroupStep = null;
        hideDialog(id);
    }
    function tab(name, restore = false) {
        if (simpleMode && name !== 'main')
            return;
        const showMain = name === 'main';
        $('paramsPanel').hidden = name !== 'params';
        $('configurationButton').setAttribute('aria-current', name === 'params' ? 'page' : 'false');
        document.querySelector('.app-scroll').scrollTop = 0;
        $('device').hidden = !showMain;
        if (!showMain) {
            station.close();
            settings.close();
            tou.close();
        }
        if (secondLcd)
            secondLcd.setPaused(!foreground || !showMain || !group || group.mode !== 'separate');
        lcd.setPaused(!foreground || !showMain);
        for (const section of ['main', 'tools']) {
            const visible = section === name;
            $(section + 'Panel').hidden = !visible;
            $(section + 'Tab').setAttribute('aria-current', visible ? 'page' : 'false');
        }
        homeNavigation === null || homeNavigation === void 0 ? void 0 : homeNavigation.section(name, restore);
    }
    function fill(c) { $('serial').setCustomValidity(''); $('host').value = (c === null || c === void 0 ? void 0 : c.host) || ''; $('serial').value = (c === null || c === void 0 ? void 0 : c.serial) || ''; $('port').value = (c === null || c === void 0 ? void 0 : c.port) || 8899; $('unit').value = (c === null || c === void 0 ? void 0 : c.unit) || 1; $('profile').value = (c === null || c === void 0 ? void 0 : c.profile) || 'auto'; }
    const viewReport = () => native('previewDiagnostics', I18n.language === 'uk');
    for (const id of ['v5Report', 'tcpReport', 'savedReport', 'searchReport', 'failureReport'])
        $(id).onclick = viewReport;
    function hideReportLinks() { $('v5Report').hidden = $('tcpReport').hidden = $('searchReport').hidden = true; }
    let failureReason = '', loggerFailure = '';
    function failedSavedLogger() {
        return !isBle(config) && loggerFailure && !demo && !group && !simpleMode && !awaitingConnection && config && !isTcp(config) &&
            savedConnections.some(saved => sameEndpoint(saved, config));
    }
    let recoveryMode = '', lastCue = '';
    const localText = (uk, en) => I18n.language === 'uk' ? uk : en;
    function silenceCue() {
        for (const button of [$('retry'), $('findLogger')])
            button.classList.remove('recommend');
    }
    function placeRetry(inside) {
        const retry = $('retry'), pair = $('failureHelp').querySelector('.pair');
        if (inside && retry.parentNode !== pair)
            pair.prepend(retry);
        if (!inside && retry.parentNode === pair)
            $('failureHelp').after(retry);
        retry.classList.toggle('solo', !inside);
        if (!inside)
            retry.classList.remove('emphasis', 'recommend');
        retry.querySelector('span').textContent = inside ? localText('Оновити', 'Refresh') : T('Повторити підключення');
    }
    function clearFailure() {
        loggerFailure = failureReason = recoveryMode = lastCue = '';
        silenceCue();
        placeRetry(false);
        $('findLogger').hidden = true;
        $('failureHelp').hidden = true;
        $('failureReason').textContent = '';
    }
    function renderFailure() {
        const show = !!failureReason && !demo && !simpleMode && !group && !!config && !isBle(config) && !awaitingConnection;
        const saved = show && !!failedSavedLogger(), box = $('failureHelp');
        box.hidden = !show;
        $('findLogger').hidden = !saved;
        box.querySelector('.pair').hidden = !saved;
        placeRetry(saved);
        if (!show)
            return;
        const mode = saved ? (loggerFailure === 'identity' ? 'changed' : recoveryMode || 'brief') : 'error';
        box.dataset.state = mode;
        const scanning = mode === 'search', changed = mode === 'changed';
        $('recoveryTitle').textContent = scanning ? localText('Шукаю логер', 'Finding logger') : changed ?
            localText('Перевір адресу логера', 'Check the logger address') : saved ? localText('Відновлюю зв’язок', 'Reconnecting') : localText('Немає зв’язку', 'Disconnected');
        $('failureReason').textContent = scanning ? localText('Перевіряю локальну мережу', 'Checking the local network') :
            changed && loggerFailure !== 'identity' ? localText('Роутер міг змінити IP-адресу', 'The router may have changed the IP address') : I18n.message(failureReason);
        $('failureReport').querySelector('span').textContent = T('Звіт про з’єднання');
        $('findLogger').querySelector('span').textContent = scanning ? localText('Зупинити', 'Stop') : T('Знайти логер');
        if (!saved)
            return;
        $('retry').hidden = false;
        const primary = changed ? $('findLogger') : $('retry');
        for (const b of [$('retry'), $('findLogger')])
            b.classList.toggle('emphasis', b === primary && !scanning);
        if (scanning) {
            silenceCue();
            return;
        }
        if (lastCue !== mode) {
            silenceCue();
            lastCue = mode;
            if (foreground)
                primary.classList.add('recommend');
        }
    }
    window.onRecoveryStage = e => {
        if (!foreground || !sameEndpoint(e === null || e === void 0 ? void 0 : e.connection, config) || !failedSavedLogger() || $('connectionDialog').open ||
            !['brief', 'changed', 'search'].includes(e.stage))
            return;
        recoveryMode = e.stage;
        renderFailure();
    };
    $('failureHelp').addEventListener('pointerdown', silenceCue, true);
    $('failureHelp').addEventListener('click', silenceCue, true);
    function directEntry(enabled) {
        $('connectionDialog').classList.toggle('direct-entry', enabled);
        $('methodBack').hidden = !enabled;
        $('formTitle').firstElementChild.textContent = T(enabled ? (connectionMode === TCP ? 'Ввести IP для Modbus TCP' : 'Ввести IP та SN вручну') : 'Додати пристрій');
    }
    $('methodBack').onclick = () => {
        if (welcomeReturn) {
            close('connectionDialog');
            return;
        }
        directEntry(false);
        $('manualEntry').open = false;
        $('connectionDialog').scrollTop = 0;
        $('modeV5').focus({ preventScroll: true });
    };
    function chooseTransport(mode) {
        $('connectionModes').hidden = false;
        $('quickHome').hidden = false;
        directEntry(false);
        hideReportLinks();
        if (mode !== connectionMode && (awaitingConnection || search)) {
            const hadSearch = !!search;
            cancelAttempt();
            cancelDiscovery();
            if (hadSearch && !suspendedGroup)
                native('resumeMonitoring', '');
            if ((selection === null || selection === void 0 ? void 0 : selection.transport) === TCP && $('tcpHost').value === selection.host)
                $('tcpHost').value = '';
            search = null;
            selection = null;
            $('tcpConnect').disabled = false;
            $('tcpFind').disabled = false;
            $('searchPanel').hidden = true;
            $('backResults').hidden = true;
        }
        connectionMode = mode;
        const tcp = mode === TCP;
        if (quick.supported) {
            $('modeV5').removeAttribute('aria-pressed');
            $('modeTcp').removeAttribute('aria-pressed');
        }
        else {
            $('modeV5').setAttribute('aria-pressed', String(!tcp));
            $('modeTcp').setAttribute('aria-pressed', String(tcp));
        }
        $('discoveryMenu').hidden = tcp || !!search;
        $('manualEntry').hidden = tcp;
        $('vpnExtra').hidden = true;
        $('tcpDiscovery').hidden = !tcp;
        $('tcpConnection').hidden = !tcp;
    }
    function tcpStatus(text) { tcpText = text || ''; $('tcpStatus').hidden = !tcpText; $('tcpStatus').textContent = tcpText ? I18n.message(tcpText) : ''; }
    function form(fromSaved = false, origin = null) { if (simpleMode)
        return; welcomeReturn = origin; mountMethods(false); quick.reset(); $('vpnExtra').open = false; $('vpnError').hidden = true; station.close(); if (demo)
        window.leaveDemoMode(); cancelAttempt(); cancelDiscovery(); search = null; selection = null; returnToSaved = fromSaved; hideDialog('savedDialog'); fill(null); $('connectionForm').querySelector('details').open = false; $('tcpHost').value = ''; $('tcpFind').disabled = false; $('tcpConnect').disabled = false; $('tcpPort').value = TCP_PORT; $('tcpUnit').value = TCP_UNIT; $('tcpHelp').open = false; tcpStatus(''); formText = null; $('formStatus').textContent = ''; $('searchPanel').hidden = true; $('backResults').hidden = true; $('manualEntry').open = false; chooseTransport('v5'); open('connectionDialog'); }
    function status(kind, text, updateForm = true) {
        if (!['retrying', 'retrying-stale', 'error', 'connecting'].includes(kind))
            clearFailure();
        if (kind === 'error' && !awaitingConnection && !$('connectionDialog').open)
            failureReason = text;
        if (kind === 'error' || kind === 'retrying-stale')
            renderFailure();
        connection = kind;
        statusText = text;
        $('connection').dataset.kind = kind;
        $('connection').textContent = I18n.message(text);
        if (updateForm) {
            if (connectionMode === TCP)
                tcpStatus(text);
            else {
                formText = text;
                $('formStatus').textContent = I18n.message(text);
            }
        }
        $('retry').hidden = $('failureHelp').hidden && !['error', 'retrying-stale', 'profile-required', 'permission-denied', 'permission-settings'].includes(kind);
        savedFeedback();
    }
    function beginConnection(next, { fromSaved = false, searchId = '', manual = false, retry = false, profileChoice = null, automatic = false } = {}) {
        if (simpleMode)
            return;
        if (!automatic)
            automaticRecovery = null;
        appliedRecovery = null;
        station.close();
        clearFailure();
        hideReportLinks();
        clearWifiOff();
        suspendForConnection();
        pinCommit = null;
        pending = next;
        savedAttempt = fromSaved;
        manualAttempt = manual && !fromSaved && !automatic && !searchId && !isTcp(next);
        activeAttempt = String(++attemptSequence);
        awaitingConnection = true;
        submittedAt = Date.now();
        status('connecting', retry ? 'Повторюю підключення…' : 'Перевіряю підключення…', !fromSaved);
        renderSaved();
        const payload = fromSaved ? Object.assign({ serial: next.serial, unit: next.unit, fromSaved: true }, (profileChoice == null ? {} : { profileChoice })) : Object.assign(Object.assign({}, next), { searchId });
        if (manualAttempt)
            payload.manualV5 = true;
        if (selection === null || selection === void 0 ? void 0 : selection.quickId) {
            payload.quickId = selection.quickId;
            payload.quickRow = selection.quickRow;
        }
        if (automatic) {
            payload.recoveryAttempt = true;
            payload.offer = automaticRecovery === null || automaticRecovery === void 0 ? void 0 : automaticRecovery.offer;
        }
        if (searchId && (selection === null || selection === void 0 ? void 0 : selection.route))
            payload.route = selection.route;
        if (!native('connect', JSON.stringify(Object.assign(Object.assign({}, payload), { attempt: activeAttempt }))))
            status('error', 'Підключення доступне у встановленому застосунку', !fromSaved);
    }
    $('firstAdd').onclick = () => form();
    $('add').onclick = () => form();
    $('mainTab').onclick = () => tab('main', true);
    $('toolsTab').onclick = () => tab('tools');
    $('savedDemo').onclick = () => window.enterDemoMode();
    $('cancelSwitch').onclick = cancelAttempt;
    $('savedCancelSwitch').onclick = cancelAttempt;
    for (const b of document.querySelectorAll('[data-close]'))
        b.onclick = () => close(b.dataset.close);
    $('serial').addEventListener('input', () => $("serial").setCustomValidity(''));
    $('connectionForm').onsubmit = e => {
        e.preventDefault();
        if (search === null || search === void 0 ? void 0 : search.running)
            return;
        const host = $('host').value.trim();
        const serial = Number($('serial').value.trim().replace(/^AP_/i, ''));
        if (!Number.isInteger(serial) || serial < 1 || serial > 4294967295) {
            $('serial').setCustomValidity(I18n.language === 'uk' ? 'Перевір SN логера' : 'Check logger SN');
            $('serial').reportValidity();
            return;
        }
        const searchId = selection && !selection.quick && selection.host === host ? selection.id : '';
        cancelDiscovery();
        $('vpnExtra').hidden = true;
        beginConnection({ host, serial: String(serial), port: Number($('port').value), unit: Number($('unit').value), profile: $('profile').value }, { searchId, manual: !searchId });
        selection = null;
    };
    $('modeV5').onclick = () => quick.supported ? quick.start(0) : chooseTransport('v5');
    $('modeTcp').onclick = () => quick.supported ? quick.start(1) : chooseTransport(TCP);
    $('qManualV5').onclick = () => { chooseTransport('v5'); directEntry(true); $('manualEntry').open = true; $('host').focus(); };
    $('qManualTcp').onclick = () => { chooseTransport(TCP); directEntry(true); $('tcpHost').focus(); };
    $('tcpForm').onsubmit = e => {
        e.preventDefault();
        if (search === null || search === void 0 ? void 0 : search.running)
            return;
        const host = $('tcpHost').value.trim(), port = Number($('tcpPort').value), unit = Number($('tcpUnit').value);
        const searchId = (selection === null || selection === void 0 ? void 0 : selection.transport) === TCP && selection.host === host && port === selection.port && unit === TCP_UNIT ? selection.id : '';
        const serial = tcpToken(host, port), remembered = savedConnections.find(c => isTcp(c) && c.serial === serial && Number(c.unit) === unit);
        selection = null;
        cancelDiscovery();
        beginConnection({ transport: TCP, host, port, unit, serial, profile: (remembered === null || remembered === void 0 ? void 0 : remembered.profile) || 'auto' }, { searchId });
    };
    function findSavedLogger() {
        if (!foreground || !failedSavedLogger() || $('failureHelp').hidden || $('connectionDialog').open)
            return;
        const target = config;
        form();
        fill(target);
        beginSearch(target);
    }
    $('findLogger').onclick = () => {
        if (recoveryMode === 'search') {
            native('quickSearch', 'cancelRecovery', '0', '');
            return;
        }
        findSavedLogger();
    };
    $('retry').onclick = () => {
        if (!group && isBle(config) && !pending) {
            native('refreshReadings', config.serial, 1);
            return;
        }
        if (group) {
            selectGroup(group);
            return;
        }
        const target = pending || config;
        if (!target) {
            form();
            return;
        }
        const entry = savedConnections.find(c => sameEndpoint(c, target));
        if (connection === 'profile-required') {
            showProfile(target, !!entry, statusText);
            return;
        }
        // A retry of the active saved V5 session must not create a pending device
        // switch. Keep its failure count and its eligibility for local IP recovery.
        if (failedSavedLogger() && loggerFailure === 'transport' && foreground &&
            native('refreshReadings', String(target.serial), Number(target.unit))) {
            status('connecting', 'Повторюю підключення…', false);
            return;
        }
        beginConnection(target, { fromSaved: !!entry, manual: manualAttempt, retry: true, profileChoice: entry && target.profile !== entry.profile ? target.profile : null });
    };
    $('grant').onclick = () => { close('permissionDialog'); native('grantLocalNetwork'); };
    $('permissionCancel').onclick = () => { if (search === null || search === void 0 ? void 0 : search.running) {
        cancelDiscovery();
        search.phase = 'permission-denied';
        search.text = 'Android не надав доступ до локальної мережі';
        renderSearch();
    } close('permissionDialog'); native('cancelPermission'); status('permission-denied', 'Доступ не надано. Можна повторити підключення'); };
    $('about').onclick = () => open('aboutDialog');
    $('licenseDetails').addEventListener('toggle', async (e) => { if (e.target.open && !licensesLoaded) {
        try {
            const r = await fetch('NOTICE.txt');
            if (!r.ok)
                throw new Error();
            $('licenses').textContent = await r.text();
            licensesLoaded = true;
        }
        catch (_b) {
            licenceError = true;
            $('licenses').textContent = T('Не вдалося прочитати локальні ліцензії');
        }
    } });
    let lightSystemBars;
    function syncSystemBars() {
        const root = document.documentElement;
        if (!root.hasAttribute('data-system-insets'))
            return;
        const light = lcd.dataset.appearance === 'light';
        if (light !== lightSystemBars) {
            lightSystemBars = light;
            native('setLightSystemBars', light);
        }
    }
    window.onSystemInsets = insets => {
        const root = document.documentElement, ratio = window.devicePixelRatio || 1;
        for (const side of ['top', 'right', 'bottom', 'left'])
            root.style.setProperty('--system-' + side, Math.max(0, Number(insets[side]) || 0) / ratio + 'px');
        root.setAttribute('data-system-insets', '');
        syncSystemBars();
    };
    // The primary card owns interface preferences. Rendering another LCD must not
    // change the application palette or its day/night state.
    function syncInterfaceAppearance() {
        const root = document.documentElement;
        root.dataset.palette = lcd.prefs.theme === 'linza' ? 'ice' : lcd.prefs.palette;
        root.dataset.dark = String(lcd.dataset.appearance === 'dark');
        if (secondLcd) {
            Object.assign(secondLcd.prefs, lcd.prefs);
            secondLcd.nativeKnown = lcd.nativeKnown;
            secondLcd.night = lcd.night;
            secondLcd.applyAppearance();
        }
        syncSystemBars();
    }
    window.addEventListener('tehnika-look-change', () => {
        lcd.loadLook();
        lcd.applyAppearance();
        lcd.renderAppearance();
        tileFold.restore();
    });
    lcd.addEventListener('appearance', syncInterfaceAppearance);
    syncInterfaceAppearance();
    window.onSystemTheme = night => lcd.setSystemTheme(night);
    window.onSystemLanguage = language => I18n.system(language);
    function installModelChoices(models) {
        if (!Array.isArray(models))
            return;
        const groups = ['1 · LV', '3 · LV', '3 · HV'];
        for (const id of ['profile', 'profileChoice']) {
            const select = $(id), was = select.value;
            select.querySelectorAll('optgroup[data-models]').forEach(g => g.remove());
            const before = select.options[1] || null;
            for (const label of groups) {
                const g = document.createElement('optgroup');
                g.dataset.models = '1';
                g.label = label;
                for (const m of models.filter(m => m.phases + ' · ' + m.voltage === label).sort((a, b) => a.watts - b.watts || a.sku.localeCompare(b.sku))) {
                    g.append(new Option(m.sku, 'model:' + m.sku));
                }
                if (g.children.length)
                    select.insertBefore(g, before);
            }
            select.value = was;
        }
    }
    window.onReady = info => { var _b; try {
        installModelChoices(info === null || info === void 0 ? void 0 : info.models);
        quick.supported = !!(info === null || info === void 0 ? void 0 : info.quickSearch);
        $('connectionDialog').classList.toggle('qNative', quick.supported);
        suspendedGroup = null;
        homeWidget.reset();
        clearFailure();
        if (info === null || info === void 0 ? void 0 : info.language)
            I18n.system(info.language);
        config = (info === null || info === void 0 ? void 0 : info.connection) || null;
        extras.update(null);
        indicators.context(config, '');
        settings.context(config, '');
        tou.contextChanged();
        $('empty').hidden = !!config;
        window.onSavedConnections(Array.isArray(info === null || info === void 0 ? void 0 : info.connections) ? info.connections : config ? [config] : []);
        const remembered = !isBle(config) && groups.find(g => groupKey(g) === restoreGroup);
        if (!remembered)
            (_b = window.TehnikaLook) === null || _b === void 0 ? void 0 : _b.activate(config);
        if (remembered)
            selectGroup(remembered);
        else if (!config)
            status('idle', idleText(), false);
        else
            showActiveTile();
        configuration.receive(info === null || info === void 0 ? void 0 : info.display);
        configuration.sync();
        welcomeScreen();
    }
    finally {
        document.documentElement.removeAttribute('data-starting');
    } };
    window.onSavedConnections = entries => {
        if (!Array.isArray(entries))
            return;
        savedConnections = entries;
        homeWidget.saved();
        if (appliedRecovery && entries.some(c => sameEndpoint(c, appliedRecovery.candidate)))
            appliedRecovery = null;
        for (const [key, item] of knownDevices)
            if (!entries.some(c => sameEndpoint(c, item.connection)))
                knownDevices.delete(key);
        const kept = groups.filter(g => g.members.every(m => entries.some(e => sameDevice(e, m))));
        if (kept.length !== groups.length) {
            groups = kept;
            if (group && !kept.includes(group))
                leaveGroup();
            else
                persistGroups(kept.some(g => groupKey(g) === restoreGroup) ? restoreGroup : '');
        }
        renderSaved();
        deviceLabel();
        configuration.sync();
        if (search && $('connectionDialog').open)
            renderSearch();
    };
    window.onPermissionNeeded = info => {
        if (demo)
            return;
        if (info && typeof info === 'object') {
            if (info.requestId) {
                if (!(search === null || search === void 0 ? void 0 : search.running) || search.stopped || String(info.requestId) !== search.id || !$('connectionDialog').open)
                    return;
            }
            else if (info.attempt) {
                if (!awaitingConnection || String(info.attempt) !== activeAttempt)
                    return;
            }
            else if ((!config && !group) || awaitingConnection || $('connectionDialog').open || $('savedDialog').open)
                return;
        }
        open('permissionDialog');
    };
    window.onLoggerRecovered = event => {
        if (!event || !foreground || demo || group || simpleMode || awaitingConnection || search || $('mainPanel').hidden || document.querySelector('dialog[open]'))
            return;
        const previous = event.previous, candidate = event.candidate;
        if (!sameEndpoint(previous, config) || isTcp(config) || !savedConnections.some(c => sameEndpoint(c, config)) || !sameDevice(candidate, config) || candidate.host === config.host || candidate.port !== config.port || candidate.profile !== config.profile || isTcp(candidate))
            return;
        automaticRecovery = { previous: config, offer: event.offer };
        beginConnection(candidate, { retry: true, automatic: true });
    };
    // One prompt per outage, even if both members fail or the monitor retries.
    // Keep the normal offline status and a way back to settings after dismissal.
    let wifiOff = false, wifiPrompted = false;
    function clearWifiOff() {
        wifiOff = false;
        wifiPrompted = false;
        hideDialog('wifiOffDialog');
    }
    function showWifiOff(manual = false) {
        if (!foreground || demo || $('wifiOffDialog').open || $('permissionDialog').open)
            return;
        if (!manual && wifiPrompted)
            return;
        wifiPrompted = true;
        $('wifiOffHint').textContent = T($('wifiOffHint').dataset.i18n);
        $('wifiOffOpen').hidden = false;
        open('wifiOffDialog');
    }
    window.onWifiEnabled = () => {
        const restore = wifiOff && !group && statusText === 'Wi-Fi вимкнено';
        clearWifiOff();
        if (restore)
            status('connecting', 'Відновлюю підключення…', awaitingConnection || !$('connectionDialog').open);
    };
    window.onWifiDisabled = event => {
        if (!foreground || demo || !event)
            return;
        if (group) {
            if (event.groupId !== groupToken || ![0, 1].includes(event.member) || !sameEndpoint(memberConnection(event.member), event.connection))
                return;
        }
        else {
            if (event.groupId || !sameEndpoint(pending || config, event.connection) || String(event.attempt || '') !== (awaitingConnection ? activeAttempt : ''))
                return;
            if (!awaitingConnection && $('connectionDialog').open)
                return;
        }
        wifiOff = true;
        if (!group && !event.manualVpn)
            status('error', 'Wi-Fi вимкнено', awaitingConnection || !$('connectionDialog').open);
        if ((awaitingConnection || !$('mainPanel').hidden) && !document.querySelector('dialog[open]:not(#connectionDialog):not(#savedDialog)'))
            showWifiOff();
    };
    window.onWifiSettingsUnavailable = () => {
        if (!foreground || demo)
            return;
        $('wifiOffHint').textContent = T('Відкрий налаштування Wi-Fi вручну.');
        $('wifiOffOpen').hidden = true;
        open('wifiOffDialog');
    };
    $('wifiOffLater').onclick = () => hideDialog('wifiOffDialog');
    $('wifiOffOpen').onclick = () => {
        hideDialog('wifiOffDialog');
        if (!native('openWifiSettings'))
            window.onWifiSettingsUnavailable();
    };
    window.onConnectionStatus = info => {
        if (demo || group || !info)
            return;
        if (Object.prototype.hasOwnProperty.call(info, 'attempt') && (awaitingConnection ? String(info.attempt) !== activeAttempt : !!info.attempt))
            return;
        if (pinCommit && info.kind === 'connected')
            return;
        const expected = pending || config;
        if (info.connection && !sameEndpoint(info.connection, expected))
            return;
        if (automaticRecovery && awaitingConnection && ['error', 'retrying-transport', 'profile-required', 'permission-denied', 'permission-settings'].includes(info.kind)) {
            cancelAttempt();
            return;
        }
        const updateForm = awaitingConnection || !$('connectionDialog').open;
        if ((selection === null || selection === void 0 ? void 0 : selection.quickId) && awaitingConnection && ['error', 'profile-required', 'permission-denied', 'permission-settings', 'retrying-transport'].includes(info.kind)) {
            if (info.kind === 'retrying-transport' && !selection.retrying) {
                selection.retrying = true;
                return;
            }
            clearAttempt();
            selection = null;
            quick.failed(I18n.message(info.message));
            return;
        }
        if ((selection === null || selection === void 0 ? void 0 : selection.quick) && selection.verified && awaitingConnection && info.kind === 'retrying-transport' && selection.retried !== activeAttempt) {
            selection.retried = activeAttempt;
            const retryText = 'Повторюю з’єднання автоматично…';
            status('retrying', retryText, updateForm);
            $('searchStatus').textContent = T(retryText);
            return;
        }
        if ((selection === null || selection === void 0 ? void 0 : selection.quick) && awaitingConnection && ['error', 'retrying-transport', 'permission-denied', 'permission-settings'].includes(info.kind)) {
            cancelAttempt();
            selection = null;
            // The selected route was consumed. Offer retry and keep manual entry available.
            if (search) {
                search.stopped = true;
                search.running = false;
                search.phase = 'failed';
                search.text = info.message;
                search.total = 0;
                search.network = '';
                $('manualEntry').open = false;
                $('searchPanel').hidden = false;
                renderSearch();
            }
        }
        // Keep the shortcut available while the same attempt retries in the background.
        if (awaitingConnection && !simpleMode && $('connectionDialog').open &&
            ['error', 'retrying-transport', 'profile-required', 'permission-settings', 'permission-denied'].includes(info.kind)) {
            $(connectionMode === TCP ? 'tcpReport' : 'v5Report').hidden = false;
        }
        if (!awaitingConnection && info.kind !== 'connecting') {
            loggerFailure = info.kind === 'retrying-transport' ? 'transport' :
                info.kind === 'error' && info.message === 'SN відповіді не збігається зі SN логера' ? 'identity' : '';
        }
        const established = foreground && !awaitingConnection && lastAt > 0 && sameEndpoint(lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.connection, info.connection);
        if (established && info.kind === 'connecting' && ['retrying', 'retrying-stale'].includes(connection))
            return;
        if (info.kind === 'retrying-sample') {
            // A busy logger or rejected sample preserves the stream. Aging still applies.
            if (established) {
                failureReason = info.message;
                if (connection === 'retrying-stale')
                    renderFailure();
                else
                    status('retrying', info.message, updateForm);
            }
            else
                status('error', info.message, updateForm);
        }
        else if (established && info.kind === 'retrying-transport') {
            // Keep the last precise reason across automatic retries, but don't disturb fresh readings.
            failureReason = info.message;
            if (connection === 'retrying-stale')
                renderFailure();
            if (connection !== 'retrying-stale')
                status('retrying', 'Повторюю з’єднання автоматично…', updateForm);
        }
        else
            status(info.kind === 'retrying-transport' ? 'error' : info.kind, info.message, updateForm);
        if (!simpleMode && info.kind === 'profile-required' && expected && updateForm && (!search || !search.running))
            showProfile(expected, savedAttempt || savedConnections.some(c => sameEndpoint(c, expected)), info.message);
        if (updateForm && info.kind === 'permission-settings') {
            formText = 'Дозвіл вимкнено в Android. Увімкни його в налаштуваннях застосунку й повтори підключення.';
            if (connectionMode === TCP)
                tcpStatus(formText);
            else
                $('formStatus').textContent = T(formText);
        }
        updateAge();
    };
    // Only Android frames pinned to a discovery route opt into this handshake.
    // A rejected or late result cannot modify samples, names, widgets or group selection.
    function finishPin() {
        const pin = pinCommit;
        if (!foreground || !(pin === null || pin === void 0 ? void 0 : pin.reply) || pin.attempt !== activeAttempt || !awaitingConnection)
            return;
        if (!pin.reply.ok) {
            pinCommit = null;
            const message = 'Мережа змінилася. Повтори пошук';
            window.onConnectionStatus({ kind: 'error', attempt: activeAttempt, connection: pending, message });
            if (awaitingConnection) {
                cancelAttempt();
                status('error', message);
            }
            return;
        }
        const elapsed = Math.max(0, performance.now() - pin.started);
        const data = Object.assign(Object.assign({}, pin.data), { requiresConfirmation: false, ageMs: pin.data.ageMs + elapsed });
        // After sleep the accepted endpoint stays pending until a fresh poll arrives.
        if (!acceptSample(data, true)) {
            // The catalogue is sent once per endpoint. Keep its metadata, never stale values.
            if (pin.tiles)
                pin.tiles = Object.assign(Object.assign({}, pin.tiles), { values: {} });
            return;
        }
        window.onTelemetry(data);
    }
    window.onConnectionConfirmed = reply => {
        // If Wi-Fi changes between WebView acceptance and native persistence, the
        // last route check rejects exactly this handoff. Never keep its readings.
        const applied = appliedRecovery;
        if (applied && (reply === null || reply === void 0 ? void 0 : reply.ok) === false && reply.attempt === applied.attempt && sameEndpoint(reply.connection, applied.candidate)) {
            appliedRecovery = null;
            if (demo || group || awaitingConnection || !sameEndpoint(config, applied.candidate) ||
                !savedConnections.some(c => sameEndpoint(c, applied.previous)))
                return;
            config = applied.previous;
            LiveGraph.reset();
            lastAt = lastMonotonic = 0;
            lastNativeElapsed = null;
            lastSnapshot = tileEvent = null;
            homeWidget.reset();
            station.close();
            extras.update(null);
            indicators.context(config, '');
            settings.context(config, '');
            tou.contextChanged();
            lcd.setTelemetry({}, null, 0);
            $('profileLabel').textContent = '';
            $('mpptNotice').hidden = true;
            renderSaved();
            deviceLabel();
            configuration.sync();
            resumeStatus();
            updateAge();
            return;
        }
        if (!pinCommit || (pinCommit.reply && !(automaticRecovery && (reply === null || reply === void 0 ? void 0 : reply.ok) === false)) || typeof (reply === null || reply === void 0 ? void 0 : reply.ok) !== 'boolean' || reply.attempt !== activeAttempt ||
            pinCommit.attempt !== activeAttempt || !sameEndpoint(reply.connection, pending))
            return;
        pinCommit.reply = reply;
        finishPin();
    };
    // Bluetooth publishes only the measurements in its fixed FC03 read plan.
    function bleTiles(sample) {
        const { connection, profile, at, values: raw } = sample;
        const micro = profile === 'micro-2250-4';
        const fields = [
            ['gridVoltage', 'grid_l1_voltage_sensor', 'Grid', 'V', 'Grid L1 voltage'],
            ['stateCode', 'device_state_sensor', 'State', '', 'State code']
        ];
        if (micro) {
            fields.push(['ac', 'output_power_sensor', 'Output', 'W', 'AC'], ['dc', 'pv_power_sensor', 'PV', 'W', 'DC'], ['today', 'today_production_sensor', 'Meter', 'kWh', 'Today'], ['total', 'total_production_sensor', 'Meter', 'kWh', 'Total'], ['temperature', 'micro_temperature_sensor', 'Info', '°C', 'Temperature'], ['frequency', 'grid_frequency_sensor', 'Grid', 'Hz', 'Grid frequency'], ['gridCurrent', 'grid_l1_current_sensor', 'Grid', 'A', 'Grid L1 current']);
            for (let i = 1; i <= 4; i++)
                for (const [suffix, metric, unit] of [['', 'power', 'W'], ['V', 'voltage', 'V'], ['A', 'current', 'A']])
                    fields.push(['pv' + i + suffix, 'pv' + i + '_' + metric + '_sensor', 'PV', unit, 'PV' + i + ' ' + metric]);
        }
        else
            fields.push(['pv', 'pv_power_sensor', 'PV', 'W', 'PV power'], ['grid', 'grid_power_sensor', 'Grid', 'W', 'Grid power'], ['load', 'load_power_sensor', 'Load', 'W', 'Load power'], ['battery', 'battery_power_sensor', 'Battery', 'W', 'Battery power'], ['batteryVoltage', 'battery_voltage_sensor', 'Battery', 'V', 'Battery voltage'], ['soc', 'battery_sensor', 'Battery', '%', 'Battery'], ['gridConnected', 'grid_connected_binary_sensor', 'Grid', '', 'Grid connected']);
        const values = {}, catalog = fields.map(([key, id, group, unit, name]) => {
            if (Number.isFinite(raw[key]))
                values[id] = { value: raw[key], at };
            return { id, group, unit, name, selectable: true, period: 30, registers: [] };
        });
        let slots = Array(9).fill('');
        try {
            const stored = JSON.parse(localStorage.getItem('tehnika-ble-tiles:' + connection.serial));
            if (Array.isArray(stored) && stored.length === 9)
                slots = stored.map(id => catalog.some(item => item.id === id) ? id : '');
        }
        catch (_b) { }
        window.onIndicators({ connection, profile, at, values, catalog, slots });
    }
    window.onBleUnavailable = () => quick.failed(I18n.language === 'uk' ? 'Не вдалося підтвердити пристрій. Повтори пошук Bluetooth.' : 'Could not verify this device. Repeat the Bluetooth search.');
    window.onBleCard = event => {
        var _b;
        const target = event === null || event === void 0 ? void 0 : event.connection;
        if (!isBle(target) || !foreground || demo || simpleMode)
            return;
        if (event.state === 'selected') {
            quick.reset(true);
            if (group)
                leaveGroup(true);
            suspendedGroup = null;
            persistGroups('');
            station.close();
            clearAttempt();
            clearFailure();
            clearWifiOff();
            homeWidget.reset();
            selection = null;
            search = null;
            profileTarget = null;
            returnToSaved = false;
            LiveGraph.reset();
            config = target;
            lastAt = 0;
            lastMonotonic = 0;
            lastSnapshot = null;
            tileEvent = null;
            extras.update(null);
            settings.context(config, '');
            indicators.context(config, '');
            tou.contextChanged();
            lcd.setTelemetry({}, null, 0);
            lcd.setStale(true);
            $('profileLabel').textContent = 'Bluetooth';
            $('empty').hidden = true;
            $('mpptNotice').hidden = true;
            for (const name of ['profileDialog', 'deviceActionsDialog', 'permissionDialog', 'connectionDialog', 'savedDialog', 'extra'])
                hideDialog(name);
            window.onSavedConnections(event.connections);
            (_b = window.TehnikaLook) === null || _b === void 0 ? void 0 : _b.activate(config);
            status('connecting', 'Підключення…', false);
            deviceLabel();
            tab('main');
            configuration.sync();
            updateAge();
        }
        if (group || awaitingConnection || !sameEndpoint(config, target))
            return;
        if (event.sample) {
            window.onTelemetry(event.sample);
            return;
        }
        if (event.state === 'reading') {
            if (!lastAt)
                status('connecting', 'Підключення…', false);
            return;
        }
        if (['error', 'off', 'permission', 'changed'].includes(event.state)) {
            const labels = { off: ['Bluetooth вимкнено', 'Bluetooth is off'], permission: ['Потрібен дозвіл Bluetooth', 'Bluetooth permission required'],
                changed: ['Інший інвертор. Повтори пошук Bluetooth.', 'Different inverter. Repeat Bluetooth search.'],
                error: ['Bluetooth · Немає відповіді', 'Bluetooth · No response'] };
            status('retrying', labels[event.state][I18n.language === 'uk' ? 0 : 1], false);
            if (event.state === 'changed') {
                lcd.setStale(true);
                $('retry').hidden = true;
            }
        }
    };
    lcd.addEventListener('mi-info', () => { if (lcd.microSample && !simpleMode && !demo && !group)
        open('miDialog'); });
    lcd.addEventListener('mi-exit', () => { if ($('miDialog').open)
        hideDialog('miDialog'); });
    window.onMicroDetails = e => {
        // Commit details only with the exact first sample accepted by the native handoff.
        if (foreground && !demo && !group && awaitingConnection && pinCommit && pinCommit.attempt === activeAttempt &&
            (e === null || e === void 0 ? void 0 : e.words) && pinCommit.data.profile === miProfile && e.generation === pinCommit.data.generation && sameEndpoint(e.connection, pending)) {
            pinCommit.microDetails = e;
            return;
        }
        if (!foreground || group || demo || awaitingConnection || !lcd.microSample || !(e === null || e === void 0 ? void 0 : e.words) ||
            e.generation !== lastGeneration || !sameEndpoint(e.connection, config) || isBle(config) || isTcp(config))
            return;
        const age = Math.max(e.ageMs, resumedElapsed - e.elapsedMs);
        if (Number.isFinite(age) && age >= 0 && age < 90000)
            lcd.micro.extra(e.words, age);
    };
    window.onTelemetry = data => {
        var _b, _c, _e, _f, _g, _h;
        if (!foreground || demo || group || (suspendedGroup && !awaitingConnection) || !data || !sameEndpoint(data.connection, pending || config))
            return;
        const received = data.connection;
        if (String(data.attempt || '') !== activeAttempt)
            return;
        if (data.requiresConfirmation && !((_b = pinCommit === null || pinCommit === void 0 ? void 0 : pinCommit.reply) === null || _b === void 0 ? void 0 : _b.ok)) {
            if (!awaitingConnection || !activeAttempt || pinCommit || !acceptSample(data, true))
                return;
            pinCommit = { attempt: activeAttempt, data, started: performance.now() };
            if (!native('confirmConnection', activeAttempt))
                cancelAttempt();
            return;
        }
        if (pinCommit && !((_c = pinCommit.reply) === null || _c === void 0 ? void 0 : _c.ok))
            return;
        if (!acceptSample(data))
            return;
        const micro = data.profile === miProfile;
        if (micro) {
            if (!lcd.microSample) {
                station.close();
                settings.close();
                tou.close();
                hideBatteryTip();
                homeWidget.reset(true);
            }
            tileEvent = null;
        }
        const confirmed = pinCommit;
        if (confirmed && automaticRecovery)
            appliedRecovery = { attempt: activeAttempt, previous: automaticRecovery.previous, candidate: received };
        if (wifiOff)
            clearWifiOff();
        const key = routeKey(received), routeChanged = vpnDevices.has(key) !== (data.viaVpn === true);
        if (data.viaVpn === true)
            vpnDevices.add(key);
        else
            vpnDevices.delete(key);
        rememberDevice(data);
        const nameChanged = rememberNominal(received, data.nominal);
        station.update(data);
        extras.update(micro ? null : data);
        const navigate = awaitingConnection;
        lastSnapshot = data;
        config = received;
        (_e = window.TehnikaLook) === null || _e === void 0 ? void 0 : _e.activate(config);
        $('mpptNotice').hidden = data.mppts !== 0;
        indicators.context(received, data.profile);
        if (((_f = data.profile) === null || _f === void 0 ? void 0 : _f.startsWith("p1")) && data.values.gridConnected !== 0) {
            if (tileEvent)
                delete tileEvent.values.load_l1_current_sensor;
            (_g = indicators.invalidateLoad) === null || _g === void 0 ? void 0 : _g.call(indicators);
        }
        (_h = window.drawWideNow) === null || _h === void 0 ? void 0 : _h.call(window);
        settings.context(received, data.profile);
        tou.contextChanged();
        if (navigate) {
            quick.reset(true);
            if (!micro)
                homeWidget.waitForSave(data);
            if (!confirmed)
                native('confirmConnection', activeAttempt);
            if (suspendedGroup) {
                suspendedGroup = null;
                persistGroups('');
            }
            clearAttempt();
            returnToSaved = false;
            cancelDiscovery();
            search = null;
            selection = null;
            profileTarget = null;
            profileReason = '';
            hideDialog('profileDialog');
            hideDialog('deviceActionsDialog');
            hideDialog('permissionDialog');
            hideDialog('connectionDialog');
            hideDialog('savedDialog');
            if ($('extra').open && $('extraBody').querySelector('[data-to=add]'))
                hideDialog('extra');
            native('resumeMonitoring', (confirmed === null || confirmed === void 0 ? void 0 : confirmed.attempt) || '');
            tab('main');
            renderSaved();
            showActiveTile();
        }
        if ((routeChanged || nameChanged) && !navigate)
            renderSaved();
        LiveGraph.accept('single:' + JSON.stringify([ratedKey(received), data.inverterSerial, data.profile]), lastAt, data.values, micro ? 'micro' : '', isBle(received) ? 30 : configuration.seconds());
        lcd.setTelemetry(data.values, data.nominal, lastAt, data);
        lcd.setStale(false);
        $('empty').hidden = true;
        deviceLabel();
        $('profileLabel').textContent = T(data.profileLabel || '');
        status('connected', 'Підключено', navigate || !$('connectionDialog').open);
        configuration.sync();
        updateAge();
        if (!micro && isBle(received))
            bleTiles(data);
        else if (!micro && !navigate)
            homeWidget.accept(data);
        if (confirmed) {
            if (micro && confirmed.microDetails)
                window.onMicroDetails(confirmed.microDetails);
            if (!micro && confirmed.tiles)
                window.onIndicators(Object.assign(Object.assign({}, confirmed.tiles), { pinAttempt: '' }));
            homeWidget.saved();
        }
    };
    window.onAppPaused = () => { var _b; silenceCue(); if (recoveryMode === 'search') {
        recoveryMode = 'changed';
        lastCue = 'changed';
        renderFailure();
    } viewer === null || viewer === void 0 ? void 0 : viewer.show(false); homeWidget.reset(); hideBatteryTip(); hideDialog('wifiOffDialog'); if (group) {
        resetFrames(Math.max(...groupCycle));
        groupLatest = [null, null];
        groupIssue = ['', ''];
    } tileEvent = null; (_b = window.pauseOfflineDemo) === null || _b === void 0 ? void 0 : _b.call(window); homeNavigation === null || homeNavigation === void 0 ? void 0 : homeNavigation.cancel(); if (automaticRecovery)
        cancelAttempt(); sumContextReady = false; if (!demo)
        extras.pause(); secondExtras === null || secondExtras === void 0 ? void 0 : secondExtras.pause(); tou.close(); configuration.close(false); station.close(); if (search && !search.stopped && !pinCommit) {
        cancelDiscovery();
        search.phase = 'paused';
        search.text = 'Пошук призупинено. Натисни «Повторити пошук»';
        search.items = [];
        invalidateSelection(search.text);
        renderSearch();
    } indicators.close(false); settings.pause(); foreground = false; lcd.setPaused(true); if (secondLcd)
        secondLcd.setPaused(true); if (!demo)
        status('paused', 'Опитування призупинено', !$('connectionDialog').open); updateAge(); };
    window.onAppResumed = elapsed => {
        var _b;
        if (Number.isFinite(elapsed))
            resumedElapsed = Math.max(resumedElapsed, elapsed);
        if (lastAt && lastNativeElapsed !== null && Number.isFinite(elapsed) && elapsed >= lastNativeElapsed)
            lastMonotonic = Math.min(lastMonotonic, performance.now() - (elapsed - lastNativeElapsed));
        if (demo)
            (_b = window.refreshOfflineDemo) === null || _b === void 0 ? void 0 : _b.call(window);
        settings.resume();
        if (search && search.phase === 'paused')
            renderSearch();
        foreground = true;
        welcomeScreen();
        if (secondLcd)
            secondLcd.setPaused($('mainPanel').hidden || (group === null || group === void 0 ? void 0 : group.mode) !== 'separate');
        lcd.setPaused($('mainPanel').hidden);
        updateAge();
        finishPin();
    };
    // The max keeps elapsed age across Android sleep, while clock rollback cannot make old data fresh.
    function passportReady() {
        return !simpleMode && !demo && !group && !!lastSnapshot && !!lastAt && foreground && !pending && !awaitingConnection && sameEndpoint(lastSnapshot.connection, config);
    }
    function syncGridNotice() {
        const notice = $('gridFlowNotice'), s = lastSnapshot;
        const slot = passportReady() && tileEvent && s.profile === 'p1-0' && !isBle(config) &&
            sameEndpoint(tileEvent.connection, config) && tileEvent.profile === s.profile &&
            sampleAgeMs() < staleSeconds() * 1000 && EnergyExtras.gridOutflow(tileEvent.values, Date.now(), s.values);
        notice.hidden = !slot;
        const label = slot ? localText('Віддача через Grid під час розряду АКБ. Sell увімкнено в періоді ', 'Grid outflow during battery discharge. Sell enabled in period ') + slot + '.' : '';
        if (notice.textContent !== label)
            notice.textContent = label;
    }
    function canCompareLoad() {
        return passportReady() && !isBle(config) && ['p3-0', 'p3-1'].includes(lastSnapshot.profile) && sampleAgeMs() < staleSeconds() * 1000;
    }
    $('loadCompare').onclick = () => { if (canCompareLoad())
        station.show('load', lastSnapshot, false, true); };
    function syncPassport() {
        syncGridNotice();
        const compare = $('loadCompare');
        compare.hidden = !canCompareLoad();
        if (!compare.hidden && compare.dataset.lang !== I18n.language) {
            compare.dataset.lang = I18n.language;
            compare.textContent = localText('Будинок показує UPS · Порівняти зі споживанням ›', 'House shows UPS · Compare with consumption ›');
        }
        const b = $('passportAction');
        if (!b) { $('mainPanel').classList.remove('has-passport'); return; }
        b.hidden = !passportReady();
        $('mainPanel').classList.toggle('has-passport', !b.hidden);
        if (b.hidden)
            return;
        if (b.dataset.locale !== I18n.language) {
            b.dataset.locale = I18n.language;
            b.querySelector('strong').textContent = localText('Зібрати паспорт', 'Collect passport');
            b.querySelector('small').textContent = localText('Показники, історія підключення й фото', 'Readings, connection history and photo');
        }
    }
    const passportBtn = $('passportAction');
    if (passportBtn) passportBtn.onclick = () => {
        if (passportReady())
            native('passport', String(config.serial), Number(config.unit));
    };
    function updateAge() { syncPassport(); if (group) {
        refreshGroupAge();
        return;
    } const at = demo ? demoAt : lastAt, mono = demo ? demoMonotonic : lastMonotonic; if (!at) {
        $('age').textContent = T('Дані ще не отримано');
        $('age').dataset.freshness = 'missing';
        lcd.setStale(true);
        indicators.freshness(true);
        return;
    } const age = Math.max(0, Math.floor((demo ? Math.max(performance.now() - mono, Date.now() - at) : sampleAgeMs()) / 1000)), freshness = age >= staleSeconds() ? 'stale' : age >= delayedSeconds() ? 'delayed' : 'fresh'; if (connection === 'retrying' && freshness === 'stale' && foreground && !demo)
        status('retrying-stale', 'Немає свіжих даних. Продовжую спроби підключення…', !$('connectionDialog').open); if (freshness === 'stale')
        settings.markStale(); lcd.setStale(freshness === 'stale'); indicators.freshness(demo || freshness === 'stale'); $('age').dataset.freshness = freshness; $('age').textContent = T(demo ? 'Демо · {age} с тому' : freshness === 'stale' ? 'Застарілі дані · {age} с тому' : freshness === 'delayed' ? 'Затримка оновлення · {age} с тому' : 'Оновлено · {age} с тому', { age }); }
    let beforeDemoGroup = null, beforeDemoLook = null;
    $('privacyButton').onclick = () => { open('privacyDialog'); $('privacyDialog').scrollTop = 0; };
    window.enterDemoMode = () => {
        clearWifiOff();
        if (simpleMode)
            return;
        station.close();
        if (demo)
            return;
        homeWidget.reset();
        beforeDemoGroup = group;
        beforeDemoLook = Object.assign({}, lcd.prefs);
        demo = true;
        native('setDemo', true);
        leaveGroup(true);
        extras.update(null);
        settings.context(null, '');
        indicators.mode(true);
        tou.contextChanged();
        clearAttempt();
        demoAt = 0;
        demoMonotonic = 0;
        $('mpptNotice').hidden = true;
        hideDialog('profileDialog');
        hideDialog('deviceActionsDialog');
        close('connectionDialog');
        close('permissionDialog');
        hideDialog('savedDialog');
        lcd.back();
        tab('main');
        $('demoBanner').hidden = false;
        $('empty').hidden = true;
        $('retry').hidden = true;
        clearFailure();
        renderSaved();
        deviceLabel();
        $('profileLabel').textContent = T('Приклад · 1 фаза · 6 кВт');
        status('demo', 'Демо: показники змодельовані');
        updateAge();
        configuration.sync();
        window.dispatchEvent(new Event('demochange'));
    };
    window.leaveDemoMode = () => {
        var _b;
        station.close();
        if (!demo)
            return;
        LiveGraph.reset();
        demo = false;
        readingPrefs.delete('demo');
        if (beforeDemoLook) {
            Object.assign(lcd.prefs, beforeDemoLook);
            lcd.applyAppearance();
            lcd.renderAppearance();
            beforeDemoLook = null;
        }
        tileFold.restore();
        batteryStrip.update(null);
        settings.close();
        settings.context(config, lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.profile);
        indicators.mode(false);
        tou.contextChanged();
        demoAt = 0;
        $('demoBanner').hidden = true;
        if (lastSnapshot) {
            lcd.setTelemetry(lastSnapshot.values, lastSnapshot.nominal, lastAt, lastSnapshot);
            $('profileLabel').textContent = T(lastSnapshot.profileLabel || '');
        }
        else {
            lcd.setTelemetry({}, null, 0);
            $('profileLabel').textContent = '';
        }
        $('mpptNotice').hidden = (lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.mppts) !== 0;
        $('empty').hidden = !!config;
        deviceLabel();
        renderSaved();
        resumeStatus();
        updateAge();
        const restore = beforeDemoGroup;
        beforeDemoGroup = null;
        if (restore && restore.members.every(m => savedConnections.some(c => sameDevice(c, m))))
            selectGroup(restore);
        else {
            (_b = window.TehnikaLook) === null || _b === void 0 ? void 0 : _b.activate(config);
            native('setDemo', false);
        }
        configuration.sync();
        window.dispatchEvent(new Event('demochange'));
    };
    window.onDemoTelemetry = data => {
        var _b, _c;
        if (!demo || !data)
            return;
        const sample = (_b = window.demoReadings) === null || _b === void 0 ? void 0 : _b.call(window);
        demoAt = Date.now();
        demoMonotonic = performance.now();
        LiveGraph.accept('demo', demoAt, data);
        lcd.setTelemetry(Object.assign(Object.assign({}, data), { demoVoltage: (_c = sample === null || sample === void 0 ? void 0 : sample.battery_voltage_sensor) === null || _c === void 0 ? void 0 : _c.value }), 6000, demoAt);
        if (sample)
            batteryStrip.update(Object.assign(Object.assign({}, EnergyExtras.estimate(sample, demoAt, 30000)), { mode: 'lithium', socNow: data.soc, cutoff: sample.battery_shutdown_soc_number.value, ah: sample.battery_capacity_number.value, volts: sample.battery_voltage_sensor.value, gridConnected: data.gridConnected }));
        station.demoUpdate(data);
        updateAge();
    };
    window.isDemoMode = () => demo;
    setInterval(() => { var _b, _c; updateAge(); if (demo)
        return; offerBatteryTip(); if (foreground && tileEvent && document.documentElement.dataset.homeView === "details" && !$("tileBlocks").hidden) {
        (_b = indicators.refreshAge) === null || _b === void 0 ? void 0 : _b.call(indicators);
        (_c = window.drawWideNow) === null || _c === void 0 ? void 0 : _c.call(window);
    } if (!config && !group)
        extras.update(null); extras.render(); secondExtras === null || secondExtras === void 0 ? void 0 : secondExtras.render(); }, 1000);
    function deviceName(index) {
        const c = savedConnections[index];
        return (c && aliasOf(c)) || automaticName(index);
    }
    function savedNominal(c) {
        const key = ratedKey(c);
        if (!ratedWatts.has(key)) {
            let watts = 0;
            try {
                watts = Number(localStorage.getItem(key));
            }
            catch (_b) { }
            ratedWatts.set(key, Number.isFinite(watts) ? watts : 0);
        }
        return ratedWatts.get(key);
    }
    function automaticName(index) {
        const c = savedConnections[index];
        if (c) {
            const watts = savedNominal(c);
            if (Number.isFinite(watts) && watts > 0)
                return T('Deye {power} кВт', { power: new Intl.NumberFormat(I18n.locale, { maximumFractionDigits: 3 }).format(watts / 1000) });
        }
        return T('Інвертор {number}', { number: index + 1 });
    }
    function deviceLabel() {
        $('device').toggleAttribute('data-ble', !!(!demo && !group && isBle(config)));
        $('bleSideBadge').toggleAttribute('data-ble', !!(!demo && !group && isBle(config)));
        syncBatteryReadings();
        const index = savedConnections.findIndex(entry => sameDevice(entry, config));
        const name = group ? (group.mode === 'sum' ? T('Група · сума') : groupMemberName(group.members[0])) : demo ? T('Демонстраційний інвертор') :
            index >= 0 ? deviceName(index) : config ? (isTcp(config) ? config.host : 'SN ' + config.serial) : T('Інвертор не додано');
        const title = $('deviceName');
        title.title = name;
        if (title.textContent === name)
            return;
        const parts = !group && !demo && index >= 0 && !aliasOf(config) && name.match(/^(\S+)( [\d.,]+ (?:кВт|kW))$/);
        if (!parts) {
            title.textContent = name;
            return;
        }
        const power = document.createElement('span');
        power.className = 'power-label';
        power.textContent = parts[2];
        title.replaceChildren(document.createTextNode(parts[1]), power);
    }
    function serialLabel(entry, short = false) {
        if (isBle(entry))
            return 'Bluetooth';
        if (isTcp(entry))
            return 'TCP ' + entry.port + ' · U' + entry.unit;
        const serial = String(entry.serial), shared = Number(entry.unit) !== 1 || savedConnections.some(other => String(other.serial) === serial && !sameDevice(other, entry));
        const shown = !short ? serial : serial.length > 6 ? serial.slice(0, 2) + '•••' + serial.slice(-3) : '•••' + (serial.length > 2 ? serial.slice(-2) : '');
        return 'SN ' + shown + (shared ? (short ? ' · U' : ' · Unit\u00a0') + entry.unit : '');
    }
    // Use the same short identifier in the list and actions, including same-power inverters.
    function pickerLabel(entry) {
        const label = serialLabel(entry, true);
        const same = savedConnections.filter(c => serialLabel(c, true) === label);
        if (same.length < 2)
            return label;
        if (!isBle(entry) && entry.host && same.every(c => sameDevice(c, entry) || c.host !== entry.host))
            return label + ' · ' + entry.host;
        return label + ' · №' + (same.findIndex(c => sameDevice(c, entry)) + 1);
    }
    function savedFeedback() {
        $('savedRefresh').disabled = awaitingConnection || deleting;
        $('createPair').disabled = groupable().length < 2 || awaitingConnection || deleting;
        const switching = savedAttempt && awaitingConnection;
        const detail = I18n.message(statusText) + (switching && pending && connection === 'error' ? ' · ' + pending.host : '');
        if (switching)
            $('connection').textContent = detail;
        const line = $('savedStatus');
        line.hidden = !switching;
        line.textContent = switching ? detail : '';
        line.dataset.kind = connection === 'permission-denied' || connection === 'permission-settings' ? 'error' : connection;
        $('savedReport').hidden = !switching || simpleMode || !['error', 'profile-required', 'permission-settings', 'permission-denied'].includes(connection);
        $('cancelSwitch').hidden = !switching;
        $('savedCancelSwitch').hidden = !switching;
        for (const node of document.querySelectorAll('.device-state.pending'))
            node.hidden = !switching || !['connecting', 'permission'].includes(connection);
    }
    function markedButton(className, entry) { const button = document.createElement('button'); button.type = 'button'; button.className = className; button.dataset.serial = entry.serial; button.dataset.unit = entry.unit; return button; }
    function selectSaved(entry) {
        if (deleting || demo)
            return;
        if (isBle(entry)) {
            if (!awaitingConnection)
                native('quickSearch', 'openBle', '0', entry.serial);
            return;
        }
        if (group) {
            beginConnection(entry, { fromSaved: true });
            return;
        }
        const current = sameDevice(entry, config), samePending = sameDevice(entry, pending);
        const failed = ['error', 'retrying-stale', 'profile-required', 'permission-denied', 'permission-settings'].includes(connection);
        if (current && (awaitingConnection && !samePending || !awaitingConnection && !failed && connection !== 'permission')) {
            cancelAttempt();
            hideDialog('savedDialog');
            tab('main');
            showActiveTile();
            return;
        }
        if (savedAttempt && samePending && !failed)
            return;
        beginConnection(entry, { fromSaved: true, retry: savedAttempt && samePending });
    }
    function infoButton(targets, name) {
        const about = document.createElement('button');
        about.type = 'button';
        about.className = 'pickerInfo';
        if (targets.length === 1) {
            about.dataset.serial = targets[0].serial;
            about.dataset.unit = targets[0].unit;
        }
        const caption = targets.length === 1 ? T('Про пристрій') : T('Про групу');
        about.setAttribute('aria-label', caption + ' · ' + name);
        about.setAttribute('aria-haspopup', 'dialog');
        about.setAttribute('aria-controls', 'configurationDialog');
        about.title = caption;
        about.innerHTML = '<svg viewBox="0 0 24 24" width="23" height="23" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><circle cx="12" cy="12" r="9.1"/><path d="M11 11h1v5m-1.2 0h2.4"/><circle cx="12" cy="7.7" r="1.15" fill="currentColor" stroke="none"/></svg>';
        about.onclick = () => configuration.inspect(() => pickerContext(targets), about);
        return about;
    }
    const paths = { home: 'M3 10 12 3l9 7v10H15v-7H9v7H3Z', tools: 'M3 7h18v13H3z M8 7V4h8v3 M3 12h18 M8 11v3 M16 11v3', settings: 'M3 6h4m4 0h10M3 12h10m4 0h4M3 18h5m4 0h9M7 4h4v4H7z M13 10h4v4h-4z M8 16h4v4H8z', arrow: 'M9 6l6 6-6 6', refresh: 'M20 5v6h-6M4 19v-6h6 M20 11A8 8 0 0 0 5 8 M4 13a8 8 0 0 0 15 3', info: 'M12 21a9 9 0 1 1 .01 0M12 11v5M12 7v.5', plus: 'M12 4v16M4 12h16', list: 'M8 6h13M8 12h13M8 18h13M3 6h1m-1 6h1m-1 6h1', clock: 'M12 21a9 9 0 1 1 .01 0M12 7v5l4 2', tiles: 'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z', battery: 'M2 6h18v12H2zM22 10v4M6 10v4m4-4v4m4-4v4', font: 'M3 19 9 4l6 15M5 14h8M15 9h7M18.5 9v10', eye: 'M2 12Q12 -2 22 12Q12 26 2 12M12 15a3 3 0 1 1 .01 0', power: 'M12 2v10M7 5a9 9 0 1 0 10 0', x: 'M6 6l12 12M6 18 18 6', down: 'M5 9l7 7 7-7', back: 'M15 5l-7 7 7 7', sun: 'M12 17a5 5 0 1 1 .01 0M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1 1m12 12 1 1M5 19l1-1M18 6l1-1', edit: 'M4 16 16 4l4 4L8 20H4zM13 7l4 4', check: 'M4 12l5 5L20 6' };
    const ico = (key, w = 21) => '<svg aria-hidden="true" viewBox="0 0 24 24" width="' + w + '" height="' + w + '" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="' + paths[key] + '"/></svg>', art = k => MenuIcons.svg(k, 'art');
    function addPickerRow(list, targets, active, name, details, more, select) {
        const row = document.createElement('div'), button = document.createElement('button');
        button.className = 'saved-select switchRow';
        button.type = 'button';
        if (targets.length === 1) {
            button.dataset.serial = targets[0].serial;
            button.dataset.unit = targets[0].unit;
        }
        row.className = 'saved-row deviceChoice' + (active ? ' is-active selected' : '') + (targets.length > 1 ? ' group-entry' : '');
        button.setAttribute('aria-current', String(active));
        const title = document.createElement('span'), label = document.createElement('strong');
        label.textContent = name;
        title.append(label, details);
        button.innerHTML = MenuIcons.svg('inverter', 'pickArt');
        button.append(title);
        if (active)
            button.insertAdjacentHTML('beforeend', ico('check', 20));
        button.onclick = () => {
            if (deleting || demo)
                return;
            if ($('savedDialog').dataset.origin === 'header')
                hideDialog('savedDialog');
            select();
        };
        const description = name + ' · ' + details.textContent;
        more.setAttribute('aria-label', more.getAttribute('aria-label') + ' · ' + details.textContent);
        row.append(button, infoButton(targets, description), more);
        if (active)
            list.prepend(row);
        else
            list.append(row);
    }
    function renderSaved() {
        var _b;
        const list = $('savedPick'), rail = $('deviceRail'), focused = document.activeElement, scrollLeft = rail.scrollLeft;
        const focusedList = rail.contains(focused) ? rail : list.contains(focused) ? list : null;
        list.replaceChildren();
        rail.replaceChildren();
        rail.hidden = demo || !savedConnections.length;
        $('pairHint').hidden = savedConnections.length >= 2;
        $('savedEmpty').hidden = !!savedConnections.length;
        $('savedRefresh').hidden = true;
        savedConnections.forEach((entry, index) => {
            const selected = !group && sameDevice(entry, config), switching = savedAttempt && sameDevice(entry, pending);
            const wrap = document.createElement('div');
            wrap.className = 'rail-device-wrap';
            if (selected)
                rail.prepend(wrap);
            else
                rail.append(wrap);
            const button = markedButton('rail-device', entry), title = document.createElement('span'), name = document.createElement('strong'), details = document.createElement('small');
            name.textContent = deviceName(index);
            title.className = 'device-title';
            title.append(name);
            button.append(title);
            if (!selected && switching) {
                const badge = document.createElement('span');
                badge.className = 'device-state pending';
                badge.textContent = T('Підключення…');
                button.append(badge);
            }
            details.className = 'device-serial';
            details.textContent = pickerLabel(entry);
            if (vpnDevices.has(routeKey(entry))) {
                const badge = document.createElement('span');
                badge.className = 'vpn-badge';
                badge.textContent = 'VPN';
                badge.title = T('Останнє підтверджене з’єднання через VPN');
                details.append(' ', badge);
            }
            if (selected)
                button.setAttribute('aria-current', 'true');
            button.append(details);
            button.onclick = () => selectSaved(entry);
            wrap.append(button, profileMore(entry, index));
            const info = details.cloneNode(true);
            if (!selected && switching)
                info.append(' · ' + T('Підключення…'));
            addPickerRow(list, [entry], selected, name.textContent, info, profileMore(entry, index), () => selectSaved(entry));
            if (selected) {
                const refresh = document.createElement('button');
                refresh.type = 'button';
                refresh.className = 'rail-refresh';
                refresh.disabled = awaitingConnection;
                refresh.append($('refreshIcon').content.cloneNode(true));
                refresh.setAttribute('aria-label', T('Оновити показники'));
                refresh.title = T('Оновити показники');
                refresh.onclick = () => native('refreshReadings', String(entry.serial), Number(entry.unit));
                wrap.after(refresh);
                $('savedRefresh').hidden = false;
            }
        });
        for (const g of groups)
            renderGroupEntry(g, list, rail);
        rail.scrollLeft = scrollLeft;
        if (focusedList && !focusedList.hidden)
            (_b = [...focusedList.querySelectorAll('button')].find(b => b.className === focused.className && sameDevice(b.dataset, focused.dataset))) === null || _b === void 0 ? void 0 : _b.focus({ preventScroll: true });
        savedFeedback();
    }
    function profileMore(entry, index) {
        const more = moreButton('entry-more');
        more.setAttribute('aria-label', T('Дії з інвертором') + ' · ' + deviceName(index));
        more.dataset.serial = entry.serial;
        more.dataset.unit = entry.unit;
        more.onclick = () => {
            if (deleting || demo)
                return;
            actionTarget = entry;
            const automatic = isBle(entry) || isMicroDevice(entry);
            $('chooseSavedProfile').hidden = automatic;
            $('groupDevices').disabled = automatic || awaitingConnection || groupable().length < 2;
            $('deviceActionsName').textContent = deviceName(index) + ' · ' + pickerLabel(entry);
            open('deviceActionsDialog');
        };
        return more;
    }
    $('removeSavedDevice').onclick = () => {
        const target = actionTarget;
        if (!target || deleting || demo || simpleMode || !savedConnections.some(c => sameDevice(c, target)))
            return;
        close('deviceActionsDialog');
        askDelete(target);
    };
    $('renameDevice').onclick = () => {
        const target = actionTarget;
        if (!target)
            return;
        const index = savedConnections.findIndex(entry => sameDevice(entry, target));
        close('deviceActionsDialog');
        renameTarget = target;
        const input = $('deviceAlias');
        input.value = aliasOf(target);
        input.placeholder = automaticName(index);
        $('renameError').hidden = true;
        open('renameDialog', false);
        input.focus();
    };
    $('renameForm').onsubmit = e => {
        e.preventDefault();
        const target = renameTarget;
        if (!target || !savedConnections.some(c => sameDevice(c, target))) {
            close('renameDialog');
            return;
        }
        const value = $('deviceAlias').value.trim();
        try {
            if (value)
                localStorage.setItem(aliasKey(target), value);
            else
                localStorage.removeItem(aliasKey(target));
        }
        catch (_b) {
            $('renameError').hidden = false;
            return;
        }
        close('renameDialog');
        renderSaved();
        deviceLabel();
        if (group)
            refreshGroupAge();
    };
    function showProfile(entry, stored, reason = '') {
        if (!entry || demo)
            return;
        $('profileChoice').options[0].disabled = false;
        profileTarget = { entry, stored };
        profileReason = reason;
        $('profileChoice').value = entry.profile === 'auto' && reason.includes('три фази · LV') ? 'p3-0' : entry.profile || 'auto';
        $('profileReason').hidden = !reason;
        $('profileReason').textContent = reason ? I18n.message(reason) : '';
        open('profileDialog');
    }
    $('chooseSavedProfile').onclick = () => { const target = actionTarget; close('deviceActionsDialog'); if (target)
        showProfile(target, true); };
    $('profileForm').onsubmit = e => {
        e.preventDefault();
        if (!profileTarget)
            return;
        const { entry, stored, submit } = profileTarget, profile = $('profileChoice').value;
        if (submit && (!profile || profile === 'auto')) {
            $('profileChoice').focus();
            return;
        }
        hideDialog('profileDialog');
        profileTarget = null;
        profileReason = '';
        if (submit) {
            submit(profile);
            return;
        }
        beginConnection(Object.assign(Object.assign({}, entry), { profile }), { fromSaved: stored, manual: manualAttempt && sameEndpoint(entry, pending), profileChoice: stored ? profile : null });
    };
    function showActiveTile() {
        $('deviceRail').scrollLeft = 0;
    }
    function askDelete(entry) { if (deleting)
        return; cancelAttempt(); deleteTarget = entry; deleteError = ''; renderDelete(); open('deleteDeviceDialog'); }
    function renderDelete() {
        if (!deleteTarget)
            return;
        const name = deviceName(savedConnections.findIndex(entry => sameDevice(entry, deleteTarget)));
        $('deleteDeviceTarget').textContent = name + ' · ' + (isBle(deleteTarget) ? '' : deleteTarget.host + ' · ') + serialLabel(deleteTarget);
        const active = sameDevice(deleteTarget, config);
        $('deleteDeviceText').textContent = T('Застосунок забуде це підключення лише на цьому телефоні.') + (active ? ' ' + T('Показники цього інвертора перестануть оновлюватися. Інші збережені підключення залишаться в списку.') : '');
        $('deleteDeviceError').hidden = !deleteError;
        $('deleteDeviceError').textContent = deleteError ? I18n.message(deleteError) : '';
        $('confirmDelete').disabled = deleting;
        $('cancelDelete').disabled = deleting;
    }
    $('confirmDelete').onclick = () => { if (!deleteTarget || deleting)
        return; deleting = true; deleteError = ''; renderDelete(); if (!native('deleteSavedConnection', String(deleteTarget.serial), Number(deleteTarget.unit))) {
        deleting = false;
        deleteError = 'Не вдалося видалити інвертор. Спробуй ще раз';
        renderDelete();
    } };
    window.onSavedConnectionDeleted = result => {
        var _b, _c;
        if (!deleting || !sameDevice(result, deleteTarget))
            return;
        deleting = false;
        if (!result.removed) {
            deleteError = result.message || 'Не вдалося видалити інвертор. Спробуй ще раз';
            renderDelete();
            $('confirmDelete').focus();
            return;
        }
        (_b = window.TehnikaLook) === null || _b === void 0 ? void 0 : _b.forget(deleteTarget);
        if (isBle(deleteTarget))
            try {
                localStorage.removeItem('tehnika-ble-tiles:' + deleteTarget.serial);
            }
            catch (_e) { }
        const artPrefix = 'tehnika-art:' + deleteTarget.serial + ':' + Number(deleteTarget.unit) + ':';
        try {
            for (const k of Object.keys(localStorage))
                if (k.startsWith(artPrefix))
                    localStorage.removeItem(k);
        }
        catch (_f) { }
        readingPrefs.delete(readingKey(deleteTarget));
        const key = ratedKey(deleteTarget);
        ratedWatts.delete(key);
        try {
            localStorage.removeItem(key);
            localStorage.removeItem(aliasKey(deleteTarget));
            localStorage.removeItem('mi:' + ratedKey(deleteTarget));
            localStorage.removeItem(wideDeviceKey(deleteTarget));
            localStorage.removeItem(readingKey(deleteTarget));
            for (const g of groups)
                if (g.members.some(m => sameDevice(m, deleteTarget)))
                    localStorage.removeItem(wideGroupKey(g));
        }
        catch (_g) { }
        vpnDevices.delete(routeKey(deleteTarget));
        settings.forget(result);
        tou.forget(result);
        close('deleteDeviceDialog');
        if (result.activeRemoved) {
            LiveGraph.reset();
            homeWidget.reset(true);
            clearFailure();
            clearWifiOff();
            station.close();
            clearAttempt();
            $('mpptNotice').hidden = true;
            config = null;
            if (!group)
                (_c = window.TehnikaLook) === null || _c === void 0 ? void 0 : _c.activate(null);
            lastSnapshot = null;
            lastAt = 0;
            lastMonotonic = 0;
            indicators.context(null, '');
            settings.context(null, '');
            $('empty').hidden = false;
            $('profileLabel').textContent = '';
            lcd.setTelemetry({}, null, 0);
            updateAge();
        }
        window.onSavedConnections(result.connections);
        if (result.activeRemoved)
            resumeStatus();
        ($('savedPick').querySelector('.saved-select') || $('savedAdd')).focus();
    };
    function cancelDiscovery() { if (search === null || search === void 0 ? void 0 : search.running)
        native('stopDiscovery', search.id); if (search) {
        search.running = false;
        search.stopped = true;
    } }
    function invalidateSelection(text) {
        if (!selection)
            return;
        if (selection.quick && awaitingConnection)
            cancelAttempt();
        if (selection.transport === TCP) {
            if ($('tcpHost').value.trim() === selection.host)
                $('tcpHost').value = '';
            selection = null;
            tcpStatus(text);
            $('backResults').hidden = true;
            $('searchPanel').hidden = false;
            return;
        }
        if ($('host').value.trim() === selection.host) {
            $('host').value = '';
            $('serial').value = '';
        }
        selection = null;
        formText = text;
        $('formStatus').textContent = I18n.message(text);
        $('manualEntry').open = false;
        $('backResults').hidden = true;
        $('searchPanel').hidden = false;
    }
    function searchStatus(text) { return I18n.message(text); }
    function verifiedV5(item) {
        return (item === null || item === void 0 ? void 0 : item.kind) === 'logger' && ['tcp', 'udp'].includes(item.source) && /^[1-9]\d{0,9}$/.test(item.serial) && Number(item.serial) <= 4294967295;
    }
    function savedMatches() {
        return search.items.filter(item => verifiedV5(item) && String(item.serial) === String(search.target.serial));
    }
    function selectableResult(item) {
        if (search === null || search === void 0 ? void 0 : search.target) {
            const matches = savedMatches();
            if (search.phase !== 'done' || search.savedAmbiguous || matches.length !== 1 || matches[0] !== item ||
                !sameEndpoint(config, search.target) || !savedConnections.some(c => sameEndpoint(c, search.target)))
                return false;
        }
        return !!search && !search.stopped && !awaitingConnection && search.items.includes(item) &&
            ((!search.running && search.phase === 'done') || (search.running && search.phase === 'scanning' &&
                search.transport !== 'modbus-tcp' && item.early === true && verifiedV5(item)));
    }
    function renderSearch() {
        if (!search)
            return;
        const running = search.running, hasLogger = search.items.some(verifiedV5);
        // Explicit recovery uses ordinary user-initiated discovery. Wait for the
        // complete result set and never suggest a different logger or DNS hint.
        const matches = search.target ? savedMatches() : null;
        const items = matches ? (search.phase === 'done' && !search.savedAmbiguous && matches.length === 1 ? matches : []) : search.items;
        $('savedLookup').hidden = !matches || !['done', 'scanning'].includes(search.phase);
        if (matches) {
            $('connectionModes').hidden = true;
            $('quickHome').hidden = true;
            $('formTitle').firstElementChild.textContent = T('Відновити зв’язок');
        }
        $('searchTitle').textContent = T(matches ? 'Пошук збереженого логера' : 'Інвертори в мережі');
        if (matches) {
            const hint = search.phase !== 'done' ? 'Шукаємо за серійним номером у Wi-Fi та через активний VPN.' :
                search.savedAmbiguous || matches.length > 1 ? 'Кілька збігів за серійним номером. Збережену адресу не змінено.' :
                    !matches.length && search.timeLimited ? 'Пошук завершено не повністю. Спробуй ще раз.' :
                        !matches.length ? 'Збережений логер не знайдено. Перевір мережу й живлення логера.' :
                            matches[0].host === search.target.host ? 'Адреса не змінилася. Натисни на логер, щоб повторити підключення.' :
                                'Знайдено нову адресу. Натисни на логер для перевірки підключення.';
            $('savedLookup').textContent = T(hint);
        }
        const unsuccessful = ['error', 'failed', 'permission-denied'].includes(search.phase) || (search.phase === 'done' && !items.length);
        $('searchReport').hidden = simpleMode || running || awaitingConnection || !unsuccessful;
        if (search.transport !== TCP) {
            $('vpnExtra').hidden = !canRepeatSubnet();
            if (!$('vpnExtra').hidden && !$('vpnExtra').open) {
                $('vpnCidr').value = search.subnet || '';
                $('vpnClear').hidden = !search.subnet;
            }
        }
        $('searchStatus').textContent = (search.network ? search.network + ' · ' : '') + searchStatus(search.text) + (search.total ? ' · ' + search.checked + '/' + search.total : '');
        $('searchProgress').hidden = !running;
        if (search.total) {
            $('searchProgress').max = search.total;
            $('searchProgress').value = search.checked;
        }
        else
            $('searchProgress').removeAttribute('value');
        $('tcpConnect').disabled = running && search.transport === TCP;
        $('tcpFind').disabled = running && search.transport === TCP;
        $('stopSearch').hidden = !running;
        $('repeatSearch').hidden = running;
        $('searchResults').setAttribute('aria-busy', String(running));
        $('wifiSettings').hidden = !['error', 'paused', 'permission-denied'].includes(search.phase);
        $('searchResults').replaceChildren();
        const tcp = search.transport === TCP;
        const ordered = tcp ? search.items.filter(item => ['port', 'logger-hint'].includes(item.source) && [TCP_PORT, 502].includes(item.port)).map(item => ({ item })) : LoggerSearch.order(items, savedConnections, { serial: config === null || config === void 0 ? void 0 : config.serial, connected: connection === 'connected' });
        for (const entry of ordered) {
            const item = entry.item;
            if (!tcp && item.kind === "device" && !item.serial && hasLogger)
                continue;
            const b = document.createElement('button');
            b.type = 'button';
            b.className = 'search-row';
            b.dataset.host = item.host;
            b.dataset.source = item.source;
            b.disabled = !selectableResult(item);
            b.setAttribute('role', 'listitem');
            const title = document.createElement('strong');
            title.textContent = item.host;
            b.append(title);
            if (item.route === 'wifi' || item.route === 'vpn') {
                const path = document.createElement('span');
                path.className = 'routeTag';
                path.textContent = item.route === 'vpn' ? 'VPN' : 'Wi-Fi';
                title.append(path);
            }
            if (tcp) {
                const detail = document.createElement('small');
                detail.textContent = item.source === 'logger-hint' ? T('Можливий логер · Modbus TCP ще не підтверджено') : T('Порт {port} доступний · перевірка після підключення').replace('{port}', String(item.port));
                b.append(detail);
                b.onclick = () => selectFound(item);
                $('searchResults').append(b);
                continue;
            }
            const detail = document.createElement('small');
            detail.textContent = T(item.kind === 'logger' ? 'Логер' : item.kind === 'possible' ? 'Можливий логер' : 'Інший пристрій') + (item.name ? ' · ' + item.name : '') + (item.serial ? ' · SN ' + item.serial : '');
            b.append(detail);
            const source = document.createElement('small');
            source.textContent = T(item.source === 'dns' ? 'SN із назви · ще не перевірено' : item.source === 'tcp' ? 'SN із пакета логера' : item.source === 'udp' ? 'SN із відповіді логера' : 'SN не визначено');
            b.append(source);
            if (entry.label && !matches) {
                const badge = document.createElement('small');
                badge.className = 'logger-badge ' + entry.key;
                badge.textContent = T(entry.label);
                b.append(badge);
            }
            b.onclick = () => selectFound(item);
            $('searchResults').append(b);
        }
        if (!matches && !ordered.length && search.phase === 'done' && !search.timeLimited) {
            const p = document.createElement('p');
            p.className = 'hint';
            p.textContent = T(tcp ? 'На портах 8899 і 502 пристроїв не знайдено. Можна ввести IP і порт із налаштувань Link2 вручну.' : 'Логер не знайдено. Повтори пошук або введи IP та SN вручну.');
            $('searchResults').append(p);
        }
    }
    // A subnet retry requires the completed empty VPN scan on the native side.
    function canRepeatSubnet() {
        return (search === null || search === void 0 ? void 0 : search.transport) === 'v5' && search.vpn && search.phase === 'done' && !search.running && !search.stopped && !search.items.some(verifiedV5);
    }
    function repeatSubnet(value) {
        if (!canRepeatSubnet())
            return;
        const match = /^(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})\/(2[2-9]|3[0-2])$/.exec(value);
        let valid = false;
        if (match) {
            const oct = match.slice(1, 5).map(Number), [a, b] = oct;
            valid = oct.join('.') === value.split('/')[0] && oct.every(x => x <= 255) && (a === 10 || a === 172 && b >= 16 && b <= 31 || a === 192 && b === 168)
                && (oct[2] * 256 + oct[3]) % Math.pow(2, 32 - Number(match[5])) === 0;
        }
        $('vpnError').hidden = !value || valid;
        if (value && !valid) {
            $('vpnError').textContent = T('Вкажи приватну підмережу від /22 до /32, наприклад 192.168.7.0/24.');
            return;
        }
        const old = search.id;
        $('vpnExtra').open = false;
        search.id = String(++searchSequence);
        search.running = true;
        search.phase = 'scanning';
        search.items = [];
        search.text = 'Шукаю логери…';
        search.checked = search.total = 0;
        if (!native('discoverSubnet', value, old, search.id)) {
            search.running = false;
            search.phase = 'error';
            search.text = 'Пошук доступний у встановленому застосунку';
        }
        renderSearch();
    }
    $('vpnCidr').oninput = () => { $('vpnError').hidden = true; };
    $('vpnForm').onsubmit = e => { e.preventDefault(); if ($('vpnCidr').value.trim())
        repeatSubnet($('vpnCidr').value.trim());
    else
        $('vpnCidr').focus(); };
    $('vpnClear').onclick = () => repeatSubnet('');
    function beginSearch(target = null) {
        hideReportLinks();
        suspendForConnection();
        cancelAttempt();
        cancelDiscovery();
        if ((selection === null || selection === void 0 ? void 0 : selection.transport) === TCP && $('tcpHost').value === selection.host)
            $('tcpHost').value = '';
        selection = null;
        const id = String(++searchSequence);
        search = { id, target, transport: connectionMode, running: true, stopped: false, phase: 'scanning', items: [], text: 'Визначаю підмережу…', checked: 0, total: 0 };
        $('vpnExtra').open = false;
        $('vpnError').hidden = true;
        $('discoveryMenu').hidden = true;
        $('quickHome').hidden = true;
        $('manualEntry').open = false;
        $('searchPanel').hidden = false;
        $('backResults').hidden = true;
        renderSearch();
        if (connectionMode === TCP) {
            tcpStatus('');
            if (native('discoverModbus', id))
                return;
            search.running = false;
            search.phase = 'error';
            search.text = 'Пошук доступний у встановленому застосунку';
            renderSearch();
            return;
        }
        const scanPort = Number((target === null || target === void 0 ? void 0 : target.port) || $('port').value || 8899);
        if (!Number.isInteger(scanPort) || scanPort < 1 || scanPort > 65535) {
            search.running = false;
            search.phase = 'error';
            search.text = 'Порт має бути від 1 до 65535';
            renderSearch();
            return;
        }
        if (!native('discover', String(scanPort), id)) {
            search.running = false;
            search.phase = 'error';
            search.text = 'Пошук доступний у встановленому застосунку';
            renderSearch();
        }
    }
    function selectFound(item) {
        var _b;
        if (!selectableResult(item))
            return;
        if (search.transport === TCP) {
            $('tcpHost').value = item.host;
            $('tcpPort').value = item.port;
            $('tcpUnit').value = TCP_UNIT;
            selection = { id: search.id, host: item.host, port: item.port, transport: TCP };
            tcpStatus(item.source === 'logger-hint' ? 'Адресу логера знайдено. Перевір порт Link2 та Unit ID.' : 'IP, порт і Unit ID заповнено. Перевір і підключись.');
            $('searchPanel').hidden = true;
            $('backResults').hidden = false;
            $('tcpHost').focus();
            return;
        }
        const matches = item.kind === 'logger' && ['tcp', 'udp'].includes(item.source) ? savedConnections.filter(entry => Number(entry.serial) === Number(item.serial)) : [];
        const remembered = search.target || (matches.length === 1 ? matches[0] : null);
        fill({ host: item.host, serial: item.serial || '', port: ((_b = search.target) === null || _b === void 0 ? void 0 : _b.port) || Number($('port').value) || 8899, unit: (remembered === null || remembered === void 0 ? void 0 : remembered.unit) || Number($('unit').value) || 1, profile: (remembered === null || remembered === void 0 ? void 0 : remembered.profile) || 'auto' });
        selection = { id: search.id, host: item.host, route: item.route };
        if (/^\d{1,10}$/.test(item.serial || '') && Number(item.serial) > 0 && Number(item.serial) <= 4294967295) {
            selection.quick = true;
            selection.verified = verifiedV5(item);
            if (search.running) {
                // Native connect consumes this exact lease and stops the scanner. Never
                // call stopDiscovery before passing the search ID to the bridge.
                search.running = false;
                search.phase = 'connecting';
                $('stopSearch').hidden = true;
                $('searchProgress').hidden = true;
                $('searchResults').setAttribute('aria-busy', 'false');
            }
            $('manualEntry').open = false;
            $('searchPanel').hidden = false;
            $('backResults').hidden = true;
            for (const row of $('searchResults').querySelectorAll('button'))
                row.disabled = true;
            beginConnection({ host: item.host, serial: String(Number(item.serial)), port: Number($('port').value), unit: Number($('unit').value), profile: $('profile').value }, { searchId: search.id });
            $('searchStatus').textContent = item.host + ' · ' + T('Перевіряю підключення…');
            return;
        }
        formText = item.source === 'dns' ? 'SN визначено з назви пристрою; його ще потрібно перевірити підключенням.' : item.serial ? 'IP та SN заповнено. Перевір параметри й натисни «Підключитися».' : 'SN не визначено. Введи серійний номер із наклейки логера.';
        $('formStatus').textContent = T(formText);
        $('searchPanel').hidden = true;
        $('manualEntry').hidden = false;
        $('manualEntry').open = true;
        $('backResults').hidden = false;
    }
    const quick = window.QuickSearchUI({
        nextId: () => String(++searchSequence),
        run: (command, id, arg) => native('quickSearch', command, id, String(arg !== null && arg !== void 0 ? arg : '')),
        prepare() {
            cancelAttempt();
            cancelDiscovery();
            search = null;
            selection = null;
            clearWifiOff();
            hideReportLinks();
            $('searchPanel').hidden = $('backResults').hidden = $('vpnExtra').hidden = true;
            $('manualEntry').open = false;
            showSearchHome();
            suspendForConnection();
        },
        pick(row, id) {
            selection = { quickId: id, quickRow: row.id };
            beginConnection(row.target);
        },
        returnHome(manual = false) {
            if (welcomeReturn && !manual) {
                close('connectionDialog');
                return;
            }
            clearAttempt();
            selection = null;
            search = null;
            showSearchHome();
            resumeSelection();
        },
        chooseProfile(row, submit) {
            showProfile(row.profileTarget, false);
            if (!profileTarget)
                return;
            profileTarget.submit = submit;
            $('profileChoice').options[0].disabled = true;
            $('profileChoice').value = '';
            $('profileReason').hidden = false;
            $('profileReason').textContent = localText('Номер логера вже отримано. Вибери профіль за моделлю інвертора.', 'Logger SN received. Select the profile for your model.');
        },
        manual(row) {
            chooseTransport(row.method === 1 ? TCP : 'v5');
            if (row.method === 1) {
                directEntry(true);
                $('tcpHost').value = row.manualHost;
                $('tcpPort').value = String(row.port || 8899);
                $('tcpUnit').value = 1;
                $('tcpHost').focus();
            }
            else {
                fill({ host: row.manualHost });
                directEntry(true);
                $('manualEntry').open = true;
                $('serial').focus();
            }
        },
        report: viewReport
    });
    // One live set of controls. Click capture prepares the session before its button runs.
    function mountMethods(onFirst) {
        const dest = onFirst ? $('welcomeMethods') : $('connectionDialog');
        if ($('quickHome').parentElement !== dest) {
            for (const id of ['quickHome', 'connectionModes', 'quickForms']) {
                if (onFirst)
                    dest.appendChild($(id));
                else
                    dest.insertBefore($(id), $('tcpDiscovery'));
            }
        }
        $('welcomeMethods').hidden = !onFirst;
        if (onFirst) {
            $('quickHome').hidden = $('connectionModes').hidden = false;
            for (const id of ['modeV5', 'modeTcp'])
                $(id).removeAttribute('aria-pressed');
        }
    }
    function welcomeScreen() {
        const visible = !!quick.supported && !$('empty').hidden && !demo && !config && !group && !simpleMode;
        const dialog = $('connectionDialog').open;
        const actions = document.querySelector('.welcome-actions'), brand = document.querySelector('.app .brand');
        const parent = visible ? brand : $('empty');
        if (actions.parentNode !== parent)
            parent.appendChild(actions);
        $('empty').classList.toggle('oneStep', visible);
        document.querySelector('.app').classList.toggle('firstRun', visible);
        $('welcomeObject').hidden = !visible;
        mountMethods(visible && !dialog);
        const inspect = foreground && $('aboutDialog').open && !$('extra').open;
        if (inspect && !viewer && window.SG06Viewer)
            viewer = window.SG06Viewer($('sgModel'));
        viewer === null || viewer === void 0 ? void 0 : viewer.show(inspect);
        if (!dialog && welcomeReturn) {
            const back = welcomeReturn;
            welcomeReturn = null;
            if (visible)
                back.focus({ preventScroll: true });
        }
    }
    $('welcomeMethods').addEventListener('click', event => {
        const button = event.target.closest('button');
        if (button && quick.supported && !simpleMode)
            form(false, button);
    }, true);
    const welcomeChanges = new MutationObserver(welcomeScreen);
    for (const el of [$('empty'), $('mainPanel'), ...document.querySelectorAll('dialog')])
        welcomeChanges.observe(el, { attributes: true, attributeFilter: ['hidden', 'open'] });
    function welcomeWords() {
        const uk = I18n.language === 'uk';
        $('sgModel').setAttribute('aria-label', uk ? 'Інвертор SG06. Проведи, щоб повернути. Утримуй, щоб зупинити.' : 'SG06 inverter. Swipe to rotate. Hold to pause.');
        $('snHelp').textContent = uk ? 'Можна вставити назву Wi-Fi логера у форматі AP_…' : 'You can paste the logger Wi-Fi name starting with AP_';
    }
    welcomeWords();
    window.addEventListener('languagechange', welcomeWords);
    function showSearchHome() {
        $('tcpConnect').disabled = $('tcpFind').disabled = false;
        chooseTransport(connectionMode);
        $('connectionDialog').scrollTop = 0;
    }
    $('findInverter').onclick = () => quick.supported && Number($('port').value || 8899) === 8899 ? quick.start(0) : beginSearch();
    $('tcpFind').onclick = () => quick.supported ? quick.start(1) : beginSearch();
    $('repeatSearch').onclick = () => beginSearch(search === null || search === void 0 ? void 0 : search.target);
    function stopSearch() {
        if (!search)
            return;
        cancelDiscovery();
        search.phase = 'cancelled';
        search.text = 'Пошук зупинено. Результати неповні';
        renderSearch();
    }
    $('stopSearch').onclick = stopSearch;
    $('wifiSettings').onclick = () => { cancelDiscovery(); if (search) {
        search.items = [];
        search.phase = 'paused';
        search.text = 'Пошук призупинено. Натисни «Повторити пошук»';
        renderSearch();
    } native('openWifiSettings'); };
    $('backResults').onclick = () => { selection = null; $('manualEntry').open = false; $('backResults').hidden = true; $('searchPanel').hidden = false; renderSearch(); };
    for (const id of ['host', 'port', 'unit', 'tcpHost', 'tcpPort', 'tcpUnit'])
        $(id).addEventListener('input', () => { selection = null; });
    function enterManual() {
        if (connectionMode === TCP)
            return;
        // A manual connection must never reuse a quick selection's route or late telemetry.
        if (selection === null || selection === void 0 ? void 0 : selection.quick) {
            cancelAttempt();
            selection = null;
            formText = null;
            $('formStatus').textContent = '';
            stopSearch();
        }
        else if (search === null || search === void 0 ? void 0 : search.running)
            stopSearch();
    }
    // <details> dispatches toggle asynchronously. Cancel the old attempt on the
    // opening click, before its telemetry can close the newly opened form.
    $('manualEntry').querySelector('summary').addEventListener('click', () => {
        if (!$('manualEntry').open)
            enterManual();
    });
    $('manualEntry').addEventListener('toggle', () => { if ($('manualEntry').open)
        enterManual(); });
    window.onLanScan = info => {
        if (!search || search.stopped || (info.transport || 'v5') !== search.transport || String(info.requestId) !== search.id || !$('connectionDialog').open)
            return;
        if ((selection === null || selection === void 0 ? void 0 : selection.quick) && awaitingConnection && ['scanning', 'done'].includes(info.phase))
            return;
        search.savedAmbiguous = info.savedAmbiguous === true;
        search.vpn = !!info.vpn;
        search.subnet = info.subnet || '';
        search.phase = info.phase;
        search.running = info.phase === 'scanning';
        search.text = info.text || 'Пошук завершено';
        search.checked = info.checked || 0;
        search.total = info.total || 0;
        search.network = info.network || '';
        search.timeLimited = !!info.timeLimited;
        search.items = Array.isArray(info.items) ? info.items : [];
        if (['paused', 'error', 'permission-denied', 'cancelled'].includes(info.phase))
            invalidateSelection(search.text);
        renderSearch();
        if (info.wifiDisabled === true && info.phase === 'error')
            showWifiOff(true);
    };
    // Follow actual opening order (e.g. picker → info, network → interval,
    // saved → actions → rename), rather than a fixed priority list.
    window.handleBack = () => {
        var _b;
        const id = openedDialogs.slice().reverse().find(key => $(key).open) || ((_b = document.querySelector('dialog[open]')) === null || _b === void 0 ? void 0 : _b.id);
        if (id) {
            if (id === 'sheetG' && homeNavigation) {
                homeNavigation.dismissMenu();
                return true;
            }
            if (id === 'connectionDialog' && quick.active()) {
                quick.back();
                return true;
            }
            if (id === 'groupDialog' && groupBack())
                return true;
            if (id === 'configurationDialog')
                configuration.back();
            else if (id === 'permissionDialog')
                $('permissionCancel').click();
            else if (id === 'connectionDialog' && !$('backResults').hidden && !awaitingConnection) {
                $('backResults').click();
                return true;
            }
            else
                close(id);
            homeNavigation === null || homeNavigation === void 0 ? void 0 : homeNavigation.backFrom(id);
            return true;
        }
        if (savedAttempt && awaitingConnection) {
            cancelAttempt();
            return true;
        }
        if (lcd.back()) {
            homeNavigation === null || homeNavigation === void 0 ? void 0 : homeNavigation.backFrom('appearance');
            return true;
        }
        if (!$('toolsPanel').hidden || !$('paramsPanel').hidden) {
            tab('main', true);
            return true;
        }
        if (homeNavigation === null || homeNavigation === void 0 ? void 0 : homeNavigation.restoreTiles())
            return true;
        return false;
    };
    $('configBack').onclick = () => window.handleBack();
    const viewport = () => { var _b; return document.documentElement.style.setProperty('--visible-height', (((_b = window.visualViewport) === null || _b === void 0 ? void 0 : _b.height) || innerHeight) + 'px'); };
    (_b = window.visualViewport) === null || _b === void 0 ? void 0 : _b.addEventListener('resize', viewport);
    window.addEventListener('resize', viewport);
    viewport();
    for (const d of document.querySelectorAll('dialog'))
        d.addEventListener('cancel', e => { e.preventDefault(); window.handleBack(); });
    function refreshLanguage() {
        if (!$('failureHelp').hidden)
            renderFailure();
        configuration.language();
        lcd.setLanguage();
        extras.render();
        secondExtras === null || secondExtras === void 0 ? void 0 : secondExtras.render();
        renderSaved();
        renderDelete();
        if (search)
            renderSearch();
        $('connection').textContent = I18n.message(statusText);
        $('formStatus').textContent = formText ? I18n.message(formText) : '';
        deviceLabel();
        settings.render();
        indicators.language();
        tcpStatus(tcpText);
        if (secondLcd)
            secondLcd.setLanguage();
        if (group)
            refreshGroupAge();
        if (profileReason)
            $('profileReason').textContent = I18n.message(profileReason);
        $('profileLabel').textContent = demo ? T('Приклад · 1 фаза · 6 кВт') : T((lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.profileLabel) || '');
        if (licenceError)
            $('licenses').textContent = T('Не вдалося прочитати локальні ліцензії');
        updateAge();
    }
    window.addEventListener('languagechange', refreshLanguage);
    refreshLanguage();
    function groupKey(g) { return JSON.stringify(g.members.map(m => JSON.stringify([m.serial, m.unit])).sort()); }
    function persistGroups(active = group ? groupKey(group) : '') {
        restoreGroup = active;
        try {
            localStorage.setItem(groupStore, JSON.stringify({ groups, active }));
        }
        catch (_b) { }
    }
    function groupMemberName(m) { return deviceName(savedConnections.findIndex(c => sameDevice(c, m))); }
    function groupName(g) { return g.members.map(m => groupMemberName(m)).join(' + '); }
    function choice(text, action, primary = false) {
        const b = document.createElement('button');
        b.type = 'button';
        b.className = (primary ? 'primary ' : '') + 'full';
        b.textContent = text;
        b.onclick = action;
        return b;
    }
    let previousGroupStep = null;
    function groupBack() {
        if (!$('groupDialog').open || !previousGroupStep)
            return false;
        const prev = previousGroupStep;
        previousGroupStep = null;
        prev();
        return true;
    }
    $('groupPrev').onclick = groupBack;
    function groupSheet(title, choices, prev = null) {
        var _b;
        previousGroupStep = prev;
        $('groupPrev').hidden = !prev;
        $('groupTitle').textContent = title;
        $('groupChoices').replaceChildren(...choices);
        open('groupDialog');
        $('groupDialog').scrollTop = 0;
        (_b = $('groupChoices').querySelector('button')) === null || _b === void 0 ? void 0 : _b.focus({ preventScroll: true });
    }
    $('createPair').onclick = () => {
        if (demo || simpleMode || awaitingConnection || groupable().length < 2)
            return;
        groupSheet(T('Перший інвертор'), groupable().map(c => {
            const b = choice(groupMemberName(c) + ' · ' + c.host + ' · ' + serialLabel(c, true), () => choosePartner(c, true));
            b.dataset.first = c.serial;
            b.dataset.unit = c.unit;
            return b;
        }));
    };
    $('groupDevices').onclick = () => {
        const first = actionTarget;
        if (!first)
            return;
        close('deviceActionsDialog');
        choosePartner(first);
    };
    function choosePartner(first, fromList = false) {
        if (demo || simpleMode || !savedConnections.some(c => sameDevice(c, first)))
            return;
        if (awaitingConnection || isBle(first) || isMicroDevice(first))
            return;
        const partners = groupable().filter(c => !sameDevice(c, first));
        const goFirst = () => $('createPair').click();
        function select(second) {
            if (![first, second].every(m => savedConnections.some(s => sameDevice(s, m)))) {
                hideDialog('groupDialog');
                return;
            }
            const members = [first, second].map(x => ({ serial: String(x.serial), unit: Number(x.unit) }));
            const existing = groups.find(g => groupKey(g) === groupKey({ members }));
            editGroup(existing || { members, mode: 'separate' }, fromList && partners.length === 1 ? goFirst : () => choosePartner(first, fromList), members);
        }
        // Preserve the explicit choice of the leading inverter even with just two devices.
        if (fromList && partners.length === 1) {
            select(partners[0]);
            return;
        }
        groupSheet(T('З ким об’єднати?'), partners.map(c => {
            const b = choice(groupMemberName(c) + ' · ' + c.host + ' · ' + serialLabel(c, true), () => select(c));
            b.dataset.partner = c.serial;
            b.dataset.unit = c.unit;
            return b;
        }), fromList ? goFirst : null);
    }
    function editGroup(saved, prev = null, members = saved.members) {
        var _b;
        // The group key ignores order. Preview the requested leader without changing
        // the running group, and keep each source attached to its physical device.
        const g = Object.assign(Object.assign({}, saved), { members });
        let mode = g.mode;
        const description = document.createElement('p');
        description.className = 'hint groupName';
        description.textContent = groupName(g);
        const sameName = groupMemberName(g.members[0]) === groupMemberName(g.members[1]);
        const memberText = (m, i) => {
            const entry = savedConnections.find(c => sameDevice(c, m));
            return '№' + (i + 1) + ' · ' + (sameName && entry ? (isTcp(entry) ? entry.host + ' · U' + entry.unit : serialLabel(entry, true)) : groupMemberName(m));
        };
        if (sameName)
            description.textContent = g.members.map(memberText).join(' + ');
        const sources = document.createElement('div');
        sources.className = 'groupSources';
        sources.hidden = mode !== 'sum';
        const selected = {};
        for (const key of ['grid', 'load']) {
            const label = document.createElement('label'), select = document.createElement('select');
            label.textContent = T(key === 'grid' ? 'Мережа' : 'Навантаження');
            select.dataset.source = key;
            [T('Сума'), ...g.members.map(memberText)].forEach((text, i) => select.add(new Option(text, String(i))));
            const source = (_b = saved.sources) === null || _b === void 0 ? void 0 : _b[key];
            const original = [1, 2].includes(source) ? saved.members[source - 1] : null;
            select.value = String(original ? members.findIndex(m => sameDevice(m, original)) + 1 : 0);
            selected[key] = select;
            label.append(select);
            sources.append(label);
        }
        const hint = document.createElement('p');
        hint.className = 'hint';
        hint.textContent = T('Якщо один інвертор уже показує загальну потужність, вибери його для цього показника.');
        sources.append(hint);
        const modes = ['separate', 'sum'].map(key => {
            const b = choice(T(key === 'sum' ? 'Сума' : 'Показати окремо'), () => {
                mode = key;
                sources.hidden = mode !== 'sum';
                for (const option of modes)
                    option.setAttribute('aria-pressed', String(option.dataset.mode === mode));
            });
            b.dataset.mode = key;
            b.setAttribute('aria-pressed', String(key === mode));
            return b;
        });
        const save = choice(T(groups.includes(saved) ? 'Застосувати' : 'Створити групу'), () => {
            if (!g.members.every(m => savedConnections.some(e => sameDevice(m, e)))) {
                hideDialog('groupDialog');
                return;
            }
            saved.members = members;
            saved.sources = { grid: Number(selected.grid.value), load: Number(selected.load.value) };
            saved.mode = mode;
            if (!groups.includes(saved))
                groups.push(saved);
            hideDialog('groupDialog');
            selectGroup(saved);
        }, true);
        save.id = 'saveGroup';
        const buttons = document.createElement('div');
        buttons.className = 'pairModes';
        buttons.append(...modes);
        groupSheet(T('Як показувати групу?'), [description, buttons, sources, save], prev);
    }
    function renderGroupEntry(g, list, rail) {
        const active = g === group;
        const title = T('Група {numbers}', { numbers: g.members.map(m => savedConnections.findIndex(c => sameDevice(c, m)) + 1).join(' + ') });
        const modeText = T(g.mode === 'sum' ? 'Сума' : 'Дві картки');
        const labels = g.members.map(m => pickerLabel(savedConnections.find(c => sameDevice(c, m)) || m));
        const wrap = document.createElement('div');
        wrap.className = 'rail-device-wrap group-entry' + (active ? ' is-active' : '');
        const pick = choice('', () => selectGroup(g));
        pick.className = 'rail-device';
        const description = [title, modeText, ...labels].join(' · ');
        pick.setAttribute('aria-label', description);
        pick.title = description;
        const caption = document.createElement('strong');
        caption.textContent = title + ' · ' + modeText;
        pick.append(caption);
        if (active)
            pick.setAttribute('aria-current', 'true');
        for (const label of labels) {
            const line = document.createElement('span');
            line.className = 'group-member-label';
            line.textContent = label;
            pick.append(line);
        }
        function groupMenu() {
            const menu = moreButton('entry-more');
            menu.setAttribute('aria-label', T('Дії з групою') + ' · ' + title);
            menu.onclick = () => groupSheet(title, [
                choice(T('Змінити режим'), () => editGroup(g, () => menu.click())),
                choice(T('Роз’єднати групу'), () => {
                    try {
                        localStorage.removeItem(wideGroupKey(g));
                    }
                    catch (_b) { }
                    const wasActive = g === group;
                    groups = groups.filter(x => x !== g);
                    hideDialog('groupDialog');
                    if (wasActive) {
                        const first = savedConnections.find(c => sameDevice(c, g.members[0]));
                        leaveGroup();
                        if (first)
                            selectSaved(first);
                    }
                    persistGroups();
                    renderSaved();
                })
            ]);
            return menu;
        }
        wrap.append(pick, groupMenu());
        if (active)
            rail.prepend(wrap);
        else
            rail.append(wrap);
        const details = document.createElement('small');
        details.textContent = labels.join(' · ');
        addPickerRow(list, g.members, active, caption.textContent, details, groupMenu(), () => selectGroup(g));
    }
    function groupCardControls(card, readonly) {
        for (const button of [card.gear, card.appearanceTrigger]) {
            button.style.visibility = readonly ? 'hidden' : '';
        }
    }
    function selectGroup(g) {
        var _b;
        clearWifiOff();
        station.close();
        if (demo || !g.members.every(m => savedConnections.some(c => sameDevice(c, m))))
            return;
        suspendedGroup = null;
        cancelDiscovery();
        clearAttempt();
        hideDialog('savedDialog');
        hideDialog('groupDialog');
        extras.block(g.mode === 'sum');
        sumContextReady = g.mode === 'sum';
        if (sumContextReady)
            extras.sumMembers(g.members.map(m => savedConnections.find(c => sameDevice(c, m))));
        LiveGraph.reset();
        resetFrames();
        group = g;
        homeWidget.selectGroupSource();
        (_b = window.TehnikaLook) === null || _b === void 0 ? void 0 : _b.activate(g.members[0]);
        groupToken = String(++groupSeq);
        groupCycle = [-1, -1];
        groupLatest = [null, null];
        groupIssue = ['', ''];
        groupTotal = null;
        persistGroups();
        indicators.context(null, '');
        indicators.context(memberConnection(0), '');
        settings.context(null, '');
        $('empty').hidden = true;
        $('mpptNotice').hidden = true;
        $('retry').hidden = true;
        clearFailure();
        lcd.back();
        lcd.setTelemetry({}, null, 0);
        lcd.setStale(true);
        groupCardControls(lcd, true);
        $('pageToggle').before($('groupSecond'));
        $('groupSecond').hidden = g.mode !== 'separate';
        if (g.mode === 'separate') {
            if (!secondLcd) {
                $('groupSecond').insertAdjacentHTML('beforeend', '<tehnika-lcd></tehnika-lcd>');
                secondLcd = $('groupSecond').querySelector('tehnika-lcd');
                secondExtras = EnergyExtras.create({ lcd: secondLcd, staleMillis: () => Math.max(30000, configuration.seconds() * 2000 + 10000) });
                groupCardControls(secondLcd, true);
                if (simpleMode)
                    lockCard(secondLcd, true);
            }
            syncInterfaceAppearance();
            secondLcd.setTelemetry({}, null, 0);
            secondLcd.setStale(true);
        }
        $('groupTileSource').hidden = false;
        tab('main');
        renderSaved();
        showActiveTile();
        refreshGroupAge();
        native('startGroup', JSON.stringify({ id: groupToken, members: g.members, mode: g.mode }));
        configuration.sync();
    }
    function leaveGroup(temporary = false) {
        var _b;
        if (!group)
            return;
        homeWidget.reset(!temporary);
        clearWifiOff();
        resetFrames();
        $('groupNotice').hidden = true;
        LiveGraph.reset();
        group = null;
        if (!temporary)
            (_b = window.TehnikaLook) === null || _b === void 0 ? void 0 : _b.activate(config);
        groupToken = '';
        groupLatest = [null, null];
        groupTotal = null;
        groupIssue = ['', ''];
        if (!temporary) {
            persistGroups();
            native('stopGroup');
        }
        groupCardControls(lcd, false);
        $('groupSecond').hidden = true;
        secondLcd === null || secondLcd === void 0 ? void 0 : secondLcd.setPaused(true);
        secondLcd === null || secondLcd === void 0 ? void 0 : secondLcd.remove();
        secondLcd = null;
        secondExtras === null || secondExtras === void 0 ? void 0 : secondExtras.destroy();
        secondExtras = null;
        extras.block(false);
        extras.update(lastSnapshot);
        $('groupTileSource').hidden = true;
        lcd.before($('groupSecond'));
        const sample = sameEndpoint(config, lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.connection) ? lastSnapshot : null;
        lcd.setTelemetry((sample === null || sample === void 0 ? void 0 : sample.values) || {}, (sample === null || sample === void 0 ? void 0 : sample.nominal) || null, (sample === null || sample === void 0 ? void 0 : sample.at) || 0);
        indicators.context(config, (sample === null || sample === void 0 ? void 0 : sample.profile) || '');
        settings.context(config, (sample === null || sample === void 0 ? void 0 : sample.profile) || '');
        $('empty').hidden = !!config;
        $('profileLabel').textContent = T((sample === null || sample === void 0 ? void 0 : sample.profileLabel) || '');
        $('mpptNotice').hidden = (sample === null || sample === void 0 ? void 0 : sample.mppts) !== 0;
        deviceLabel();
        renderSaved();
        resumeStatus();
        configuration.sync();
        updateAge();
    }
    // A group key persists only serial + unit. Resolve the current endpoint before accepting readings.
    const memberConnection = i => savedConnections.find(c => sameDevice(c, group === null || group === void 0 ? void 0 : group.members[i]));
    const summing = () => (group === null || group === void 0 ? void 0 : group.mode) === 'sum';
    const memberLabel = i => '№' + (i + 1) + ' · ' + groupMemberName(group.members[i]);
    const sourceFor = k => { var _b; return (k === 'grid' || k === 'load') && [1, 2].includes((_b = group === null || group === void 0 ? void 0 : group.sources) === null || _b === void 0 ? void 0 : _b[k]) ? group.sources[k] - 1 : -1; };
    const powerKeys = { pv_power_sensor: 'pv', grid_power_sensor: 'grid', battery_power_sensor: 'battery', load_power_sensor: 'load' };
    let groupFrames = new Map(), groupMeta = null, groupFloor = -1, groupPendingAt = 0;
    function resetFrames(floor = -1) {
        groupFrames.clear();
        groupFloor = floor;
        groupMeta = null;
        groupPendingAt = 0;
        tileEvent = null;
    }
    function frameFor(cycle) {
        if (!groupFrames.has(cycle))
            groupFrames.set(cycle, { cycle, pair: [null, null], energy: [null, null] });
        for (const key of groupFrames.keys())
            if (key < Math.max(...groupCycle) - 1)
                groupFrames.delete(key);
        return groupFrames.get(cycle);
    }
    function combine(values, key, rule = 'sum') {
        const i = sourceFor(key);
        if (i >= 0)
            return Number.isFinite(values[i]) ? values[i] : null;
        const [a, b] = values;
        if (!Number.isFinite(a) || !Number.isFinite(b))
            return null;
        return rule === 'mean' ? (a + b) / 2 : rule === 'max' ? Math.max(a, b) : a + b;
    }
    function sumGroup(frame) {
        var _b, _c;
        const [a, b] = frame.pair, values = {};
        for (const key of ['pv', 'grid', 'load', 'battery', 'soc']) {
            values[key] = combine([a.values[key], b.values[key]], key, key === 'soc' ? 'mean' : 'sum');
        }
        const states = [a.values.stateCode, b.values.stateCode];
        values.stateCode = states.includes(4) ? 4 : states.includes(3) ? 3 : states[0] === states[1] ? states[0] : null;
        const grid = [a.values.gridConnected, b.values.gridConnected];
        values.gridConnected = sourceFor('grid') >= 0 ? grid[sourceFor('grid')] : grid.includes(1) ? 1 : grid.every(v => v === 0) ? 0 : null;
        return Object.assign(Object.assign({}, frame), { at: Math.min(a.at, b.at), measuredAtMono: Math.min(a.measuredAtMono, b.measuredAtMono), values, nominal: a.nominal > 0 && b.nominal > 0 ? a.nominal + b.nominal : null, profile: ((_b = a.profile) === null || _b === void 0 ? void 0 : _b.startsWith('p3')) && ((_c = b.profile) === null || _c === void 0 ? void 0 : _c.startsWith('p3')) ? 'p3-group' : 'p1-group' });
    }
    function groupAge(sample) { return sample ? Math.max(0, Math.floor(Math.max(Date.now() - sample.at, performance.now() - sample.measuredAtMono) / 1000)) : Infinity; }
    function ageCaption(sample) {
        const sec = groupAge(sample);
        return Number.isFinite(sec) ? T(sec >= staleSeconds() ? 'Застарілі дані · {age} с тому' : sec >= delayedSeconds() ? 'Затримка оновлення · {age} с тому' : 'Оновлено · {age} с тому', { age: sec }) : T('Очікуємо дані');
    }
    // Only numeric readings with common units and a known physical meaning are combined.
    // Unrelated device-specific registers stay on member 1 and are labelled as such.
    function metricRule(id) {
        if (Object.hasOwnProperty.call(powerKeys, id) || id === 'battery_sensor')
            return 'main';
        if (/^(battery|grid|load|output|generator)_(l[123]_)?(voltage|frequency)_sensor$/.test(id))
            return 'mean';
        if (/^(battery_|dc_)?temperature_sensor$/.test(id))
            return 'max';
        if (/^(battery|grid|load|output|generator|load_ups|load_consumption)_(l[123]_)?(current|power)_sensor$/.test(id) ||
            /^(today|total)_(production|energy|load_consumption|battery_charge|battery_discharge|energy_import|energy_export|losses)_sensor$/.test(id) ||
            /^(generator_energy(_today)?|power|power_losses)_sensor$/.test(id))
            return 'sum';
        return 'first';
    }
    function metricSource(id) {
        return /^(grid_|(today|total)_energy_(import|export)_)/.test(id) ? 'grid' : /^(load_|(today|total)_load_consumption_)/.test(id) ? 'load' : '';
    }
    function freshValue(sample, id, now) {
        if (!sample || !Number.isFinite(sample.at) || sample.at > now + 2000 || !Number.isFinite(sample.value))
            return null;
        const cadence = /^total_|^generator_energy_sensor/.test(id) ? 300000 : /^today_|^generator_energy_today/.test(id) ? 60000 : id.includes('temperature') ? 30000 : 0;
        const ttl = Math.max(staleSeconds() * 1000, cadence * 2 + 10000);
        if (now - sample.at >= ttl || now >= sample.expires)
            return null;
        if (/^today_|^generator_energy_today/.test(id) && new Date(sample.at).toDateString() !== new Date(now).toDateString())
            return null;
        return sample;
    }
    function groupReadings() {
        const g = groupTotal, now = Date.now(), values = {};
        if (!g || groupAge(g) >= staleSeconds())
            return values;
        const make = (value, at, first = false) => ({ value, at, first, expires: g.at + staleSeconds() * 1000, delayAt: g.at + delayedSeconds() * 1000 });
        for (const [id, k] of Object.entries(powerKeys))
            values[id] = make(g.values[k], g.at);
        const soc = lcd.batteryDisplay;
        if ((soc === null || soc === void 0 ? void 0 : soc.aggregate) && soc.mode === 'soc')
            values.battery_sensor = Object.assign(Object.assign({}, make(soc.soc, g.at)), { aggregate: true });
        const [a, b] = g.energy.map(e => (e === null || e === void 0 ? void 0 : e.values) || {});
        for (const id of new Set([...Object.keys(a), ...Object.keys(b)])) {
            const rule = metricRule(id);
            if (rule === 'main')
                continue;
            if (rule === 'first') {
                if (a[id] && now - a[id].at < Math.max(staleSeconds() * 1000, 2 * (periods.get(id) || 0) + 10000) && a[id].at <= now + 2000)
                    values[id] = Object.assign(Object.assign({}, a[id]), { first: true, expires: g.at + staleSeconds() * 1000, delayAt: g.at + delayedSeconds() * 1000 });
                continue;
            }
            const src = metricSource(id), idx = sourceFor(src);
            if (idx < 0 && /^(grid|load|output)_l[123]_/.test(id) && g.pair[0].profile.startsWith('p3') !== g.pair[1].profile.startsWith('p3'))
                continue;
            if (id === 'load_l1_current_sensor' && g.profile === 'p1-group' && g.values.gridConnected !== 0)
                continue;
            const pair = [a, b].map(v => freshValue(v[id], id, now));
            const val = combine(pair.map(x => x === null || x === void 0 ? void 0 : x.value), src, rule);
            if (Number.isFinite(val))
                values[id] = make(val, idx >= 0 ? pair[idx].at : Math.min(pair[0].at, pair[1].at));
        }
        return values;
    }
    function paintGroupTiles() {
        var _b;
        if (!summing())
            return;
        const values = groupReadings();
        if (groupMeta) {
            indicators.snapshot(Object.assign(Object.assign({}, groupMeta), { values }));
            configuration.updateTiles();
        }
        (_b = window.drawWideNow) === null || _b === void 0 ? void 0 : _b.call(window, values);
    }
    function refreshGroupAge() {
        if (!group)
            return;
        const sum = summing(), sample = sum ? groupTotal : groupLatest[0];
        deviceLabel();
        $('profileLabel').textContent = sum ? groupName(group) : ageCaption(groupLatest[0]);
        const size = groupTotal === null || groupTotal === void 0 ? void 0 : groupTotal.nominal;
        const sourceLabels = ['grid', 'load'].filter(k => sourceFor(k) >= 0).map(k => T(k === 'grid' ? 'Мережа' : 'Навантаження') + ' №' + (sourceFor(k) + 1));
        $('groupTileSource').textContent = T('Плитки · {name}', { name: sum ? (size ? T('Група {kw} кВт', { kw: new Intl.NumberFormat(I18n.locale).format(size / 1000) }) : T('Група · сума')) : memberLabel(0) }) + (sum && sourceLabels.length ? ' · ' + sourceLabels.join(' · ') : '');
        if (!sum) {
            $('groupSecondLabel').textContent = memberLabel(1);
            $('groupSecondAge').textContent = ageCaption(groupLatest[1]);
            secondLcd === null || secondLcd === void 0 ? void 0 : secondLcd.setStale(groupAge(groupLatest[1]) >= staleSeconds());
        }
        const latest = Math.max(...groupCycle);
        const waiting = [0, 1].filter(i => !groupLatest[i] || groupLatest[i].cycle < latest || groupAge(groupLatest[i]) >= delayedSeconds() || sum && !groupLatest[i].inCycle || groupIssue[i]);
        const permanent = groupIssue.find(issue => issue && ['error', 'profile-required', 'permission-settings', 'permission-denied'].includes(issue.kind));
        const incomplete = sum && (!groupTotal || groupTotal.cycle < latest || groupAge(groupTotal) >= delayedSeconds());
        if (incomplete || waiting.length) {
            if (!groupPendingAt)
                groupPendingAt = performance.now();
        }
        else
            groupPendingAt = 0;
        const warn = permanent || groupIssue.some(e => e && e.kind !== 'connecting') || groupPendingAt && performance.now() - groupPendingAt >= 1500 || sum && groupAge(groupTotal) >= delayedSeconds() && !!groupTotal;
        const names = waiting.map(memberLabel).join(', ');
        const detail = waiting.length ? T('Очікуємо: {names}', { names }) : incomplete ? T('Очікуємо спільний цикл') : T('Підключено');
        $('connection').textContent = !foreground ? T('Опитування призупинено') : permanent ? memberLabel(groupIssue.indexOf(permanent)) + ' · ' + I18n.message(permanent.message) : detail;
        $('connection').dataset.kind = permanent ? 'error' : warn ? 'retrying' : 'connected';
        $('retry').hidden = true;
        clearFailure();
        $('age').textContent = sum ? ageCaption(groupTotal) : '';
        const note = $('groupNotice');
        note.hidden = !foreground || !sum || !warn;
        if (!note.hidden) {
            const age = groupAge(groupTotal);
            const live = groupLatest.findIndex((x, i) => x && !waiting.includes(i) && Number.isFinite(x.values.load));
            const extra = Number.isFinite(age) ? T('Остання сума {age} с тому', { age }) :
                live >= 0 ? T('Навантаження') + ' №' + (live + 1) + ' · ' + new Intl.NumberFormat(I18n.locale, { maximumFractionDigits: 2 }).format(groupLatest[live].values.load / 1000) + ' ' + T('кВт') : '';
            note.textContent = detail + (extra ? '\n' + extra : '');
        }
        lcd.setStale(groupAge(sample) >= staleSeconds());
        indicators.freshness(groupAge(sample) >= staleSeconds());
        if (sum)
            paintGroupTiles();
    }
    function publishFrame(frame) {
        var _b;
        if (!frame || frame.cycle <= ((_b = groupTotal === null || groupTotal === void 0 ? void 0 : groupTotal.cycle) !== null && _b !== void 0 ? _b : -1) || !frame.pair.every(x => (x === null || x === void 0 ? void 0 : x.inCycle) && groupAge(x) < staleSeconds()))
            return;
        const [a, b] = frame.pair;
        const period = configuration.seconds() * 1000;
        const grace = a.withinWindow || b.withinWindow ? Math.min(period / 4, 2000) : 0;
        if (Math.abs(a.at - b.at) > period + grace)
            return;
        groupTotal = sumGroup(frame);
        LiveGraph.accept('sum:' + groupToken, groupTotal.at, groupTotal.values, 'sum', configuration.seconds());
        lcd.setTelemetry(groupTotal.values, groupTotal.nominal, groupTotal.at);
        if (!sumContextReady) {
            extras.sumMembers([memberConnection(0), memberConnection(1)]);
            sumContextReady = true;
        }
        for (const x of frame.pair)
            extras.sumTelemetry(x);
        for (const e of frame.energy)
            if (e)
                extras.sumEnergy(e);
        homeWidget.accept(groupTotal);
    }
    window.onGroupTelemetry = data => {
        var _b;
        if (!group || !foreground || (data === null || data === void 0 ? void 0 : data.groupId) !== groupToken || ![0, 1].includes(data.member) || !Number.isSafeInteger(data.cycle) || data.cycle <= groupFloor ||
            !Number.isFinite(data.at) || data.at <= 0 || data.at > Date.now() + 2000 || Date.now() - data.at >= staleSeconds() * 1000 || !data.values || typeof data.profile !== 'string')
            return;
        const i = data.member;
        if (!sameEndpoint(memberConnection(i), data.connection) || data.cycle < groupCycle[i] || data.cycle === ((_b = groupLatest[i]) === null || _b === void 0 ? void 0 : _b.cycle))
            return;
        if (wifiOff && !groupIssue[1 - i])
            clearWifiOff();
        data = Object.assign(Object.assign({}, data), { inCycle: data.inCycle === true || data.withinWindow === true, measuredAtMono: performance.now() - Math.max(0, Date.now() - data.at) });
        rememberDevice(data);
        if (rememberNominal(data.connection, data.nominal)) {
            renderSaved();
            deviceLabel();
        }
        groupLatest[i] = data;
        groupCycle[i] = data.cycle;
        groupIssue[i] = '';
        configuration.sync();
        const frame = frameFor(data.cycle);
        if (frame)
            frame.pair[i] = data;
        if (i === 0) {
            indicators.context(data.connection, data.profile);
            if (!summing())
                extras.update(data);
        }
        if (!summing() && i === 0)
            LiveGraph.accept('pair:' + groupToken, data.at, data.values, 'pair', configuration.seconds());
        if (!summing()) {
            (i === 0 ? lcd : secondLcd).setTelemetry(data.values, data.nominal, data.at);
            if (i === 1)
                secondExtras === null || secondExtras === void 0 ? void 0 : secondExtras.update(data);
        }
        else
            publishFrame(frame);
        if (i === 0 && !summing())
            homeWidget.accept(data);
        refreshGroupAge();
    };
    window.onGroupEnergy = e => {
        var _b, _c, _e, _f, _g;
        if (!group || !foreground || (e === null || e === void 0 ? void 0 : e.groupId) !== groupToken || ![0, 1].includes(e.member) || !sameEndpoint(memberConnection(e.member), e.connection))
            return;
        const cycle = (_b = e.cycle) !== null && _b !== void 0 ? _b : (_c = groupLatest[e.member]) === null || _c === void 0 ? void 0 : _c.cycle, frame = groupFrames.get(cycle);
        if (!frame || ((_e = frame.pair[e.member]) === null || _e === void 0 ? void 0 : _e.profile) !== e.profile || cycle <= groupFloor)
            return;
        frame.energy[e.member] = e;
        if (summing()) {
            if ((groupTotal === null || groupTotal === void 0 ? void 0 : groupTotal.cycle) === cycle) {
                extras.sumEnergy(e);
                paintGroupTiles();
            }
        }
        else if (((_f = groupLatest[e.member]) === null || _f === void 0 ? void 0 : _f.cycle) === cycle)
            (_g = (e.member === 0 ? extras : secondExtras)) === null || _g === void 0 ? void 0 : _g.receive(e);
    };
    window.onGroupStatus = data => {
        if (!group || !foreground || (data === null || data === void 0 ? void 0 : data.groupId) !== groupToken || ![0, 1].includes(data.member) || !Number.isSafeInteger(data.cycle) || data.cycle <= groupFloor || data.cycle < groupCycle[data.member])
            return;
        groupCycle[data.member] = data.cycle;
        groupIssue[data.member] = data.kind === 'connected' ? '' : data;
        refreshGroupAge();
    };
    configuration.sync();
    {
        const historyItems = [
            ['Читання даних', 'Уточнено показники TOU, нульові лічильники та визначення профілів.', 'Звірити пороги SOC із дисплеєм.'],
            ['Генератор та час АКБ', 'Додано порт GEN, Smart Load, Microinverter і першу оцінку часу АКБ.', 'Звірити режим порту.'],
            ['Сумісність LP1', 'Покращено підключення LP1. Час АКБ можна було додати як плитку.', 'Перевірити підключення однофазної моделі.'],
            ['Меню АКБ', 'Додано перегляд лімітів та оцінку резерву за поточним навантаженням.', 'Зіставити струми з інвертором.'],
            ['Горизонтальний режим', 'Оновлено меню Т, підтримку Voltage та середній SOC у групі.', 'Повернути телефон горизонтально.'],
            ['Смуга часу АКБ', 'Час перенесено з плиток під LCD. Враховано активну ціль TOU за підтвердженого заряду від мережі.', 'Звірити прогноз із ціллю TOU.'],
            ['До дев’яти плиток', 'Пришвидшено появу часу АКБ, додано відновлення зв’язку з локальним логером V5.', 'Зменшити й відновити кількість плиток.'],
            ['Значки та шкали', 'Додано 30 значків, компактний режим і спільні стилі шкал.', 'Перевірити підбір значків.'],
            ['Енергія АКБ', 'Оновлено шапку, навігацію, шкали окремих плиток і перевірку потужності GRID та LOAD. Додано оцінку кВт·год.', 'Звірити енергію зі станом заряду.', 'Перевірити окремі шкали.']
        ];
        const showExtra = (title) => { $('extraTitle').textContent = T(title); const b = $('extraBody'); b.replaceChildren(); open('extra'); $('extra').scrollTop = 0; return b; };
        $('extraClose').onclick = () => hideDialog('extra');
        function row(b, t, action) {
            const el = document.createElement(action ? 'button' : 'p');
            el.textContent = t;
            if (action) {
                el.className = 'full';
                el.onclick = () => { hideDialog('extra'); action(); };
            }
            b.append(el);
        }
        window.showTileMetric = (txt, edit, scaleHint) => {
            const b = showExtra('Показник');
            row(b, txt);
            if (scaleHint)
                row(b, scaleHint);
            row(b, T('Змінити показник'), edit);
        };
        $('entry').onclick = () => {
            if (simpleMode)
                return;
            form();
            directEntry(true);
            $('manualEntry').open = true;
            $('connectionDialog').scrollTop = 0;
            $('host').focus({ preventScroll: true });
        };
        $('visual').onclick = () => { configuration.close(false); tab('main'); lcd.scrollIntoView({ block: 'nearest' }); lcd.openAppearance('looks'); };
        $('fontSetting').slot = 'font';
        lcd.append($('fontSetting'));
        $('configHome').append(document.querySelector('[data-config=interval]'), document.querySelector('[data-config=simple]'));
        $('groupsTrial').onclick = () => $('manageSaved').click();
        const aboutBtn = document.createElement('button');
        aboutBtn.id = 'appAbout';
        const aboutLabel = () => { aboutBtn.textContent = T('Про застосунок') + '  ·  5.0'; };
        aboutLabel();
        window.addEventListener('languagechange', aboutLabel);
        aboutBtn.className = 'full';
        aboutBtn.onclick = () => $('about').click();
        $('toolsPanel').append(aboutBtn);
        $('about').hidden = true;
        const version = '5.0', unread = () => {
            try {
                return !localStorage.getItem('seen' + version);
            }
            catch (_a) {
                return true;
            }
        };
        $('toolsTab').classList.toggle('unread', unread());
        $('aboutHistory').querySelector('small').hidden = !unread();
        $('aboutHistory').onclick = () => $('logTrial').click();
        $('logTrial').onclick = () => {
            const b = showExtra('Історія змін');
            $('toolsTab').classList.remove('unread');
            $('aboutHistory').querySelector('small').hidden = true;
            try {
                localStorage.setItem('seen' + version, '1');
            }
            catch (_a) { }
            const all = historyItems.concat([[
                    'Огляд і деталі',
                    'На головному екрані проведіть ліворуч, щоб побачити час АКБ і плитки. Проведіть праворуч для повернення. Застосунок запам’ятає обраний екран. Після оновлення над вашими плитками з’являться чотири великі. Після першого встановлення під ними буде шість порожніх плиток. Торкніться порожньої плитки, щоб вибрати показник. Угорі можна вибрати інвертор і переглянути стан зв’язку. Кнопки внизу переміщуються за останню плитку, якщо бракує місця.',
                    'Відкрийте «Деталі» й перезапустіть застосунок. Перевірте, чи відкрився той самий екран.',
                    'Звірте збережені інвертори, малі плитки та шкали. Над ними мають з’явитися чотири великі плитки.',
                    'Згорніть і розгорніть «Плитки» біля часу АКБ. Перевірте «Інструменти» та «Параметри» внизу екрана.'
                ], I18n.language === 'uk' ? [
                    'Меню та свайпи',
                    'Інструменти й параметри зібрано в меню з повзунками.',
                    'Проведіть пальцем під карткою в обидва боки. Спробуйте той самий жест на картці — екран має залишитися на місці.',
                    'Відкрийте меню й перевірте збережені інвертори та налаштування плиток.',
                    'Перезапустіть застосунок і перевірте, чи відкрилася остання вкладка.'
                ] : ['Menu and swipes', 'Tools and settings are in the sliders menu.',
                    'Swipe below the LCD. A gesture on the LCD should leave the view unchanged.',
                    'Check saved inverters and tiles in the menu.', 'Restart and check your last tab.']]);
            all.push(I18n.language === 'uk' ? [
                'Знайомство із застосунком',
                'На старті можна вибрати мову й відкрити деморежим без обладнання. Перед поширенням діагностики можна переглянути технічний звіт.',
                'Переглянь «Огляд» та «Деталі» в деморежимі.',
                'Відкрий політику конфіденційності в меню.'
            ] : ['Getting started', 'Choose a language and explore the offline demo on the welcome screen. You can now preview a technical report before sharing it.',
                'Explore Overview and Details in the demo.', 'Find the privacy policy in the menu.']);
            all.push(I18n.language === 'uk' ? [
                'Оновлення показників і свайпи',
                'Плитки оновлюються з урахуванням типу даних. Годинник позначає затримку. Уточнено фазність і відображення вихідного струму окремих однофазних моделей. Прибрано спалах привітання під час запуску.',
                'Перевірте короткий свайп під карткою та вертикальне прокручування.',
                'Згорніть плитки й розгорніть знову. Звірте показники після відновлення зв’язку.'
            ] : ['Readings and swipes', 'Tile refresh rates now depend on the reading. A clock marks delayed values. Phase count and output current have been corrected for selected single-phase inverters. The welcome image no longer flashes at startup.',
                'Try a short swipe below the main card and scroll vertically.',
                'Collapse and reopen the tiles. Check readings after reconnecting.']);
            all.push(I18n.language === 'uk' ? [
                'Групи та інформація про інвертори',
                'У режимі «Сума» табло й плитки показують потужність за даними обох інверторів. Уточнено показник LD для однофазних моделей.',
                'У верхньому списку натисніть ⓘ біля інвертора або групи. Активне підключення залишиться без змін.',
                'Відкрийте меню з повзунками й виберіть UA або EN.'
            ] : ['Groups and device information',
                'In Sum mode, the display and tiles show power from both inverters. LD readings have been corrected for single-phase models.',
                'Tap ⓘ next to an inverter or group in the top list to view its details without switching connections.',
                'Open the sliders menu and select UA or EN.']);
            all.push(I18n.language === 'uk' ? [
                'Підключення та стабільність',
                'Підтверджений логер можна вибрати до завершення пошуку. Покращено повторне підключення, обробку неповних показників і оновлення даних після зміни часу.',
                'Спробуйте додати інвертор зі списку під час пошуку.',
                'Звірте показники мережі, навантаження, сонячних панелей та АКБ.'
            ] : ['Connection and stability',
                'You can select an identified logger while discovery continues. We improved reconnection, handling of incomplete readings and updates after clock changes.',
                'Try adding an inverter while discovery is running.',
                'Check grid, load, PV and battery readings.']);
            all.push(I18n.language === 'uk' ? [
                'Пошук через Wi-Fi та VPN',
                'Автопошук перевіряє Wi-Fi та активний VPN. Можна ввести IP і SN вручну в будь-який момент. Якщо Wi-Fi вимкнено, підказка допоможе відкрити налаштування. На сторінці «АКБ 3» уточнено назву протоколу BMS.',
                'Відкрийте «Додати пристрій» і натисніть «Знайти інвертор». Звірте мережу та серійний номер логера.',
                'Щоб додати інший логер, відкрийте «Ввести IP та SN вручну» навіть за наявності результатів.'
            ] : [
                'Wi-Fi and VPN discovery',
                'Auto search checks Wi-Fi and an active VPN. You can enter the IP and serial number at any time. When Wi-Fi is off, a prompt lets you open Wi-Fi settings. The BMS protocol label on Battery 3 is clearer.',
                'Open Add device and tap Find inverter. Check the network and logger serial number.',
                'To add a different logger, use manual entry even if search has already found a device.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Показники плиток і звіт про з’єднання',
                'На плитці «Сонце» можна вибрати потужність у ватах для кожного входу PV. На трифазних інверторах для «Мережі» й «Навантаження» можна вибрати напругу, струм або потужність по фазах.',
                'Відкрийте «Деталі», торкніться великої плитки та виберіть показник. Після перезапуску перевірте, чи зберігся вибір.',
                'Натисніть індикатор зв’язку вгорі та перегляньте звіт. Після помилки звіт також доступний у формі підключення. Ви самі вирішуєте, чи надсилати його.'
            ] : [
                'Tile readings and connection report',
                'The Solar tile can show watts for each PV input. On three-phase inverters, the Grid and Load tiles can show voltage, current or power for each phase.',
                'Open Details, tap a large tile and select a reading. Restart the app to check that your choice is saved.',
                'Tap the connection indicator at the top to preview the report. You can also open it from the connection form after an error. You decide whether to share it.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'АКБ, меню та відновлення зв’язку',
                'Торкніться цифр над АКБ, щоб перемикати автоматичний режим, заряд у відсотках, напругу або обидва показники. Упорядкували меню, уточнили українські назви показників і покращили відновлення зв’язку після тривалого простою.',
                'У меню «Головний екран → АКБ на екрані» виберіть «Заряд + напруга». Перевірте, чи зберігся вибір після перезапуску.',
                'Поверніться після тривалої перерви й перевірте, чи оновлюються дані. Якщо ні, натисніть індикатор зв’язку вгорі та перегляньте звіт.'
            ] : [
                'Battery, menu and reconnection',
                'Tap the numbers above the battery to switch between automatic mode, charge percentage, voltage or both readings. We reorganized the menu, improved Ukrainian reading names and updated how the app reconnects after long idle periods.',
                'Open the battery display settings and select charge and voltage together. Restart the app and check that it remembers your choice.',
                'Return after a long break and check that the readings update. If they do not, tap the connection indicator at the top to view the report.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Нова тема «Скло»',
                'Після оновлення відкриється тема «Скло» з тлом «Дім на воді», прозорою поверхнею та палітрою «Крига». Вигляд автоматично змінюється разом зі світлим і темним режимами Android.',
                'Відкрийте «Оформлення». Спробуйте інше тло або матове скло. Тут також можна повернути попередню тему.',
                'Виберіть оформлення для кожного інвертора й перемкніться між ними. Переконайтеся, що вибір зберігся.'
            ] : [
                'New Glass theme',
                'Glass is now the default theme, with the Lake house background, clear glass and the Ice palette. Light and dark modes follow Android automatically.',
                'Open Appearance to try another background, switch to frosted glass or select your previous theme.',
                'Choose a different look for each inverter. Switch between them to check that your choices are saved.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Скляні віджети й таймер екрана',
                'На головному екрані Android тепер є віджети 4×2, 4×1 та 2×2. Додали шкали на плитках, уточнили українські назви показників і пояснення помилок у звіті про з’єднання. Для мови застосунку можна вибрати «Як у системі».',
                'Додайте віджет і відкрийте ТЕХНіКУ для першого зчитування. Після згортання натисніть ↻ на віджеті й перевірте час останнього виміру.',
                'У меню «Застосунок → Не вимикати екран» виберіть час або «Завжди». Екран залишатиметься ввімкненим, поки застосунок відкритий.'
            ] : [
                'Glass widgets and screen timer',
                'Add a 4×2, 4×1 or 2×2 widget to your Android home screen. More tiles have gauges, Ukrainian labels are clearer and the connection report explains errors in more detail. You can now select “Use system language”.',
                'Add a widget and open ТЕХНіКА for the first reading. Return to your home screen, tap ↻ on the widget and check the time of the last reading.',
                'In the app settings, open “Keep screen on” and choose a duration or “Always”. The screen stays on while the app is open.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Меню інвертора та горизонтальний режим',
                'Під шестернею зібрали вісім розділів інвертора. Додали сторінки мережі, смартпристроїв та інформації про інвертор. Риска означає, що значення недоступне. Перегляд не змінює налаштувань інвертора.',
                'Відкрийте «Смартпристрої» й виберіть Smart Switch. Натисніть ESC для повернення до списку.',
                'Поверніть телефон горизонтально. Якщо праворуч є плитки, натисніть кнопку з чотирма кутами, щоб розгорнути схему.'
            ] : [
                'Inverter menu and landscape view',
                'The gear opens eight inverter sections, including new grid, smart device and inverter information pages. A dash means the value is unavailable. Viewing settings leaves the inverter unchanged.',
                'Open Smart Devices and select Smart Switch. Tap ESC to return to the list.',
                'Rotate your phone to landscape. If tiles appear on the right, tap the four corners to expand the diagram.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Зв’язок, показники АКБ та віджети',
                'Якщо збережений логер змінив адресу, ТЕХНіКА перевіряє його в локальній мережі. У звіті видно повторні розбіжності між струмом, напругою та потужністю АКБ. Оновили віджети й шкалу напруги мережі.',
                'Якщо з’єднання зникло, натисніть «Знайти логер» у тій самій мережі Wi-Fi.',
                'Відкрийте плитку напруги. На шкалі 150–300 В риска позначає номінальну напругу.'
            ] : [
                'Connection, battery readings and widgets',
                'If a saved logger changes its address, the app checks for it on your local network. The report flags repeated discrepancies between battery current, voltage and power. Widgets and the grid voltage scale have been updated.',
                'If the connection drops, tap “Find logger” on the same Wi-Fi network.',
                'Open a grid voltage tile. The mark on the 150–300 V scale shows the nominal voltage.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'АВТО та Bluetooth',
                'Пошук перевіряє логери по черзі й показує потужність та фазність. Додано обмежений перегляд Bluetooth і пряме підключення до Wi-Fi логера. Уточнено пошук з активним VPN.',
                'У «Додати пристрій» натисніть АВТО та звірте знайдені інвертори.',
                'Виберіть «Продовжити пошук» або запустіть один спосіб вручну.'
            ] : [
                'AUTO and Bluetooth',
                'Search checks each logger and displays rated power and phases. Added a limited Bluetooth viewer, direct logger Wi-Fi and improved discovery with a VPN.',
                'Tap AUTO in Add device and check the inverters found.',
                'Choose Continue search or start a single method manually.'
            ]);
            const first03 = all.length - 1;
            all.push(I18n.language === 'uk' ? [
                'АВТО з увімкненим VPN',
                'SolarMan V5 перевіряє маршрути окремо для кожної адреси. Під час пошуку видно, чому АВТО перейшов до наступного способу. На пристроях без Bluetooth LE цей крок пропускається.',
                'Увімкніть VPN і натисніть синю кнопку «АВТО». Перевірте, які інвертори доступні через Wi-Fi та VPN.',
                'Виберіть інвертор і звірте його потужність та поточні показники.'
            ] : [
                'AUTO with a VPN',
                'SolarMan V5 checks each address separately. AUTO shows why it moved to the next method and skips Bluetooth LE on devices without it.',
                'Turn on your VPN and tap the blue AUTO button. Check which inverters are available over Wi-Fi and VPN.',
                'Select an inverter and check its rated power and current readings.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Перший запуск і пошук логера',
                'АВТО, Bluetooth і ручне підключення тепер на одному екрані. SolarMan V5 слухає перше з’єднання та перевіряє підказку локального DNS. Якщо після розпізнавання зв’язок перервався, пошук повторює читання цього інвертора один раз.',
                'Проведіть по моделі, затримайте палець і відпустіть.',
                'Запустіть АВТО з VPN та без нього. Звірте потужність і показники.'
            ] : [
                'First launch and logger search',
                'AUTO, Bluetooth and manual connections share one screen. SolarMan V5 now listens on the first connection and checks local DNS hints. A temporary loss of connection after identification triggers one more read for that inverter.',
                'Spin the model, hold it still and release it.',
                'Try AUTO with and without VPN. Check the power rating and live readings.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Bluetooth на головній картці',
                'Збережіть інвертор через Bluetooth. Між читаннями є пауза 30 секунд. За тривалої втрати зв’язку через Wi-Fi застосунок перевіряє, чи змінилася адреса логера. Для VPN діє звичайне повторне підключення.',
                'Підключіть інвертор через Bluetooth і відкрийте його зі списку після перезапуску.',
                'Знайдіть модель SG06 у розділі «Про застосунок».'
            ] : [
                'Bluetooth on the main card',
                'Save a Bluetooth connection. Reads are separated by 30 seconds. After a prolonged Wi-Fi outage, the app checks for a new logger address. VPN connections use the regular retry.',
                'Connect over Bluetooth and select the saved inverter after restarting.',
                'Find the SG06 model under About.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Мікроінвертор із чотирма MPPT',
                'Модель на 2,25 кВт має окрему картку з виходом AC і чотирма входами PV. SolarMan V5 та Bluetooth використовують той самий профіль.',
                'Виберіть АВТО або введіть цифровий серійний номер логера.',
                'Звірте потужність PV1–PV4 та вихід AC. У «Деталях» перевірте лічильники.'
            ] : [
                'Microinverter with four MPPTs',
                'The 2.25 kW model has its own card with AC output and four PV inputs. SolarMan V5 and Bluetooth use the same profile.',
                'Choose AUTO or enter the numeric logger serial number.',
                'Check PV1–PV4 and AC power. Open Details for energy counters.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Живі графіки та нове меню',
                'Графік показує до п’яти хвилин вимірів від моменту підключення. Для інверторів і груп тепер є спільний список. Поліпшено пошук логерів та оновлення плиток.',
                'Торкніться середньої крапки під карткою. Утримуйте палець на графіку, щоб побачити показники за вибраний час.',
                'Торкніться індикатора біля назви інвертора. Перегляньте звіт про з’єднання перед надсиланням файлу TXT.'
            ] : [
                'Live graphs and a new menu',
                'See up to five minutes of readings from the start of your connection. Inverters and groups share one list. Logger discovery and tile updates have also improved.',
                'Tap the middle dot below the card. Touch and hold the graph to see readings at a specific time.',
                'Tap the status indicator next to the inverter name. Preview the connection report before sharing the TXT file.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Стабільність моніторингу',
                'Після довгої перерви лічильники виробітку відновлюються за підтвердженими показами. Уточнено стан зв’язку та звіт про з’єднання.',
                'Поверніться до плиток після перерви. Перевірте виробіток за день і загалом.',
                'Після повернення в застосунок перевірте показники PV і заряд АКБ.'
            ] : [
                'Monitoring Stability',
                'After a long gap, production counters recover once readings are confirmed. Connection status and diagnostic reports are more accurate.',
                'Return to the tiles after a break. Check daily and total production.',
                'After resuming the app, check PV readings and battery charge.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Перевірка нового ядра',
                'Публічний інтерфейс 0.3.6 працює з новим ядром розпізнавання інверторів і читання показників.',
                'Порівняйте потужність, фазність і кількість MPPT з етикеткою інвертора.',
                'Звірте PV, мережу, АКБ і навантаження з екраном інвертора.'
            ] : [
                'Testing the new core',
                'The 0.3.6 interface uses the new core for inverter identification and live readings.',
                'Compare rated power, phase count and MPPT count with the inverter label.',
                'Compare PV, grid, battery and load readings with the inverter display.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Швидкий пошук і паспорт інвертора',
                'АВТО показує перший інвертор з даними, щойно його перевірено. Якщо швидкий пошук не дав показників, застосунок автоматично продовжить перевірку.',
                'Якщо інверторів кілька, натисніть «Шукати ще · поглиблено».',
                'Під карткою натисніть «Зібрати паспорт». Додайте фото етикетки й виберіть, кому надіслати ZIP з показниками та історією підключень.'
            ] : [
                'Fast search and inverter passport',
                'AUTO shows the first inverter as soon as readings are confirmed. If the fast search finds no readings, a deeper check starts automatically.',
                'If you have several inverters, tap “Find more · in-depth”.',
                'Tap “Collect passport” under the card. Add a photo of the nameplate and choose who receives the ZIP containing readings and connection history.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Фото й надсилання паспорта',
                'Після сканування додайте фото етикетки з камери або галереї.',
                'Поки паспорт відкритий, ZIP можна надіслати повторно або зберегти у файли.',
                'Після повернення з Telegram перевірте, чи можна повторно надіслати ZIP без сканування.'
            ] : [
                'Photo and passport sharing',
                'After scanning, add the nameplate photo from the camera or gallery.',
                'While the passport is open, you can share the ZIP again or save it to Files.',
                'Return from Telegram and check that you can send the ZIP again without rescanning.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Відновлення збору паспорта',
                'Після обриву зв’язку збір продовжиться, якщо вдасться підтвердити той самий інвертор. Для часткового звіту можна додати фото з камери й зберегти ZIP.',
                'Перевірте прогрес основних даних і всієї карти.',
                'Якщо бракує даних, спробуйте продовжити збір.'
            ] : [
                'Resume passport collection',
                'After a disconnect, collection resumes once the same inverter is verified. You can attach a camera photo and save a partial ZIP.',
                'Check progress for both primary data and the entire map.',
                'Try resuming an incomplete collection.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Адаптивний збір паспорта',
                'Застосунок підлаштовує швидкість під відповіді логера та дочитує пропуски. Після збору додайте фото з камери й надішліть ZIP.',
                'Перевірте лічильники основних даних і всієї карти.',
                'Після короткого збою дочекайтеся автоматичного продовження.'
            ] : [
                'Adaptive passport collection',
                'The app adjusts its pace to the logger and retries missing blocks. Add a camera photo and send the ZIP after collection.',
                'Check progress for primary data and the entire map.',
                'After a brief interruption, wait for automatic recovery.'
            ]);
            all.push(I18n.language === 'uk' ? [
                'Профілі за моделями',
                'В АВТО застосунок звіряє параметри інвертора з каталогом. Якщо є кілька варіантів, у відомостях про пристрій можна побачити можливі моделі.',
                'Звірте кількість MPPT і показники PV з екраном інвертора. На сумісних прошивках перевірте нові позначки в меню АКБ та Time of Use.',
                'Зберіть паспорт, додайте фото етикетки з камери або галереї та надішліть ZIP розробнику в особистому повідомленні.'
            ] : [
                'Model profiles',
                'AUTO compares the inverter with the model catalogue. If several models match, check the possible models in device information.',
                'Compare MPPT count and PV readings with the inverter display. Check the new Battery and Time of Use flags on supported firmware.',
                'Collect a passport, attach a nameplate photo from the camera or gallery and send the ZIP privately to the developer.'
            ]);
            const serviceVersions = ['4.0', '4.1', '4.2', '4.3', '4.4', version];
            const serviceStart = all.length - serviceVersions.length;
            all.forEach(([label, desc, ...checks], i) => {
                const d = document.createElement('details'), sum = document.createElement('summary');
                sum.textContent = (i >= serviceStart ? serviceVersions[i - serviceStart] : i >= first03 ? '0.3.' + (i - first03) : i >= historyItems.length ? '0.2.' + (i - historyItems.length) : '0.1.' + (25 + i)) + ' · ' + T(label);
                d.open = i === all.length - 1;
                d.append(sum);
                row(d, T(desc));
                row(d, T('Що спробувати'));
                checks.forEach((t, j) => {
                    const l = document.createElement('label'), c = document.createElement('input'), key = 'checked-' + i + '-' + j;
                    c.type = 'checkbox';
                    try {
                        c.checked = localStorage.getItem(key) === '1';
                    }
                    catch (_a) { }
                    c.onchange = () => {
                        try {
                            localStorage.setItem(key, c.checked ? '1' : '0');
                        }
                        catch (_a) { }
                    };
                    l.append(c, document.createTextNode(t));
                    d.append(l);
                });
                b.prepend(d);
            });
        };
        for (const [id, k] of Object.entries({ mainTab: 'home', toolsTab: 'tools', configurationButton: 'settings', add: 'plus', manageSaved: 'list', logTrial: 'clock', demoTools: 'eye', groupsTrial: 'tiles', visual: 'settings' })) {
            const el = $(id), ensure = () => {
                if (!el.querySelector('svg'))
                    el.insertAdjacentHTML('afterbegin', ico(k, 19));
            };
            ensure();
            new MutationObserver(ensure).observe(el, { childList: true });
        }
        const wide = document.createElement('section');
        wide.id = 'wide';
        const rail = $('indicatorRail');
        rail.before(wide);
        const labels = ['Сонце', 'Мережа', 'АКБ', 'Навантаження'], symbols = ['pv', 'grid', 'battery', 'house'];
        function readWide() {
            const p = { order: [0, 1, 2, 3], count: 4, first: true, bars: true, details: true };
            try {
                const saved = JSON.parse((window.TehnikaLook || localStorage).getItem('wide10')) || {};
                if (Array.isArray(saved.order) && saved.order.length === 4 && p.order.every(i => saved.order.includes(i)))
                    p.order = saved.order;
                if (Number.isInteger(saved.count) && saved.count >= 0 && saved.count <= 4)
                    p.count = saved.count;
                for (const flag of ['first', 'bars', 'details'])
                    if (typeof saved[flag] === 'boolean')
                        p[flag] = saved[flag];
            }
            catch (_) { }
            return p;
        }
        const pref = readWide();
        let samples = null, demoSample = null, mask = -1;
        const decimal = (n, digits) => I18n.language === 'uk' ? n.toFixed(digits).replace('.', ',') : n.toFixed(digits);
        const print = (n, unit, digits = 1) => Number.isFinite(n) ? decimal(n, digits) + ' ' + T(unit) : '—';
        const wideTr = (uk, en) => I18n.language === 'uk' ? uk : en;
        const wideData = () => demo ? demoSample : summing() ? groupTotal : group ? groupLatest[0] : sameEndpoint(lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.connection, config) ? lastSnapshot : null;
        const metricKey = () => demo ? '' : summing() ? wideGroupKey(group) : group ? wideDeviceKey(group.members[0]) : config ? wideDeviceKey(config) : '';
        const solarModes = ['va', 'vw', 'aw', 'w'], phaseModes = ['v', 'a', 'w'];
        // Keyed by logger + Unit ID, independent of its label, address or tile position.
        // A sum is its own dashboard. Separate cards follow their first device.
        function metrics() {
            const key = metricKey();
            let saved;
            try {
                if (key)
                    saved = JSON.parse(localStorage.getItem(key));
            }
            catch (_b) { }
            return { key, pv: solarModes.includes(saved === null || saved === void 0 ? void 0 : saved.pv) ? saved.pv : 'va',
                grid: phaseModes.includes(saved === null || saved === void 0 ? void 0 : saved.grid) ? saved.grid : 'v',
                load: phaseModes.includes(saved === null || saved === void 0 ? void 0 : saved.load) ? saved.load : 'v' };
        }
        function metricControl(j, three, quick = false) {
            const _b = metrics(), { key } = _b, state = __rest(_b, ["key"]);
            if (!key || simpleMode || !pref.details || j === 2 || (!three && j !== 0))
                return null;
            const k = ['pv', 'grid', null, 'load'][j], tr = wideTr;
            const options = j === 0 ? [
                ['va', tr('Напруга + струм', 'Voltage + current')],
                ['vw', tr('Напруга + потужність', 'Voltage + power')],
                ['aw', tr('Струм + потужність', 'Current + power')],
                ['w', tr('Тільки потужність (Вт)', 'Power only (W)')]
            ] : [
                ['v', tr('Напруга (В)', 'Voltage (V)')],
                ['a', j === 1 ? tr('Струм внутрішніх CT (А)', 'Internal CT current (A)') : tr('Струм виходу (А)', 'Output current (A)')],
                ['w', tr('Потужність (Вт)', 'Power (W)')]
            ];
            const line = document.createElement('label'), caption = document.createElement('span'), select = document.createElement('select');
            line.className = 'wideMetric';
            caption.textContent = quick ? (j === 0 ? tr('Показники PV', 'PV readings') : tr('Показники фаз', 'Phase readings')) : T(labels[j]);
            select.dataset.metric = k;
            for (const [value, text] of options)
                select.add(new Option(text, value));
            select.value = state[k];
            const badge = document.createElement('span');
            badge.className = 'metricBadge';
            badge.setAttribute('aria-hidden', 'true');
            const updateBadge = () => {
                const code = select.value;
                const units = { v: T('В'), a: T('А'), w: T('Вт') };
                badge.textContent = code === 'a' ? (j === 1 ? tr('CT · А', 'CT · A') : tr('Вихід · А', 'Out · A')) :
                    code.split('').map(unit => units[unit]).join(' · ');
            };
            select.onchange = () => {
                const _b = metrics(), { key: current } = _b, next = __rest(_b, ["key"]);
                if (current !== key || simpleMode)
                    return;
                next[k] = select.value;
                try {
                    localStorage.setItem(key, JSON.stringify(next));
                }
                catch (_c) {
                    select.value = state[k];
                    return;
                }
                updateBadge();
                paintWide();
            };
            line.append(caption, select);
            if (!quick) {
                updateBadge();
                line.append(badge);
            }
            return line;
        }
        // Same flags as EntityTiles. Keep 0..15 unchanged for the default layout.
        function pollMask(state, three) {
            const visible = pref.order.slice(0, pref.count).reduce((a, b) => a | (1 << b), 0);
            let flags = visible;
            if ((visible & 1) && state.pv === 'w')
                flags |= 512;
            if (three && (visible & 2))
                flags |= phaseModes.indexOf(state.grid) << 5;
            if (three && (visible & 8))
                flags |= phaseModes.indexOf(state.load) << 7;
            return flags;
        }
        function cards(totals, state = metrics()) {
            var _b, _c, _e;
            const sum = summing(), data = wideData();
            const ok = data && (demo || sum || sameEndpoint(data.connection, group ? memberConnection(0) : config)) && (group ? groupAge(data) < staleSeconds() : demo || sampleAgeMs() < staleSeconds() * 1000);
            const v = ok ? data.values : {}, three = (_b = data === null || data === void 0 ? void 0 : data.profile) === null || _b === void 0 ? void 0 : _b.startsWith('p3'), e = demo ? (((_c = window.demoReadings) === null || _c === void 0 ? void 0 : _c.call(window)) || {}) : sum ? (totals || groupReadings()) : ok && samples && (!group ? !samples.groupId : samples.groupId === groupToken) && samples.profile === data.profile && sameEndpoint(data.connection, samples.connection) ? samples.values : {};
            let delays = Array(4).fill(!!(sum && groupTotal && groupAge(groupTotal) >= delayedSeconds()));
            const read = (...ids) => {
                var _b;
                for (const id of ids) {
                    const x = e === null || e === void 0 ? void 0 : e[id + '_sensor'];
                    if (x && Number.isFinite(x.value) && sameDayReading(id, x.at, Date.now()) && (Number.isFinite(x.expiresMono) ? performance.now() < x.expiresMono : Date.now() < ((_b = x.expires) !== null && _b !== void 0 ? _b : (x.at + staleSeconds() * 1000)))) {
                        if (Number.isFinite(x.delayMono) ? performance.now() > x.delayMono : Date.now() > x.delayAt)
                            delays[id.startsWith('pv') || id === 'today_production' ? 0 : id.startsWith('grid') || id.startsWith('internal_ct') ? 1 : id.startsWith('battery') ? 2 : 3] = true;
                        return x.value;
                    }
                }
                return null;
            };
            const phaseRow = (k, n) => {
                var _b;
                const grid = k === 'grid', name = 'L' + n;
                // Group callbacks include cached values during the early battery pass.
                // Only pair measurements from this frame, respecting the chosen source.
                const measured = id => {
                    if (!sum || !ok)
                        return read(id);
                    const key = id + '_sensor', now = Date.now();
                    return combine(data.energy.map(member => {
                        var _b, _c;
                        const x = (_b = member === null || member === void 0 ? void 0 : member.values) === null || _b === void 0 ? void 0 : _b[key];
                        return (x === null || x === void 0 ? void 0 : x.priorCycle) ? null : (_c = freshValue(x, key, now)) === null || _c === void 0 ? void 0 : _c.value;
                    }), k);
                };
                if (state[k] === 'w')
                    return [name, print(measured((grid ? 'grid_l' : 'load_ups_l') + n + '_power'), 'Вт', 0)];
                if (state[k] === 'a') {
                    // These are the inverter's internal Grid CT and output currents.
                    // Neither is derived from active power or presented as UPS current.
                    const id = (grid ? 'internal_ct' : 'output_l') + n + '_current';
                    const amps = measured(id);
                    return [grid ? name + ' CT' : name + wideTr(' вих.', ' out'), print(amps, 'А')];
                }
                return [name, print((_b = read(k + '_l' + n + '_voltage')) !== null && _b !== void 0 ? _b : (grid && n === 1 ? v.gridVoltage : null), 'В', 0)];
            };
            const ac = k => {
                const single = t => { var _b; return (_b = read(k + '_l1_' + t, k + '_' + t)) !== null && _b !== void 0 ? _b : (k === 'grid' && t === 'voltage' ? v.gridVoltage : null); };
                const output = k === 'load' && !demo;
                const rows = three ? [1, 2, 3].map(n => phaseRow(k, n)) : [
                    ['Напруга', print(single('voltage'), 'В')],
                    [output && v.gridConnected === 0 ? wideTr('Струм виходу', 'Output current') : 'Струм', print(output && v.gridConnected !== 0 ? null : single('current'), 'А')]
                ];
                rows.push(k === 'grid' ? ['Частота', print(read('grid_frequency'), 'Гц')] : ['За день', print(read('today_load_consumption'), 'кВт·год')]);
                return rows;
            };
            const count = (_e = data === null || data === void 0 ? void 0 : data.mppts) !== null && _e !== void 0 ? _e : (demo ? 2 : 0), pv = [];
            function pvRows(total, field, prefix) {
                for (let n = 1; n <= 8; n++) {
                    const id = 'pv' + n + '_';
                    const u = state.pv.includes('v') ? field(id + 'voltage') : null;
                    const a = state.pv.includes('a') ? field(id + 'current') : null;
                    const w = state.pv.includes('w') ? field(id + 'power') : null;
                    if (n > total && u == null && a == null && w == null)
                        continue;
                    const volts = print(u, 'В', 0), amps = print(a, 'А'), watts = print(w, 'Вт', 0);
                    const pair = (left, right) => left === '—' && right === '—' ? '—' : left + ' · ' + right;
                    const value = state.pv === 'w' ? watts : state.pv === 'vw' ? pair(volts, watts) :
                        state.pv === 'aw' ? pair(amps, watts) : a == null ? volts : pair(volts, amps);
                    pv.push([prefix + 'PV' + n, value]);
                }
            }
            if (sum && ok) {
                const now = Date.now();
                data.pair.forEach((x, i) => pvRows(x.mppts, k => { var _b, _c, _e; return (_e = freshValue((_c = (_b = data.energy[i]) === null || _b === void 0 ? void 0 : _b.values) === null || _c === void 0 ? void 0 : _c[k + '_sensor'], k + '_sensor', now)) === null || _e === void 0 ? void 0 : _e.value; }, '№' + (i + 1) + ' '));
            }
            else if (!sum)
                pvRows(count, read, '');
            const fields = [[...pv, ['За день', print(read('today_production'), 'кВт·год')]], ac('grid'), [['Заряд', print(sum ? read('battery') : ['none', 'voltage', 'unknown'].includes(lcd.dataset.batteryMode) && !demo ? null : v.soc, '%', 0)], ['Напруга', print(read('battery_voltage'), 'В')], ['Струм', print(read('battery_current'), 'А')], ['Темп.', print(read('battery_temperature'), '°C')]], ac('load')];
            const sources = ['pv', 'grid', 'battery', 'load'];
            const rating = k => {
                var _b, _c;
                const idx = sum ? sourceFor(k) : -1;
                return idx >= 0 ? (_c = (_b = data === null || data === void 0 ? void 0 : data.pair) === null || _b === void 0 ? void 0 : _b[idx]) === null || _c === void 0 ? void 0 : _c.nominal : data === null || data === void 0 ? void 0 : data.nominal;
            };
            return labels.map((title, j) => { var _b; return ({ title: T(title), three, delayed: delays[j], p: v[sources[j]], max: rating(sources[j]), rows: fields[j], note: T([pv.length && (sum ? (_b = data === null || data === void 0 ? void 0 : data.pair) === null || _b === void 0 ? void 0 : _b.every(x => x.mppts > 0) : count > 0) ? pv.length + ' MPPT' : '', v.gridConnected === 0 ? 'Відсутня' : v.grid > 0 ? 'Із мережі' : v.grid < 0 ? 'У мережу' : '', v.battery > 0 ? 'Розряд' : v.battery < 0 ? 'Заряд' : '', ''][j]) }); });
        }
        function chooseWide(i) {
            if (simpleMode || demo)
                return;
            const b = showExtra(T('Розширена плитка {number}', { number: i + 1 }));
            row(b, T('Вибери показник. Плитки поміняються місцями.'));
            labels.forEach((n, j) => row(b, (pref.order[i] === j ? '✓  ' : '') + T(n), () => { const k = pref.order.indexOf(j); [pref.order[i], pref.order[k]] = [j, pref.order[i]]; commitWide(); }));
        }
        function updateWideRows(block, a) {
            const lines = [print(a.p, 'Вт', 0) + '  ' + a.note, ...a.rows.map(([k, v]) => T(k) + '   ' + v)];
            if (block.lines === lines.join('\n'))
                return;
            block.lines = lines.join('\n');
            block.replaceChildren();
            for (const line of lines)
                row(block, line);
        }
        function fullWide(i) {
            if (simpleMode)
                return;
            const j = pref.order[i], a = cards()[j], b = showExtra(a.title);
            if (group)
                row(b, summing() ? $('groupTileSource').textContent : T('Дані першого інвертора групи'));
            const control = metricControl(j, a.three, true);
            if (control)
                b.append(control);
            const block = document.createElement('div');
            block.id = 'wideReadings';
            block.tile = j;
            block.scope = metricKey();
            updateWideRows(block, a);
            b.append(block);
            if (!demo)
                row(b, T('Змінити плитку'), () => chooseWide(i));
        }
        function gesture(t, short, long) {
            let timeout, held = false, x, y;
            function cancel() { clearTimeout(timeout); t.classList.remove('holding'); }
            t.onpointerdown = e => { cancel(); held = false; x = e.clientX; y = e.clientY; t.classList.add('holding'); timeout = setTimeout(() => { held = true; cancel(); long(); }, 560); };
            t.onpointermove = e => {
                if (Math.hypot(e.clientX - x, e.clientY - y) > 9)
                    cancel();
            };
            t.onpointercancel = t.onpointerup = cancel;
            t.oncontextmenu = e => e.preventDefault();
            t.onclick = e => {
                if (!held || !e.detail)
                    short();
            };
        }
        // A single formatter serves the tile and the full detail view.
        const smallGlyph = key => {
            const shapes = {
                hz: 'M1 9c4 0 3-7 7-7s3 12 7 12c3 0 3-7 6-7',
                day: 'M3 4h16v12H3zM7 2v4m8-4v4M3 8h16M7 12h3'
            };
            return '<svg viewBox="0 0 22 18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="' + shapes[key] + '"/></svg>';
        };
        const wideArt = symbols.map(k => MenuIcons.svg(k, 'wi'));
        function tileContent(a, j, r, dual) {
            const power = Number.isFinite(a.p) ? decimal(Math.abs(a.p) / 1000, 2) : '—';
            let rows = a.rows.slice(), side = '';
            if (pref.details) {
                if (j === 2) {
                    const [, soc] = rows.shift();
                    side = '<span class="miniReading soc" aria-label="' + T('Заряд АКБ') + ' ' + soc + '">' + soc + '</span>';
                }
                else if (j === 1 && a.three) {
                    const [, hz] = rows.pop();
                    side = '<span class="miniReading hz" aria-label="' + T('Частота') + ' ' + hz + '">' + smallGlyph('hz') + hz + '</span>';
                }
                else if ((j === 3 && a.three) || (j === 0 && rows.length > 3)) {
                    const [, day] = rows.pop();
                    const amount = day.split(' ')[0];
                    const stacked = amount.length > 5 || power.length > 5;
                    const detail = stacked && day !== '—'
                        ? '<span class="dayNumber">' + smallGlyph('day') + amount + '</span><small>' + T('кВт·год') + '</small>'
                        : '<small>' + T('За день') + '</small>' + day.replace(' ', '&#8239;');
                    side = '<span class="miniReading today' + (amount.length >= 5 || stacked ? ' dayLong' : '') + '" title="' + T('За день') + ' ' + day + '" aria-label="' + T('За день') + ' ' + day + '">' + detail + '</span>';
                }
            }
            let html = '<span class="wt">' + wideArt[j] + '<span>' + a.title + '</span><small>' + a.note + '</small></span>' +
                '<span class="wp"><span class="watts"><b>' + power + '</b> ' + T('кВт') + '</span>' + side + '</span>';
            if (pref.bars)
                html += '<span class="wl ' + (dual ? 'dual' : '') + '"><i style="left:' + (dual ? (a.p < 0 ? 50 - r : 50) : 0) + '%;width:' + r + '%;min-width:' + (r ? 2 : 0) + 'px"></i></span>';
            if (pref.details)
                html += '<span class="wdata">' + rows.map(([k, v]) => '<span class="wr"><span>' + T(k) + '</span><b>' + v + '</b></span>').join('') + '</span>';
            return html;
        }
        function paintWide(totals) {
            var _b, _c;
            const live = !simpleMode && (demo || !!group || !!config) && pref.count > 0 && (demo || !!group || (lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.profile) !== miProfile);
            const visible = document.documentElement.dataset.homeView === 'details' && !$('tileBlocks').hidden && !$('mainPanel').hidden && !simpleMode;
            const state = metrics(), three = !!((_c = (_b = wideData()) === null || _b === void 0 ? void 0 : _b.profile) === null || _c === void 0 ? void 0 : _c.startsWith('p3'));
            const next = !visible ? 16 : live && !demo && pref.details ? pollMask(state, three) : 0;
            const panel = $('wideOptions');
            if (panel && $('configurationDialog').open && (panel.scope !== state.key || panel.three !== three))
                wideOptions();
            if (!demo && next !== mask && native('setDisplayNumber', 'wideTiles', '', next))
                mask = next;
            wide.hidden = !live;
            tileFold.wide(live ? pref.count : 0);
            if (!live)
                return;
            const all = cards(totals, state);
            const block = $('wideReadings');
            if (block && $('extra').open) {
                if (block.scope === state.key)
                    updateWideRows(block, all[block.tile]);
                else
                    hideDialog('extra');
            }
            while (wide.children.length > pref.count)
                wide.lastChild.remove();
            pref.order.slice(0, pref.count).forEach((j, i) => {
                let t = wide.children[i];
                if (!t) {
                    t = document.createElement('button');
                    wide.append(t);
                    gesture(t, () => fullWide(i), () => chooseWide(i));
                }
                const a = all[j], val = Number.isFinite(a.p), dual = j === 1 || j === 2, r = val && a.max > 0 ? Math.min(1, Math.abs(a.p) / a.max) * (dual ? 50 : 100) : 0;
                t.classList.toggle('readingDelayed', !!a.delayed);
                const html = tileContent(a, j, r, dual);
                if (t.content !== html) {
                    t.classList.remove('tone0', 'tone1', 'tone2', 'tone3');
                    t.classList.add('wc', 'tone' + j);
                    t.innerHTML = html;
                    t.content = html;
                }
            });
        }
        function commitWide(save = true) {
            if (save)
                try {
                    (window.TehnikaLook || localStorage).setItem('wide10', JSON.stringify(pref));
                }
                catch (_a) { }
            if (pref.first)
                rail.before(wide);
            else
                rail.after(wide);
            paintWide();
            wideOptions();
        }
        function wideOptions() {
            var _b, _c;
            const target = $('wideOptions');
            if (!target)
                return;
            const tr = (ua, en) => I18n.language === 'uk' ? ua : en;
            target.scope = metricKey();
            target.three = !!((_c = (_b = wideData()) === null || _b === void 0 ? void 0 : _b.profile) === null || _c === void 0 ? void 0 : _c.startsWith('p3'));
            const cap = $('wideCountBadge');
            if (cap)
                cap.textContent = pref.count;
            const order = $('tileOrder');
            if (order)
                order.checked = pref.first;
            const controls = window.tileControls;
            if (!controls)
                return;
            const fragment = document.createDocumentFragment();
            fragment.append(controls.quantity('wideCount', pref.count, 4, n => {
                pref.count = n;
                commitWide();
            }));
            const slots = document.createElement('div');
            slots.className = 'wideSlots';
            const trName = j => tr(labels[j], ['Solar', 'Grid', 'Battery', 'Load'][j]);
            pref.order.slice(0, pref.count).forEach((j, i) => {
                const b = document.createElement('button');
                b.type = 'button';
                b.className = 'wideSlot';
                b.dataset.wide = i;
                b.innerHTML = MenuIcons.svg(symbols[j], 'slotArt') + '<strong>' + trName(j) + '</strong>' + controls.arrow;
                b.setAttribute('aria-label', tr('Позиція ', 'Position ') + (i + 1) + ' · ' + trName(j));
                b.onclick = () => {
                    if (simpleMode)
                        return;
                    if (slots.dataset.chosen === String(i)) {
                        wideOptions();
                        return;
                    }
                    slots.dataset.chosen = String(i);
                    const msg = $('moveHint');
                    msg.textContent = tr('Замість «' + trName(j) + '» показати', 'Replace ' + trName(j) + ' with');
                    // All four templates remain selectable even when a block shows only one tile.
                    slots.replaceChildren();
                    labels.forEach((_, k) => {
                        const alt = document.createElement('button');
                        alt.type = 'button';
                        alt.className = 'wideSlot';
                        alt.dataset.choice = k;
                        alt.innerHTML = MenuIcons.svg(symbols[k], 'slotArt') + '<strong>' + trName(k) + '</strong>' + (j === k ? controls.check : '');
                        alt.setAttribute('aria-pressed', String(j === k));
                        alt.onclick = () => {
                            var _b;
                            const at = pref.order.indexOf(k);
                            [pref.order[i], pref.order[at]] = [pref.order[at], pref.order[i]];
                            commitWide();
                            (_b = target.querySelector('[data-wide="' + i + '"]')) === null || _b === void 0 ? void 0 : _b.focus({ preventScroll: true });
                        };
                        slots.append(alt);
                    });
                    slots.querySelector('[aria-pressed=true]').focus({ preventScroll: true });
                };
                slots.append(b);
            });
            if (pref.count) {
                const msg = document.createElement('p');
                msg.id = 'moveHint';
                msg.className = 'sectionHint';
                msg.textContent = tr('Торкнися плитки, щоб змінити її вміст', 'Tap a tile to change its content');
                fragment.append(msg, slots);
            }
            else
                fragment.append(controls.empty());
            const options = document.createElement('div');
            options.className = 'optGroup';
            for (const [k, text] of [['details', tr('Додаткові показники', 'Additional readings')], ['bars', tr('Шкали потужності', 'Power scales')]]) {
                options.append(controls.toggle('wide-' + k, text, pref[k], v => {
                    pref[k] = v;
                    commitWide();
                }));
            }
            const selectors = pref.order.slice(0, pref.count).map(j => metricControl(j, target.three)).filter(Boolean);
            if (selectors.length) {
                const list = document.createElement('details'), title = document.createElement('summary');
                list.id = 'wideMetrics';
                title.textContent = tr('Показники плиток', 'Tile readings');
                list.ontoggle = () => { if (list.open && list.isConnected)
                    list.scrollIntoView({ block: 'nearest' }); };
                list.append(title, ...selectors);
                options.append(list);
            }
            fragment.append(options);
            target.replaceChildren(fragment);
        }
        window.tileLayout = {
            first: () => pref.first,
            count: () => pref.count,
            setFirst: value => { pref.first = value; commitWide(); }
        };
        window.wideOptions = wideOptions;
        window.drawWideNow = paintWide;
        const viewObserver = new MutationObserver(() => { if (document === null || document === void 0 ? void 0 : document.getElementById('mainPanel'))
            paintWide(); });
        viewObserver.observe($('tileBlocks'), { attributes: true, attributeFilter: ['hidden'] });
        viewObserver.observe(document.documentElement, { attributes: true, attributeFilter: ['data-home-view'] });
        viewObserver.observe($('mainPanel'), { attributes: true, attributeFilter: ['hidden'] });
        const oldInd = window.onIndicators;
        window.onIndicators = e => {
            const snapshot = oldInd(e);
            if (snapshot) {
                samples = snapshot;
                paintWide();
            }
        };
        window.addEventListener('demochange', () => {
            demoSample = null;
            document.body.classList.toggle('showing-demo', demo);
            if (demo)
                paintWide();
            else {
                Object.assign(pref, readWide());
                commitWide(false);
            }
        });
        const oldDemo = window.onDemoTelemetry;
        window.onDemoTelemetry = d => { oldDemo(d); demoSample = { values: d, nominal: 6000, at: Date.now() }; paintWide(); };
        const oldReady = window.onReady;
        window.addEventListener('tehnika-look-change', () => {
            samples = null;
            Object.assign(pref, readWide());
            commitWide(false);
        });
        window.onReady = d => { mask = -1; oldReady(d); commitWide(false); };
        setInterval(paintWide, 1100);
        const params = document.createElement('section');
        params.hidden = true;
        params.id = 'paramsPanel';
        params.innerHTML = '<h1>Параметри</h1>';
        params.append($('configHome'));
        $('toolsPanel').after(params);
        $('configurationButton').onclick = () => {
            if (simpleMode)
                document.querySelector('[data-config=simple]').click();
            else
                tab('params');
        };
        $('device').setAttribute('aria-haspopup', 'dialog');
        $('device').setAttribute('aria-expanded', 'false');
        const dialog = $('savedDialog'), body = $('savedBody');
        for (const [id, key] of Object.entries({ savedRefresh: 'refresh', createPair: 'list', savedDemo: 'eye', savedAdd: 'plus' })) {
            $(id).insertAdjacentHTML('afterbegin', ico(key, 18));
        }
        $('savedRefresh').onclick = () => {
            const refresh = $('deviceRail').querySelector('.rail-refresh');
            if (refresh && !refresh.disabled) {
                hideDialog('savedDialog');
                refresh.click();
            }
        };
        $('savedAdd').onclick = () => form(dialog.dataset.origin === 'menu');
        $('manageSaved').onclick = () => { if (demo)
            window.leaveDemoMode(); picker('menu'); };
        function picker(origin = 'header') {
            if (simpleMode || dialog.open)
                return;
            if (demo) {
                homeNavigation.menu();
                return;
            }
            if (origin === 'header' && !config && !group && !savedConnections.length) {
                form();
                return;
            }
            dialog.dataset.origin = origin;
            renderSaved();
            open('savedDialog');
            dialog.scrollTop = 0;
            const button = $('device'), horizontal = $('wideDevices');
            const anchor = () => {
                const dock = button.getBoundingClientRect().width ? button : horizontal;
                const r = dock.getBoundingClientRect();
                const edge = dock === horizontal ? r.right : document.querySelector('.header-actions').getBoundingClientRect().right;
                const root = getComputedStyle(document.documentElement);
                const inset = side => parseFloat(root.getPropertyValue('--system-' + side)) || 0;
                const right = Math.max(inset('right') + 8, Math.min(innerWidth - dialog.offsetWidth - inset('left') - 8, innerWidth - edge));
                dialog.style.setProperty('--pickerTop', Math.max(inset('top') + 6, r.bottom + 5) + 'px');
                dialog.style.setProperty('--pickerRight', right + 'px');
                for (const el of [button, horizontal])
                    el.setAttribute('aria-expanded', String(el === dock));
            };
            anchor();
            window.addEventListener('resize', anchor);
            dialog.addEventListener('close', () => {
                for (const el of [button, horizontal])
                    el.setAttribute('aria-expanded', 'false');
                window.removeEventListener('resize', anchor);
            }, { once: true });
        }
        let startTouch = null;
        body.ontouchstart = e => {
            startTouch = dialog.dataset.origin === 'header' && e.touches.length === 1 && !e.target.closest('.pickerInfo,.entry-more') ? e.touches[0] : null;
        };
        body.ontouchcancel = () => { startTouch = null; };
        body.ontouchend = e => {
            const start = startTouch;
            startTouch = null;
            if (!start || e.touches.length)
                return;
            const dx = e.changedTouches[0].clientX - start.clientX;
            const entries = $('savedPick').querySelectorAll('.switchRow');
            if (Math.abs(dx) > 60 && Math.abs(e.changedTouches[0].clientY - start.clientY) < 35 && entries.length > 1) {
                entries[dx < 0 ? 1 : entries.length - 1].click();
            }
        };
        $('device').onclick = () => picker();
        const panelEntry = document.querySelector('[data-config="panel"]');
        function decorateEntry() {
            panelEntry.innerHTML = MenuIcons.svg('tiles', 'entryArt') + '<span>' + (I18n.language === 'uk' ? 'Плитки та шкали' : 'Tiles and scales') + '</span>';
        }
        decorateEntry();
        window.addEventListener('languagechange', decorateEntry);
        const tip = document.createElement('small');
        tip.id = 'holdTip';
        tip.dataset.i18n = 'Утримуй плитку, щоб змінити показник  ×';
        tip.textContent = T(tip.dataset.i18n);
        tip.onclick = () => {
            tip.hidden = true;
            try {
                localStorage.hideTip = '1';
            }
            catch (_a) { }
        };
        try {
            tip.hidden = localStorage.hideTip === '1';
        }
        catch (_d) { }
        $('indicatorRail').after(tip);
        function signal() {
            const stamp = group ? Math.max(...group.members.map((_, i) => groupAge(groupLatest[i]))) : lastAt ? sampleAgeMs() / 1000 : Infinity;
            const msg = $('signalMsg'), dot = $('signalDot'), idle = !config && !group && !demo;
            const starting = summing() && !groupTotal && groupPendingAt && performance.now() - groupPendingAt < delayedSeconds() * 1000 && !groupIssue.some(e => e && e.kind !== 'connecting');
            const action = wifiOff && !demo && !idle ? 'Wi-Fi вимкнено' : !group && !demo && (connection === 'permission-denied' || connection === 'permission-settings' ? 'Потрібен дозвіл' : connection === 'profile-required' ? 'Потрібен профіль' : '');
            const state = demo ? 'demo' : action ? 'lost' : idle ? 'idle' : starting ? 'late' :
                stamp >= staleSeconds() || $('connection').dataset.kind === 'error' ? 'lost' :
                    stamp >= delayedSeconds() || $('connection').dataset.kind === 'retrying' ? 'late' : 'ok';
            dot.dataset.state = state;
            msg.dataset.state = state;
            const age = Number.isFinite(stamp) && !demo && !idle && !group ? T('{age} с тому', { age: Math.floor(stamp) }) : '';
            const stateText = action ? T(action) : T(state === 'lost' ? (!group && connection === 'connecting' ? 'З’єднання…' : 'Немає зв’язку') : state === 'late' ? (starting ? 'Очікуємо' : 'Затримка') : state === 'demo' ? 'Демо' : '');
            const signalText = stateText;
            if (msg.textContent !== signalText)
                msg.textContent = signalText;
            const description = [stateText, age].filter(Boolean).join(' · ');
            dot.setAttribute('aria-label', description || T('Стан підключення'));
            msg.setAttribute('aria-label', description || T('Стан підключення'));
            document.querySelector('.app').classList.toggle('welcomeMode', !$('empty').hidden && !group && !demo && !config);
        }
        signal();
        window.addEventListener('languagechange', () => { signal(); paintWide(); });
        new MutationObserver(signal).observe($('empty'), { attributes: true, attributeFilter: ['hidden'] });
        new MutationObserver(signal).observe($('age'), { childList: true });
        new MutationObserver(signal).observe($('connection'), { attributes: true, attributeFilter: ['data-kind'] });
        setInterval(signal, 1200);
        $('signalDot').onclick = $('signalMsg').onclick = () => {
            if (demo) {
                homeNavigation.menu();
                return;
            }
            if (wifiOff && !demo) {
                showWifiOff(true);
                return;
            }
            openNetwork();
        };
        function openNetwork() {
            var _b;
            if (simpleMode)
                return;
            const b = showExtra('Зв’язок і діагностика');
            const action = (key, title, fn) => {
                const button = document.createElement('button');
                button.type = 'button';
                button.className = 'full';
                button.dataset.to = key;
                button.textContent = T(title);
                button.onclick = fn;
                b.append(button);
                return button;
            };
            if (!demo) {
                // In landscape the failure card can be below the fold. Reuse its
                // action from the existing status button, including picture mode.
                if (!group && config && !isTcp(config) && !isBle(config)) {
                    const find = action('findLogger', 'Знайти логер', () => { hideDialog('extra'); $('findLogger').click(); });
                    const sync = () => { find.hidden = $('findLogger').hidden; find.textContent = $('findLogger').querySelector('span').textContent; };
                    sync();
                    const observer = new MutationObserver(sync);
                    observer.observe($('findLogger'), { attributes: true, attributeFilter: ['hidden'], childList: true, subtree: true });
                    $('extra').addEventListener('close', () => observer.disconnect(), { once: true });
                }
                if (!config && !group && !(quick.supported && !$('empty').hidden))
                    action('add', 'Додати пристрій', () => form());
                if (wifiOff)
                    action('wifiOff', 'Wi-Fi вимкнено', () => { hideDialog('extra'); showWifiOff(true); });
                if (!group && isBle(config)) {
                    const info = document.createElement('p');
                    info.textContent = 'Bluetooth · ' + T('{seconds} с', { seconds: 30 });
                    b.append(info);
                }
                else if (config || group) {
                    const poll = action('interval', 'Інтервал опитування', () => document.querySelector('[data-config=interval]').click());
                    const updateInterval = () => { poll.textContent = T('Інтервал опитування') + ' · ' + T('{seconds} с', { seconds: configuration.seconds() }); };
                    updateInterval();
                    $('configurationDialog').addEventListener('close', updateInterval);
                    $('extra').addEventListener('close', () => $('configurationDialog').removeEventListener('close', updateInterval), { once: true });
                }
                action('shareReport', 'Переглянути звіт про з’єднання', viewReport);
            }
            const label = document.createElement('h3');
            label.textContent = T('Стан підключення');
            b.append(label);
            row(b, $('connection').textContent);
            row(b, $('age').textContent);
            if (!demo) {
                for (const { connection: c, sample, name } of displayContext().members) {
                    const i = group ? group.members.findIndex(m => sameDevice(m, c)) : -1;
                    row(b, i >= 0 ? memberLabel(i) + ' · ' + ageCaption(sample) : name);
                    if (i >= 0 && ((_b = groupIssue[i]) === null || _b === void 0 ? void 0 : _b.message))
                        row(b, I18n.message(groupIssue[i].message));
                    if (isBle(c)) {
                        if ((sample === null || sample === void 0 ? void 0 : sample.profile) !== 'micro-2250-4')
                            row(b, T('SN інвертора') + ' · ' + ((sample === null || sample === void 0 ? void 0 : sample.inverterSerial) || '—'));
                        continue;
                    }
                    row(b, T('SN інвертора') + ' · ' + ((sample === null || sample === void 0 ? void 0 : sample.inverterSerial) || '—'));
                    if (c.transport !== 'modbus-tcp')
                        row(b, T('SN логера') + ' · ' + c.serial);
                    row(b, 'IP · ' + c.host + ' · ' + c.port);
                    row(b, 'Unit ID · ' + c.unit);
                }
                row(b, $('profileLabel').textContent);
            }
            if (!$('retry').hidden)
                row(b, T('Повторити підключення'), () => $('retry').click());
        }
        homeNavigation = HomePages.install({ isLocked: () => simpleMode, hasDevice: () => !!(config || group || demo), second: () => secondLcd, openNetwork, openPicker: picker, openDialog: open, hideDialog });
    }
    if (!native('ready'))
        window.onReady({ connection: null, connections: [] });
})();
