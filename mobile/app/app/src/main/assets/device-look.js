/* Presentation only. Keep the old, unsuffixed values as defaults for new devices.
   The address of a V5 logger, its display name and the list order are mutable.
   For direct TCP the saved serial is already the tcp:host:port token. */
window.TehnikaLook = (() => {
    'use strict';
    let prefix = '';
    function keyFor(c) {
        if (!c || c.unit == null || !Number.isInteger(Number(c.unit))) return '';
        const serial = c.serial || (c.transport === 'modbus-tcp' && c.host && c.port
            ? 'tcp:' + c.host + ':' + c.port : '');
        return serial ? 'tehnika-look-v1:' + JSON.stringify([String(serial), Number(c.unit)]) + ':' : '';
    }
    function activate(c) {
        const next = keyFor(c);
        if (next === prefix || window.isDemoMode?.()) return;
        prefix = next;
        window.dispatchEvent(new Event('tehnika-look-change'));
    }
    function getItem(name) {
        const value = localStorage.getItem(prefix + name);
        return value == null && prefix ? localStorage.getItem(name) : value;
    }
    function setItem(name, value) {
        if (!window.isDemoMode?.()) localStorage.setItem(prefix + name, value);
    }
    // Called only on confirmed removal from the user's saved connections.
    function forget(c) {
        const removed = keyFor(c);
        if (!removed) return;
        try {
            for (const k of Object.keys(localStorage))
                if (k.startsWith(removed)) localStorage.removeItem(k);
        } catch (_) {}
    }
    return Object.freeze({activate, getItem, setItem, forget});
})();
