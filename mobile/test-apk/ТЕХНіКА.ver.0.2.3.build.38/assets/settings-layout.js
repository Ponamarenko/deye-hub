/* LCD settings geometry from Alpha 0.9.26. Pure display definitions. */
(() => {
    "use strict";
    const pair = (en, uk) => ({ en, uk });
    const page = (title, caption, controls, extra = []) => ({ title, caption, controls, extra });
    const number = (name, en, uk, x, y, w, unit = "", h = 26) => ({
        name, label: pair(en, uk), x, y, w, h, unit, kind: "number", domain: "number",
    });
    const toggle = (name, en, uk, x, y, w, h = 24) => ({
        name, label: pair(en, uk), x, y, w, h, kind: "checkbox", domain: "switch",
    });
    const radio = (name, option, en, uk, x, y, w) => (Object.assign(Object.assign({}, toggle(name, en, uk, x, y, w, 20)), { kind: "radio", option, domain: "select" }));
    const option = (name, en, uk, x, y, w) => (Object.assign(Object.assign({}, number(name, en, uk, x, y, w)), { kind: "select", domain: "select" }));
    const time = (name, en, uk, x, y, w) => (Object.assign(Object.assign({}, number(name, en, uk, x, y, w, "", 24)), { kind: "time", domain: ["time", "number", "select"] }));
    const label = (en, uk, x, y, w, align = "start", h = 20, font = 3.48) => ({
        label: pair(en, uk), x, y, w, h, align, font, kind: "label",
    });
    const readout = (name, en, uk, x, y, w, h = 20) => (Object.assign(Object.assign({}, label(en, uk, x, y, w, "start", h)), { kind: "readout", name }));
    const days = [
        ["mon", "Mon", "Пн"], ["tue", "Tue", "Вт"], ["wed", "Wed", "Ср"], ["thu", "Thu", "Чт"],
        ["fri", "Fri", "Пт"], ["sat", "Sat", "Сб"], ["sun", "Sun", "Нд"],
    ];
    const touControls = Array.from({ length: 6 }, (_, index) => {
        const n = index + 1;
        const y = 80 + 30.7 * index;
        return [
            toggle(`tou_${n}_grid_charge`, `Slot ${n} · Grid Charge`, `Період ${n} · заряд від мережі`, 22, y, 31),
            toggle(`tou_${n}_gen_charge`, `Slot ${n} · Gen Charge`, `Період ${n} · заряд від генератора`, 76, y, 31),
            time(`tou_${n}_start`, `Slot ${n} · start`, `Період ${n} · початок`, 125, y, 49),
            Object.assign(Object.assign({}, time(`tou_${n % 6 + 1}_start`, `Slot ${n} · end`, `Період ${n} · кінець`, 179, y, 49)), { alias: true }),
            number(`tou_${n}_power`, `Slot ${n} · Power`, `Період ${n} · потужність`, 233, y, 49, "", 24),
            number(`tou_${n}_battery`, `Slot ${n} · Batt`, `Період ${n} · поріг АКБ`, 287, y, 49, "%", 24),
        ].map(control => (Object.assign(Object.assign({}, control), { compact: true })));
    }).reduce((all, row) => all.concat(row), []);
    const settingsMenus = [
        { id: "battery", title: pair("Battery Setting", "Налаштування АКБ"), pages: [
                page(null, pair("Batt Mode", "Режим АКБ"), [
                    label("Batt Mode", "Режим АКБ", 12, 36, 125),
                    ...[
                        ["lithium", "Lithium", "Літієва"], ["voltage", "Use Batt V", "За напругою"],
                        ["soc", "Use Batt %", "За зарядом"], ["none", "No Batt", "Без АКБ"],
                    ].map(([id, en, uk], i) => radio("battery_mode", id, en, uk, 14, 74 + i * 28.5, 135)),
                    label("Batt Capacity", "Ємність АКБ", 157, 75, 114),
                    number("battery_capacity", "Batt Capacity", "Ємність АКБ", 274, 71, 58, "Ah"),
                    label("Max A Charge", "Струм заряду", 157, 108, 114),
                    number("battery_max_charging_current", "Max A Charge", "Макс. струм заряду", 274, 104, 58, "A"),
                    label("Max A Discharge", "Струм розряду", 157, 141, 114),
                    number("battery_max_discharging_current", "Max A Discharge", "Макс. струм розряду", 274, 137, 58, "A"),
                    toggle("battery_activate", "Activate Battery", "Активувати АКБ", 10, 224, 152, 29),
                    toggle("battery_disable_float_charge", "Disable Float Charge", "Вимкнути підтримку", 166, 224, 177, 29),
                ], ["battery_control_mode", "battery_operation_mode"]),
                page(null, pair("Batt Set2", "АКБ 2"), [
                    label("Start", "Пуск", 26, 55, 59),
                    number("generator_start", "Gen Start", "Пуск генератора", 85, 51, 67),
                    number("grid_start", "Grid Start", "Пуск від мережі", 214, 51, 67),
                    label("A", "А", 26, 91, 46),
                    number("generator_charge_current", "Gen charge current", "Струм заряду від генератора", 85, 88, 67, "A"),
                    number("grid_charge_current", "Grid charge current", "Струм заряду від мережі", 214, 88, 67, "A"),
                    toggle("generator_charge", "Gen Charge", "Заряд від GEN", 30, 125, 146, 27),
                    toggle("grid_charge", "Grid Charge", "Заряд від мережі", 184, 125, 155, 27),
                    toggle("generator_signal", "Gen Signal", "Сигнал GEN", 30, 159, 146, 27),
                    toggle("grid_signal", "Grid Signal", "Сигнал мережі", 184, 159, 155, 27),
                    toggle("generator_force", "Gen Force", "Примусовий пуск GEN", 30, 205, 305, 29),
                ], ["generator_charge_start_soc", "generator_charge_start_voltage", "grid_charge_start_soc", "grid_charge_start_voltage", "charging_signal"]),
                page(null, pair("Batt Set3", "АКБ 3"), [
                    label("Lithium Mode", "Режим літієвої АКБ", 12, 57, 119, "start", 32, 3.1),
                    Object.assign(Object.assign({}, option("battery_lithium_mode", "Lithium Mode", "Режим літієвої АКБ", 135, 60, 98)), { domain: ["select", "number"] }),
                    readout("battery_lithium_profile", "BMS profile", "Профіль BMS", 248, 62, 96),
                    label("Shutdown", "Вимкнення", 12, 106, 119),
                    number("battery_shutdown", "Shutdown", "Поріг вимкнення", 135, 102, 98),
                    label("Low Batt", "Низький заряд", 12, 148, 119),
                    number("battery_low", "Low Batt", "Поріг низького заряду", 135, 144, 98),
                    label("Restart", "Перезапуск", 12, 190, 119),
                    number("battery_restart", "Restart", "Поріг перезапуску", 135, 186, 98),
                ], ["battery_shutdown_voltage", "battery_low_voltage", "battery_restart_voltage"]),
            ] },
        { id: "work", title: pair("Work Mode", "Режим роботи"), pages: [
                page(null, pair("Work Mode1", "Режим 1"), [
                    radio("work_mode", "sell", "Selling First", "Продаж у пріоритеті", 12, 40, 149),
                    radio("work_mode", "load", "Zero Export To Load", "Нульовий експорт · Load", 12, 77, 168),
                    radio("work_mode", "ct", "Zero Export To CT", "Нульовий експорт · CT", 12, 115, 168),
                    number("max_solar_power", "Max Solar Power", "Ліміт сонячної генерації", 163, 42, 65, "W"),
                    label("Max Solar Power", "Ліміт сонця", 232, 43, 114, "start", 23, 2.95),
                    Object.assign(Object.assign({}, toggle("solar_sell", "Solar Sell", "Продаж надлишку", 185, 77, 153)), { forMode: "load" }),
                    Object.assign(Object.assign({}, toggle("solar_sell", "Solar Sell", "Продаж надлишку", 185, 114, 153)), { forMode: "ct" }),
                    label("Max Sell Power", "Ліміт продажу", 9, 156, 103),
                    number("max_sell_power", "Max Sell Power", "Ліміт продажу", 113, 150, 50, "", 26),
                    label("Zero-export Power", "Нульовий експорт", 167, 156, 128),
                    number("zero_export_power", "Zero-export Power", "Потужність нульового експорту", 295, 150, 45),
                    label("Energy pattern", "Пріоритет", 9, 194, 109),
                    radio("energy_pattern", "battery", "Batt First", "АКБ", 116, 193, 96),
                    radio("energy_pattern", "load", "Load First", "Навантаження", 214, 193, 128),
                    toggle("grid_peak_shaving", "Grid Peak Shaving", "Шейвінг мережі", 10, 232, 158, 27),
                    number("grid_peak_shaving_power", "Power", "Ліміт шейвінгу мережі", 171, 232, 69, "W"),
                    label("Power", "Потужність", 243, 234, 96),
                ]),
                page(null, pair("Work Mode2", "Режим 2"), [
                    label("Grid Charge", "Мережа", 9, 40, 57, "center", 33),
                    label("Gen", "GEN", 68, 49, 45, "center"),
                    Object.assign(Object.assign({}, toggle("time_of_use", "Time Of Use", "Time Of Use", 159, 36, 180, 27)), { domain: ["switch", "select"] }),
                    label("Time", "Час", 124, 63, 105, "center", 15),
                    label("Power", "Потужн.", 233, 63, 49, "center", 15),
                    label("Batt", "АКБ", 287, 63, 49, "center", 15),
                    ...touControls,
                ], Array.from({ length: 6 }, (_, index) => [
                    `tou_${index + 1}_charge`, `tou_${index + 1}_battery_voltage`,
                ]).flat()),
                page(null, pair("Work Mode4", "Режим 4"), days.flatMap(([id, en, uk], index) => [
                    label(en, uk, 7 + 50 * index, 66, 34, "center"),
                    Object.assign(Object.assign({}, toggle(`tou_${id}`, en, uk, 11 + 50 * index, 85, 29, 28)), { compact: true }),
                ])),
            ] },
    ];
    // Geometry follows the photographed PORT Set1; unknown sources remain visible as n/a.
    const compact = c => (Object.assign(Object.assign({}, c), { compact: true }));
    const gen = { id: "gen", title: pair("Gen PORT USE", "Порт генератора"), pages: [
            page(null, pair("PORT Set1", "Порт 1"), [
                label("Mode", "Режим", 43, 36, 100, "center", 18, 3.3),
                radio("gen_port_mode", "Generator", "Generator Input", "Вхід генератора", 10, 64, 170),
                label("Rated Power", "Номінал", 35, 87, 110, "start", 17, 3.15),
                compact(number("gen_rated_power", "Rated Power", "Номінал генератора", 34, 106, 93, "W", 27)),
                radio("gen_port_mode", "SmartLoad", "SmartLoad Output", "Вихід SmartLoad", 10, 146, 176),
                label("Power", "Потужність", 35, 168, 110, "start", 17, 3.15),
                compact(number("gen_smart_power", "Power", "Потужність SmartLoad", 34, 185, 93, "W", 26)),
                radio("gen_port_mode", "Microinverter", "Micro Inv Input", "Вхід мікроінвертора", 10, 211, 180),
                label("ON", "УВІМК.", 8, 245, 35, "start", 17, 2.8),
                compact(number("gen_on_threshold", "ON", "Поріг ON", 46, 240, 62, "%", 23)),
                label("OFF", "ВИМК.", 112, 245, 35, "start", 17, 2.8),
                compact(number("gen_off_threshold", "OFF", "Поріг OFF", 151, 240, 62, "%", 23)),
                toggle("gen_ac_grid", "AC couple on grid side", "AC-зв’язок з мережею", 188, 37, 160, 32),
                toggle("gen_ac_load", "AC couple on load side", "AC-зв’язок з Load", 188, 79, 160, 32),
                toggle("gen_grid_input", "GEN connect to Grid input", "GEN на вході Grid", 165, 121, 183, 30),
                toggle("gen_always_on", "On Grid always on", "З мережею завжди увімк.", 188, 163, 160, 32),
                toggle("gen_off_grid_off", "off grid immediately off", "Без мережі вимикати", 165, 193, 183, 30),
                label("AC Couple Frz High", "Верхня частота AC", 219, 228, 130, "center", 17, 2.75),
                compact(number("gen_ac_frequency", "AC Couple Frz High", "Верхня частота AC", 247, 246, 75, "Hz", 23)),
            ]),
            page(null, pair("PORT Set2", "Порт 2"), [
                toggle("gen_peak_shaving", "Gen Peak Shaving", "Шейвінг генератора", 12, 48, 325, 30),
                label("Power", "Потужність", 14, 104, 130),
                number("gen_peak_power", "Power", "Ліміт шейвінгу генератора", 155, 98, 110, "W", 29),
            ])
        ] };
    // Native Batt Set3 in Use Batt V / Use Batt % (photographed 2026-12-11).
    // Same positions and page order; only threshold units depend on the mode.
    const staged = [
        label('Float V', 'Float V', 10, 51, 115),
        number('battery_float', 'Float V', 'Підтримувальна напруга', 128, 47, 60, 'V'),
        label('Absorption V', 'Absorption V', 10, 94, 115),
        number('battery_absorption', 'Absorption V', 'Напруга абсорбції', 128, 90, 60, 'V'),
        label('Equalization V', 'Equalization V', 10, 137, 115),
        number('battery_equalization', 'Equalization V', 'Напруга вирівнювання', 128, 133, 60, 'V'),
        label('Equalization Days', 'Дні вирівнювання', 10, 180, 115, 'start', 22, 2.9),
        number('battery_equalization_cycle', 'Equalization Days', 'Період вирівнювання', 128, 176, 60, 'd'),
        label('Equalization Hours', 'Год. вирівнювання', 10, 223, 115, 'start', 22, 2.8),
        Object.assign(Object.assign({}, number('battery_equalization_time', 'Equalization Hours', 'Час вирівнювання', 128, 219, 60, 'h')), { decimals: 1 }),
        label('Shutdown', 'Вимкнення', 196, 51, 91),
        number('battery_shutdown', 'Shutdown', 'Поріг вимкнення', 286, 47, 60),
        label('Low Batt', 'Низький заряд', 196, 94, 91, 'start', 26, 2.6),
        number('battery_low', 'Low Batt', 'Поріг низького заряду', 286, 90, 60),
        label('Restart', 'Перезапуск', 196, 137, 91),
        number('battery_restart', 'Restart', 'Поріг перезапуску', 286, 133, 60),
        label('TEMPCO(mV/C/Cell)', 'TEMPCO(mV/C/Cell)', 196, 171, 150, 'start', 20, 2.7),
        Object.assign(Object.assign({}, number('battery_temperature_compensation', 'TEMPCO', 'Температурна компенсація', 286, 191, 60)), { compact: true }),
        label('Batt Resistance', 'Опір АКБ', 225, 222, 122, 'center', 18, 2.8),
        number('battery_resistance', 'Batt Resistance', 'Опір АКБ', 279, 240, 67, 'mΩ', 25),
    ];
    settingsMenus[0].pages[2].staged = staged;
    // Keep all first-page fields inside the native 268-unit frame.
    window.SettingsLayouts = { battery: settingsMenus[0], work: settingsMenus[1], gen };
})();
