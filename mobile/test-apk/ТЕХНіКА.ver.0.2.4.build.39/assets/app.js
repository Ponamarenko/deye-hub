(() => {
    'use strict';
    var _b;
    const T = (key, args) => I18n.t(key, args);
    const $ = id => document.getElementById(id), lcd = $('lcd');
    let config = null, pending = null, lastAt = 0, lastMonotonic = 0, connection = 'idle', foreground = true, licensesLoaded = false, awaitingConnection = false, submittedAt = 0, lastSnapshot = null, demo = false, demoAt = 0, demoMonotonic = 0, statusText = 'Додай пристрій для підключення', formText = null, licenceError = false;
    let search = null, searchSequence = 0, attemptSequence = 0, activeAttempt = '', selection = null, automaticRecovery = null, savedConnections = [];
    const vpnDevices = new Set();
    const ratedKey = c => 'tehnika-nominal:' + c.serial + ':' + c.unit;
    const ratedWatts = new Map();
    // Keep only verified identity details in memory. Opening an info card never starts a session.
    const pickerTargets = new WeakMap(), knownDevices = new Map();
    function rememberDevice({ connection, inverterSerial, profileLabel, nominal }) {
        knownDevices.set(ratedKey(connection), { connection, inverterSerial, profileLabel, nominal });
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
    let savedAttempt = false, returnToSaved = false, deleteTarget = null, deleting = false, deleteError = '';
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
    catch (_e) { }
    const TCP = 'modbus-tcp', TCP_PORT = 8899, TCP_UNIT = 1;
    let simpleMode = false, homeNavigation = null;
    let connectionMode = 'v5', actionTarget = null, profileTarget = null, profileReason = '', tcpText = '';
    const isTcp = c => (c === null || c === void 0 ? void 0 : c.transport) === TCP;
    const tcpToken = (host, port) => 'tcp:' + host + ':' + port;
    const sameDevice = (a, b) => !!a && !!b && String(a.serial) === String(b.serial) && Number(a.unit) === Number(b.unit);
    const sameEndpoint = (a, b) => sameDevice(a, b) && ['host', 'port', 'profile'].every(key => String(a[key]) === String(b[key]));
    const native = (name, ...args) => { if (window.Native && typeof Native[name] === 'function') {
        Native[name](...args);
        return true;
    } return false; };
    function open(id, focus = true) { var _b; if (simpleMode && !['configurationDialog', 'permissionDialog'].includes(id))
        return; const d = $(id); if (d.open)
        return; if (typeof d.showModal === 'function')
        d.showModal();
    else {
        d.setAttribute('open', '');
        $('shade').hidden = false;
    } if (focus)
        (_b = d.querySelector('input,button,select')) === null || _b === void 0 ? void 0 : _b.focus(); }
    function hideDialog(id) { const d = $(id); if (!d.open)
        return; if (typeof d.close === 'function')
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
    const indicators = IndicatorTiles.create({ nominal: c => summing() ? groupTotal === null || groupTotal === void 0 ? void 0 : groupTotal.nominal : c ? ratedWatts.get(ratedKey(c)) : 0, open, hide: hideDialog, native, moreButton, deviceName: () => group ? groupMemberName(group.members[0]) : $('device').textContent });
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
    const settings = SettingsReader.create({ lcd, native, sameEndpoint });
    const tou = TehnikaTou.attach({ lcd, context: displayContext, reader: settings });
    const station = StationDetails.create({ native, sameEndpoint, lcd, staleMillis: () => staleSeconds() * 1000 });
    const batteryStrip = BatteryStrip.create(document.getElementById('batteryStrip'));
    const extras = EnergyExtras.create({ lcd, staleMillis: () => Math.max(30000, configuration.seconds() * 2000 + 10000), onTime: result => { indicators.batteryTime(result); batteryStrip.update(result); }, onPort: () => { if (!simpleMode && !group && !demo)
            station.show('port', lastSnapshot, false, false); } });
    // Keep tile choices intact while suspending optional reads.
    function createTileFold() {
        const button = $('tilesToggle'), band = $('tileBand'), body = $('tileBlocks');
        const caption = button.querySelector('.foldCaption');
        const key = 'tehnika-tiles-collapsed';
        let collapsed = false, regular = 0, wide = 0, rendered = '';
        try {
            collapsed = localStorage.getItem(key) === 'true';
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
                    localStorage.setItem(key, String(collapsed));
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
                collapsed = localStorage.getItem(key) === 'true';
            }
            catch (_b) { } render(); },
            regular(n) { regular = n; render(); },
            wide(n) { wide = n; render(); }
        };
    }
    const tileFold = createTileFold();
    const configuration = InverterConfiguration.create({ open, hide: hideDialog, native, indicators, context: displayContext, applySimple, onTileCount: tileFold.regular });
    $('landscapeBrand').onclick = () => $('configurationButton').click();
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
        for (const button of card.shadowRoot.querySelectorAll('[data-gauge],[data-gear],[data-open-appearance]')) {
            button.setAttribute('tabindex', locked ? '-1' : '0');
        }
    }
    $('simpleReconnect').onclick = () => { if (simpleMode && native('repairSimpleConnection'))
        resumeStatus(); };
    window.onDisplayPreferences = configuration.receive;
    function delayedSeconds() { return Math.max(30, configuration.seconds() + 10); }
    // Display-only cache. Never feed retained readings back into ETA, TOU or settings.
    let tileEvent = null, periods = new Map();
    function tileSnapshot(e) {
        var _b, _e, _f;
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
        for (const [id, old] of Object.entries((tileEvent === null || tileEvent === void 0 ? void 0 : tileEvent.values) || {})) {
            if (!/(?:^|_)(?:power|voltage|current|temperature|frequency)_sensor$|^(?:today_|total_|month_)/.test(id))
                continue;
            if (id === 'load_l1_current_sensor' && ((_b = e.profile) === null || _b === void 0 ? void 0 : _b.startsWith('p1')))
                continue;
            if (!(id in values) || ((_e = values[id]) === null || _e === void 0 ? void 0 : _e.at) < old.at)
                values[id] = old;
        }
        const poll = configuration.seconds() * 1000;
        for (const [id, x] of Object.entries(values)) {
            const age = now - (x === null || x === void 0 ? void 0 : x.at), period = (_f = periods.get(id)) !== null && _f !== void 0 ? _f : (id.startsWith('today_') ? 60000 : 0);
            const due = Math.max(poll, Math.ceil(period / poll) * poll), ttl = Math.max(staleSeconds() * 1000, due * 2 + 10000);
            if (!Number.isFinite(age) || age < -2000 || age >= ttl) {
                delete values[id];
                continue;
            }
            values[id] = Object.assign(Object.assign({}, x), { expires: x.at + ttl, delayAt: x.at + due + Math.max(3000, poll / 2) });
        }
        tileEvent = Object.assign(Object.assign({}, e), { values });
        return tileEvent;
    }
    function staleSeconds() { return Math.max(60, configuration.seconds() * 2 + 10); }
    lcd.addEventListener('station', e => {
        if (!simpleMode && !group)
            station.show(e.detail.source, demo ? { values: lcd.data, mppts: 2 } : lastSnapshot, demo, e.detail.keyboard);
    });
    lcd.addEventListener('readsettings', e => { if (!simpleMode)
        settings.show(e.detail); });
    window.onIndicators = e => {
        var _b, _e;
        if (demo || !group && (e === null || e === void 0 ? void 0 : e.groupId))
            return;
        if (group) {
            if (!foreground || (e === null || e === void 0 ? void 0 : e.groupId) !== groupToken || e.cycle !== ((_b = groupLatest[0]) === null || _b === void 0 ? void 0 : _b.cycle) || !sameEndpoint(memberConnection(0), e.connection) || e.profile !== ((_e = groupLatest[0]) === null || _e === void 0 ? void 0 : _e.profile))
                return;
            if (summing()) {
                if (e.catalog)
                    periods = new Map(e.catalog.map(x => [x.id, x.period]));
                groupMeta = { connection: e.connection, profile: e.profile, slots: e.slots, catalog: e.catalog };
                paintGroupTiles();
                // Subsequent refreshes carry only readings. Never restore slots over a newer binding.
                groupMeta = { connection: e.connection, profile: e.profile };
                configuration.updateTiles();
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
        if (snapshot === tileEvent)
            return snapshot;
    };
    window.onIndicatorBindings = e => { indicators.bindings(e); configuration.updateTiles(); };
    window.onIndicatorPreview = e => { if (!demo && !group)
        extras.receive(e, true); indicators.preview(e); station.preview(e); if (!demo)
        settings.preview(e); };
    function clearAttempt() { automaticRecovery = null; activeAttempt = ''; awaitingConnection = false; pending = null; savedAttempt = false; }
    function idleText() { return savedConnections.length ? 'Обери збережений інвертор' : 'Додай пристрій для підключення'; }
    function resumeStatus() { status(config ? 'connecting' : 'idle', config ? 'Відновлюю підключення…' : idleText(), false); }
    function cancelAttempt() { if (!awaitingConnection)
        return; clearAttempt(); if (!demo) {
        native('resumeMonitoring');
        resumeStatus();
    } renderSaved(); }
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
            (_b = [...$('savedPick').querySelectorAll('.saved-delete')].find(b => sameDevice(b.dataset, target))) === null || _b === void 0 ? void 0 : _b.focus();
            return;
        }
        if (id === 'connectionDialog') {
            const wasBusy = awaitingConnection || !!search, back = returnToSaved;
            returnToSaved = false;
            cancelDiscovery();
            clearAttempt();
            hideDialog(id);
            if (!demo) {
                native('resumeMonitoring');
                if (wasBusy)
                    resumeStatus();
                if (back)
                    open('savedDialog');
            }
            renderSaved();
            return;
        }
        if (id === 'savedDialog')
            cancelAttempt();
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
    function fill(c) { $('host').value = (c === null || c === void 0 ? void 0 : c.host) || ''; $('serial').value = (c === null || c === void 0 ? void 0 : c.serial) || ''; $('port').value = (c === null || c === void 0 ? void 0 : c.port) || 8899; $('unit').value = (c === null || c === void 0 ? void 0 : c.unit) || 1; $('profile').value = (c === null || c === void 0 ? void 0 : c.profile) || 'auto'; }
    function chooseTransport(mode) {
        if (mode !== connectionMode && (awaitingConnection || search)) {
            const hadSearch = !!search;
            cancelAttempt();
            cancelDiscovery();
            if (hadSearch)
                native('resumeMonitoring');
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
        $('modeV5').setAttribute('aria-pressed', String(!tcp));
        $('modeTcp').setAttribute('aria-pressed', String(tcp));
        $('discoveryMenu').hidden = tcp || !!search;
        $('manualEntry').hidden = tcp;
        $('tcpDiscovery').hidden = !tcp;
        $('tcpConnection').hidden = !tcp;
    }
    function tcpStatus(text) { tcpText = text || ''; $('tcpStatus').hidden = !tcpText; $('tcpStatus').textContent = tcpText ? I18n.message(tcpText) : ''; }
    function form(fromSaved = false) { if (simpleMode)
        return; station.close(); if (demo)
        window.leaveDemoMode(); leaveGroup(); cancelAttempt(); cancelDiscovery(); search = null; selection = null; returnToSaved = fromSaved; hideDialog('savedDialog'); fill(null); $('tcpHost').value = ''; $('tcpFind').disabled = false; $('tcpConnect').disabled = false; $('tcpPort').value = TCP_PORT; $('tcpUnit').value = TCP_UNIT; $('tcpHelp').open = false; tcpStatus(''); formText = null; $('formStatus').textContent = ''; $('searchPanel').hidden = true; $('backResults').hidden = true; $('manualEntry').open = false; chooseTransport('v5'); open('connectionDialog'); }
    function status(kind, text, updateForm = true) { connection = kind; statusText = text; $('connection').dataset.kind = kind; $('connection').textContent = I18n.message(text); if (updateForm) {
        if (connectionMode === TCP)
            tcpStatus(text);
        else {
            formText = text;
            $('formStatus').textContent = I18n.message(text);
        }
    } $('retry').hidden = !['error', 'retrying-stale', 'profile-required', 'permission-denied', 'permission-settings'].includes(kind); savedFeedback(); }
    function beginConnection(next, { fromSaved = false, searchId = '', retry = false, profileChoice = null, automatic = false } = {}) {
        if (simpleMode)
            return;
        if (!automatic)
            automaticRecovery = null;
        station.close();
        leaveGroup();
        pending = next;
        savedAttempt = fromSaved;
        activeAttempt = String(++attemptSequence);
        awaitingConnection = true;
        submittedAt = Date.now();
        status('connecting', retry ? 'Повторюю підключення…' : 'Перевіряю підключення…', !fromSaved);
        renderSaved();
        const payload = fromSaved ? Object.assign({ serial: next.serial, unit: next.unit, fromSaved: true }, (profileChoice == null ? {} : { profileChoice })) : Object.assign(Object.assign({}, next), { searchId });
        if (!native('connect', JSON.stringify(Object.assign(Object.assign({}, payload), { attempt: activeAttempt }))))
            status('error', 'Підключення доступне у встановленому застосунку', !fromSaved);
    }
    $('firstAdd').onclick = () => form();
    $('add').onclick = () => form();
    $('mainTab').onclick = () => tab('main', true);
    $('toolsTab').onclick = () => tab('tools');
    $('manageSaved').onclick = () => { if (demo)
        window.leaveDemoMode(); renderSaved(); open('savedDialog'); };
    $('savedAdd').onclick = () => form(true);
    $('cancelSwitch').onclick = cancelAttempt;
    $('savedCancelSwitch').onclick = cancelAttempt;
    for (const b of document.querySelectorAll('[data-close]'))
        b.onclick = () => close(b.dataset.close);
    $('connectionForm').onsubmit = e => { e.preventDefault(); if (search === null || search === void 0 ? void 0 : search.running)
        return; const searchId = selection && selection.host === $('host').value.trim() ? selection.id : ''; selection = null; cancelDiscovery(); beginConnection({ host: $('host').value.trim(), serial: String(Number($('serial').value.trim())), port: Number($('port').value), unit: Number($('unit').value), profile: $('profile').value }, { searchId }); };
    $('modeV5').onclick = () => chooseTransport('v5');
    $('modeTcp').onclick = () => chooseTransport(TCP);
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
    $('retry').onclick = () => {
        if (group) {
            selectGroup(group);
            return;
        }
        const target = pending || config;
        if (!target) {
            form();
            return;
        }
        const entry = savedConnections.find(c => sameDevice(c, target));
        if (connection === 'profile-required') {
            showProfile(target, !!entry, statusText);
            return;
        }
        beginConnection(target, { fromSaved: !!entry, retry: true, profileChoice: entry && target.profile !== entry.profile ? target.profile : null });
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
        root.dataset.palette = lcd.prefs.palette;
        root.dataset.dark = String(lcd.dataset.appearance === 'dark');
        if (secondLcd) {
            Object.assign(secondLcd.prefs, lcd.prefs);
            secondLcd.nativeKnown = lcd.nativeKnown;
            secondLcd.night = lcd.night;
            secondLcd.applyAppearance();
        }
        syncSystemBars();
    }
    lcd.addEventListener('appearance', syncInterfaceAppearance);
    syncInterfaceAppearance();
    window.onSystemTheme = night => lcd.setSystemTheme(night);
    window.onSystemLanguage = language => I18n.system(language);
    window.onReady = info => { try {
        if (info.freshLanguage)
            I18n.firstInstall();
        if (info === null || info === void 0 ? void 0 : info.language)
            I18n.system(info.language);
        config = (info === null || info === void 0 ? void 0 : info.connection) || null;
        extras.update(null);
        indicators.context(config, '');
        settings.context(config, '');
        tou.contextChanged();
        $('empty').hidden = !!config;
        window.onSavedConnections(Array.isArray(info === null || info === void 0 ? void 0 : info.connections) ? info.connections : config ? [config] : []);
        const remembered = groups.find(g => groupKey(g) === restoreGroup);
        if (remembered)
            selectGroup(remembered);
        else if (!config)
            status('idle', idleText(), false);
        else
            showActiveTile();
        configuration.receive(info === null || info === void 0 ? void 0 : info.display);
        configuration.sync();
    }
    finally {
        document.documentElement.removeAttribute('data-starting');
    } };
    window.onSavedConnections = entries => {
        if (!Array.isArray(entries))
            return;
        savedConnections = entries;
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
        automaticRecovery = { previous: config };
        beginConnection(candidate, { retry: true, automatic: true });
    };
    window.onConnectionStatus = info => {
        if (demo || group || !info)
            return;
        if (Object.prototype.hasOwnProperty.call(info, 'attempt') && (awaitingConnection ? String(info.attempt) !== activeAttempt : !!info.attempt))
            return;
        const expected = pending || config;
        if (info.connection && !sameEndpoint(info.connection, expected))
            return;
        if (automaticRecovery && awaitingConnection && ['error', 'retrying-transport', 'profile-required', 'permission-denied', 'permission-settings'].includes(info.kind)) {
            cancelAttempt();
            return;
        }
        const updateForm = awaitingConnection || !$('connectionDialog').open;
        if ((selection === null || selection === void 0 ? void 0 : selection.quick) && awaitingConnection && ['error', 'retrying-transport', 'permission-denied', 'permission-settings'].includes(info.kind)) {
            cancelAttempt();
            selection = null;
            search = null;
            $('manualEntry').open = true;
            $('manualEntry').hidden = false;
            $('discoveryMenu').hidden = false;
            $('searchPanel').hidden = true;
        }
        const established = foreground && !awaitingConnection && lastAt > 0 && sameEndpoint(lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.connection, info.connection);
        if (established && info.kind === 'connecting' && ['retrying', 'retrying-stale'].includes(connection))
            return;
        if (established && info.kind === 'retrying-transport') {
            if (connection !== 'retrying-stale')
                status('retrying', 'Повторюю з’єднання автоматично…', updateForm);
        }
        else
            status(info.kind === 'retrying-transport' ? 'error' : info.kind, info.message, updateForm);
        if (!simpleMode && info.kind === 'profile-required' && expected && updateForm && (!search || !search.running))
            showProfile(expected, savedAttempt || !!savedConnections.find(c => sameDevice(c, expected)), info.message);
        if (updateForm && info.kind === 'permission-settings') {
            formText = 'Дозвіл вимкнено в Android. Увімкни його в налаштуваннях застосунку й повтори підключення.';
            if (connectionMode === TCP)
                tcpStatus(formText);
            else
                $('formStatus').textContent = T(formText);
        }
        updateAge();
    };
    window.onTelemetry = data => {
        var _b, _e, _f;
        if (demo || group || !data || !sameEndpoint(data.connection, pending || config))
            return;
        const received = data.connection;
        if (String(data.attempt || '') !== activeAttempt)
            return;
        if (typeof data.at !== 'number' || !Number.isFinite(data.at) || data.at <= 0 || awaitingConnection && data.at < submittedAt || !awaitingConnection && data.at < lastAt)
            return;
        const key = routeKey(received), routeChanged = vpnDevices.has(key) !== (data.viaVpn === true);
        if (data.viaVpn === true)
            vpnDevices.add(key);
        else
            vpnDevices.delete(key);
        rememberDevice(data);
        const nameChanged = rememberNominal(received, data.nominal);
        station.update(data);
        extras.update(data);
        const navigate = awaitingConnection;
        lastSnapshot = data;
        config = received;
        $('mpptNotice').hidden = data.mppts !== 0;
        indicators.context(received, data.profile);
        if (((_b = data.profile) === null || _b === void 0 ? void 0 : _b.startsWith("p1")) && data.values.gridConnected !== 0) {
            if (tileEvent)
                delete tileEvent.values.load_l1_current_sensor;
            (_e = indicators.invalidateLoad) === null || _e === void 0 ? void 0 : _e.call(indicators);
        }
        (_f = window.drawWideNow) === null || _f === void 0 ? void 0 : _f.call(window);
        settings.context(received, data.profile);
        tou.contextChanged();
        if (navigate) {
            native('confirmConnection', activeAttempt);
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
            native('resumeMonitoring');
            tab('main');
            renderSaved();
            showActiveTile();
        }
        if ((routeChanged || nameChanged) && !navigate)
            renderSaved();
        lastAt = data.at;
        lastMonotonic = performance.now() - Math.max(0, Date.now() - data.at);
        lcd.setTelemetry(data.values, data.nominal, lastAt);
        lcd.setStale(false);
        $('empty').hidden = true;
        deviceLabel();
        $('profileLabel').textContent = T(data.profileLabel || '');
        status('connected', 'Підключено', navigate || !$('connectionDialog').open);
        configuration.sync();
        updateAge();
    };
    window.onAppPaused = () => { var _b; if (group) {
        resetFrames(Math.max(...groupCycle));
        groupLatest = [null, null];
        groupIssue = ['', ''];
    } tileEvent = null; (_b = window.pauseOfflineDemo) === null || _b === void 0 ? void 0 : _b.call(window); homeNavigation === null || homeNavigation === void 0 ? void 0 : homeNavigation.cancel(); if (automaticRecovery)
        cancelAttempt(); sumContextReady = false; if (!demo)
        extras.pause(); secondExtras === null || secondExtras === void 0 ? void 0 : secondExtras.pause(); tou.close(); configuration.close(false); station.close(); if (search && !search.stopped) {
        cancelDiscovery();
        search.phase = 'paused';
        search.text = 'Пошук призупинено. Натисни «Повторити пошук»';
        search.items = [];
        invalidateSelection(search.text);
        renderSearch();
    } indicators.close(false); settings.pause(); foreground = false; lcd.setPaused(true); if (secondLcd)
        secondLcd.setPaused(true); if (!demo)
        status('paused', 'Опитування призупинено', !$('connectionDialog').open); updateAge(); };
    window.onAppResumed = () => { var _b; if (demo)
        (_b = window.refreshOfflineDemo) === null || _b === void 0 ? void 0 : _b.call(window); settings.resume(); if (search && search.phase === 'paused')
        renderSearch(); foreground = true; if (secondLcd)
        secondLcd.setPaused($('mainPanel').hidden || (group === null || group === void 0 ? void 0 : group.mode) !== 'separate'); lcd.setPaused($('mainPanel').hidden); updateAge(); };
    // The max keeps elapsed age across Android sleep, while clock rollback cannot make old data fresh.
    function updateAge() { if (group) {
        refreshGroupAge();
        return;
    } const at = demo ? demoAt : lastAt, mono = demo ? demoMonotonic : lastMonotonic; if (!at) {
        $('age').textContent = T('Дані ще не отримано');
        $('age').dataset.freshness = 'missing';
        lcd.setStale(true);
        indicators.freshness(true);
        return;
    } const age = Math.max(0, Math.floor(Math.max(performance.now() - mono, Date.now() - at) / 1000)), freshness = age >= staleSeconds() ? 'stale' : age >= delayedSeconds() ? 'delayed' : 'fresh'; if (connection === 'retrying' && freshness === 'stale' && foreground && !demo)
        status('retrying-stale', 'Немає свіжих даних. Продовжую спроби підключення…', !$('connectionDialog').open); if (freshness === 'stale')
        settings.markStale(); lcd.setStale(freshness === 'stale'); indicators.freshness(demo || freshness === 'stale'); $('age').dataset.freshness = freshness; $('age').textContent = T(demo ? 'Демо · {age} с тому' : freshness === 'stale' ? 'Застарілі дані · {age} с тому' : freshness === 'delayed' ? 'Затримка оновлення · {age} с тому' : 'Оновлено · {age} с тому', { age }); }
    let beforeDemoGroup = null, beforeDemoLook = null;
    $('privacyButton').onclick = () => { open('privacyDialog'); $('privacyDialog').scrollTop = 0; };
    window.enterDemoMode = () => {
        if (simpleMode)
            return;
        station.close();
        if (demo)
            return;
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
        renderSaved();
        deviceLabel();
        $('profileLabel').textContent = T('Приклад · 1 фаза · 6 кВт');
        status('demo', 'Демо: показники змодельовані');
        updateAge();
        configuration.sync();
        window.dispatchEvent(new Event('demochange'));
    };
    window.leaveDemoMode = () => {
        station.close();
        if (!demo)
            return;
        demo = false;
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
            lcd.setTelemetry(lastSnapshot.values, lastSnapshot.nominal, lastAt);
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
        else
            native('setDemo', false);
        configuration.sync();
        window.dispatchEvent(new Event('demochange'));
    };
    window.onDemoTelemetry = data => {
        var _b;
        if (!demo || !data)
            return;
        demoAt = Date.now();
        demoMonotonic = performance.now();
        lcd.setTelemetry(data, 6000, demoAt);
        const sample = (_b = window.demoReadings) === null || _b === void 0 ? void 0 : _b.call(window);
        if (sample)
            batteryStrip.update(Object.assign(Object.assign({}, EnergyExtras.estimate(sample, demoAt, 30000)), { mode: 'lithium', socNow: data.soc, cutoff: sample.battery_shutdown_soc_number.value, ah: sample.battery_capacity_number.value, volts: sample.battery_voltage_sensor.value, gridConnected: data.gridConnected }));
        station.demoUpdate(data);
        updateAge();
    };
    window.isDemoMode = () => demo;
    setInterval(() => { var _b, _e; updateAge(); if (demo)
        return; if (foreground && tileEvent && document.documentElement.dataset.homeView === "details" && !$("tileBlocks").hidden) {
        (_b = indicators.refreshAge) === null || _b === void 0 ? void 0 : _b.call(indicators);
        (_e = window.drawWideNow) === null || _e === void 0 ? void 0 : _e.call(window);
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
        if (isTcp(entry))
            return 'TCP ' + entry.port + ' · U' + entry.unit;
        const serial = String(entry.serial), shared = Number(entry.unit) !== 1 || savedConnections.some(other => String(other.serial) === serial && !sameDevice(other, entry));
        const shown = short && serial.length > 6 ? serial.slice(0, 2) + '•••' + serial.slice(-3) : serial;
        return 'SN ' + shown + (shared ? (short ? ' · U' : ' · Unit\u00a0') + entry.unit : '');
    }
    function savedFeedback() {
        const switching = savedAttempt && awaitingConnection;
        const detail = I18n.message(statusText) + (switching && pending && connection === 'error' ? ' · ' + pending.host : '');
        if (switching)
            $('connection').textContent = detail;
        const line = $('savedStatus');
        line.hidden = !switching;
        line.textContent = switching ? detail : '';
        line.dataset.kind = connection === 'permission-denied' || connection === 'permission-settings' ? 'error' : connection;
        $('cancelSwitch').hidden = !switching;
        $('savedCancelSwitch').hidden = !switching;
        for (const node of document.querySelectorAll('.device-state.pending'))
            node.hidden = !switching || !['connecting', 'permission'].includes(connection);
    }
    function markedButton(className, entry) { const button = document.createElement('button'); button.type = 'button'; button.className = className; button.dataset.serial = entry.serial; button.dataset.unit = entry.unit; return button; }
    function selectSaved(entry) {
        if (deleting || demo)
            return;
        if (group) {
            leaveGroup();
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
    function renderSaved() {
        var _b;
        const list = $('savedPick'), rail = $('deviceRail'), focused = document.activeElement, scrollLeft = rail.scrollLeft;
        const focusedList = rail.contains(focused) ? rail : list.contains(focused) ? list : null;
        list.replaceChildren();
        rail.replaceChildren();
        rail.hidden = demo || !savedConnections.length;
        $('savedEmpty').hidden = !!savedConnections.length;
        $('savedHint').hidden = !savedConnections.length;
        savedConnections.forEach((entry, index) => {
            const selected = !group && sameDevice(entry, config), switching = savedAttempt && sameDevice(entry, pending);
            const row = document.createElement('div');
            row.className = 'saved-row' + (selected ? ' is-active' : '');
            const wrap = document.createElement('div');
            wrap.className = 'rail-device-wrap';
            if (selected)
                rail.prepend(wrap);
            else
                rail.append(wrap);
            for (const [container, short] of [[wrap, true], [row, false]]) {
                const button = markedButton(short ? 'rail-device' : 'saved-select', entry), title = document.createElement('span'), name = document.createElement('strong'), details = document.createElement('small');
                name.textContent = deviceName(index);
                title.className = 'device-title';
                title.append(name);
                button.append(title);
                if ((selected && !short) || (!selected && switching)) {
                    const badge = document.createElement('span');
                    badge.className = 'device-state' + (selected ? '' : ' pending');
                    badge.textContent = T(selected ? 'Вибрано' : 'Підключення…');
                    (short ? button : title).append(badge);
                }
                const serial = document.createElement('span');
                serial.textContent = (short ? '' : entry.host + ' · ') + serialLabel(entry, short);
                details.className = 'device-serial';
                details.append(serial);
                if (vpnDevices.has(routeKey(entry))) {
                    const badge = document.createElement('span');
                    badge.className = 'vpn-badge';
                    badge.textContent = 'VPN';
                    badge.title = T('Останнє підтверджене з’єднання через VPN');
                    details.append(badge);
                }
                if (selected)
                    button.setAttribute('aria-current', 'true');
                button.append(details);
                button.onclick = () => selectSaved(entry);
                container.append(button);
                if (short) {
                    pickerTargets.set(button, [entry]);
                    container.append(profileMore(entry, index));
                }
            }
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
            }
            const remove = markedButton('saved-delete', entry);
            remove.textContent = T('Видалити');
            remove.setAttribute('aria-label', T('Видалити інвертор {number}', { number: index + 1 }));
            remove.onclick = () => askDelete(entry);
            const actions = document.createElement('div');
            actions.className = 'entry-actions';
            actions.append(profileMore(entry, index), remove);
            row.append(actions);
            list.append(row);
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
        more.onclick = () => { if (deleting || demo)
            return; actionTarget = entry; $('groupDevices').disabled = savedConnections.length < 2; $('deviceActionsName').textContent = deviceName(index); open('deviceActionsDialog'); };
        return more;
    }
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
        profileTarget = { entry, stored };
        profileReason = reason;
        $('profileChoice').value = entry.profile || 'auto';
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
        const { entry, stored } = profileTarget, profile = $('profileChoice').value;
        hideDialog('profileDialog');
        profileTarget = null;
        profileReason = '';
        beginConnection(Object.assign(Object.assign({}, entry), { profile }), { fromSaved: stored, profileChoice: stored ? profile : null });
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
        $('deleteDeviceTarget').textContent = name + ' · ' + deleteTarget.host + ' · ' + serialLabel(deleteTarget);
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
        if (!deleting || !sameDevice(result, deleteTarget))
            return;
        deleting = false;
        if (!result.removed) {
            deleteError = result.message || 'Не вдалося видалити інвертор. Спробуй ще раз';
            renderDelete();
            $('confirmDelete').focus();
            return;
        }
        const artPrefix = 'tehnika-art:' + deleteTarget.serial + ':' + Number(deleteTarget.unit) + ':';
        try {
            for (const k of Object.keys(localStorage))
                if (k.startsWith(artPrefix))
                    localStorage.removeItem(k);
        }
        catch (_b) { }
        const key = ratedKey(deleteTarget);
        ratedWatts.delete(key);
        try {
            localStorage.removeItem(key);
            localStorage.removeItem(aliasKey(deleteTarget));
        }
        catch (_e) { }
        vpnDevices.delete(routeKey(deleteTarget));
        settings.forget(result);
        tou.forget(result);
        close('deleteDeviceDialog');
        if (result.activeRemoved) {
            station.close();
            clearAttempt();
            $('mpptNotice').hidden = true;
            config = null;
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
    function renderSearch() {
        if (!search)
            return;
        const running = search.running;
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
        const ordered = tcp ? search.items.filter(item => ['port', 'logger-hint'].includes(item.source) && [TCP_PORT, 502].includes(item.port)).map(item => ({ item })) : LoggerSearch.order(search.items, savedConnections, { serial: config === null || config === void 0 ? void 0 : config.serial, connected: connection === 'connected' });
        for (const entry of ordered) {
            const item = entry.item, b = document.createElement('button');
            b.type = 'button';
            b.className = 'search-row';
            b.dataset.host = item.host;
            b.dataset.source = item.source;
            b.disabled = awaitingConnection || running || search.stopped || search.phase !== 'done';
            b.setAttribute('role', 'listitem');
            const title = document.createElement('strong');
            title.textContent = item.host;
            b.append(title);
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
            if (entry.label) {
                const badge = document.createElement('small');
                badge.className = 'logger-badge ' + entry.key;
                badge.textContent = T(entry.label);
                b.append(badge);
            }
            b.onclick = () => selectFound(item);
            $('searchResults').append(b);
        }
        if (!ordered.length && search.phase === 'done' && !search.timeLimited) {
            const p = document.createElement('p');
            p.className = 'hint';
            p.textContent = T(tcp ? 'На портах 8899 і 502 пристроїв не знайдено. Можна ввести IP і порт із налаштувань Link2 вручну.' : 'Логер не знайдено. Повтори пошук або введи IP та SN вручну.');
            $('searchResults').append(p);
        }
    }
    function beginSearch() {
        cancelAttempt();
        cancelDiscovery();
        if ((selection === null || selection === void 0 ? void 0 : selection.transport) === TCP && $('tcpHost').value === selection.host)
            $('tcpHost').value = '';
        selection = null;
        const id = String(++searchSequence);
        search = { id, transport: connectionMode, running: true, stopped: false, phase: 'scanning', items: [], text: 'Визначаю підмережу…', checked: 0, total: 0 };
        $('discoveryMenu').hidden = true;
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
        const scanPort = Number($('port').value || 8899);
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
        if (!search || search.running || search.stopped || search.phase !== 'done' || awaitingConnection)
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
        const remembered = matches.length === 1 ? matches[0] : null;
        fill({ host: item.host, serial: item.serial || '', port: Number($('port').value) || 8899, unit: (remembered === null || remembered === void 0 ? void 0 : remembered.unit) || Number($('unit').value) || 1, profile: (remembered === null || remembered === void 0 ? void 0 : remembered.profile) || 'auto' });
        selection = { id: search.id, host: item.host };
        if (/^\d{1,10}$/.test(item.serial || '') && Number(item.serial) > 0 && Number(item.serial) <= 4294967295) {
            selection.quick = true;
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
        $('manualEntry').open = true;
        $('backResults').hidden = false;
    }
    $('findInverter').onclick = beginSearch;
    $('tcpFind').onclick = beginSearch;
    $('repeatSearch').onclick = beginSearch;
    $('stopSearch').onclick = () => { cancelDiscovery(); search.phase = 'cancelled'; search.text = 'Пошук зупинено. Результати неповні'; renderSearch(); };
    $('wifiSettings').onclick = () => { cancelDiscovery(); if (search) {
        search.items = [];
        search.phase = 'paused';
        search.text = 'Пошук призупинено. Натисни «Повторити пошук»';
        renderSearch();
    } native('openWifiSettings'); };
    $('backResults').onclick = () => { $('manualEntry').open = false; $('backResults').hidden = true; $('searchPanel').hidden = false; renderSearch(); };
    for (const id of ['host', 'port', 'unit', 'tcpHost', 'tcpPort', 'tcpUnit'])
        $(id).addEventListener('input', () => { selection = null; });
    $('manualEntry').addEventListener('toggle', () => { if ($('manualEntry').open && (search === null || search === void 0 ? void 0 : search.running)) {
        cancelDiscovery();
        search.phase = 'cancelled';
        search.text = 'Пошук зупинено. Результати неповні';
        renderSearch();
    } });
    window.onLanScan = info => {
        if (!search || search.stopped || (info.transport || 'v5') !== search.transport || String(info.requestId) !== search.id || !$('connectionDialog').open)
            return;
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
    };
    window.handleBack = () => { if (configuration.inspecting && !$('permissionDialog').open)
        return configuration.back(); if ($('sheetG').open) {
        $('sheetG').close();
        return true;
    } if ($('extra').open) {
        hideDialog('extra');
        return true;
    } if (!$('permissionDialog').open && configuration.back())
        return true; for (const id of ['permissionDialog', 'renameDialog', 'groupDialog', 'indicatorDialog', 'profileDialog', 'deviceActionsDialog', 'deleteDeviceDialog', 'privacyDialog', 'aboutDialog', 'connectionDialog', 'savedDialog'])
        if ($(id).open) {
            if (id === 'permissionDialog')
                $('permissionCancel').click();
            else
                close(id);
            return true;
        } if (savedAttempt && awaitingConnection) {
        cancelAttempt();
        return true;
    } if (lcd.back())
        return true; if (!$('toolsPanel').hidden || !$('paramsPanel').hidden) {
        tab('main', true);
        return true;
    } return false; };
    const viewport = () => { var _b; return document.documentElement.style.setProperty('--visible-height', (((_b = window.visualViewport) === null || _b === void 0 ? void 0 : _b.height) || innerHeight) + 'px'); };
    (_b = window.visualViewport) === null || _b === void 0 ? void 0 : _b.addEventListener('resize', viewport);
    window.addEventListener('resize', viewport);
    viewport();
    for (const d of document.querySelectorAll('dialog'))
        d.addEventListener('cancel', e => { e.preventDefault(); window.handleBack(); });
    function refreshLanguage() {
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
    function groupSheet(title, choices) { $('groupTitle').textContent = title; $('groupChoices').replaceChildren(...choices); open('groupDialog'); }
    $('groupDevices').onclick = () => {
        const first = actionTarget;
        if (!first)
            return;
        close('deviceActionsDialog');
        groupSheet(T('З ким об’єднати?'), savedConnections.filter(c => !sameDevice(c, first)).map(c => {
            const b = choice(groupMemberName(c) + ' · ' + c.host + ' · ' + serialLabel(c, true), () => {
                const members = [first, c].map(x => ({ serial: String(x.serial), unit: Number(x.unit) }));
                const existing = groups.find(g => groupKey(g) === groupKey({ members }));
                editGroup(existing || { members, mode: 'separate' });
            });
            b.dataset.partner = c.serial;
            return b;
        }));
    };
    function editGroup(g) {
        var _b;
        let mode = g.mode;
        const description = document.createElement('p');
        description.className = 'hint';
        description.textContent = groupName(g);
        const sources = document.createElement('div');
        sources.className = 'groupSources';
        sources.hidden = mode !== 'sum';
        const selected = {};
        for (const key of ['grid', 'load']) {
            const label = document.createElement('label'), select = document.createElement('select');
            label.textContent = T(key === 'grid' ? 'Мережа' : 'Навантаження');
            select.dataset.source = key;
            [T('Сума'), ...g.members.map((m, i) => '№' + (i + 1) + ' · ' + groupMemberName(m))].forEach((text, i) => select.add(new Option(text, String(i))));
            select.value = String([1, 2].includes((_b = g.sources) === null || _b === void 0 ? void 0 : _b[key]) ? g.sources[key] : 0);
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
        const save = choice(T(groups.includes(g) ? 'Застосувати' : 'Створити групу'), () => {
            if (!groups.includes(g))
                groups.push(g);
            g.sources = { grid: Number(selected.grid.value), load: Number(selected.load.value) };
            g.mode = mode;
            hideDialog('groupDialog');
            selectGroup(g);
        }, true);
        save.id = 'saveGroup';
        groupSheet(T('Як показувати групу?'), [description, ...modes, sources, save]);
    }
    function renderGroupEntry(g, list, rail) {
        const active = g === group;
        const title = T('Група {numbers}', { numbers: g.members.map(m => savedConnections.findIndex(c => sameDevice(c, m)) + 1).join(' + ') });
        const memberLabels = g.members.map(member => {
            const entry = savedConnections.find(c => sameDevice(c, member));
            if (!entry)
                return serialLabel(member);
            return isTcp(entry) ? entry.host + ':' + entry.port + ' · U' + entry.unit : serialLabel(entry);
        });
        const description = [title, T(g.mode === 'sum' ? 'Сума' : 'Дві картки'), ...memberLabels].join(' · ');
        for (const parent of [rail, list]) {
            const short = parent === rail, wrap = document.createElement('div');
            wrap.className = (short ? 'rail-device-wrap' : 'saved-row') + ' group-entry' + (active ? ' is-active' : '');
            const pick = choice('', () => selectGroup(g));
            pick.className = short ? 'rail-device' : 'saved-select';
            if (short)
                pickerTargets.set(pick, g.members);
            pick.setAttribute('aria-label', description);
            pick.title = description;
            if (active)
                pick.setAttribute('aria-current', 'true');
            for (const label of memberLabels) {
                const line = document.createElement('span');
                line.className = 'group-member-label';
                line.textContent = label;
                pick.append(line);
            }
            const menu = moreButton('entry-more');
            menu.setAttribute('aria-label', T('Дії з групою') + ' · ' + title);
            menu.onclick = () => groupSheet(title, [
                choice(T('Змінити режим'), () => editGroup(g)),
                choice(T('Роз’єднати групу'), () => {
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
            wrap.append(pick, menu);
            if (short && active)
                parent.prepend(wrap);
            else
                parent.append(wrap);
        }
    }
    function groupCardControls(card, readonly) {
        for (const button of [card.gear, card.appearanceTrigger]) {
            button.style.visibility = readonly ? 'hidden' : '';
        }
    }
    function selectGroup(g) {
        station.close();
        if (demo || !g.members.every(m => savedConnections.some(c => sameDevice(c, m))))
            return;
        cancelAttempt();
        cancelDiscovery();
        clearAttempt();
        hideDialog('savedDialog');
        hideDialog('groupDialog');
        extras.block(g.mode === 'sum');
        sumContextReady = g.mode === 'sum';
        if (sumContextReady)
            extras.sumMembers(g.members.map(m => savedConnections.find(c => sameDevice(c, m))));
        resetFrames();
        group = g;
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
        if (!group)
            return;
        resetFrames();
        $('groupNotice').hidden = true;
        group = null;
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
        var _b, _e;
        const [a, b] = frame.pair, values = {};
        for (const key of ['pv', 'grid', 'load', 'battery', 'soc']) {
            values[key] = combine([a.values[key], b.values[key]], key, key === 'soc' ? 'mean' : 'sum');
        }
        const states = [a.values.stateCode, b.values.stateCode];
        values.stateCode = states.includes(4) ? 4 : states.includes(3) ? 3 : states[0] === states[1] ? states[0] : null;
        const grid = [a.values.gridConnected, b.values.gridConnected];
        values.gridConnected = sourceFor('grid') >= 0 ? grid[sourceFor('grid')] : grid.includes(1) ? 1 : grid.every(v => v === 0) ? 0 : null;
        return Object.assign(Object.assign({}, frame), { at: Math.min(a.at, b.at), measuredAtMono: Math.min(a.measuredAtMono, b.measuredAtMono), values, nominal: a.nominal > 0 && b.nominal > 0 ? a.nominal + b.nominal : null, profile: ((_b = a.profile) === null || _b === void 0 ? void 0 : _b.startsWith('p3')) && ((_e = b.profile) === null || _e === void 0 ? void 0 : _e.startsWith('p3')) ? 'p3-group' : 'p1-group' });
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
        if (groupMeta)
            indicators.snapshot(Object.assign(Object.assign({}, groupMeta), { values }));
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
    }
    window.onGroupTelemetry = data => {
        var _b;
        if (!group || !foreground || (data === null || data === void 0 ? void 0 : data.groupId) !== groupToken || ![0, 1].includes(data.member) || !Number.isSafeInteger(data.cycle) || data.cycle <= groupFloor ||
            !Number.isFinite(data.at) || data.at <= 0 || data.at > Date.now() + 2000 || Date.now() - data.at >= staleSeconds() * 1000 || !data.values || typeof data.profile !== 'string')
            return;
        const i = data.member;
        if (!sameEndpoint(memberConnection(i), data.connection) || data.cycle < groupCycle[i] || data.cycle === ((_b = groupLatest[i]) === null || _b === void 0 ? void 0 : _b.cycle))
            return;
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
        if (!summing()) {
            (i === 0 ? lcd : secondLcd).setTelemetry(data.values, data.nominal, data.at);
            if (i === 1)
                secondExtras === null || secondExtras === void 0 ? void 0 : secondExtras.update(data);
        }
        else
            publishFrame(frame);
        refreshGroupAge();
    };
    window.onGroupEnergy = e => {
        var _b, _e, _f, _g, _h;
        if (!group || !foreground || (e === null || e === void 0 ? void 0 : e.groupId) !== groupToken || ![0, 1].includes(e.member) || !sameEndpoint(memberConnection(e.member), e.connection))
            return;
        const cycle = (_b = e.cycle) !== null && _b !== void 0 ? _b : (_e = groupLatest[e.member]) === null || _e === void 0 ? void 0 : _e.cycle, frame = groupFrames.get(cycle);
        if (!frame || ((_f = frame.pair[e.member]) === null || _f === void 0 ? void 0 : _f.profile) !== e.profile || cycle <= groupFloor)
            return;
        frame.energy[e.member] = e;
        if (summing()) {
            if ((groupTotal === null || groupTotal === void 0 ? void 0 : groupTotal.cycle) === cycle) {
                extras.sumEnergy(e);
                paintGroupTiles();
            }
        }
        else if (((_g = groupLatest[e.member]) === null || _g === void 0 ? void 0 : _g.cycle) === cycle)
            (_h = (e.member === 0 ? extras : secondExtras)) === null || _h === void 0 ? void 0 : _h.receive(e);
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
        const paths = { home: 'M3 10 12 3l9 7v10H15v-7H9v7H3Z', tools: 'M3 7h18v13H3z M8 7V4h8v3 M3 12h18 M8 11v3 M16 11v3', settings: 'M3 6h4m4 0h10M3 12h10m4 0h4M3 18h5m4 0h9M7 4h4v4H7z M13 10h4v4h-4z M8 16h4v4H8z', arrow: 'M9 6l6 6-6 6', refresh: 'M20 5v6h-6M4 19v-6h6 M20 11A8 8 0 0 0 5 8 M4 13a8 8 0 0 0 15 3', info: 'M12 21a9 9 0 1 1 .01 0M12 11v5M12 7v.5', plus: 'M12 4v16M4 12h16', list: 'M8 6h13M8 12h13M8 18h13M3 6h1m-1 6h1m-1 6h1', clock: 'M12 21a9 9 0 1 1 .01 0M12 7v5l4 2', tiles: 'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z', battery: 'M2 6h18v12H2zM22 10v4M6 10v4m4-4v4m4-4v4', font: 'M3 19 9 4l6 15M5 14h8M15 9h7M18.5 9v10', eye: 'M2 12Q12 -2 22 12Q12 26 2 12M12 15a3 3 0 1 1 .01 0', power: 'M12 2v10M7 5a9 9 0 1 0 10 0', x: 'M6 6l12 12M6 18 18 6', down: 'M5 9l7 7 7-7', back: 'M15 5l-7 7 7 7', sun: 'M12 17a5 5 0 1 1 .01 0M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1 1m12 12 1 1M5 19l1-1M18 6l1-1', edit: 'M4 16 16 4l4 4L8 20H4zM13 7l4 4', check: 'M4 12l5 5L20 6' };
        const ico = (key, w = 21) => '<svg aria-hidden="true" viewBox="0 0 24 24" width="' + w + '" height="' + w + '" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="' + paths[key] + '"/></svg>', art = k => MenuIcons.svg(k, 'art');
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
        const showExtra = (title) => { $('extra').classList.remove('topPicker'); $('extraBody').ontouchstart = $('extraBody').ontouchend = null; $('extraTitle').textContent = T(title); const b = $('extraBody'); b.replaceChildren(); open('extra'); $('extra').scrollTop = 0; return b; };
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
        window.showTileMetric = (txt, edit, id) => {
            const b = showExtra('Показник');
            row(b, txt);
            if (id === 'grid_power_sensor')
                row(b, T('Ліворуч — у мережу, праворуч — з мережі.'));
            if (id === 'battery_power_sensor')
                row(b, T('Ліворуч — заряд, праворуч — розряд.'));
            if (/^grid.*voltage/.test(id))
                row(b, T('Центр шкали — 230 В.'));
            row(b, T('Змінити показник'), edit);
        };
        $('entry').onclick = () => { form(); $('manualEntry').open = true; $('host').focus(); };
        $('visual').onclick = () => { configuration.close(false); tab('main'); lcd.scrollIntoView({ block: 'nearest' }); lcd.openAppearance(); };
        $('configHome').append($('fontSetting'), document.querySelector('[data-config=interval]'), document.querySelector('[data-config=simple]'));
        $('groupsTrial').onclick = () => { const b = showExtra('Групи інверторів'); row(b, T('Щоб створити групу, збережи два інвертори. У списку відкрий меню потрібного інвертора та вибери групування.')); row(b, T('Збережені інвертори'), () => $('manageSaved').click()); };
        const aboutBtn = document.createElement('button');
        aboutBtn.id = 'appAbout';
        const aboutLabel = () => { aboutBtn.textContent = T('Про застосунок') + '  ·  0.2.4'; };
        aboutLabel();
        window.addEventListener('languagechange', aboutLabel);
        aboutBtn.className = 'full';
        aboutBtn.onclick = () => $('about').click();
        $('toolsPanel').append(aboutBtn);
        $('about').hidden = true;
        const version = '0.2.4', unread = () => {
            try {
                return !localStorage.getItem('seen' + version);
            }
            catch (_a) {
                return true;
            }
        };
        $('toolsTab').classList.toggle('unread', unread());
        $('logTrial').onclick = () => {
            const b = showExtra('Історія змін');
            $('toolsTab').classList.remove('unread');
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
            all.forEach(([label, desc, ...checks], i) => {
                const d = document.createElement('details'), sum = document.createElement('summary');
                sum.textContent = (i >= historyItems.length ? '0.2.' + (i - historyItems.length) : '0.1.' + (25 + i)) + ' · ' + T(label);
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
        const pref = { order: [0, 1, 2, 3], count: 4, first: true, bars: true, details: true };
        try {
            Object.assign(pref, JSON.parse(localStorage.getItem('wide10')));
        }
        catch (_c) { }
        let samples = null, demoSample = null, mask = -1;
        const decimal = (n, digits) => I18n.language === 'uk' ? n.toFixed(digits).replace('.', ',') : n.toFixed(digits);
        const print = (n, unit, digits = 1) => Number.isFinite(n) ? decimal(n, digits) + ' ' + T(unit) : '—';
        function cards(totals) {
            var _b, _e, _f;
            const sum = summing(), data = demo ? demoSample : sum ? groupTotal : group ? groupLatest[0] : lastSnapshot;
            const ok = data && (demo || sum || sameEndpoint(data.connection, group ? memberConnection(0) : config)) && (group ? groupAge(data) < staleSeconds() : Date.now() - data.at < staleSeconds() * 1000);
            const v = ok ? data.values : {}, three = (_b = data === null || data === void 0 ? void 0 : data.profile) === null || _b === void 0 ? void 0 : _b.startsWith('p3'), e = demo ? (((_e = window.demoReadings) === null || _e === void 0 ? void 0 : _e.call(window)) || {}) : sum ? (totals || groupReadings()) : ok && samples && (!group ? !samples.groupId : samples.groupId === groupToken) && samples.profile === data.profile && sameEndpoint(data.connection, samples.connection) ? samples.values : {};
            let delays = Array(4).fill(!!(sum && groupTotal && groupAge(groupTotal) >= delayedSeconds()));
            const read = (...ids) => {
                var _b;
                for (const id of ids) {
                    const x = e === null || e === void 0 ? void 0 : e[id + '_sensor'];
                    if (x && Number.isFinite(x.value) && Date.now() < ((_b = x.expires) !== null && _b !== void 0 ? _b : (x.at + staleSeconds() * 1000))) {
                        if (Date.now() > x.delayAt)
                            delays[id.startsWith('pv') || id === 'today_production' ? 0 : id.startsWith('grid') ? 1 : id.startsWith('battery') ? 2 : 3] = true;
                        return x.value;
                    }
                }
                return null;
            };
            const vi = (u, i) => print(u, 'В', 0) + (Number.isFinite(i) ? ' · ' + print(i, 'А') : '');
            const ac = k => {
                const phase = (n, t) => {
                    if (!three && k === 'load' && t === 'current' && !demo && v.gridConnected !== 0)
                        return null;
                    var _a;
                    return (_a = read(k + '_l' + n + '_' + t, ...(!three ? [k + '_' + t] : []))) !== null && _a !== void 0 ? _a : (k === 'grid' && n === 1 && t === 'voltage' ? v.gridVoltage : null);
                };
                return (three ? [1, 2, 3].map(n => ['L' + n, vi(phase(n, 'voltage'), phase(n, 'current'))]) : [['Напруга', print(phase(1, 'voltage'), 'В')], [k === 'load' && !demo && v.gridConnected === 0 ? (I18n.language === 'uk' ? 'Струм виходу' : 'Output current') : 'Струм', print(phase(1, 'current'), 'А')]]).concat([k === 'grid' ? ['Частота', print(read('grid_frequency'), 'Гц')] : ['За день', print(read('today_load_consumption'), 'кВт·год')]]);
            };
            const count = (_f = data === null || data === void 0 ? void 0 : data.mppts) !== null && _f !== void 0 ? _f : (demo ? 2 : 0), pv = [];
            if (sum && ok) {
                for (const [i, x] of data.pair.entries()) {
                    const field = k => { var _b, _e, _f; return (_f = freshValue((_e = (_b = data.energy[i]) === null || _b === void 0 ? void 0 : _b.values) === null || _e === void 0 ? void 0 : _e[k + '_sensor'], k + '_sensor', Date.now())) === null || _f === void 0 ? void 0 : _f.value; };
                    for (let n = 1; n <= 8; n++) {
                        const u = field('pv' + n + '_voltage'), a = field('pv' + n + '_current');
                        if (n <= x.mppts || u != null || a != null)
                            pv.push(['№' + (i + 1) + ' PV' + n, vi(u, a)]);
                    }
                }
            }
            if (!sum)
                for (let n = 1; n <= 8; n++) {
                    let u = read('pv' + n + '_voltage'), a = read('pv' + n + '_current');
                    if (n <= count || u !== null || a !== null)
                        pv.push(['PV' + n, vi(u, a)]);
                }
            const fields = [[...pv, ['За день', print(read('today_production'), 'кВт·год')]], ac('grid'), [['Заряд', print(sum ? read('battery') : ['none', 'voltage', 'unknown'].includes(lcd.dataset.batteryMode) && !demo ? null : v.soc, '%', 0)], ['Напруга', print(read('battery_voltage'), 'В')], ['Струм', print(read('battery_current'), 'А')], ['Темп.', print(read('battery_temperature'), '°C')]], ac('load')];
            return labels.map((title, j) => ({ title: T(title), three, delayed: delays[j], p: v[['pv', 'grid', 'battery', 'load'][j]], max: data === null || data === void 0 ? void 0 : data.nominal, rows: fields[j], note: T([pv.length ? pv.length + ' MPPT' : '', v.gridConnected === 0 ? 'Відсутня' : v.grid > 0 ? 'Із мережі' : v.grid < 0 ? 'У мережу' : '', v.battery > 0 ? 'Розряд' : v.battery < 0 ? 'Заряд' : '', ''][j]) }));
        }
        function chooseWide(i) {
            if (simpleMode || demo)
                return;
            const b = showExtra(T('Розширена плитка {number}', { number: i + 1 }));
            row(b, T('Вибери показник. Плитки поміняються місцями.'));
            labels.forEach((n, j) => row(b, (pref.order[i] === j ? '✓  ' : '') + T(n), () => { const k = pref.order.indexOf(j); [pref.order[i], pref.order[k]] = [j, pref.order[i]]; commitWide(); }));
        }
        function fullWide(i) {
            if (simpleMode)
                return;
            const a = cards()[pref.order[i]], b = showExtra(a.title);
            if (group)
                row(b, summing() ? $('groupTileSource').textContent : T('Дані першого інвертора групи'));
            row(b, print(a.p, 'Вт', 0) + '  ' + a.note);
            for (const [k, v] of a.rows)
                row(b, T(k) + '   ' + v);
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
                html += '<span class="wdata">' + rows.slice(0, 4).map(([k, v]) => '<span class="wr"><span>' + T(k) + '</span><b>' + v + '</b></span>').join('') + '</span>';
            return html;
        }
        function paintWide(totals) {
            const live = !simpleMode && (demo || !!group || !!config) && pref.count > 0;
            const visible = document.documentElement.dataset.homeView === 'details' && !$('tileBlocks').hidden && !$('mainPanel').hidden && !simpleMode;
            const next = !visible ? 16 : live && !demo && pref.details ? pref.order.slice(0, pref.count).reduce((a, b) => a | (1 << b), 0) : 0;
            if (!demo && next !== mask && native('setDisplayNumber', 'wideTiles', '', next))
                mask = next;
            wide.hidden = !live;
            tileFold.wide(live ? pref.count : 0);
            if (!live)
                return;
            const all = cards(totals);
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
        function commitWide() {
            try {
                localStorage.setItem('wide10', JSON.stringify(pref));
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
            const target = $('wideOptions');
            if (!target)
                return;
            const tr = (ua, en) => I18n.language === 'uk' ? ua : en;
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
        window.addEventListener('demochange', () => { demoSample = null; document.body.classList.toggle('showing-demo', demo); paintWide(); });
        const oldDemo = window.onDemoTelemetry;
        window.onDemoTelemetry = d => { oldDemo(d); demoSample = { values: d, nominal: 6000, at: Date.now() }; paintWide(); };
        const oldReady = window.onReady;
        window.onReady = d => { oldReady(d); mask = -1; commitWide(); };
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
        function picker() {
            var _b, _e;
            if (simpleMode)
                return;
            const tr = (ua, en) => I18n.language === 'uk' ? ua : en;
            const b = showExtra(tr('Інвертори', 'Inverters')), dialog = $('extra');
            dialog.classList.add('topPicker');
            const header = $('device').getBoundingClientRect();
            dialog.style.setProperty('--pickerTop', Math.max(8, header.bottom + 7) + 'px');
            dialog.style.setProperty('--pickerRight', Math.max(10, innerWidth - document.querySelector('.header-actions').getBoundingClientRect().right) + 'px');
            $('device').setAttribute('aria-expanded', 'true');
            const done = () => { $('device').setAttribute('aria-expanded', 'false'); dialog.removeEventListener('close', done); };
            dialog.addEventListener('close', done);
            const entries = demo ? [] : Array.from($('deviceRail').querySelectorAll('.rail-device'));
            const options = document.createElement('div');
            options.className = 'deviceOptions';
            for (const el of entries) {
                const active = el.getAttribute('aria-current') === 'true';
                const button = document.createElement('button'), text = document.createElement('span'), label = document.createElement('strong'), info = document.createElement('small');
                button.type = 'button';
                button.className = 'switchRow';
                button.setAttribute('aria-current', String(active));
                label.textContent = ((_b = el.querySelector('strong')) === null || _b === void 0 ? void 0 : _b.textContent) || el.title;
                info.textContent = ((_e = el.querySelector('small')) === null || _e === void 0 ? void 0 : _e.textContent) || '';
                text.append(label, info);
                button.innerHTML = MenuIcons.svg('inverter', 'pickArt');
                button.append(text);
                if (active)
                    button.insertAdjacentHTML('beforeend', ico('check', 20));
                button.onclick = () => { hideDialog('extra'); el.click(); };
                const targets = pickerTargets.get(el);
                if (!targets) {
                    options.append(button);
                    continue;
                }
                const entry = document.createElement('div'), about = document.createElement('button');
                entry.className = 'deviceChoice';
                entry.classList.toggle('selected', active);
                about.type = 'button';
                about.className = 'pickerInfo';
                const caption = targets.length === 1 ? tr('Про пристрій', 'Device information') : tr('Про групу', 'Group information');
                about.setAttribute('aria-label', caption + ' · ' + label.textContent + ' ' + info.textContent);
                about.setAttribute('aria-haspopup', 'dialog');
                about.setAttribute('aria-controls', 'configurationDialog');
                about.title = caption;
                about.innerHTML = '<svg viewBox="0 0 24 24" width="23" height="23" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><circle cx="12" cy="12" r="9.1"/><path d="M11 11h1v5m-1.2 0h2.4"/><circle cx="12" cy="7.7" r="1.15" fill="currentColor" stroke="none"/></svg>';
                about.onclick = () => configuration.inspect(() => pickerContext(targets), about);
                entry.append(button, about);
                options.append(entry);
            }
            if (entries.length)
                b.append(options);
            else
                row(b, demo ? tr('Деморежим', 'Demo') : tr('Збережених пристроїв немає', 'No saved devices'));
            const action = (key, text, f) => {
                row(b, text, f);
                const button = b.lastChild;
                button.classList.add('pickAction');
                button.insertAdjacentHTML('afterbegin', ico(key, 18));
            };
            const ref = demo ? null : $('deviceRail').querySelector('.rail-refresh');
            if (ref)
                action('refresh', tr('Оновити показники', 'Refresh readings'), () => ref.click());
            action('list', tr('Збережені інвертори', 'Saved inverters'), () => $('manageSaved').click());
            action('plus', tr('Додати пристрій', 'Add device'), () => form());
            let x, y;
            b.ontouchstart = e => { x = e.target.closest('.pickerInfo') ? null : e.touches[0].clientX; y = e.touches[0].clientY; };
            b.ontouchend = e => {
                if (x == null || e.touches.length)
                    return;
                const dx = e.changedTouches[0].clientX - x;
                if (Math.abs(dx) > 60 && Math.abs(e.changedTouches[0].clientY - y) < 35 && entries.length > 1) {
                    hideDialog('extra');
                    entries[dx < 0 ? 1 : entries.length - 1].click();
                }
            };
        }
        $('device').onclick = picker;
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
            const stamp = group ? Math.max(...group.members.map((_, i) => groupAge(groupLatest[i]))) : lastAt ? Math.max(Date.now() - lastAt, performance.now() - lastMonotonic) / 1000 : Infinity;
            const msg = $('signalMsg'), dot = $('signalDot'), idle = !config && !group && !demo;
            const starting = summing() && !groupTotal && groupPendingAt && performance.now() - groupPendingAt < delayedSeconds() * 1000 && !groupIssue.some(e => e && e.kind !== 'connecting');
            const state = demo ? 'demo' : idle ? 'idle' : starting ? 'late' :
                stamp >= staleSeconds() || $('connection').dataset.kind === 'error' ? 'lost' :
                    stamp >= delayedSeconds() || $('connection').dataset.kind === 'retrying' ? 'late' : 'ok';
            dot.dataset.state = state;
            msg.dataset.state = state;
            msg.textContent = T(state === 'lost' ? (!group && connection === 'connecting' ? 'З’єднання…' : 'Немає зв’язку') : state === 'late' ? (starting ? 'Очікуємо' : 'Затримка') : state === 'demo' ? 'Демо' : '');
            dot.setAttribute('aria-label', msg.textContent || T('Стан підключення'));
            document.querySelector('.app').classList.toggle('welcomeMode', !$('empty').hidden && !group && !demo && !config);
        }
        signal();
        window.addEventListener('languagechange', () => { signal(); paintWide(); });
        new MutationObserver(signal).observe($('empty'), { attributes: true, attributeFilter: ['hidden'] });
        new MutationObserver(signal).observe($('age'), { childList: true });
        new MutationObserver(signal).observe($('connection'), { attributes: true, attributeFilter: ['data-kind'] });
        setInterval(signal, 1200);
        $('signalDot').onclick = $('signalMsg').onclick = () => {
            var _b;
            if (simpleMode)
                return;
            const b = showExtra('Стан підключення');
            row(b, $('connection').textContent);
            row(b, $('age').textContent);
            if (!demo) {
                for (const { connection: c, sample, name } of displayContext().members) {
                    const i = group ? group.members.findIndex(m => sameDevice(m, c)) : -1;
                    row(b, i >= 0 ? memberLabel(i) + ' · ' + ageCaption(sample) : name);
                    if (i >= 0 && ((_b = groupIssue[i]) === null || _b === void 0 ? void 0 : _b.message))
                        row(b, I18n.message(groupIssue[i].message));
                    row(b, T('SN інвертора') + ' · ' + ((sample === null || sample === void 0 ? void 0 : sample.inverterSerial) || '—'));
                    if (c.transport !== 'modbus-tcp')
                        row(b, T('SN логера') + ' · ' + c.serial);
                    row(b, 'IP · ' + c.host + ' · ' + c.port);
                    row(b, 'Unit ID · ' + c.unit);
                }
                row(b, 'Інтервал опитування · ' + configuration.seconds() + ' с');
                row(b, $('profileLabel').textContent);
            }
            if (!$('retry').hidden)
                row(b, T('Повторити підключення'), () => $('retry').click());
        };
    }
    homeNavigation = HomePages.install({ isLocked: () => simpleMode, hasDevice: () => !!(config || group || demo), second: () => secondLcd });
    if (!native('ready'))
        window.onReady({ connection: null, connections: [] });
})();
