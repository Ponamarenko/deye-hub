/* Shared search presentation. IP/name matches never establish logger identity. */
(function (root) {
    'use strict';
    const valid = sn => /^\d{1,10}$/.test(String(sn)) && Number(sn) > 0 && Number(sn) <= 4294967295;
    function describe(item, saved = [], active = {}) {
        const confirmed = item.kind === 'logger' && valid(item.serial) && item.source !== 'dns';
        if (!confirmed) {
            const match = valid(item.serial) ? saved.find(d => String(d.serial) === String(item.serial)) : null;
            const address = null;
            const record = match || address, kw = record ? Number(record.power) / 1000 : 0;
            return { item, key: record ? 'saved-candidate' : item.kind === 'device' ? 'device' : 'candidate', label: match ? 'Уже додано · SN ще не перевірено' : address ? 'Збережена адреса' : '', savedName: record ? (record.label || (kw > 0 ? '' + kw + ' кВт' : '')) : '', rank: record ? 2 : item.kind === 'device' ? 4 : 3 };
        }
        const sn = String(Number(item.serial)), record = saved.find(d => String(Number(d.serial)) === sn);
        const current = active.connected === true && String(Number(active.serial)) === sn;
        const key = current ? 'connected' : record ? 'saved' : 'new';
        const kw = record ? Number(record.power) / 1000 : 0;
        return { item, key, label: current ? 'Підключений зараз' : record ? 'Уже додано' : 'Новий', savedName: record ? (record.label || (kw > 0 ? '' + kw + ' кВт' : '')) : '', rank: current ? 0 : record ? 1 : 2 };
    }
    function order(items, saved, active) { return items.map(item => describe(item, saved, active)).sort((a, b) => a.rank - b.rank || String(a.item.host || a.item.ip).localeCompare(String(b.item.host || b.item.ip), undefined, { numeric: true })); }
    root.LoggerSearch = { describe, order };
})(typeof window === 'undefined' ? globalThis : window);
