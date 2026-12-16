/* Shim: maps TEXHIKA 0.2.3 window.Native.* calls to DeyeHub shell Bridge.call().
   Also translates shell callbacks to the 0.2.3 callback names/shape. */
(function () {
  'use strict';
  function bridge() { return window.DeyeHubNative || window.DeyeHub || null; }
  function call(method, args) {
    try {
      var b = bridge();
      if (!b) return '';
      return b.call(method, JSON.stringify(args === undefined ? [] : (Array.isArray(args) ? args : [args])));
    } catch (e) { return ''; }
  }
  function later(fn) { setTimeout(function () { try { fn(); } catch (e) {} }, 0); }

  var Native = {
    ready: function () { call('ready'); return true; },
    connect: function (payload) {
      var form = payload;
      if (typeof form === 'string') { try { form = JSON.parse(form); } catch (e) { form = null; } }
      call('connectDirect', form || {});
      return true;
    },
    resumeMonitoring: function () { call('resumeMonitoring'); },
    pauseMonitoring: function () { call('pauseMonitoring'); },
    refreshReadings: function () { call('refresh'); },
    discover: function (port, requestId) { call('discover', { port: String(port || '8899'), requestId: String(requestId || '') }); },
    discoverModbus: function (requestId) { call('discoverModbus', { requestId: String(requestId || '') }); },
    stopDiscovery: function (requestId) { call('stopDiscovery'); },
    deleteSavedConnection: function (serial, unit) { call('deleteSavedConnection', { serial: String(serial), unit: Number(unit) }); },
    confirmConnection: function (attempt) { call('confirmConnection', { attempt: String(attempt || '') }); },
    cancelPermission: function () { call('cancelPermission'); },
    grantLocalNetwork: function () { call('openSettings'); },
    openWifiSettings: function () { call('openSettings'); },
    repairSimpleConnection: function () { call('refresh'); return true; },
    setDemo: function (on) { call('setDemo', { on: !!on }); },
    setAppFontSize: function (percent) { call('setAppFontSize', { percent: Number(percent) || 0 }); },
    setLightSystemBars: function (light) { /* no-op */ },
    setDisplayNumber: function () { return false; },
    startGroup: function () {},
    stopGroup: function () {},
    startIndicatorPreview: function () {},
    stopIndicatorPreview: function () {},
    startSettingsPreview: function () {},
    setIndicatorTile: function () {},
    uiEvent: function () {},
    uiLanguage: function () {},
    openExternal: function (url) { if (url) call('openExternal', String(url)); },
    locationSettings: function () { call('openSettings'); },
    permissionSettings: function () { call('openSettings'); },
    wifiSettings: function () { call('openSettings'); },
    vpnSettings: function () { call('openSettings'); },
    roleAccess: function (role) { later(function () { if (window.onRoleAccess) window.onRoleAccess({ role: role || 'expert', allowed: true }); }); },
    unlockExpert: function () { later(function () { if (window.onExpertAccess) window.onExpertAccess({ unlocked: true, profile: 'auto', serial: '', epoch: Date.now(), text: '' }); }); }
  };
  window.Native = Native;

  // --- Callbacks: shell -> 0.2.3 shape ---
  var lastConn = null;
  function connObj(host, port, serial, transport) {
    return { host: String(host||''), port: Number(port||8883), serial: String(serial||''), unit: 1, transport: transport || 'mqtt', profile: 'auto', label: '' };
  }
  window.__dh_emitReady = function (info) {
    var c = null;
    if (info && info.serial) c = connObj(info.host || '', info.port || 8883, info.serial, info.transport || 'mqtt');
    lastConn = c;
    if (window.onReady) window.onReady({ connection: c, connections: c ? [c] : [], language: null, freshLanguage: false, display: {} });
  };
  window.__dh_emitTelemetry = function (t) {
    if (!t) return;
    var now = Date.now();
    var conn = lastConn || connObj(t.host || '', t.port || 8883, t.serial || t.device || '', 'mqtt');
    var values = {};
    function putVal(id, v) {
      if (v === null || v === undefined || v === '') return;
      var n = Number(v);
      if (Number.isFinite(n)) values[id] = { value: n, at: now, expires: now + 60000 };
    }
    putVal('pv_power_sensor', t.pv);
    putVal('grid_power_sensor', t.grid);
    putVal('load_power_sensor', t.load);
    putVal('battery_power_sensor', t.battery);
    putVal('battery_soc_sensor', t.soc);
    putVal('battery_sensor', t.soc);
    putVal('grid_voltage_sensor', t.gridVoltage);
    putVal('battery_voltage_sensor', t.batteryVoltage);
    var evt = { connection: conn, profile: t.profile || 'auto', values: values, at: now };
    if (window.onIndicators) window.onIndicators(evt);
  };
})();