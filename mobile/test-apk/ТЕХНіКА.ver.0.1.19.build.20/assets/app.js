(() => {
    'use strict';
    var _a;
    const T = (key, args) => I18n.t(key, args);
    const $ = id => document.getElementById(id), lcd = $('lcd');
    let config = null, pending = null, lastAt = 0, lastMonotonic = 0, connection = 'idle', foreground = true, licensesLoaded = false, awaitingConnection = false, submittedAt = 0, lastSnapshot = null, demo = false, demoAt = 0, demoMonotonic = 0, statusText = 'Додай пристрій для підключення', formText = null, licenceError = false;
    let search = null, searchSequence = 0, attemptSequence = 0, activeAttempt = '', selection = null, savedConnections = [];
    const vpnDevices = new Set();
    const ratedKey = c => 'tehnika-nominal:' + c.serial + ':' + c.unit;
    const ratedWatts = new Map();
    const aliasKey = c => 'tehnika-device-name:' + c.serial + ':' + c.unit;
    let renameTarget = null;
    function aliasOf(c) { try {
        return localStorage.getItem(aliasKey(c)) || '';
    }
    catch (_a) {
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
        catch (_a) { }
        return true;
    }
    const routeKey = c => JSON.stringify([c.serial, c.unit, c.host, c.port]);
    let savedAttempt = false, returnToSaved = false, deleteTarget = null, deleting = false, deleteError = '';
    let groups = [], group = null, restoreGroup = '', groupToken = '', groupSeq = Date.now(), groupCycle = [-1, -1], groupLatest = [null, null], groupIssue = ['', ''], groupTotal = null;
    let secondLcd = null;
    const groupStore = 'tehnika-groups-v1';
    try {
        const state = JSON.parse(localStorage.getItem(groupStore) || '{}');
        if (Array.isArray(state.groups))
            groups = state.groups.filter(g => g && ['sum', 'separate'].includes(g.mode) && Array.isArray(g.members) && g.members.length === 2 && g.members.every(m => m && typeof m.serial === 'string' && Number.isInteger(m.unit)));
        restoreGroup = state.active || '';
    }
    catch (_b) { }
    const TCP = 'modbus-tcp', TCP_PORT = 8899, TCP_UNIT = 1;
    let simpleMode = false;
    let connectionMode = 'v5', actionTarget = null, profileTarget = null, profileReason = '', tcpText = '';
    const isTcp = c => (c === null || c === void 0 ? void 0 : c.transport) === TCP;
    const tcpToken = (host, port) => 'tcp:' + host + ':' + port;
    const sameDevice = (a, b) => !!a && !!b && String(a.serial) === String(b.serial) && Number(a.unit) === Number(b.unit);
    const sameEndpoint = (a, b) => sameDevice(a, b) && ['host', 'port', 'profile'].every(key => String(a[key]) === String(b[key]));
    const native = (name, ...args) => { if (window.Native && typeof Native[name] === 'function') {
        Native[name](...args);
        return true;
    } return false; };
    function open(id, focus = true) { var _a; if (simpleMode && !['configurationDialog', 'permissionDialog'].includes(id))
        return; const d = $(id); if (d.open)
        return; if (typeof d.showModal === 'function')
        d.showModal();
    else {
        d.setAttribute('open', '');
        $('shade').hidden = false;
    } if (focus)
        (_a = d.querySelector('input,button,select')) === null || _a === void 0 ? void 0 : _a.focus(); }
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
    const indicators = IndicatorTiles.create({ open, hide: hideDialog, native, moreButton, deviceName: () => group ? groupMemberName(group.members[0]) : $('device').textContent });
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
    const station = StationDetails.create({ native, sameEndpoint, lcd, staleMillis: () => staleSeconds() * 1000 });
    const configuration = InverterConfiguration.create({ open, hide: hideDialog, native, indicators, context: displayContext, applySimple });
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
    function staleSeconds() { return Math.max(60, configuration.seconds() * 2 + 10); }
    lcd.addEventListener('station', e => {
        if (!simpleMode && !group)
            station.show(e.detail.source, demo ? { values: lcd.data, mppts: 2 } : lastSnapshot, demo, e.detail.keyboard);
    });
    lcd.addEventListener('readsettings', e => { if (!simpleMode)
        settings.show(e.detail); });
    window.onIndicators = e => { indicators.snapshot(e); configuration.updateTiles(); if (!group && !demo)
        station.snapshot(e, config, lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.profile); if (!demo)
        settings.snapshot(e); };
    window.onIndicatorBindings = e => { indicators.bindings(e); configuration.updateTiles(); };
    window.onIndicatorPreview = e => { indicators.preview(e); station.preview(e); if (!demo)
        settings.preview(e); };
    function clearAttempt() { activeAttempt = ''; awaitingConnection = false; pending = null; savedAttempt = false; }
    function idleText() { return savedConnections.length ? 'Обери збережений інвертор' : 'Додай пристрій для підключення'; }
    function resumeStatus() { status(config ? 'connecting' : 'idle', config ? 'Відновлюю підключення…' : idleText(), false); }
    function cancelAttempt() { if (!awaitingConnection)
        return; clearAttempt(); if (!demo) {
        native('resumeMonitoring');
        resumeStatus();
    } renderSaved(); }
    function close(id) {
        var _a;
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
            (_a = [...$('savedPick').querySelectorAll('.saved-delete')].find(b => sameDevice(b.dataset, target))) === null || _a === void 0 ? void 0 : _a.focus();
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
    function tab(name) {
        if (simpleMode && name !== 'main')
            return;
        const showMain = name === 'main';
        $('configurationButton').hidden = !showMain;
        if (!showMain) {
            station.close();
            settings.close();
        }
        if (secondLcd)
            secondLcd.setPaused(!foreground || !showMain || !group || group.mode !== 'separate');
        lcd.setPaused(!foreground || !showMain);
        for (const section of ['main', 'tools']) {
            const visible = section === name;
            $(section + 'Panel').hidden = !visible;
            $(section + 'Tab').setAttribute('aria-current', visible ? 'page' : 'false');
        }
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
        return; station.close(); leaveGroup(); if (demo)
        window.leaveDemoMode(); cancelAttempt(); cancelDiscovery(); search = null; selection = null; returnToSaved = fromSaved; hideDialog('savedDialog'); fill(null); $('tcpHost').value = ''; $('tcpFind').disabled = false; $('tcpConnect').disabled = false; $('tcpPort').value = TCP_PORT; $('tcpUnit').value = TCP_UNIT; $('tcpHelp').open = false; tcpStatus(''); formText = null; $('formStatus').textContent = ''; $('searchPanel').hidden = true; $('backResults').hidden = true; $('manualEntry').open = false; chooseTransport('v5'); open('connectionDialog'); }
    function status(kind, text, updateForm = true) { connection = kind; statusText = text; $('connection').dataset.kind = kind; $('connection').textContent = I18n.message(text); if (updateForm) {
        if (connectionMode === TCP)
            tcpStatus(text);
        else {
            formText = text;
            $('formStatus').textContent = I18n.message(text);
        }
    } $('retry').hidden = !['error', 'retrying-stale', 'profile-required', 'permission-denied', 'permission-settings'].includes(kind); savedFeedback(); }
    function beginConnection(next, { fromSaved = false, searchId = '', retry = false, profileChoice = null } = {}) {
        if (simpleMode)
            return;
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
    $('mainTab').onclick = () => tab('main');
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
        catch (_a) {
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
    lcd.addEventListener('appearance', e => { document.documentElement.dataset.dark = String(e.detail.dark); syncSystemBars(); });
    window.onSystemTheme = night => { lcd.setSystemTheme(night); if (secondLcd)
        secondLcd.setSystemTheme(night); document.documentElement.dataset.dark = String(lcd.dataset.appearance === 'dark'); };
    window.onSystemLanguage = language => I18n.system(language);
    window.onReady = info => { if (info === null || info === void 0 ? void 0 : info.language)
        I18n.system(info.language); config = (info === null || info === void 0 ? void 0 : info.connection) || null; indicators.context(config, ''); settings.context(config, ''); $('empty').hidden = !!config; window.onSavedConnections(Array.isArray(info === null || info === void 0 ? void 0 : info.connections) ? info.connections : config ? [config] : []); const remembered = groups.find(g => groupKey(g) === restoreGroup); if (remembered)
        selectGroup(remembered);
    else if (!config)
        status('idle', idleText(), false);
    else
        showActiveTile(); configuration.receive(info === null || info === void 0 ? void 0 : info.display); configuration.sync(); };
    window.onSavedConnections = entries => {
        if (!Array.isArray(entries))
            return;
        savedConnections = entries;
        const kept = groups.filter(g => g.members.every(m => entries.some(e => sameDevice(e, m))));
        if (kept.length !== groups.length) {
            groups = kept;
            if (group && !kept.includes(group))
                leaveGroup();
            else
                persistGroups(restoreGroup);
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
    window.onConnectionStatus = info => {
        if (demo || group || !info)
            return;
        if (Object.prototype.hasOwnProperty.call(info, 'attempt') && (awaitingConnection ? String(info.attempt) !== activeAttempt : !!info.attempt))
            return;
        const expected = pending || config;
        if (info.connection && !sameEndpoint(info.connection, expected))
            return;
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
        const nameChanged = rememberNominal(received, data.nominal);
        station.update(data);
        const navigate = awaitingConnection;
        lastSnapshot = data;
        config = received;
        $('mpptNotice').hidden = data.mppts !== 0;
        indicators.context(received, data.profile);
        settings.context(received, data.profile);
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
    window.onAppPaused = () => { configuration.close(false); station.close(); if (search && !search.stopped) {
        cancelDiscovery();
        search.phase = 'paused';
        search.text = 'Пошук призупинено. Натисни «Повторити пошук»';
        search.items = [];
        invalidateSelection(search.text);
        renderSearch();
    } indicators.close(false); settings.pause(); foreground = false; lcd.setPaused(true); if (secondLcd)
        secondLcd.setPaused(true); if (!demo)
        status('paused', 'Опитування призупинено', !$('connectionDialog').open); updateAge(); };
    window.onAppResumed = () => { settings.resume(); if (search && search.phase === 'paused')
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
    window.enterDemoMode = () => {
        if (simpleMode)
            return;
        station.close();
        if (demo)
            return;
        leaveGroup();
        demo = true;
        settings.context(null, '');
        indicators.mode(true);
        clearAttempt();
        demoAt = 0;
        demoMonotonic = 0;
        native('setDemo', true);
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
        settings.context(config, lastSnapshot === null || lastSnapshot === void 0 ? void 0 : lastSnapshot.profile);
        indicators.mode(false);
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
        native('setDemo', false);
        configuration.sync();
        window.dispatchEvent(new Event('demochange'));
    };
    window.onDemoTelemetry = data => { if (!demo || !data)
        return; demoAt = Date.now(); demoMonotonic = performance.now(); lcd.setTelemetry(data, 6000, demoAt); station.demoUpdate(data); updateAge(); };
    window.isDemoMode = () => demo;
    setInterval(updateAge, 1000);
    function deviceName(index) {
        const c = savedConnections[index];
        return (c && aliasOf(c)) || automaticName(index);
    }
    function automaticName(index) {
        const c = savedConnections[index];
        if (c) {
            const key = ratedKey(c);
            let watts = ratedWatts.get(key);
            if (watts === undefined) {
                try {
                    watts = Number(localStorage.getItem(key));
                }
                catch (_a) { }
                ratedWatts.set(key, watts || 0);
            }
            if (Number.isFinite(watts) && watts > 0)
                return T('Deye {power} кВт', { power: new Intl.NumberFormat(I18n.locale, { maximumFractionDigits: 3 }).format(watts / 1000) });
        }
        return T('Інвертор {number}', { number: index + 1 });
    }
    function deviceLabel() {
        const index = savedConnections.findIndex(entry => sameDevice(entry, config));
        const name = group ? (group.mode === 'sum' ? T('Група · сума') : groupMemberName(group.members[0])) : demo ? T('Демонстраційний інвертор') :
            index >= 0 ? deviceName(index) : config ? (isTcp(config) ? config.host : 'SN ' + config.serial) : T('Інвертор не додано');
        const title = $('device');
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
        var _a;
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
                if (short)
                    container.append(profileMore(entry, index));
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
            (_a = [...focusedList.querySelectorAll('button')].find(b => b.className === focused.className && sameDevice(b.dataset, focused.dataset))) === null || _a === void 0 ? void 0 : _a.focus({ preventScroll: true });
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
        catch (_a) {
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
        const key = ratedKey(deleteTarget);
        ratedWatts.delete(key);
        try {
            localStorage.removeItem(key);
            localStorage.removeItem(aliasKey(deleteTarget));
        }
        catch (_a) { }
        vpnDevices.delete(routeKey(deleteTarget));
        settings.forget(result);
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
    window.handleBack = () => { if (!$('permissionDialog').open && configuration.back())
        return true; for (const id of ['permissionDialog', 'renameDialog', 'groupDialog', 'indicatorDialog', 'profileDialog', 'deviceActionsDialog', 'deleteDeviceDialog', 'aboutDialog', 'connectionDialog', 'savedDialog'])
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
        return true; if (!$('toolsPanel').hidden) {
        tab('main');
        return true;
    } return false; };
    const viewport = () => { var _a; return document.documentElement.style.setProperty('--visible-height', (((_a = window.visualViewport) === null || _a === void 0 ? void 0 : _a.height) || innerHeight) + 'px'); };
    (_a = window.visualViewport) === null || _a === void 0 ? void 0 : _a.addEventListener('resize', viewport);
    window.addEventListener('resize', viewport);
    viewport();
    for (const d of document.querySelectorAll('dialog'))
        d.addEventListener('cancel', e => { e.preventDefault(); window.handleBack(); });
    function refreshLanguage() {
        configuration.language();
        lcd.setLanguage();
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
        catch (_a) { }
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
        let mode = g.mode;
        const description = document.createElement('p');
        description.className = 'hint';
        description.textContent = groupName(g);
        const modes = ['separate', 'sum'].map(key => {
            const b = choice(T(key === 'sum' ? 'Сума' : 'Показати окремо'), () => {
                mode = key;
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
            g.mode = mode;
            hideDialog('groupDialog');
            selectGroup(g);
        }, true);
        save.id = 'saveGroup';
        groupSheet(T('Як показувати групу?'), [description, ...modes, save]);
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
        group = g;
        groupToken = String(++groupSeq);
        groupCycle = [-1, -1];
        groupLatest = [null, null];
        groupIssue = ['', ''];
        groupTotal = null;
        persistGroups();
        indicators.context(null, '');
        indicators.context(g.members[0], '');
        settings.context(null, '');
        $('empty').hidden = true;
        $('mpptNotice').hidden = true;
        $('retry').hidden = true;
        lcd.back();
        lcd.setTelemetry({}, null, 0);
        lcd.setStale(true);
        groupCardControls(lcd, true);
        $('indicatorRail').before($('groupSecond'), $('groupTileSource'));
        $('groupSecond').hidden = g.mode !== 'separate';
        if (g.mode === 'separate') {
            if (!secondLcd) {
                $('groupSecond').insertAdjacentHTML('beforeend', '<tehnika-lcd></tehnika-lcd>');
                secondLcd = $('groupSecond').querySelector('tehnika-lcd');
                groupCardControls(secondLcd, true);
                if (simpleMode)
                    lockCard(secondLcd, true);
            }
            Object.assign(secondLcd.prefs, lcd.prefs);
            secondLcd.setSystemTheme(lcd.night);
            secondLcd.setTelemetry({}, null, 0);
            secondLcd.setStale(true);
        }
        $('groupTileSource').hidden = false;
        tab('main');
        renderSaved();
        showActiveTile();
        refreshGroupAge();
        native('startGroup', JSON.stringify({ id: groupToken, members: g.members }));
        configuration.sync();
    }
    function leaveGroup() {
        if (!group)
            return;
        group = null;
        groupToken = '';
        groupLatest = [null, null];
        groupTotal = null;
        groupIssue = ['', ''];
        persistGroups();
        native('stopGroup');
        groupCardControls(lcd, false);
        $('groupSecond').hidden = true;
        secondLcd === null || secondLcd === void 0 ? void 0 : secondLcd.setPaused(true);
        secondLcd === null || secondLcd === void 0 ? void 0 : secondLcd.remove();
        secondLcd = null;
        $('groupTileSource').hidden = true;
        lcd.before($('groupSecond'), $('groupTileSource'));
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
    function sumGroup(samples) {
        const [a, b] = samples, values = {};
        for (const key of ['pv', 'grid', 'load', 'battery', 'soc']) {
            const l = a.values[key], r = b.values[key];
            values[key] = Number.isFinite(l) && Number.isFinite(r) ? (l + r) / (key === 'soc' ? 2 : 1) : null;
        }
        const states = [a.values.stateCode, b.values.stateCode];
        values.stateCode = states.includes(4) ? 4 : states.includes(3) ? 3 : states[0] === states[1] ? states[0] : null;
        const grid = [a.values.gridConnected, b.values.gridConnected];
        values.gridConnected = grid.includes(1) ? 1 : grid.every(v => v === 0) ? 0 : null;
        return { at: Math.min(a.at, b.at), measuredAtMono: Math.min(a.measuredAtMono, b.measuredAtMono), values, nominal: a.nominal > 0 && b.nominal > 0 ? a.nominal + b.nominal : null };
    }
    function groupAge(sample) { return sample ? Math.max(0, Math.floor(Math.max(Date.now() - sample.at, performance.now() - sample.measuredAtMono) / 1000)) : Infinity; }
    function ageCaption(sample) {
        const sec = groupAge(sample);
        return Number.isFinite(sec) ? T(sec >= staleSeconds() ? 'Застарілі дані · {age} с тому' : sec >= delayedSeconds() ? 'Затримка оновлення · {age} с тому' : 'Оновлено · {age} с тому', { age: sec }) : T('Очікуємо дані');
    }
    function refreshGroupAge() {
        if (!group)
            return;
        const sum = group.mode === 'sum', sample = sum ? groupTotal : groupLatest[0];
        deviceLabel();
        $('profileLabel').textContent = sum ? groupName(group) : ageCaption(groupLatest[0]);
        $('groupTileSource').textContent = T('Плитки · {name}', { name: groupMemberName(group.members[0]) });
        if (!sum) {
            $('groupSecondLabel').textContent = groupMemberName(group.members[1]);
            $('groupSecondAge').textContent = ageCaption(groupLatest[1]);
            secondLcd === null || secondLcd === void 0 ? void 0 : secondLcd.setStale(groupAge(groupLatest[1]) >= staleSeconds());
        }
        const latest = Math.max(...groupCycle);
        const waiting = group.members.filter((_, i) => !groupLatest[i] || groupLatest[i].cycle < latest || groupAge(groupLatest[i]) >= delayedSeconds() || sum && !groupLatest[i].inCycle || groupIssue[i]);
        $('connection').textContent = !foreground ? T('Опитування призупинено') : waiting.length ? T('Очікуємо: {names}', { names: waiting.map(groupMemberName).join(', ') }) : T('Підключено');
        const permanent = groupIssue.find(issue => issue && ['error', 'profile-required', 'permission-settings', 'permission-denied'].includes(issue.kind));
        if (foreground && permanent)
            $('connection').textContent = groupMemberName(group.members[groupIssue.indexOf(permanent)]) + ' · ' + I18n.message(permanent.message);
        $('retry').hidden = !permanent;
        $('connection').dataset.kind = permanent ? 'error' : waiting.length ? 'retrying' : 'connected';
        $('age').textContent = sum ? ageCaption(groupTotal) : '';
        lcd.setStale(groupAge(sample) >= staleSeconds());
        indicators.freshness(groupAge(groupLatest[0]) >= staleSeconds());
    }
    window.onGroupTelemetry = data => {
        var _a;
        if (!group || !foreground || (data === null || data === void 0 ? void 0 : data.groupId) !== groupToken || ![0, 1].includes(data.member) || !Number.isInteger(data.cycle) || !(data.at > 0) || !data.values)
            return;
        const i = data.member;
        if (!sameDevice(group.members[i], data.connection) || data.cycle < groupCycle[i] || data.cycle === ((_a = groupLatest[i]) === null || _a === void 0 ? void 0 : _a.cycle))
            return;
        data.measuredAtMono = performance.now() - Math.max(0, Date.now() - data.at);
        if (rememberNominal(data.connection, data.nominal)) {
            renderSaved();
            deviceLabel();
        }
        groupLatest[i] = data;
        groupCycle[i] = data.cycle;
        groupIssue[i] = '';
        configuration.sync();
        if (i === 0)
            indicators.context(data.connection, data.profile);
        if (group.mode === 'separate')
            (i === 0 ? lcd : secondLcd).setTelemetry(data.values, data.nominal, data.at);
        else if (groupLatest.every(v => v && v.inCycle && v.cycle === data.cycle)) {
            groupTotal = sumGroup(groupLatest);
            lcd.setTelemetry(groupTotal.values, groupTotal.nominal, groupTotal.at);
        }
        refreshGroupAge();
    };
    window.onGroupStatus = data => {
        if (!group || (data === null || data === void 0 ? void 0 : data.groupId) !== groupToken || ![0, 1].includes(data.member) || !Number.isInteger(data.cycle) || data.cycle < groupCycle[data.member])
            return;
        groupCycle[data.member] = data.cycle;
        groupIssue[data.member] = data.kind === 'connected' ? '' : data;
        refreshGroupAge();
    };
    native('ready');
})();
