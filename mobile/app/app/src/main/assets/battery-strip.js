/* Dedicated UI; no inverter requests or stored telemetry. */
window.BatteryStrip = (() => {
    'use strict';
    const finite = n => typeof n === 'number' && Number.isFinite(n), tr = (uk, en) => I18n.language === 'uk' ? uk : en;
    const designs = ['line', 'segments', 'glass'], saved = (key, fallback) => { var _a; try {
        return (_a = (window.TehnikaLook || localStorage).getItem(key)) !== null && _a !== void 0 ? _a : fallback;
    }
    catch (_b) {
        return fallback;
    } }, store = (key, value) => { try {
        (window.TehnikaLook || localStorage).setItem(key, value);
    }
    catch (_a) { } };
    function reading(r) { const value = EnergyExtras.tileReading(r)[0], hours = (r === null || r === void 0 ? void 0 : r.status) === 'estimate' && finite(r.hours) && r.hours >= 0 ? r.hours : ['full', 'threshold'].includes(r === null || r === void 0 ? void 0 : r.status) ? 0 : null; return { value, ratio: hours === null ? 0 : Math.max(0, Math.min(1, hours / 24)), valid: hours !== null }; }
    function create(root) {
        let result = null, design = saved('tehnika-battery-strip-design', 'line');
        if (!designs.includes(design))
            design = 'line';
        root.className = 'battery-strip';
        root.innerHTML = '<button type="button" class="bs-card" aria-expanded="false" aria-controls="batteryStripDetails"><span class="bs-row"><span class="bs-icon" aria-hidden="true"></span><span class="bs-caption"><span class="bs-label"></span><span class="bs-energy" hidden></span></span><output class="bs-value"></output><span class="bs-chevron" aria-hidden="true"></span></span><span class="bs-glass" aria-hidden="true"></span><span class="bs-track" aria-hidden="true"><span class="bs-fill"></span></span><span class="bs-segments" aria-hidden="true">' + Array.from({ length: 24 }, () => '<i><b></b></i>').join('') + '</span><span class="bs-ticks" aria-hidden="true"><span>0</span><span>6</span><span>12</span><span>18</span><span>24</span></span></button><section class="bs-details" id="batteryStripDetails" hidden><p class="bs-explanation"></p><p class="bs-scale-note"></p><span class="bs-style-label"></span><div class="bs-designs" role="group">' + designs.map(name => '<button type="button" data-design="' + name + '" aria-pressed="false"><span class="bs-mini bs-mini-' + name + '" aria-hidden="true"></span><span class="bs-design-name"></span></button>').join('') + '</div></section>';
        const card = root.querySelector('.bs-card'), details = root.querySelector('.bs-details');
        card.onclick = () => { const open = details.hidden; details.hidden = !open; card.setAttribute('aria-expanded', String(open)); };
        function setDesign(next) {
            var _a;
            if (!designs.includes(next))
                return;
            design = next;
            if (!((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window)))
                store('tehnika-battery-strip-design', design);
            render();
        }
        for (const b of root.querySelectorAll('[data-design]'))
            b.onclick = () => setDesign(b.dataset.design);
        function render() {
            var _a, _b, _c, _d;
            root.setAttribute('aria-label', tr('Час АКБ', 'Battery time'));
            const onlyOffGrid = saved('tehnika-battery-discharge-offgrid-only', 'false') === 'true', discharge = (result === null || result === void 0 ? void 0 : result.basis) === 'load' || (result === null || result === void 0 ? void 0 : result.status) === 'estimate' && !result.charge || (result === null || result === void 0 ? void 0 : result.status) === 'threshold';
            root.hidden = !((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window)) && (saved('tehnika-battery-strip-enabled', 'true') === 'false' || onlyOffGrid && discharge && result.gridConnected !== 0);
            root.dataset.design = design;
            document.documentElement.dataset.tileStyle = design;
            const value = reading(result), reserve = (result === null || result === void 0 ? void 0 : result.basis) === 'load';
            const label = reserve ? tr('Резерв АКБ', 'Battery reserve') : (result === null || result === void 0 ? void 0 : result.status) === 'full' ? tr('Заряджено', 'Charged') : (result === null || result === void 0 ? void 0 : result.status) === 'threshold' ? tr('Поріг досягнуто', 'Threshold reached') : (result === null || result === void 0 ? void 0 : result.charge) ? tr('До заряджання', 'Until charged') : (result === null || result === void 0 ? void 0 : result.status) === 'estimate' ? tr('До розряджання', 'Until discharged') : tr('Час АКБ', 'Battery time');
            root.querySelector('.bs-label').textContent = label;
            root.querySelector('.bs-value').textContent = value.value;
            const energy = root.querySelector('.bs-energy');
            const kWh = (result === null || result === void 0 ? void 0 : result.status) === 'estimate' ? result.kWh : ['full', 'threshold'].includes(result === null || result === void 0 ? void 0 : result.status) ? 0 : null;
            energy.hidden = !finite(kWh) || kWh < 0;
            energy.textContent = energy.hidden ? '' : '≈ ' + new Intl.NumberFormat(tr('uk-UA', 'en-US'), { minimumFractionDigits: 2, maximumFractionDigits: 2 }).format(kWh) + ' ' + tr('кВт·год', 'kWh');
            card.setAttribute('aria-label', label + ': ' + value.value + ' ' + energy.textContent + '. ' + tr('Деталі та стиль', 'Details and style'));
            card.style.setProperty('--bs-progress', value.ratio * 100 + '%');
            card.toggleAttribute('data-unknown', !value.valid);
            root.querySelector('.bs-icon').innerHTML = ((_b = window.MenuIcons) === null || _b === void 0 ? void 0 : _b.svg('battery', 'bs-art')) || '';
            root.querySelectorAll('.bs-segments b').forEach((n, i) => n.style.width = Math.min(1, Math.max(0, value.ratio * 24 - i)) * 100 + '%');
            const explanation = !value.valid ? ((result === null || result === void 0 ? void 0 : result.mode) === 'voltage' || (result === null || result === void 0 ? void 0 : result.status) === 'voltage' ? tr('АКБ працює за напругою. Для оцінки часу недостатньо лише вольтів.', 'Voltage-based battery. Voltage alone cannot determine the time remaining.') : tr('Очікуємо свіжий повний набір даних цього інвертора.', 'Waiting for complete, fresh readings from this inverter.')) : reserve ? tr('Орієнтовний резерв за поточним навантаженням до власного Shutdown, без внеску мережі та PV.', 'Estimated reserve at current LOAD until this inverter’s Shutdown, without grid or PV support.') : (result === null || result === void 0 ? void 0 : result.charge) || (result === null || result === void 0 ? void 0 : result.status) === 'full' ? tr('Орієнтовний час до ' + ((_c = result === null || result === void 0 ? void 0 : result.target) !== null && _c !== void 0 ? _c : 100) + '% за поточної потужності заряду' + ((result === null || result === void 0 ? void 0 : result.targetSource) === 'tou-grid' ? ' · активний період TOU.' : '.'), 'Estimated time until ' + ((_d = result === null || result === void 0 ? void 0 : result.target) !== null && _d !== void 0 ? _d : 100) + '% at the current charging rate' + ((result === null || result === void 0 ? void 0 : result.targetSource) === 'tou-grid' ? ' · active TOU period.' : '.')) : tr('Орієнтовний час до власного Shutdown за поточної потужності розряду.', 'Estimated time until this inverter’s Shutdown at the current discharge rate.');
            root.querySelector('.bs-explanation').textContent = explanation;
            root.querySelector('.bs-scale-note').textContent = tr('Шкала — 24 години. Понад добу вона повна, час показується без обрізання.', '24-hour scale. Beyond one day the bar is full and the duration is not truncated.');
            root.querySelector('.bs-style-label').textContent = tr('Стиль смуги й плиток', 'Strip and tile style');
            root.querySelector('.bs-designs').setAttribute('aria-label', tr('Стиль смуги й плиток', 'Strip and tile style'));
            const { socNow: soc, cutoff: cut, ah, volts, mode } = result || {};
            const valid = ['lithium', 'soc'].includes(mode) && [soc, cut, ah, volts].every(finite) && soc >= 0 && soc <= 100 && cut >= 0 && cut <= 100 && ah > 0 && volts > 0;
            card.classList.toggle('socScale', valid);
            if (valid) {
                card.style.setProperty('--bs-progress', soc + '%');
                card.style.setProperty('--blocked', Math.min(soc, cut) + '%');
                const fmt = n => '≈ ' + (n * ah * volts / 100000).toFixed(2).replace('.', ',') + tr(' кВт·год', ' kWh');
                root.querySelector('.bs-scale-note').textContent = tr('Заряд ', 'Charge ') + soc + '% · Shutdown ' + cut + tr('%\nВ АКБ ', '%\nIn battery ') + fmt(soc) + tr('\nДоступно ', '\nAvailable ') + fmt(Math.max(0, soc - cut)) + tr('\nНижче порога ', '\nBelow threshold ') + fmt(Math.min(soc, cut));
                energy.dataset.prefix = result.charge ? tr('Дозарядити ', 'To charge ') : tr('Доступно ', 'Available ');
            }
            const names = I18n.language === 'uk' ? ['Лінія', 'Сегменти', 'Заливка'] : ['Line', 'Segments', 'Fill'];
            root.querySelectorAll('[data-design]').forEach((b, i) => { b.setAttribute('aria-pressed', String(b.dataset.design === design)); b.querySelector('.bs-design-name').textContent = names[i]; });
        }
        const close = () => { details.hidden = true; card.setAttribute('aria-expanded', 'false'); };
        function update(next) { if (next === null)
            close(); result = next; render(); }
        function changeDemo() { var _a; if (!((_a = window.isDemoMode) === null || _a === void 0 ? void 0 : _a.call(window))) {
            const previous = saved('tehnika-battery-strip-design', 'line');
            design = designs.includes(previous) ? previous : 'line';
        } render(); }
        window.addEventListener('demochange', changeDemo);
        window.addEventListener('tehnika-look-change', changeDemo);
        window.addEventListener('batterytimechange', render);
        window.addEventListener('languagechange', render);
        render();
        return { update, render, close, setDesign, destroy() { window.removeEventListener('demochange', changeDemo); window.removeEventListener('tehnika-look-change', changeDemo); window.removeEventListener('batterytimechange', render); window.removeEventListener('languagechange', render); root.replaceChildren(); }, get design() { return design; } };
    }
    return { create, reading };
})();
