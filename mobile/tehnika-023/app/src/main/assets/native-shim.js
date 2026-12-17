/* Shim: maps TEXHIKA 0.2.4 window.Native.* calls to DeyeHub shell Bridge.call().
   Also translates shell callbacks to the 0.2.4 callback names/shape. */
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

  // --- Callbacks: shell -> 0.2.4 shape ---
  var lastConn = null;
  function connObj(host, port, serial, transport) {
    return { host: String(host || ''), port: Number(port || 8883), serial: String(serial || ''), unit: 1, transport: transport || 'mqtt', profile: 'auto', label: '' };
  }
  function isObj(v) { return v && typeof v === 'object' && !Array.isArray(v); }
  function num(v) {
    if (v === null || v === undefined || v === '') return null;
    if (typeof v === 'boolean') return v ? 1 : 0;
    var n = Number(v);
    return typeof n === 'number' && isFinite(n) ? n : null;
  }
  function firstNum() {
    for (var i = 0; i < arguments.length; i++) {
      var n = num(arguments[i]);
      if (n !== null) return n;
    }
    return null;
  }
  function pick(o, keys) {
    if (!isObj(o)) return null;
    for (var i = 0; i < keys.length; i++) {
      if (o[keys[i]] !== undefined && o[keys[i]] !== null) return o[keys[i]];
    }
    return null;
  }

  window.__dh_emitReady = function (info) {
    var c = null;
    if (info && info.serial) c = connObj(info.host || '', info.port || 8883, info.serial, info.transport || 'mqtt');
    lastConn = c;
    if (window.onReady) window.onReady({ connection: c, connections: c ? [c] : [], language: null, freshLanguage: false, display: {} });
  };

  window.__dh_emitStatus = function (info) {
    info = info || {};
    var kind = info.kind || 'connecting';
    var message = info.message || info.text || '';
    var conn = info.connection || lastConn;
    if (window.onConnectionStatus) {
      try { window.onConnectionStatus({ kind: kind, message: message, connection: conn }); } catch (e) {}
    }
    if (window.onMqttStatus) {
      try {
        window.onMqttStatus({
          kind: kind === 'connected' ? 'connected' : (kind === 'connecting' ? '' : 'error'),
          text: message || (kind === 'connected' ? 'Підключено · MQTT' : '')
        });
      } catch (e) {}
    }
  };

  window.__dh_emitTelemetry = function (t) {
    if (!t) return;
    var now = num(t.at) || Date.now();
    var raw = isObj(t.raw) ? t.raw : t;
    var tele = isObj(raw.telemetry) ? raw.telemetry : raw;
    var pvO = isObj(tele.pv) ? tele.pv : {};
    var batO = isObj(tele.battery) ? tele.battery : {};
    var gridO = isObj(tele.grid) ? tele.grid : {};
    var loadO = isObj(tele.load) ? tele.load : {};
    var tempO = isObj(tele.temp) ? tele.temp : {};

    var pvPower = firstNum(tele.pv_power, tele.pv_power_w, tele.pvPower, pvO.power_w, pvO.pv_power, pvO.total_w, pvO.pv_total_w, t.pv);
    var pvHasInputs = false;
    for (var i = 1; i <= 4; i++) {
      if (num(pvO['pv' + i + '_w']) !== null || num(pvO['pv' + i + '_v']) !== null || num(pvO['pv' + i + '_a']) !== null) pvHasInputs = true;
    }
    if (pvPower === null) {
      var pvSum = 0, pvAny = false;
      for (var j = 1; j <= 4; j++) {
        var w = firstNum(pvO['pv' + j + '_w'], tele['pv' + j + '_w'], tele['pv' + j + '_power']);
        if (w !== null) { pvSum += w; pvAny = true; }
      }
      if (pvAny) pvPower = pvSum;
    }

    var gridPower = firstNum(tele.grid_power, gridO.power_w, t.grid);
    var loadPower = firstNum(tele.load_power, loadO.power_w, t.load);
    var batteryPower = firstNum(tele.battery_power, batO.power_w, t.battery);
    var soc = firstNum(tele.battery_soc, batO.soc, t.soc);
    var gridVoltage = firstNum(tele.grid_voltage, gridO.voltage_v, t.gridVoltage);
    var batteryVoltage = firstNum(tele.battery_voltage, batO.voltage_v, t.batteryVoltage);
    var batteryCurrent = firstNum(tele.battery_current, batO.current_a);
    var batteryTemp = firstNum(tele.battery_temperature, batO.temp_c);
    var loadVoltage = firstNum(tele.load_voltage, loadO.voltage_v);
    var gridFrequency = firstNum(tele.grid_frequency, gridO.freq_hz);
    var pvToday = firstNum(tele.pv_energy_today, pvO.today_kwh, pvO.today);
    var pvTotal = firstNum(tele.pv_energy_total, pvO.total_kwh, pvO.total);
    var stateCode = firstNum(tele.state_code);
    if (stateCode === null) {
      var st = String(tele.state || tele.inverter_status || '').toLowerCase();
      if (st === 'normal' || st === 'on') stateCode = 2;
      else if (st === 'alarm') stateCode = 3;
      else if (st === 'fault') stateCode = 4;
      else if (st === 'check') stateCode = 1;
      else if (st === 'wait') stateCode = 0;
    }
    var relay = gridO.relay;
    var gridConnected = null;
    if (relay === false) gridConnected = 0;
    else if (relay === true) gridConnected = 1;
    else if (gridVoltage !== null) gridConnected = gridVoltage >= 20 ? 1 : 0;
    else if (gridPower !== null) gridConnected = 1;

    var values = {};
    function put(id, val, unit) {
      if (val === null || val === undefined) return;
      if (typeof val === 'number' && !isFinite(val)) return;
      values[id] = { value: val, unit: unit || '', at: now };
    }
    function sensor(id, val, unit) { put(id + '_sensor', val, unit); }

    // Scalar fields used by the LCD, gauges and station cards.
    if (pvPower !== null) values.pv = pvPower;
    if (gridPower !== null) values.grid = gridPower;
    if (loadPower !== null) values.load = loadPower;
    if (batteryPower !== null) values.battery = batteryPower;
    if (soc !== null) values.soc = soc;
    if (gridVoltage !== null) values.gridVoltage = gridVoltage;
    if (stateCode !== null) values.stateCode = stateCode;
    if (gridConnected !== null) values.gridConnected = gridConnected;

    // Sensor entries for tiles and details.
    sensor('pv_power', pvPower, 'W');
    for (var n = 1; n <= 4; n++) {
      var pvW = firstNum(pvO['pv' + n + '_w'], tele['pv' + n + '_w'], tele['pv' + n + '_power']);
      var pvV = firstNum(pvO['pv' + n + '_v'], tele['pv' + n + '_v'], tele['pv' + n + '_voltage']);
      var pvA = firstNum(pvO['pv' + n + '_a'], tele['pv' + n + '_a'], tele['pv' + n + '_current']);
      sensor('pv' + n + '_power', pvW, 'W');
      sensor('pv' + n + '_voltage', pvV, 'V');
      sensor('pv' + n + '_current', pvA, 'A');
    }
    sensor('today_production', pvToday, 'kWh');
    sensor('total_production', pvTotal, 'kWh');

    sensor('grid_power', gridPower, 'W');
    sensor('grid_voltage', gridVoltage, 'V');
    sensor('grid_l1_voltage', gridVoltage, 'V');
    sensor('grid_frequency', gridFrequency, 'Hz');
    if (gridPower !== null && gridVoltage !== null && gridVoltage > 0) sensor('grid_l1_current', Math.abs(gridPower) / gridVoltage, 'A');
    sensor('grid_tie_power', firstNum(gridO.ct_power_w, tele.grid_tie_power), 'W');
    sensor('today_energy_import', firstNum(gridO.today_import_kwh, tele.grid_energy_today), 'kWh');
    sensor('total_energy_import', firstNum(gridO.total_import_kwh, tele.grid_energy_total), 'kWh');
    sensor('today_energy_export', firstNum(gridO.today_export_kwh), 'kWh');
    sensor('total_energy_export', firstNum(gridO.total_export_kwh), 'kWh');

    sensor('battery', soc, '%');
    sensor('battery_bms_soc', firstNum(batO.soc, tele.battery_soc), '%');
    sensor('battery_power', batteryPower, 'W');
    sensor('battery_voltage', batteryVoltage, 'V');
    sensor('battery_current', batteryCurrent, 'A');
    sensor('battery_temperature', batteryTemp, '°C');
    sensor('today_battery_charge', firstNum(batO.today_charge_kwh, batO.charge_today_kwh), 'kWh');
    sensor('today_battery_discharge', firstNum(batO.today_discharge_kwh, batO.discharge_today_kwh), 'kWh');

    sensor('load_power', loadPower, 'W');
    sensor('load_voltage', loadVoltage, 'V');
    sensor('load_l1_voltage', loadVoltage, 'V');
    if (loadPower !== null && loadVoltage !== null && loadVoltage > 0) sensor('load_l1_current', Math.abs(loadPower) / loadVoltage, 'A');
    sensor('today_load_consumption', firstNum(loadO.today_kwh, tele.load_energy_today), 'kWh');

    sensor('dc_temperature', firstNum(tempO.dc_c, tele.dc_temperature), '°C');
    sensor('ac_temperature', firstNum(tempO.ac_c, tele.ac_temperature), '°C');

    var serial = String(t.serial || t.device || tele.inverter_sn || raw.inverter_sn || raw.serial || '');
    var conn = lastConn || connObj(t.host || '', t.port || 8883, serial, 'mqtt');
    lastConn = conn;
    var nominal = firstNum(tele.nominal, tele.rated_power_w, tele.nominal_w, t.nominal);
    if (nominal === null || nominal <= 0) nominal = 6000;
    var mppts = pvHasInputs ? 4 : 2;
    for (var k = 2; k <= 4; k++) {
      if (num(pvO['pv' + k + '_w']) === null && num(pvO['pv' + k + '_v']) === null && num(pvO['pv' + k + '_a']) === null) { mppts = k - 1; break; }
    }
    var inverterSerial = String(tele.inverter_sn || raw.inverter_sn || '');

    var evt = {
      connection: conn,
      profile: 'auto',
      profileLabel: 'MQTT',
      values: values,
      at: now,
      nominal: nominal,
      mppts: mppts,
      inverterSerial: inverterSerial,
      attempt: '',
      measuredAtMono: (typeof performance !== 'undefined' && performance.now) ? performance.now() : 0
    };
    if (window.onTelemetry) { try { window.onTelemetry(evt); } catch (e) {} }
    if (window.onIndicators) { try { window.onIndicators(evt); } catch (e) {} }
  };
})();
