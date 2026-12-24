/* Clearly labelled local sample. It never uses a socket or requests network permission. */
(() => {
    'use strict';
    let timer = 0, step = 0;
    // No endpoint, serial, stored profile or live cache is consulted. Discard everything on exit.
    let readings = null;
    window.demoReadings = () => window.isDemoMode() ? readings : null;
    function examples({ pv, grid, load, battery, soc, gridVoltage }) {
        const now = Date.now(), data = Object.create(null);
        const put = (id, value, unit = '', word) => { data[id] = { value, unit, word, at: now }; };
        const sensor = (id, value, unit) => put(id + '_sensor', value, unit);
        const round = n => Math.round(n * 100) / 100, volts = 52.4, amps = round(battery / volts);
        const first = Math.round(pv * .52);
        for (const [n, w, v] of [[1, first, 315], [2, pv - first, 303]]) {
            sensor('pv' + n + '_power', w, 'W');
            sensor('pv' + n + '_voltage', v, 'V');
            sensor('pv' + n + '_current', round(w / v), 'A');
        }
        for (const [id, value] of Object.entries({ grid_tie_power: -grid, external_power: grid, internal_power: grid, battery_power: battery }))
            sensor(id, value, 'W');
        for (const [id, value] of Object.entries({ today_production: 12.3, total_production: 2836, today_load_consumption: 8.1,
            total_load_consumption: 2440, today_energy_import: 1.2, total_energy_import: 702, today_energy_export: 2.1, total_energy_export: 884 }))
            sensor(id, value, 'kWh');
        for (const [name, watts] of [['grid', grid], ['load', load]]) {
            sensor(name + '_l1_voltage', gridVoltage, 'V');
            sensor(name + '_l1_current', round(Math.abs(watts) / gridVoltage), 'A');
        }
        // All supplementary pages describe the same simulated one-phase inverter.
        sensor('grid_frequency', 50, 'Hz');
        sensor('grid_voltage', gridVoltage, 'V');
        sensor('grid_binary', true);
        sensor('grid_power', grid, 'W');
        sensor('pv_power', pv, 'W');
        sensor('external_ct1_power', grid, 'W');
        sensor('external_ct1_current', round(grid / gridVoltage), 'A');
        put('grid_frequency_select', '50 Hz');
        put('grid_reconnection_time_number', 60, 's');
        put('grid_voltage_protection_low_number', 195, 'V');
        put('grid_voltage_protection_high_number', 253, 'V');
        put('grid_frequency_protection_low_number', 47.5, 'Hz');
        put('grid_frequency_protection_high_number', 51.5, 'Hz');
        put('off_grid_switch', false);
        put('meter_switch', false);
        put('generator_min_pv_power_number', 500, 'W');
        put('generator_operating_time_number', 6, 'h');
        put('generator_cooling_time_number', 0.5, 'h');
        put('smartload_on_number', 90, '%');
        put('smartload_off_number', 75, '%');
        put('smartload_on_voltage_number', 54, 'V');
        put('smartload_off_voltage_number', 51, 'V');
        put('microinverter_export_cut_off_switch', false);
        const clock = new Date(now);
        put('date_time_datetime', [clock.getFullYear() % 100, clock.getMonth() + 1, clock.getDate()].join('/') + ' ' +
            [clock.getHours(), clock.getMinutes(), clock.getSeconds()].join(':'));
        put('self_check_time_number', 30, 's');
        sensor('device', 'Single-Phase Hybrid Inverter');
        sensor('device_rated_phase', 'Single-Phase');
        sensor('device_modbus_address', 1);
        sensor('device_protocol_version', '1.4.0');
        sensor('device_serial_number', '••••••0001');
        sensor('device_chip_type', 'AT32F403A');
        sensor('device_control_board_firmware_version', '0001-0002-0003');
        sensor('device_communication_board_firmware_version', '0001-0002');
        sensor('device_phases', 1);
        sensor('device_mppts', 2);
        sensor('device_rated_power', 6000, 'W');
        sensor('device_state', 'Normal');
        sensor('device_alarm', 'OK');
        sensor('device_fault', 'OK');
        for (const prefix of ['battery', 'battery_bms']) {
            sensor(prefix + '_voltage', volts, 'V');
            sensor(prefix + '_current', amps, 'A');
            sensor(prefix + '_temperature', 26, '°C');
        }
        sensor('battery', soc, '%');
        sensor('battery_bms_soc', soc, '%');
        sensor('battery_soh', 99, '%');
        sensor('battery_bms_charging_voltage', 55.2, 'V');
        sensor('battery_bms_charging_current', 50, 'A');
        sensor('battery_bms_discharging_current', 100, 'A');
        sensor('battery_alarm_binary', false);
        sensor('battery_fault_binary', false);
        const example = TehnikaTou.example(), b = example.battery;
        put('battery_control_mode_select', 'Lithium');
        put('battery_operation_mode_select', 'Capacity');
        put('battery_capacity_number', 100, 'Ah');
        put('battery_bms_type_select', 'Li-BMS', '', 0);
        put('battery_max_charging_current_number', b.charge, 'A');
        put('battery_max_discharging_current_number', b.discharge, 'A');
        put('battery_grid_charging_current_number', b.grid, 'A');
        put('battery_generator_charging_current_number', b.gen, 'A');
        put('battery_grid_charging_switch', b.gridOn);
        put('battery_generator_charging_switch', b.genOn);
        put('battery_wake_up_switch', true);
        put('battery_disable_float_charge_switch', false);
        for (const [name, value] of Object.entries({ shutdown: 15, low: 20, restart: 35 }))
            put('battery_' + name + '_soc_number', value, '%');
        for (const side of ['grid', 'generator'])
            put('battery_' + side + '_charging_start_number', 20, '%');
        put('charging_signal_select', 'Grid');
        put('work_mode_select', 'Selling First');
        put('energy_pattern_select', 'Load First');
        put('pv_power_number', 6000, 'W');
        put('export_surplus_switch', true);
        put('export_surplus_power_number', 3000, 'W');
        put('zero_export_power_number', 20, 'W');
        put('io_mode_select', 'Generator');
        put('ac_coupling_select', 'Disabled');
        for (const name of ['grid_peak_shaving', 'generator_grid_side', 'generator_on_grid', 'generator_peak_shaving'])
            put(name + '_switch', false);
        put('generator_peak_shaving_number', 3000, 'W');
        put('grid_peak_shaving_number', 5000, 'W');
        put('time_of_use_select', 'Enabled', '', 255);
        for (const slot of example.slots) {
            const key = 'program_' + (slot.id + 1) + '_';
            put(key + 'time_time', [Math.floor(slot.start / 60), slot.start % 60].map(n => String(n).padStart(2, '0')).join(':'));
            put(key + 'power_number', slot.kw * 1000, 'W');
            put(key + 'soc_number', slot.soc, '%');
            put(key + 'charging_select', slot.grid ? 'Grid' : slot.gen ? 'Generator' : 'Disabled');
        }
        return data;
    }
    function sample() {
        const curve = [0, .08, .13, .06, -.04, -.1, -.03, .04], n = curve[step++ % curve.length], pv = Math.round(2250 * (1 + n)), load = Math.round(1480 * (1 - n / 2)), battery = -600, grid = load - pv - battery;
        const values = { pv, grid, load, battery, soc: 76, stateCode: 2, gridConnected: 1, gridVoltage: 230 };
        readings = examples(values);
        window.onDemoTelemetry(values);
    }
    window.pauseOfflineDemo = () => { clearInterval(timer); timer = 0; };
    window.refreshOfflineDemo = changed;
    function changed() { clearInterval(timer); timer = 0; readings = null; if (window.isDemoMode() && !document.hidden) {
        step = 0;
        sample();
        timer = setInterval(sample, 10000);
    } }
    window.addEventListener('demochange', changed);
    document.addEventListener('visibilitychange', changed);
    for (const id of ['demoStart', 'demoTools']) {
        const b = document.getElementById(id);
        if (b)
            b.onclick = () => window.enterDemoMode();
    }
    const exit = document.getElementById('demoExit');
    if (exit)
        exit.onclick = () => window.leaveDemoMode();
})();
