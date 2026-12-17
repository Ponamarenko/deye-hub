/* Shared LCD and one set of live widgets. Only the visible view changes. */
window.HomePages = (() => {
    'use strict';
    function install({ isLocked, hasDevice, second }) {
        const d = document, $ = id => d.getElementById(id), root = d.documentElement;
        const main = $('mainPanel'), lcd = $('lcd'), scroller = d.querySelector('.app-scroll'), head = d.querySelector('.brand');
        const picker = $('pageToggle'), stage = $('pageDeck'), panes = [$('overviewPlane'), $('detailPlane')], tabs = [$('overviewTab'), $('detailsTab')];
        const wide = matchMedia('(orientation:landscape) and (max-height:600px)');
        const quiet = matchMedia('(prefers-reduced-motion:reduce)');
        const pref = 'tehnika-home-view-v1', views = ['overview', 'details'];
        let choice = 0, seen = false, current = 0, drag = null, animation = null, skipClick = false, tilePress = null;
        let route = 'main', savedTop = 0, returnButton = null;
        try {
            const value = localStorage.getItem(pref);
            choice = Math.max(0, views.indexOf(value));
            seen = views.includes(value);
            if (value === 'stats')
                localStorage.setItem(pref, 'overview');
        }
        catch (_a) { }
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
        const sheet = $('sheetG'), font = $('fontSetting'), fontParent = font.parentElement, fontNext = font.nextSibling;
        function restoreFont() {
            if (sheet.contains(font)) {
                font.open = false;
                fontParent.insertBefore(font, fontNext);
            }
        }
        sheet.addEventListener('close', restoreFont);
        function closeSheet() { restoreFont(); sheet.close(); }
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
            restoreFont();
            sheet.innerHTML = '<header><span id="menuTitle"></span><button type="button">×</button></header>';
            const captions = [];
            const translate = (node, uk, en) => captions.push(() => { node.textContent = tr(uk, en); });
            translate($('menuTitle'), 'Меню', 'Menu');
            const closeButton = sheet.querySelector('button');
            closeButton.onclick = closeSheet;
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
            header.onpointerup = e => { if (header.hasPointerCapture(e.pointerId) && e.clientY - startY > 42)
                closeSheet(); };
            for (const [title, ...items] of [
                [['Пристрої', 'Devices'], ['inverter', 'manageSaved', 'Мої інвертори', 'My inverters'], ['signal', 'add', 'Додати пристрій', 'Add device'], ['grid', 'groupsTrial', 'Групи інверторів', 'Inverter groups']],
                [['Персоналізація', 'Personalization'], ['palette', 'visual', 'Оформлення', 'Appearance'], ['tiles', 'panel', 'Плитки та шкали', 'Tiles and scales'], ['battery', 'energy', 'Час АКБ', 'Battery time'], ['settings', 'font', 'Розмір шрифту', 'Font size']],
                [['Застосунок', 'App'], ['clock', 'interval', 'Інтервал опитування', 'Polling interval'], ['smart', 'simple', 'Спрощений режим', 'Simple mode'], ['bms', 'info', 'Інформація про пристрій', 'Device information'], ['cycles', 'logTrial', 'Історія змін', 'Release notes'], ['sun', 'demoTools', 'Деморежим', 'Demo mode'], ['signal', 'shareReport', 'Поділитися діагностикою', 'Share diagnostics'], ['privacy', 'privacyButton', 'Політика конфіденційності', 'Privacy policy'], ['house', 'appAbout', 'Про застосунок', 'About']]
            ]) {
                const heading = d.createElement('h3'), group = d.createElement('article');
                translate(heading, ...title);
                sheet.append(heading, group);
                for (const [icon, key, uk, en] of items) {
                    if (key === 'simple' && (!hasDevice() || window.isDemoMode()))
                        continue;
                    if (window.isDemoMode() && ['demoTools', 'interval', 'panel', 'font', 'energy', 'groupsTrial'].includes(key))
                        continue;
                    const button = d.createElement('button');
                    button.type = 'button';
                    button.dataset.to = key;
                    button.innerHTML = MenuIcons.svg(icon, 'picG');
                    const caption = d.createTextNode('');
                    button.append(caption);
                    translate(caption, uk, en);
                    if (key === 'logTrial' && $('toolsTab').classList.contains('unread')) {
                        const badge = d.createElement('small');
                        translate(badge, '● Нове', '● New');
                        button.append(badge);
                    }
                    group.append(button);
                    button.onclick = () => {
                        var _a, _b;
                        if (isLocked()) {
                            closeSheet();
                            return;
                        }
                        if (key === 'font') {
                            if (sheet.contains(font)) {
                                restoreFont();
                                return;
                            }
                            group.after(font);
                            font.open = true;
                            $('fontSlider').focus();
                            return;
                        }
                        if (key === 'shareReport') {
                            closeSheet();
                            (_b = (_a = window.Native) === null || _a === void 0 ? void 0 : _a.previewDiagnostics) === null || _b === void 0 ? void 0 : _b.call(_a, I18n.language === 'uk');
                            return;
                        }
                        const target = $(key) || d.querySelector('[data-config="' + key + '"]');
                        closeSheet();
                        target.click();
                    };
                }
            }
            syncMenu();
            sheet.showModal();
            sheet.scrollTop = 0;
        }
        $('moreG').onclick = menu;
        $('welcomeMenu').onclick = menu;
        sheet.onclick = e => { if (e.target === sheet && e.clientY < sheet.getBoundingClientRect().top)
            closeSheet(); };
        function labels() {
            if (sheet.open)
                syncMenu();
            $('moreG').setAttribute('aria-label', tr('Меню', 'Menu'));
            $('welcomeMenu').textContent = tr('Меню', 'Menu');
            picker.setAttribute('aria-label', tr('Режим перегляду', 'Dashboard views'));
            tabs[0].querySelector('span').textContent = tr('Огляд', 'Overview');
            tabs[1].querySelector('span').textContent = tr('Деталі', 'Details');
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
            $('gestureNote').hidden = seen;
            root.dataset.homeView = views[index];
            tabs.forEach((el, i) => el.setAttribute('aria-pressed', String(i === index)));
            clearMotion();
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
            if (enabled === picker.hidden && current === (enabled ? 1 : choice))
                return;
            cancel();
            picker.hidden = enabled;
            // The existing locked display keeps its optional battery strip. Never save
            // this temporary state as the owner's preferred page.
            render(enabled ? 1 : choice);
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
        return { cancel, section, setSimple };
    }
    return { install };
})();
