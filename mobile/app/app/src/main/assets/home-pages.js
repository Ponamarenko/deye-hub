/* Shared LCD and one set of live widgets. Only the visible view changes. */
window.HomePages = (() => {
    'use strict';
    function install({ isLocked, hasDevice, second, openNetwork, openPicker, openDialog, hideDialog }) {
        var _a;
        const d = document, $ = id => d.getElementById(id), root = d.documentElement;
        const main = $('mainPanel'), lcd = $('lcd'), scroller = d.querySelector('.app-scroll'), head = d.querySelector('.brand');
        const picker = $('pageToggle'), stage = $('pageDeck'), panes = [$('overviewPlane'), $('graphPlane'), $('detailPlane')], tabs = [$('overviewTab'), $('graphTab'), $('detailsTab')];
        const wide = matchMedia('(orientation:landscape) and (max-height:600px)');
        const quiet = matchMedia('(prefers-reduced-motion:reduce)');
        const pref = 'tehnika-home-view-v1', views = ['overview', 'graph', 'details'];
        let choice = 0, seen = false, current = 0, drag = null, animation = null, skipClick = false, tilePress = null;
        let route = 'main', savedTop = 0, returnButton = null;
        try {
            const value = localStorage.getItem(pref);
            choice = Math.max(0, views.indexOf(value));
            seen = views.includes(value);
            if (value === 'stats')
                localStorage.setItem(pref, 'overview');
        }
        catch (_b) { }
        const tr = (uk, en) => I18n.language === 'uk' ? uk : en;
        function action(el, tools) {
            const id = tools ? 'toolsTab' : 'configurationButton';
            const name = tools ? tr('Інструменти', 'Tools') : tr('Параметри', 'Settings');
            el.setAttribute('aria-controls', tools ? 'toolsPanel' : 'paramsPanel');
            el.textContent = '';
            const icon = d.createElement('span');
            icon.className = 'footIco' + (tools ? ' toolIco' : '');
            const shape = $(id).querySelector('svg');
            if (shape)
                icon.append(shape.cloneNode(true));
            el.append(icon, d.createTextNode(name));
            el.onclick = () => {
                if (isLocked())
                    return;
                if (route === 'main') {
                    savedTop = scroller.scrollTop;
                    returnButton = el;
                }
                $(id).click();
                if (route !== 'main' && !wide.matches)
                    $('goHome').focus({ preventScroll: true });
            };
        }
        const sheet = $('sheetG');
        // Coordinates are measured after showModal(), including real Android insets.
        let motion = null, closing = false;
        function stopMotion() {
            if (motion) {
                motion.onfinish = null;
                motion.cancel();
                motion = null;
            }
            closing = false;
        }
        function closeSheet() { stopMotion(); hideDialog('sheetG'); }
        function menuAnchor() {
            for (const id of [wide.matches ? 'wideMenu' : 'moreG', 'welcomeMenu']) {
                const r = $(id).getBoundingClientRect();
                if (r.width && r.height && r.bottom > 0 && r.top < innerHeight)
                    return r;
            }
            return null;
        }
        function placeSheet() {
            const r = menuAnchor();
            // On the first-run screen the button may be near the bottom. Measure the
            // whole menu inside the system insets before choosing its resting position.
            sheet.style.setProperty('--menu-x', Math.round(r ? Math.max(8, innerWidth - r.right) : 8) + 'px');
            sheet.style.setProperty('--menu-y', '0px');
            if (!r || !sheet.open)
                return;
            const bounds = sheet.getBoundingClientRect(), top = bounds.top;
            const space = parseFloat(getComputedStyle(sheet).maxHeight);
            if (!Number.isFinite(space))
                return;
            const lastTop = top + Math.max(0, space - bounds.height);
            const above = r.top - 7 - bounds.height;
            const y = r.bottom + 7 <= lastTop ? r.bottom + 7 : above >= top ? above : lastTop;
            sheet.style.setProperty('--menu-y', Math.floor(y) + 'px');
        }
        function moveSheet(out) {
            if (!sheet.open || closing)
                return;
            const r = menuAnchor();
            if (!r || quiet.matches || !sheet.animate) {
                if (out)
                    closeSheet();
                return;
            }
            const live = motion && out ? getComputedStyle(sheet) : null;
            const full = live ? { transform: live.transform, opacity: live.opacity } : { transform: 'none', opacity: 1 };
            stopMotion();
            const b = sheet.getBoundingClientRect();
            if (!b.width || !b.height) {
                if (out)
                    closeSheet();
                return;
            }
            const small = { transform: 'translate(' + (r.right - b.right) + 'px,' + (r.top - b.top) + 'px) scale(' + (r.width / b.width) + ',' + (r.height / b.height) + ')', opacity: .12 };
            closing = out;
            motion = sheet.animate(out ? [full, small] : [small, full], {
                duration: out ? 155 : 260, easing: out ? 'cubic-bezier(.42,0,.8,.4)' : 'cubic-bezier(.18,.83,.23,1)', fill: 'both'
            });
            motion.onfinish = () => { if (out)
                closeSheet();
            else
                stopMotion(); };
        }
        function dismissMenu() { moveSheet(true); }
        window.addEventListener('resize', () => {
            if (!sheet.open)
                return;
            if (closing) {
                closeSheet();
                return;
            }
            stopMotion();
            placeSheet();
        });
        // A drill-down opened through the menu returns there on Android Back.
        // Explicit dismissal, successful actions and independent shortcuts stay on the dashboard.
        let origin = null;
        const childOf = { network: 'extra', manageSaved: 'savedDialog', appAbout: 'aboutDialog', visual: 'appearance',
            energy: 'configurationDialog', panel: 'configurationDialog', simple: 'configurationDialog', keepScreen: 'configurationDialog' };
        function remember(key) {
            origin = { key, child: childOf[key], top: sheet.scrollTop, demo: window.isDemoMode() };
        }
        function backFrom(child) {
            if (!origin || origin.child !== child || isLocked() || origin.demo !== window.isDemoMode() ||
                d.querySelector('dialog[open]') || !lcd.popup.hidden || route !== 'main')
                return;
            const marker = origin;
            menu();
            const row = sheet.querySelector('[data-to="' + marker.key + '"]');
            if (row) {
                sheet.scrollTop = marker.top;
                row.focus({ preventScroll: true });
            }
        }
        // Never apply a stale return path to a later entry from the dashboard.
        d.addEventListener('click', e => {
            if (!e.isTrusted || !origin || sheet.open || d.querySelector('dialog[open]') || !lcd.popup.hidden)
                return;
            origin = null;
        }, true);
        // Keep the landscape actions outside the scroller. Use the same name, signal and
        // menu glyph as the portrait header, without a second source of device state.
        const rail = d.createElement('nav');
        rail.id = 'monitorRail';
        const wordmark = head.querySelector('.brand-identity');
        function topAction(id, handler, dialog) {
            const b = d.createElement('button');
            b.id = id;
            b.type = 'button';
            if (dialog) {
                b.setAttribute('aria-haspopup', 'dialog');
                b.setAttribute('aria-controls', dialog);
            }
            b.append(d.createElement('span'));
            b.onclick = () => { if (!isLocked())
                handler(); };
            rail.append(b);
            return b;
        }
        const connection = topAction('wideConnection', () => $('signalMsg').click(), 'extra');
        const devices = topAction('wideDevices', openPicker, 'savedDialog');
        if ($('bleSideBadge'))
            devices.prepend($('bleSideBadge'));
        const exit = topAction('wideDemoExit', () => $('demoExit').click());
        const picture = topAction('widePicture', () => pictureMode(!main.hasAttribute('data-picture-only')));
        picture.innerHTML = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path class="enlarge" d="M4 9V4h5m6 0h5v5m0 6v5h-5m-6 0H4v-5"/><path class="restore" d="M4 9h5V4m6 0v5h5m0 6h-5v5m-6 0v-5H4"/></svg>';
        function pictureMode(enlarge) {
            const available = wide.matches && main.hasAttribute('data-side-tiles') && !isLocked() && hasDevice();
            const shown = available && enlarge;
            picture.hidden = !available;
            main.toggleAttribute('data-picture-only', shown);
            picture.setAttribute('aria-pressed', String(shown));
            picture.title = shown ? tr('Показати плитки', 'Show tiles') : tr('Розгорнути схему', 'Expand diagram');
            picture.setAttribute('aria-label', picture.title);
        }
        function restoreTiles() {
            if (!main.hasAttribute('data-picture-only'))
                return false;
            pictureMode(false);
            picture.focus({ preventScroll: true });
            return true;
        }
        new MutationObserver(() => pictureMode(main.hasAttribute('data-picture-only')))
            .observe(main, { attributes: true, attributeFilter: ['data-side-tiles'] });
        const wideMenu = topAction('wideMenu', menu, 'sheetG');
        wideMenu.prepend($('moreG').querySelector('svg').cloneNode(true));
        const caption = d.createElement('span');
        caption.className = 'menuCaption';
        $('moreG').append(caption);
        scroller.before(rail);
        function syncShortcuts() {
            if (rail.hidden || !wide.matches || window.isDemoMode())
                return;
            const name = $('deviceName').textContent || tr('Інвертори', 'Inverters');
            const signal = $('signalMsg'), text = signal.textContent || tr('Зв’язок', 'Connection');
            const label = devices.querySelector('span'), info = connection.querySelector('span');
            if (label.textContent !== name)
                label.textContent = name;
            if (info.textContent !== text)
                info.textContent = text;
            devices.setAttribute('aria-label', tr('Інвертори', 'Inverters') + ' · ' + name);
            devices.dataset.state = connection.dataset.state = signal.dataset.state || 'idle';
            connection.setAttribute('aria-label', tr('Стан підключення', 'Connection status') + ' · ' + text);
        }
        const headerUpdates = new MutationObserver(syncShortcuts);
        headerUpdates.observe($('deviceName'), { childList: true, subtree: true, characterData: true });
        headerUpdates.observe($('signalMsg'), { childList: true, attributes: true, attributeFilter: ['data-state'] });
        function refreshRail() {
            const demo = window.isDemoMode(), start = !hasDevice();
            const parent = wide.matches ? rail : head;
            if (wordmark.parentNode !== parent)
                parent.prepend(wordmark);
            rail.hidden = isLocked() || start;
            pictureMode(main.hasAttribute('data-picture-only'));
            $('device').setAttribute('aria-controls', demo ? 'sheetG' : start && !$('savedPick').childElementCount ? 'connectionDialog' : 'savedDialog');
            rail.setAttribute('aria-label', tr('Швидкі дії', 'Quick actions'));
            devices.hidden = demo;
            connection.hidden = demo;
            exit.hidden = !demo;
            exit.firstChild.textContent = tr('Вийти з демо', 'Exit demo');
            wideMenu.querySelector('span').textContent = caption.textContent = tr('Меню', 'Menu');
            const brand = $('landscapeBrand');
            brand.querySelector('span').textContent = tr('Вийти', 'Exit');
            brand.removeAttribute('data-i18n-aria');
            brand.setAttribute('aria-label', tr('Вийти зі спрощеного режиму', 'Exit simple mode'));
            syncShortcuts();
        }
        $('landscapeBrand').onclick = () => { if (isLocked())
            $('configurationButton').click(); };
        new MutationObserver(refreshRail).observe($('empty'), { attributes: true, attributeFilter: ['hidden'] });
        if (wide.addEventListener)
            wide.addEventListener('change', refreshRail);
        else
            (_a = wide.addListener) === null || _a === void 0 ? void 0 : _a.call(wide, refreshRail);
        window.addEventListener('demochange', refreshRail);
        let syncMenu = () => { };
        function addLanguages(closeButton) {
            // Keep localized accessible names and the original locale codes behind the short labels.
            const group = d.createElement('div');
            group.className = 'menu-languages';
            group.setAttribute('role', 'group');
            group.setAttribute('data-i18n-aria', 'Мова');
            for (const [code, shortName, name, flag] of [
                ['uk', 'UA', 'Українська', '<svg viewBox="0 0 24 16"><path fill="#0057b7" d="M0 0h24v8H0z"/><path fill="#ffdd00" d="M0 8h24v8H0z"/></svg>'],
                ['en', 'EN', 'English', '<svg viewBox="0 0 48 32"><path fill="#012169" d="M0 0h48v32H0z"/><path stroke="#fff" stroke-width="6" d="M0 0l48 32M48 0L0 32"/><path stroke="#c8102e" stroke-width="2" d="M-1 0l24 16m2 0l24 16M0 33l24-16m0-2L48-1"/><path stroke="#fff" stroke-width="10" d="M24 0v32M0 16h48"/><path stroke="#c8102e" stroke-width="6" d="M24 0v32M0 16h48"/></svg>']
            ]) {
                const button = d.createElement('button');
                button.type = 'button';
                button.dataset.language = code;
                button.lang = code;
                button.setAttribute('aria-label', name);
                const label = d.createElement('span');
                label.innerHTML = flag;
                label.firstChild.setAttribute('aria-hidden', 'true');
                label.append(d.createTextNode(shortName));
                button.append(label);
                button.onclick = () => { if (!isLocked())
                    I18n.choose(code); };
                group.append(button);
            }
            closeButton.before(group);
            I18n.apply(sheet);
        }
        function menu() {
            if (isLocked() || sheet.open)
                return;
            origin = null;
            sheet.innerHTML = '<header><span id="menuTitle"></span><button type="button">×</button></header>';
            const captions = [];
            const translate = (node, uk, en) => captions.push(() => { node.textContent = tr(uk, en); });
            translate($('menuTitle'), 'Меню', 'Menu');
            const closeButton = sheet.querySelector('button');
            closeButton.onclick = dismissMenu;
            syncMenu = () => {
                closeButton.setAttribute('aria-label', tr('Закрити', 'Close'));
                captions.forEach(update => update());
            };
            addLanguages(closeButton);
            const header = sheet.querySelector('header');
            let startY;
            header.onpointerdown = e => { if (!e.target.closest('button')) {
                startY = e.clientY;
                header.setPointerCapture(e.pointerId);
            } };
            header.onpointerup = e => { if (header.hasPointerCapture(e.pointerId) && Math.abs(e.clientY - startY) > 42)
                dismissMenu(); };
            const inDemo = window.isDemoMode(), connected = hasDevice() && !inDemo;
            const sections = [
                [['Обладнання', 'Equipment'],
                    inDemo ? ['power', 'demoExit', 'Вийти з деморежиму', 'Exit demo'] : ['inverter', 'manageSaved', 'Інвертори й групи', 'Inverters and groups'],
                    ['signal', 'network', 'Зв’язок і діагностика', 'Connection and diagnostics']],
                [['Головний екран', 'Home screen'],
                    ['battery', 'energy', 'АКБ на екрані', 'Battery display'],
                    ['tiles', 'panel', 'Плитки та шкали', 'Tiles and scales'],
                    ['palette', 'visual', 'Оформлення', 'Appearance']],
                [['Застосунок', 'App'],
                    ['clock', 'keepScreen', 'Не вимикати екран', 'Keep screen on'],
                    ['smart', 'simple', 'Спрощений режим', 'Simple mode'],
                    ['house', 'appAbout', 'Про застосунок', 'About']]
            ];
            for (const [title, ...items] of sections) {
                const rows = items.filter(([, key]) => {
                    if ((key === 'energy' || key === 'panel') && lcd.microSample)
                        return false;
                    if (key === 'simple' || key === 'energy' || key === 'panel')
                        return connected;
                    if (key === 'network')
                        return !inDemo;
                    if (key === 'visual')
                        return hasDevice();
                    return true;
                });
                if (!rows.length)
                    continue;
                const heading = d.createElement('h3'), group = d.createElement('article');
                translate(heading, ...(rows[0][1] === 'demoExit' ? ['Демо', 'Demo'] : title));
                group.setAttribute('role', 'group');
                heading.id = 'menu-' + rows[0][1];
                group.setAttribute('aria-labelledby', heading.id);
                sheet.append(heading, group);
                for (const [icon, key, uk, en] of rows) {
                    const button = d.createElement('button');
                    button.type = 'button';
                    button.dataset.to = key;
                    button.innerHTML = MenuIcons.svg(icon, 'picG');
                    const caption = d.createTextNode('');
                    button.append(caption);
                    translate(caption, uk, en);
                    if (key === 'appAbout' && $('toolsTab').classList.contains('unread')) {
                        const badge = d.createElement('small');
                        translate(badge, '● Нове', '● New');
                        button.append(badge);
                    }
                    group.append(button);
                    button.onclick = () => {
                        if (isLocked()) {
                            closeSheet();
                            return;
                        }
                        if (childOf[key])
                            remember(key);
                        if (key === 'network') {
                            closeSheet();
                            openNetwork();
                            return;
                        }
                        const target = $(key) || d.querySelector('[data-config="' + key + '"]');
                        closeSheet();
                        target.click();
                    };
                }
            }
            sheet.style.setProperty('--menu-columns', String(sheet.querySelectorAll('article').length));
            syncMenu();
            stopMotion();
            openDialog('sheetG', false);
            placeSheet();
            sheet.scrollTop = 0;
            moveSheet(false);
        }
        $('moreG').onclick = menu;
        $('welcomeMenu').onclick = menu;
        sheet.onclick = e => {
            if (e.target !== sheet || !sheet.open)
                return;
            const r = sheet.getBoundingClientRect();
            if (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom)
                dismissMenu();
        };
        function labels() {
            refreshRail();
            if (sheet.open)
                syncMenu();
            $('moreG').setAttribute('aria-label', tr('Меню', 'Menu'));
            $('welcomeMenu').textContent = tr('Меню', 'Menu');
            picker.setAttribute('aria-label', tr('Режим перегляду', 'Dashboard views'));
            tabs[0].querySelector('span').textContent = tr('Огляд', 'Overview');
            tabs[1].querySelector('span').textContent = tr('Графіки', 'Graphs');
            tabs[2].querySelector('span').textContent = tr('Деталі', 'Details');
            tabs.forEach(b => b.setAttribute('aria-label', b.querySelector('span').textContent));
            $('powerTrace').setAttribute('aria-label', tr('Потужність і заряд. Утримуйте для перегляду історії', 'Power and charge. Hold to inspect readings'));
            $('homeVersion').textContent = 'v' + d.querySelector('#configHome .config-version small').textContent.trim();
            $('gestureNote').querySelector('span').textContent = tr('Проведи ліворуч, щоб побачити всі дані', 'Swipe left to see all readings');
            $('underTiles').setAttribute('aria-label', tr('Розділи', 'Sections'));
            $('goHome').querySelector('span').textContent = tr('Головна', 'Home');
            action($('openTools'), true);
            action($('openParams'), false);
            action($('crossLink'), route === 'params');
        }
        function unread() { root.classList.toggle('unseen', $('toolsTab').classList.contains('unread')); }
        function shadow() { head.classList.toggle('shadowed', route !== 'main' && scroller.scrollTop > 1); }
        function section(name, restore) {
            cancel();
            const wasHome = route === 'main';
            route = name;
            root.classList.toggle('insidePage', route !== 'main');
            if (route !== 'main')
                action($('crossLink'), route === 'params');
            else if (!wasHome) {
                if (restore && !isLocked() && !wide.matches && returnButton) {
                    scroller.scrollTop = savedTop;
                    returnButton.focus({ preventScroll: true });
                }
                savedTop = 0;
                returnButton = null;
            }
            shadow();
        }
        $('goHome').onclick = () => $('mainTab').click();
        labels();
        unread();
        new MutationObserver(unread).observe($('toolsTab'), { attributes: true, attributeFilter: ['class'] });
        window.addEventListener('languagechange', labels);
        scroller.addEventListener('scroll', shadow, { passive: true });
        function position(fraction) { picker.style.setProperty('--shift', String(fraction + Math.max(0, fraction - 1) * .15)); }
        function clearMotion() {
            if (animation) {
                animation.cancel();
                animation = null;
            }
            stage.classList.remove('drag');
            stage.style.height = '';
            picker.classList.remove('drag');
            panes.forEach((el, i) => {
                el.hidden = i !== current;
                el.classList.remove('preview');
                el.style.transform = '';
                el.inert = i !== current;
            });
            position(current);
        }
        function cancel() {
            if (drag === null || drag === void 0 ? void 0 : drag.moving)
                skipClick = true;
            drag = null;
            tilePress = null;
            clearMotion();
        }
        function render(index, animate = false, offset = 0) {
            const delta = index - current;
            current = index;
            $('gestureNote').hidden = true;
            root.dataset.homeView = views[index];
            tabs.forEach((el, i) => el.setAttribute('aria-pressed', String(i === index)));
            clearMotion();
            if (index === 1)
                LiveGraph.sync();
            else
                LiveGraph.release();
            if (delta && animate)
                scroller.scrollTop = 0;
            if (animate && !quiet.matches && panes[index].animate && (delta || offset)) {
                const start = offset + delta * stage.clientWidth;
                animation = panes[index].animate([
                    { transform: 'translate3d(' + start + 'px,0,0)', opacity: delta ? 0.75 : 1 },
                    { transform: 'translate3d(0,0,0)', opacity: 1 }
                ], { duration: delta ? 240 : 140, easing: 'cubic-bezier(.18,.72,.32,1)' });
            }
        }
        function setSimple(enabled) {
            refreshRail();
            if (enabled)
                origin = null;
            if (enabled === picker.hidden && current === (enabled ? 2 : choice))
                return;
            cancel();
            picker.hidden = enabled;
            // The existing locked display keeps its optional battery strip. Never save
            // this temporary state as the owner's preferred page.
            render(enabled ? 2 : choice);
        }
        function canSwitch() {
            return !isLocked() && hasDevice() && !main.hidden && !wide.matches && !d.querySelector('dialog[open]') &&
                [lcd, second()].every(card => !card || (card.popup.hidden && !card.screen.hasAttribute('hidden')));
        }
        let livePage = null;
        window.addEventListener('demochange', () => {
            cancel();
            if (window.isDemoMode()) {
                livePage = { choice, seen };
                choice = 0;
                seen = false;
            }
            else if (livePage) {
                ({ choice, seen } = livePage);
                livePage = null;
            }
            render(choice);
            scroller.scrollTop = 0;
        });
        function choose(index, offset = 0) {
            if (!canSwitch()) {
                cancel();
                return;
            }
            if (index !== choice) {
                choice = index;
                seen = true;
                try {
                    if (!window.isDemoMode())
                        localStorage.setItem(pref, views[choice]);
                }
                catch (_a) { }
            }
            render(choice, true, offset);
        }
        tabs.forEach((button, i) => button.onclick = () => choose(i));
        picker.addEventListener('keydown', e => {
            if (e.key !== 'ArrowRight' && e.key !== 'ArrowLeft')
                return;
            const index = Math.max(0, Math.min(views.length - 1, current + (e.key === 'ArrowRight' ? 1 : -1)));
            e.preventDefault();
            choose(index);
            tabs[index].focus({ preventScroll: true });
        });
        // Keep OS edge gestures, the device picker, menu controls and vertical scroll independent.
        function down(e) {
            if (drag) {
                cancel();
                if (!e.isPrimary)
                    return;
            }
            skipClick = false;
            tilePress = null;
            if (!e.isPrimary || e.button !== 0 || !main.contains(e.target))
                return;
            const tile = e.target.closest('.wc,.indicator-tile');
            if (tile && !d.querySelector('dialog[open]'))
                tilePress = e.pointerId;
            if (!canSwitch() || e.clientX < 24 || e.clientX > innerWidth - 24 ||
                e.target.closest('tehnika-lcd,#lcd,#groupSecond,#moreG,input,textarea,select,[data-design],#retry,#cancelSwitch,#demoExit') ||
                e.composedPath().some(n => { var _a; return (_a = n === null || n === void 0 ? void 0 : n.matches) === null || _a === void 0 ? void 0 : _a.call(n, '[data-open-appearance],[data-gear],.appearance-dialog'); }))
                return;
            drag = { id: e.pointerId, x: e.clientX, y: e.clientY, time: e.timeStamp, moving: false, offset: 0, tile };
        }
        function move(e) {
            var _a, _b;
            if (!drag || drag.id !== e.pointerId)
                return;
            if (LiveGraph.inspecting()) {
                drag = null;
                return;
            }
            const dx = e.clientX - drag.x, dy = e.clientY - drag.y;
            if (!drag.moving) {
                if (Math.abs(dy) > 9 && Math.abs(dy) >= Math.abs(dx)) {
                    drag = null;
                    return;
                }
                if (Math.abs(dx) < 10 || Math.abs(dx) < 1.25 * Math.abs(dy))
                    return;
                if (!canSwitch()) {
                    drag = null;
                    return;
                }
                LiveGraph.release();
                drag.moving = true;
                if (animation) {
                    animation.cancel();
                    animation = null;
                }
                (_b = (_a = drag.tile) === null || _a === void 0 ? void 0 : _a.onpointercancel) === null || _b === void 0 ? void 0 : _b.call(_a);
                try {
                    main.setPointerCapture(e.pointerId);
                }
                catch (_c) { }
                if (!current)
                    stage.style.height = (stage.offsetHeight + $('footSpace').offsetHeight) + 'px';
                stage.classList.add('drag');
                picker.classList.add('drag');
                drag.dir = dx < 0 ? 1 : -1;
                drag.next = current + drag.dir;
                drag.peak = 0;
                const other = panes[drag.next];
                if (!other) {
                    drag = null;
                    clearMotion();
                    return;
                }
                other.classList.add('preview');
                other.hidden = false;
                other.inert = true;
                if (drag.next === 1)
                    LiveGraph.sync();
            }
            const dir = drag.dir, width = Math.max(1, stage.clientWidth);
            const dist = Math.sign(dx) * Math.min(width, Math.abs(dx)) * (dx * dir > 0 ? 0.10 : 1);
            drag.offset = dist;
            drag.peak = Math.max(drag.peak, -dx * dir);
            position(Math.min(views.length - 1, Math.max(0, current - dist / width)));
            if (!quiet.matches) {
                panes[current].style.transform = 'translate3d(' + dist + 'px,0,0)';
                panes[drag.next].style.transform = 'translate3d(' + (dir * width + dist) + 'px,0,0)';
            }
        }
        function up(e) {
            // A long press can open a dialog beneath the finger. Ignore its synthesized
            // click on release, then accept the next deliberate touch immediately.
            if (tilePress === e.pointerId) {
                skipClick = !!d.querySelector('dialog[open]');
                tilePress = null;
            }
            if (!drag || drag.id !== e.pointerId)
                return;
            move(e);
            if (!drag)
                return;
            const finish = drag;
            drag = null;
            if (!finish.moving)
                return;
            skipClick = true;
            const dx = e.clientX - finish.x, dy = e.clientY - finish.y;
            const duration = Math.max(1, e.timeStamp - finish.time);
            const fast = duration <= 280 && finish.peak / duration >= 0.24;
            const threshold = fast ? 26 : Math.max(36, Math.min(48, stage.clientWidth * .115));
            // Keep a committed horizontal swipe through a slight release recoil.
            const distance = -dx * finish.dir;
            const cross = distance >= threshold || (finish.peak >= threshold && distance >= threshold * .66 && finish.peak - distance <= 18);
            choose(cross ? finish.next : current, finish.offset);
        }
        window.addEventListener('pointerdown', down, true);
        window.addEventListener('pointermove', move, { capture: true, passive: true });
        window.addEventListener('pointerup', up, true);
        window.addEventListener('pointercancel', e => { if ((drag === null || drag === void 0 ? void 0 : drag.id) === e.pointerId || tilePress === e.pointerId)
            cancel(); }, true);
        window.addEventListener('click', e => {
            if (skipClick && e.detail) {
                skipClick = false;
                e.preventDefault();
                e.stopImmediatePropagation();
            }
        }, true);
        window.addEventListener('blur', cancel);
        let lastWidth = innerWidth;
        window.addEventListener('resize', () => { if (drag && innerWidth !== lastWidth)
            cancel(); lastWidth = innerWidth; });
        render(choice);
        setSimple(isLocked());
        root.classList.add('homePages');
        return { cancel, section, setSimple, menu, dismissMenu, backFrom, refreshRail, restoreTiles };
    }
    return { install };
})();
