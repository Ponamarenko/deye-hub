/* Responsive presentation of the original, already bound LCD controls.
 * Reparents the same nodes; never creates bindings, requests, or inverter writes. */
(() => {
  'use strict';
  const word = (card, en, uk) => card.t(en, uk);
  const label = (card, input) => input?.getAttribute(card.config?.language === 'en' ? 'data-en-label' : 'data-uk-label') || input?.getAttribute('aria-label') || '';
  function update(card) {
    if (!card.settingsScreen) return;
    const active = card.dataset.look === 'stations02b' || card.dataset.stationEditor === 'true';
    card.settingsScreen.toggleAttribute('data-stations-settings', active);
    if (!active) return;
    for (const action of ['cancel', 'apply']) {
      const button = card.settingsScreen.querySelector(`[data-settings-button="${action}"]`);
      if (!button) continue;
      let text = button.querySelector('.station-action-label');
      if (!text) { text = document.createElement('span'); text.className = 'station-action-label'; button.append(text); }
      text.textContent = action === 'cancel' ? word(card, 'Back', 'Назад') : word(card, 'Apply', 'Застосувати');
    }
    for (const [key, page] of card.settingsPanels) {
      const node = page.element;
      for (const field of node.querySelectorAll('.lcd-setting')) {
        const input = field.querySelector('input,select');
        if (!input) continue;
        field.classList.toggle('station-stepped', Boolean(field.querySelector('[data-local-step]')));
        // Existing checkbox/radio text already labels the complete touch target.
        const needsLabel = field.classList.contains('native-number') || field.hasAttribute('data-compact');
        if (needsLabel) {
          let text = field.querySelector(':scope > .station-field-label');
          if (!text) { text = document.createElement('span'); text.className = 'station-field-label'; field.prepend(text); }
          text.textContent = label(card, input).replace(/^(?:Slot|Період) \d+ · /, '');
        }
      }
      if (key === 'work:1' && !node.querySelector('.station-tou-slot')) {
        const controls = [...node.querySelectorAll('.lcd-setting')].filter(el => /^tou_\d_/.test(el.dataset.setting));
        // Includes the original end-time aliases: they must keep referring to
        // the next period's start rather than introduce a seventh time value.
        if (controls.length === 36) for (let i = 0; i < 6; i++) {
          const group = document.createElement('section'); group.className = 'station-tou-slot'; group.dataset.touSlot = String(i + 1);
          const heading = document.createElement('h3'); heading.className = 'station-tou-heading'; group.append(heading, ...controls.slice(i * 6, i * 6 + 6)); node.append(group);
        }
      }
      for (const group of node.querySelectorAll('.station-tou-slot')) group.querySelector('h3').textContent = word(card, 'Period ', 'Період ') + group.dataset.touSlot;
      for (const output of [...page.readouts]) {
        if (output.parentElement.classList.contains('station-readout-row')) continue;
        const wrap = document.createElement('div'); wrap.className = 'station-readout-row';
        const text = document.createElement('span'); text.className = 'station-readout-label';
        output.before(wrap); wrap.append(text, output);
      }
      for (const wrap of node.querySelectorAll('.station-readout-row')) {
        const output = wrap.querySelector('[data-readout]');
        wrap.classList.toggle('station-alarm-row', output.dataset.readout === 'device_alarms');
        wrap.querySelector('.station-readout-label').textContent = label(card, output) || (output.dataset.readout === 'device_alarms' ? word(card, 'Alarms · occurrence time', 'Тривоги · час події') : '');
      }
      for (const caption of node.querySelectorAll('.native-caption')) {
        if (/experimental|експеримент/i.test(caption.textContent)) caption.classList.add('station-settings-note');
      }
      let empty = node.querySelector('.station-settings-empty');
      const noFields = !node.querySelector('.lcd-setting,[data-readout]');
      if (noFields && !empty) { empty = document.createElement('p'); empty.className = 'station-settings-empty'; node.append(empty); }
      if (empty) { empty.textContent = word(card, 'No readings available for this profile.', 'Немає доступних показників для цього профілю.'); empty.hidden = !noFields; }
    }
  }
  window.TehnikaStationsSettings = Object.freeze({ update });
})();
