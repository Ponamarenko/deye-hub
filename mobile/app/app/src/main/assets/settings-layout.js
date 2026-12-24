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
                    label("Max A Discharge", "Струм розряду", 157, 141, 114, "start", 20, 3.0),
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
                    Object.assign(Object.assign({}, label("BMS protocol", "Протокол BMS", 12, 57, 119, "start", 32, 3.48)), { lithiumOnly: true }),
                    Object.assign(Object.assign({}, option("battery_lithium_mode", "BMS protocol code", "Код протоколу BMS", 135, 60, 60)), { domain: ["select", "number"], lithiumOnly: true }),
                    Object.assign(Object.assign({}, readout("battery_lithium_profile", "BMS protocol name", "Назва протоколу BMS", 205, 53, 138, 40)), { lithiumOnly: true }),
                    Object.assign(Object.assign({}, label("The protocol code does not identify the battery brand.", "Код протоколу не визначає марку АКБ.", 12, 222, 331, "start", 38, 3.05)), { lithiumOnly: true }),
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
                    radio("work_mode", "sell", "Selling First", "Спершу продаж", 12, 40, 149),
                    radio("work_mode", "load", "Zero Export To Load", "Без експорту · Load", 12, 77, 168),
                    radio("work_mode", "ct", "Zero Export To CT", "Без експорту · CT", 12, 115, 168),
                    number("max_solar_power", "Max Solar Power", "Ліміт сонячної генерації", 163, 42, 65, "W"),
                    label("Max Solar Power", "Ліміт сонця", 232, 43, 114, "start", 23, 2.95),
                    Object.assign(Object.assign({}, toggle("solar_sell", "Solar Sell", "Продаж надлишку", 185, 77, 153)), { forMode: "load" }),
                    Object.assign(Object.assign({}, toggle("solar_sell", "Solar Sell", "Продаж надлишку", 185, 114, 153)), { forMode: "ct" }),
                    label("Max Sell Power", "Ліміт продажу", 9, 156, 103, "start", 20, 3.0),
                    number("max_sell_power", "Max Sell Power", "Ліміт продажу", 113, 150, 50, "", 26),
                    label("Zero-export Power", "Нульовий експорт", 167, 156, 128, "start", 20, 3.0),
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
                    label("Power", "Пот.", 233, 63, 49, "center", 15),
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
                label("ON", "Увім.", 8, 245, 35, "start", 17, 2.8),
                compact(number("gen_on_threshold", "ON", "Поріг ON", 46, 240, 62, "%", 23)),
                label("OFF", "Вим.", 112, 245, 35, "start", 17, 2.8),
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
    // Additional screens use the inverter's 400 × 268 LCD coordinate system.
    // A page owns only the FC03 fields it displays. No synthetic grid levels,
    // action controls, write addresses or service-mode commands are registered.
    const rule = y => ({ kind: "line", x: 9, y, w: 329, h: 1 });
    const row = (name, en, uk, y, split = 176, h = 30) => [
        label(en, uk, 12, y, split - 17, "start", h, 3.25),
        number(name, en, uk, split, y, 337 - split, "", h),
    ];
    const live = (id, en, uk, pages) => ({ id, title: pair(en, uk), live: true, pages });
    const byPhase = (title, caption, controls, single) => (Object.assign(Object.assign({}, page(title, caption, controls)), { single }));
    const genReadings = live("gen", "Gen Port Use", "Порт генератора", [
        page(null, pair("GEN", "GEN"), [
            ...row("gen_port_mode", "GEN port mode", "Режим порту GEN", 43, 165),
            label("Smart Load", "Smart Load", 12, 83, 143, "start", 24),
            label("ON", "Увімк.", 155, 83, 86, "center", 24),
            label("OFF", "Вимк.", 250, 83, 86, "center", 24),
            label("Battery threshold", "Поріг АКБ", 12, 111, 138, "start", 29),
            number("gen_on_threshold", "Smart Load ON", "Поріг увімкнення", 155, 111, 86, "", 29),
            number("gen_off_threshold", "Smart Load OFF", "Поріг вимкнення", 250, 111, 86, "", 29),
            ...row("smart_pv_min", "Min PV power", "Мін. потужність PV", 149),
            rule(188),
            ...row("smart_ac", "AC coupling", "Зв’язок AC", 196, 159, 27),
            toggle("micro_cutoff", "Microinverter export cut-off", "Обмеження віддачі мікроінвертора", 12, 233, 324, 24),
        ])
    ]);
    const gridOverview = single => [
        label("Grid frequency", "Частота мережі", 12, 45, 142, "start", 26),
        radio("grid_frequency", "50 Hz", "50 Hz", "50 Гц", 162, 48, 84),
        radio("grid_frequency", "60 Hz", "60 Hz", "60 Гц", 253, 48, 84),
        ...(single ? row("grid_live_l1", "Measured voltage", "Фактична напруга", 82, 194, 35)
            : row("grid_output_voltage", "Nominal voltage", "Номінал напруги", 82, 150, 35)),
        ...row("grid_phases", "Inverter phases", "Кількість фаз", 126, 199),
        rule(165),
        ...row("grid_present", "Grid status", "Стан мережі", 174, 157, 32),
        ...row("grid_live_frequency", "Measured frequency", "Фактична частота", 216, 194, 32)
    ];
    const gridReadings = live("grid", "Grid Setting", "Налаштування мережі", [
        byPhase(null, pair("Grid 1", "Мережа 1"), gridOverview(false), gridOverview(true)),
        byPhase(pair("Grid Setting / Connect", "Мережа / Підключення"), pair("Grid 2", "Мережа 2"), [
            ...row("grid_reconnect_time", "Reconnection time", "Час перепідключення", 43, 207),
            ...row("grid_power_factor", "Power factor", "Коефіцієнт потужності", 82, 207),
            rule(122),
            label("Measured voltage", "Виміряна напруга", 12, 129, 325, "center", 24),
            ...["L1", "L2", "L3"].flatMap((phase, i) => [
                label(phase, phase, 12 + 110 * i, 158, 104, "center", 20),
                number("grid_live_l" + (i + 1), phase, phase, 12 + 110 * i, 181, 104, "", 31)
            ]),
            ...row("grid_live_power", "Grid power", "Потужність мережі", 226, 180, 30)
        ], [
            ...row("grid_reconnect_time", "Reconnection time", "Час перепідключення", 43, 207),
            toggle("grid_peak_shaving", "Grid peak shaving", "Обмеження піків мережі", 12, 86, 322, 25),
            ...row("grid_peak_shaving_power", "Peak limit", "Ліміт потужності", 122, 184),
            rule(163),
            ...row("grid_live_current", "Grid current", "Струм мережі", 175, 184),
            ...row("grid_live_power", "Grid power", "Потужність мережі", 218, 184)
        ]),
        page(pair("Grid Setting / Protection", "Мережа / Захист"), pair("Grid 3", "Мережа 3"), [
            label("Protection limits", "Межі захисту", 10, 45, 328, "center", 24, 3.8),
            label("Low", "Нижня", 131, 81, 98, "center", 23),
            label("High", "Верхня", 238, 81, 98, "center", 23),
            label("Voltage", "Напруга", 12, 111, 115, "start", 31),
            number("grid_low_v", "Low voltage", "Нижня межа напруги", 131, 111, 98, "V", 31),
            number("grid_high_v", "High voltage", "Верхня межа напруги", 238, 111, 98, "V", 31),
            label("Frequency", "Частота", 12, 156, 115, "start", 31),
            number("grid_low_hz", "Low frequency", "Нижня межа частоти", 131, 156, 98, "Hz", 31),
            number("grid_high_hz", "High frequency", "Верхня межа частоти", 238, 156, 98, "Hz", 31),
            rule(203),
            label("Individual protection stages are not reported by this profile.", "Профіль не передає окремі ступені захисту.", 12, 212, 325, "center", 44, 3.1)
        ])
    ]);
    const basicReadings = live("basic", "Basic Setting", "Основні налаштування", [
        page(null, pair("Basic", "Основні"), [
            label("Inverter date and time", "Дата й час інвертора", 12, 41, 326, "center", 24, 3.8),
            ...[["year", "Year", "Рік"], ["month", "Month", "Місяць"], ["day", "Day", "День"],
                ["hour", "Hour", "Година"], ["minute", "Minute", "Хвилина"], ["second", "Second", "Секунда"]].flatMap(([part, en, uk], i) => {
                const x = 12 + i % 3 * 112, y = i < 3 ? 73 : 139;
                return [label(en, uk, x, y, 101, "center", 21), number("basic_" + part, en, uk, x, y + 23, 101, "", 32)];
            }),
            rule(207),
            ...row("basic_check", "Self-check time", "Час самоперевірки", 220, 195, 31)
        ])
    ]);
    const advancedReadings = live("advanced", "Advanced Function", "Додаткові функції", [
        page(null, pair("GEN", "GEN"), [
            toggle("adv_off_grid", "Off-grid mode", "Автономний режим", 12, 46, 322, 25),
            toggle("gen_peak_shaving", "Gen peak shaving", "Обмеження піків GEN", 12, 85, 322, 25),
            ...row("gen_peak_power", "Peak limit", "Ліміт потужності", 122, 186),
            rule(163),
            ...row("adv_gen_run", "GEN operating time", "Час роботи GEN", 175, 201),
            ...row("adv_gen_cool", "GEN cooling time", "Охолодження GEN", 218, 201)
        ]),
        byPhase(null, pair("CT", "CT"), [
            ...row("adv_modbus_sn", "Modbus address", "Адреса Modbus", 43, 202),
            ...row("adv_internal", "Internal total", "Внутрішні CT", 81, 175),
            rule(120),
            label("External CT power", "Потужність зовнішніх CT", 12, 128, 325, "center", 24),
            ...[1, 2, 3].flatMap((n, i) => [
                label("CT" + n, "CT" + n, 12 + 110 * i, 157, 104, "center", 20),
                number("adv_ct" + n, "CT" + n, "CT" + n, 12 + 110 * i, 181, 104, "", 31)
            ]),
            ...row("adv_external", "External total", "Сумарно за CT", 225, 175, 30)
        ], [
            ...row("adv_modbus_sn", "Modbus address", "Адреса Modbus", 43, 202),
            toggle("adv_meter", "Meter", "Лічильник", 12, 84, 320, 24),
            rule(120),
            label("External CT", "Зовнішній трансформатор струму", 12, 130, 325, "center", 24),
            ...row("adv_ct_current", "CT1 current", "Струм CT1", 169, 175),
            ...row("adv_ct1", "CT1 power", "Потужність CT1", 216, 175)
        ]),
        byPhase(null, pair("Limits", "Ліміти"), [
            ...row("adv_export_limit", "Export limit", "Ліміт експорту", 43, 181),
            ...row("adv_import_limit", "Import limit", "Ліміт імпорту", 83, 181),
            rule(122),
            toggle("adv_asymmetry", "Asymmetric export", "Асиметрична віддача", 12, 135, 323, 26),
            toggle("adv_mppt_scan", "MPPT multi-point scanning", "Багатоточковий пошук MPPT", 12, 176, 323, 26),
            ...row("max_solar_power", "Max solar power", "Макс. потужність PV", 218, 184)
        ], [
            ...row("max_solar_power", "Max solar power", "Макс. потужність PV", 43, 188),
            ...row("adv_pv_power", "Current solar power", "Поточна потужність PV", 83, 188),
            rule(122),
            toggle("solar_sell", "Solar Sell", "Продаж надлишку", 12, 133, 322, 25),
            ...row("max_sell_power", "Max sell power", "Ліміт продажу", 172, 188),
            ...row("zero_export_power", "Zero-export power", "Нульовий експорт", 218, 188)
        ])
    ]);
    const deviceReadings = live("device", "Device Info.", "Інформація", [
        page(null, pair("Info 1", "Інфо 1"), [
            ...row("device_serial", "Inverter ID", "ID інвертора", 42, 142, 27),
            ...row("device_main", "Control board FW", "ПЗ керування", 76, 142, 27),
            ...row("device_comm", "Comms board FW", "ПЗ зв’язку", 110, 142, 27),
            rule(147),
            label("Active alarms", "Попередження", 11, 154, 118, "start", 46, 3.05),
            Object.assign(Object.assign({}, readout("device_alarm", "Active alarms", "Активні попередження", 134, 154, 203, 46)), { multiline: true }),
            label("Active faults", "Помилки", 11, 207, 118, "start", 46, 3.05),
            Object.assign(Object.assign({}, readout("device_fault", "Active faults", "Активні помилки", 134, 207, 203, 46)), { multiline: true })
        ]),
        page(null, pair("Info 2", "Інфо 2"), [
            ...row("device_state", "Device state", "Стан інвертора", 42, 158, 28),
            ...row("device_power", "Rated power", "Номінал", 79, 158, 28),
            ...row("grid_phases", "Phases", "Кількість фаз", 116, 158, 28),
            ...row("device_mppts", "MPPTs", "Кількість MPPT", 153, 158, 28),
            ...row("device_protocol", "Protocol version", "Версія протоколу", 190, 158, 28),
            ...row("adv_modbus_sn", "Modbus address", "Адреса Modbus", 227, 158, 28)
        ])
    ]);
    // LCD screen order and coordinates follow the photographed firmware.
    // Values below are samples. The live reader resolves names via its profile catalog.
    const box = (x, y, w, h) => ({ kind: "box", x, y, w, h });
    const field = (name, en, uk, x, y, w, h, demo) => (Object.assign(Object.assign({}, number(name, en, uk, x, y, w, "", h)), { demo }));
    const check = (name, en, uk, x, y, w, h, demo) => (Object.assign(Object.assign({}, toggle(name, en, uk, x, y, w, h)), { demo }));
    // Display samples from the photographed LCD belong to demo mode only.
    // Keep repeated labels in separate groups independent, even when the samples match.
    const gridConnect = (reconnect, y, lowHz, highHz, lowV, highV) => {
        const name = reconnect ? "grid_reconnect_" : "grid_connect_";
        const en = reconnect ? "Reconnect" : "Normal";
        const uk = reconnect ? "Повторне підключення" : "Підключення";
        return [
            label(reconnect ? "Reconnect after trip" : "Normal connect", uk, 18, y, 135, "start", 24, 2.8),
            label(en + " Ramp rate", "Час наростання", 154, y, 116, "start", 24, 2.65),
            field(name + "ramp", en + " Ramp rate", uk + " · час наростання", 272, y, 65, 24, "60s"),
            label("Low frequency", "Нижня частота", 18, y + 33, 87, "start", 24, 2.74),
            field(name + "low_hz", en + " · Low frequency", uk + " · нижня частота", 106, y + 33, 65, 24, lowHz),
            label("High frequency", "Верхня частота", 182, y + 33, 89, "start", 24, 2.74),
            field(name + "high_hz", en + " · High frequency", uk + " · верхня частота", 272, y + 33, 65, 24, highHz),
            label("Low voltage", "Нижня напруга", 18, y + 66, 87, "start", 24, 2.74),
            field(name + "low_v", en + " · Low voltage", uk + " · нижня напруга", 106, y + 66, 65, 24, lowV),
            label("High voltage", "Верхня напруга", 182, y + 66, 89, "start", 24, 2.74),
            field(name + "high_v", en + " · High voltage", uk + " · верхня напруга", 272, y + 66, 65, 24, highV),
        ];
    };
    const gridTrip = (code, value, delay, x, y) => {
        const id = "grid_ip_" + code.toLowerCase();
        return [
            label(code, code, x, y, 25, "start", 24, 2.96),
            field(id, code, code, x + 26, y, 58, 24, value),
            ...(delay ? [
                label("--", "--", x + 86, y, 14, "center", 24, 2.7),
                field(id + "_delay", code + " delay", code + " · затримка", x + 101, y, 49, 24, delay),
            ] : []),
        ];
    };
    const gridDroop = (over, y, hz) => {
        const id = over ? "grid_over_frequency_" : "grid_under_frequency_";
        const en = over ? "Over frequency" : "Under frequency";
        const uk = over ? "Підвищена частота" : "Знижена частота";
        return [
            box(6, y - 4, 337, 96),
            label(en, uk, 18, y, 145, "start", 24, 2.96),
            label("Droop f", "Статизм f", 184, y, 86, "start", 24, 2.96),
            field(id + "droop", en + " · Droop f", uk + " · статизм", 272, y, 65, 24, "40%PE/Hz"),
            label("start freq f", "Частота пуску", 18, y + 33, 86, "start", 24, 2.8),
            field(id + "start", en + " · start freq f", uk + " · частота пуску", 106, y + 33, 65, 24, hz),
            label("stop freq f", "Частота зуп.", 184, y + 33, 86, "start", 24, 2.8),
            field(id + "stop", en + " · stop freq f", uk + " · частота зупинки", 272, y + 33, 65, 24, hz),
            label("start delay f", "Затримка пуску", 18, y + 66, 87, "start", 24, 2.7),
            field(id + "start_delay", en + " · start delay f", uk + " · затримка пуску", 106, y + 66, 65, 24, "0.00s"),
            label("stop delay f", "Затримка зуп.", 184, y + 66, 86, "start", 24, 2.7),
            field(id + "stop_delay", en + " · stop delay f", uk + " · затримка зупинки", 272, y + 66, 65, 24, "0.00s"),
        ];
    };
    const gridLocks = (id, curve, x, lockIn, lockOut) => [
        label("Lock-in/Pn", "Ввімк./Pn", x - 14, 83, 75, "center", 16, 2.85),
        field(id + "_in", curve + " · Lock-in/Pn", curve + " · поріг увімкнення/Pn", x, 100, 48, 24, lockIn),
        label("Lock-out/Pn", "Вимк./Pn", x + 68, 83, 75, "center", 16, 2.85),
        field(id + "_out", curve + " · Lock-out/Pn", curve + " · поріг вимкнення/Pn", x + 82, 100, 48, 24, lockOut),
    ];
    const gridPoints = (id, curve, code, x, y, values) => values.flatMap((value, i) => {
        const tag = code + (i + 1), caption = curve + " · " + tag, w = code === "PF" ? 22 : 18;
        return [
            label(tag, tag, x - w, y + 33 * i, w, "start", 23, code === "PF" ? 2.62 : 2.84),
            field(id + "_" + tag.toLowerCase(), caption, caption, x, y + 33 * i, 48, 23, value),
        ];
    });
    const grid = live("grid", "Grid Setting", "Налаштування мережі", [
        page(pair("Grid Setting", "Налаштування мережі"), pair("Grid\nSet1", "Мережа\n1"), [
            check("grid_unlock", "Unlock Grid Setting", "Розблокувати налаштування мережі", 10, 39, 325, 24, false),
            label("Grid Mode", "Режим мережі", 10, 68, 79, "start", 28, 2.78),
            field("grid_mode", "Grid Mode", "Режим мережі", 90, 68, 198, 28, "VDE4105"),
            Object.assign(Object.assign({}, readout("grid_mode_index", "Grid Mode index", "Номер режиму", 298, 68, 45, 28)), { demo: "10/25" }),
            label("Grid Frequency", "Частота мережі", 10, 103, 113, "start", 20, 3.3),
            Object.assign(Object.assign({}, radio("grid_frequency", "50 Hz", "50HZ", "50 Гц", 124, 103, 77)), { demo: "50 Hz" }),
            Object.assign(Object.assign({}, radio("grid_frequency", "60 Hz", "60HZ", "60 Гц", 124, 128, 77)), { demo: "50 Hz" }),
            label("INV Output Voltage", "Напруга виходу", 204, 116, 137, "center", 18, 3.28),
            field("grid_output_voltage", "INV Output Voltage", "Вихідна напруга інвертора", 216, 135, 114, 28, "230V"),
            label("Grid Type", "Тип мережі", 10, 181, 98, "start", 20, 3.55),
            Object.assign(Object.assign({}, radio("grid_type", "single", "Single Phase", "Одна фаза", 112, 181, 228)), { demo: "single" }),
            Object.assign(Object.assign({}, radio("grid_type", "split", "120/240V Split Phase", "120/240 В · розщеплена фаза", 112, 206, 228)), { demo: "single" }),
            Object.assign(Object.assign({}, radio("grid_type", "three", "120/208V 3 Phase", "120/208 В · три фази", 112, 231, 228)), { demo: "single" }),
        ]),
        page(pair("Grid Setting/Connect", "Мережа/Підключення"), pair("Grid\nSet2", "Мережа\n2"), [
            ...gridConnect(false, 40, "47.50Hz", "51.50Hz", "175.0V", "287.5V"),
            rule(135),
            ...gridConnect(true, 141, "47.70Hz", "51.30Hz", "175.0V", "258.0V"),
            rule(235),
            label("Reconnection Time", "Час відновлення", 18, 240, 128, "start", 23, 2.94),
            field("grid_reconnect_time", "Reconnection Time", "Час повторного підключення", 148, 240, 64, 23, "60s"),
            label("PF", "PF", 234, 240, 35, "start", 23, 3),
            field("grid_connect_pf", "PF", "Коефіцієнт потужності PF", 272, 240, 65, 23, "1.000"),
        ]),
        page(pair("Grid Setting/IP protection", "Мережа/Захист IP"), pair("Grid\nSet3", "Мережа\n3"), [
            label("Over voltage U>(10 min. running mean)", "Перенапруга U> (середнє за 10 хв)", 47, 39, 235, "center", 24, 2.9),
            field("grid_ip_over_voltage_mean", "Over voltage U> (10 min. running mean)", "Перенапруга U> (середнє за 10 хв)", 284, 39, 49, 24, "260.0V"),
            ...[
                ["HV3", "287.5V", null, "HF3", "51.50Hz", null],
                ["HV2", "287.5V", "0.12s", "HF2", "51.50Hz", "0.12s"],
                ["HV1", "253.0V", "0.12s", "HF1", "51.50Hz", "0.12s"],
                ["LV1", "175.0V", "1.00s", "LF1", "47.50Hz", "0.12s"],
                ["LV2", "103.5V", "0.20s", "LF2", "47.50Hz", "0.12s"],
                ["LV3", "175.0V", null, "LF3", "47.50Hz", null],
            ].flatMap(([v, volts, vt, f, hz, ft], i) => [
                ...gridTrip(v, volts, vt, 10, 69 + 33.4 * i),
                ...gridTrip(f, hz, ft, 184, 69 + 33.4 * i),
            ]),
        ]),
        page(pair("Grid Setting/F(W)", "Мережа/F(W)"), pair("Grid\nSet4", "Мережа\n4"), [
            Object.assign(Object.assign({}, check("grid_p_lf", "P(Lf)", "P(Lf)", 106, 39, 85, 28, true)), { font: 3 }),
            Object.assign(Object.assign({}, check("grid_p_hf", "P(Hf)", "P(Hf)", 206, 39, 85, 28, true)), { font: 3 }),
            ...gridDroop(true, 74, "50.20Hz"),
            ...gridDroop(false, 173, "49.80Hz"),
        ]),
        page(pair("Grid Setting/V(W) V(Q)", "Мережа/V(W) V(Q)"), pair("Grid\nSet5", "Мережа\n5"), [
            box(6, 81, 162, 182), box(176, 81, 163, 182),
            label("Mincosphi", "Мін. cos φ", 50, 43, 59, "start", 24, 2.9),
            field("grid_min_cosphi", "Mincosphi", "Мінімальний cos φ", 110, 43, 49, 24, "0.000"),
            Object.assign(Object.assign({}, check("grid_qu", "Q(U)", "Q(U)", 182, 43, 64, 28, false)), { font: 2.92 }),
            label("R.T(3Tau)", "R.T(3Tau)", 224, 62, 56, "start", 16, 2.82),
            field("grid_qu_rt", "Q(U) · R.T(3Tau)", "Q(U) · R.T(3Tau)", 282, 55, 48, 24, "6.0s"),
            Object.assign(Object.assign({}, check("grid_pu", "P(U)", "P(U)", 10, 85, 67, 28, false)), { font: 2.92 }),
            label("R.T(3Tau)", "R.T(3Tau)", 54, 107, 55, "start", 16, 2.82),
            field("grid_pu_rt", "P(U) · R.T(3Tau)", "P(U) · R.T(3Tau)", 110, 100, 49, 24, "3.0s"),
            ...gridLocks("grid_qu", "Q(U)", 199, "20.0%", "5.0%"),
            ...gridPoints("grid_pu", "P(U)", "V", 29, 134, ["110.0%", "111.0%", "112.0%", "112.0%"]),
            ...gridPoints("grid_pu", "P(U)", "P", 110, 134, ["100%", "50%", "0%", "0%"]),
            ...gridPoints("grid_qu", "Q(U)", "V", 199, 134, ["93.0%", "97.0%", "103.0%", "107.0%"]),
            ...gridPoints("grid_qu", "Q(U)", "Q", 281, 134, ["43.6%", "0.0%", "0.0%", "-43.6%"]),
        ]),
        page(pair("Grid Setting/P(Q) P(F)", "Мережа/P(Q) P(F)"), pair("Grid\nSet6", "Мережа\n6"), [
            box(6, 113, 164, 150), box(180, 81, 162, 182),
            label("Fixed Q", "Фікс. Q", 10, 42, 43, "start", 24, 2.8),
            field("grid_fixed_q", "Fixed Q", "Фіксоване Q", 54, 42, 49, 24, "20.0%"),
            label("R.T(3Tau)", "R.T(3Tau)", 110, 42, 53, "start", 24, 2.82),
            field("grid_qp_rt", "R.T(3Tau)", "R.T(3Tau)", 164, 42, 48, 24, "1.0s"),
            Object.assign(Object.assign({}, check("grid_pfp", "PF(P)", "PF(P)", 246, 43, 88, 28, false)), { font: 3 }),
            Object.assign(Object.assign({}, check("grid_qp", "Q(P)", "Q(P)", 77, 76, 84, 28, false)), { font: 3 }),
            ...gridLocks("grid_pfp", "PF(P)", 201, "50.0%", "100.0%"),
            ...gridPoints("grid_qp", "Q(P)", "P", 29, 135, ["20%", "100%", "100%", "100%"]),
            ...gridPoints("grid_qp", "Q(P)", "Q", 111, 135, ["20%", "20%", "20%", "20%"]),
            ...gridPoints("grid_pfp", "PF(P)", "P", 201, 135, ["50%", "100%", "100%", "100%"]),
            ...gridPoints("grid_pfp", "PF(P)", "PF", 283, 135, ["-2.360", "0.800", "0.800", "0.800"]),
        ]),
        page(pair("Grid Setting/LVRT", "Мережа/LVRT"), pair("Grid\nSet7", "Мережа\n7"), [
            Object.assign(Object.assign({}, check("grid_lvrt", "LVRT", "LVRT", 10, 43, 95, 28, true)), { font: 3 }),
            Object.assign(Object.assign({}, check("grid_hvrt", "HVRT", "HVRT", 110, 43, 95, 28, true)), { font: 3 }),
            Object.assign(Object.assign({}, check("grid_zero_i", "Zero I enable", "Нульовий струм", 210, 43, 134, 28, true)), { font: 2.96 }),
            box(6, 81, 198, 182),
            ...[
                ["HV3", "125%", "0.10s"], ["HV2", "120%", "5.00s"], ["HV1", "115%", "60.00s"],
                ["LV1", "85%", "3.00s"], ["LV2", "5%", "0.25s"],
            ].flatMap(([code, value, delay], i) => {
                const id = "grid_ride_through_" + code.toLowerCase(), y = 102 + 33 * i;
                return [
                    label(code, code, 10, y, 31, "start", 23, 3),
                    field(id, code, code, 44, y, 48, 23, value),
                    label(code + "_T", code + "_T", 110, y, 37, "start", 23, 2.88),
                    field(id + "_t", code + "_T", code + "_T", 148, y, 48, 23, delay),
                ];
            }),
        ]),
    ]);
    const basic = live("basic", "Basic Setting", "Основні налаштування", [
        page(null, pair("Basic\nSet1", "Основні\n1"), [
            Object.assign(Object.assign({}, check("basic_time_syncs", "Time Syncs", "Синхр. часу", 17, 51, 125, 28, true)), { font: 3.5 }),
            Object.assign(Object.assign({}, check("basic_beep", "Beep", "Звук", 150, 51, 88, 28, true)), { font: 3.65 }),
            Object.assign(Object.assign({}, check("basic_auto_dim", "Auto Dim", "Автояркість", 238, 51, 107, 28, true)), { font: 3.15 }),
            ...[
                ["basic_year", "Year", "Рік", 10, 106, "2026"],
                ["basic_month", "Month", "Місяць", 125, 106, "12"],
                ["basic_day", "Day", "День", 240, 106, "19"],
                ["basic_hour", "Hour", "Година", 125, 176, "11"],
                ["basic_minute", "Minute", "Хвилина", 240, 176, "47"]
            ].flatMap(([name, en, uk, x, y, value]) => [
                label(en, uk, x, y - 23, 99, "center", 20, 3.65),
                Object.assign(Object.assign({}, field(name, en, uk, x, y, 99, 37, value)), { stepper: true })
            ]),
            Object.assign(Object.assign({}, check("basic_24_hour", "24-Hour", "24 години", 18, 181, 104, 27, true)), { font: 3.55 }),
            Object.assign(Object.assign({}, check("basic_factory_reset", "Factory Reset", "Скидання", 18, 227, 148, 27, false)), { font: 3.55 }),
            Object.assign(Object.assign({}, check("basic_lock_changes", "Lock out all changes", "Заборона змін", 171, 227, 174, 27, false)), { font: 3.36 })
        ])
    ]);
    const advanced = live("advanced", "Advanced Function", "Додаткові функції", [
        page(null, pair("Func\nSet1", "Функції\n1"), [
            Object.assign(Object.assign({}, check("adv_solar_arc", "Solar Arc Fault ON", "Захист від дуги PV", 10, 43, 185, 28, false)), { font: 3.64 }),
            Object.assign(Object.assign({}, check("adv_clear_arc", "Clear Arc_Fault", "Скинути збій дуги", 43, 77, 150, 24, false)), { font: 3.32 }),
            Object.assign(Object.assign({}, check("adv_selfcheck", "System selfcheck", "Самоперевірка", 11, 115, 176, 27, false)), { font: 3.6 }),
            Object.assign(Object.assign({}, check("adv_drm", "DRM", "DRM", 11, 152, 169, 27, false)), { font: 3.65 }),
            Object.assign(Object.assign({}, check("adv_neutral_earth", "Neutral to earth bonding", "З’єднання N із землею", 11, 189, 187, 27, false)), { font: 3.14 }),
            Object.assign(Object.assign({}, check("adv_bms_err_stop", "BMS_Err_Stop", "Стоп за збою BMS", 11, 226, 174, 27, false)), { font: 3.41 }),
            label("Backup Delay", "Затримка резерву", 199, 43, 144, "start", 20, 3.55),
            field("adv_backup_delay", "Backup Delay", "Затримка резерву", 199, 66, 70, 28, "0ms"),
            Object.assign(Object.assign({}, check("gen_peak_shaving", "Gen peak-shaving", "Зріз піків GEN", 191, 115, 154, 27, false)), { font: 3.32 }),
            label("CT Ratio", "Коефіцієнт CT", 199, 152, 143, "start", 19, 3.55),
            field("adv_ct_ratio", "CT Ratio", "Коефіцієнт CT", 199, 172, 70, 28, "2000:1"),
            Object.assign(Object.assign({}, check("adv_cei_report", "CEI 0-21 Report", "Звіт CEI 0-21", 191, 226, 154, 27, false)), { font: 3.5 })
        ]),
        page(null, pair("Func\nSet4", "Функції\n4"), [
            Object.assign(Object.assign({}, check("adv_ats", "ATS", "ATS", 9, 47, 71, 27, false)), { font: 3.65 }),
            field("adv_ats_status", "ATS status", "Стан ATS", 84, 47, 70, 29, "OFF"),
            field("adv_ac_output_limit", "AC Output P Limit", "Ліміт виходу AC", 201, 47, 70, 24, "6000W"),
            label("AC Output P Limit", "Ліміт виходу AC", 200, 74, 145, "start", 14, 2.85),
            field("adv_export_limit", "Export P limiter", "Ліміт експорту", 4, 90, 70, 24, "6000W"),
            label("Export P limiter", "Ліміт експорту", 3, 118, 112, "start", 14, 2.85),
            field("adv_import_limit", "Import P limiter", "Ліміт імпорту", 117, 90, 70, 24, "11500W"),
            label("Import P limiter", "Ліміт імпорту", 117, 118, 106, "start", 14, 2.85),
            field("adv_ac_backup_limit", "AC backup P limit", "Ліміт резерву AC", 226, 90, 70, 24, "6000W"),
            label("AC backup P limit", "Ліміт резерву AC", 225, 118, 120, "start", 14, 2.85),
            rule(135),
            Object.assign(Object.assign({}, check("adv_low_noise", "Low Noise Mode", "Тихий режим", 10, 142, 320, 27, false)), { font: 3 }),
            Object.assign(Object.assign({}, check("adv_low_power", "Low Power Mode<Low Batt", "Економія за низького заряду АКБ", 10, 175, 320, 27, false)), { font: 3 }),
            Object.assign(Object.assign({}, check("adv_mppt_scan", "MPPT Multi-Point Scanning", "Багатоточковий пошук MPPT", 10, 208, 320, 25, false)), { font: 3 }),
            ...[60, 153, 248].map((x, i) => (Object.assign(Object.assign({}, check("adv_scan_pv" + (i + 1), "PV" + (i + 1) + " Enable", "Увімк. PV" + (i + 1), x, 234, 92, 26, false)), { font: 2.72 })))
        ])
    ]);
    const deviceText = (name, en, uk, x, y, w, demo, font = 3.42, h = 16) => (Object.assign(Object.assign({}, field(name, en, uk, x, y, w, h, demo)), { plain: true, align: "start", font }));
    const deviceHeader = () => [
        deviceText("device_code", "Device code", "Код пристрою", 8, 38, 77, "4516"),
        label("Flash", "Flash", 299, 38, 46, "start", 16, 3.42)
    ];
    const device = live("device", "Device Info.", "Інформація", [
        page(null, pair("Device\nInfo.", "Інфо"), [
            ...deviceHeader(),
            label("Inverter ID:", "ID інвертора:", 109, 38, 82, "start", 16, 3.21),
            deviceText("device_serial", "Inverter ID", "ID інвертора", 192, 38, 104, "••••••0001"),
            label("HMI: Ver", "HMI: Вер.", 8, 55, 61, "start", 16, 3.22),
            deviceText("device_comm", "HMI version", "Версія HMI", 69, 55, 88, "0000-C384"),
            label("MAIN: Ver", "MAIN: Вер.", 158, 55, 85, "start", 16, 3.42),
            deviceText("device_main", "MAIN version", "Версія MAIN", 244, 55, 100, "0-4389-1516"),
            rule(73),
            label("Alarms Code", "Код аварії", 8, 77, 213, "start", 18, 3.52),
            label("Occurred", "Час події", 246, 77, 97, "start", 18, 3.52),
            // Fictional timestamps. Current alarm flags cannot supply a journal.
            ...[
                ["F56  DC_VoltLow_Fault", "2025-05-17 15:43"],
                ["F14  DC_OverCurr_Fault", "2025-05-13 10:28"],
                ["F14  DC_OverCurr_Fault", "2025-05-13 10:11"],
                ["F14  DC_OverCurr_Fault", "2025-05-13 09:52"]
            ].flatMap(([code, stamp], i) => [
                Object.assign(Object.assign({}, deviceText("device_event_" + (i + 1), "Alarms Code", "Код аварії", 5, 97 + 21 * i, 215, code, 3.46, 19)), { demoOnly: true }),
                Object.assign(Object.assign({}, deviceText("device_time_" + (i + 1), "Occurred", "Час події", 224, 97 + 21 * i, 120, stamp, 3.24, 19)), { demoOnly: true })
            ]),
            Object.assign(Object.assign({}, label("Event history unavailable", "Журнал подій недоступний", 8, 125, 332, "center", 24, 3.85)), { demoOnly: false }),
            Object.assign(Object.assign({}, label("Open Readings to see active alarms", "Поточні помилки є в «Показниках»", 8, 151, 332, "center", 24, 3.32)), { demoOnly: false })
        ]),
        page(null, pair("Device\nInfo.", "Інфо"), [
            ...deviceHeader(),
            label("Smart TX:", "Smart TX:", 110, 38, 80, "start", 16, 3.42),
            deviceText("device_smart_tx", "Smart TX", "Smart TX", 191, 38, 104, ""),
            label("Ver:  Ver", "Вер:  Вер", 8, 55, 61, "start", 16, 3.16),
            deviceText("device_tx_ver", "Smart TX version", "Версія Smart TX", 69, 55, 88, "0000")
        ])
    ]);
    for (const [screen, summary] of [[grid, gridReadings], [basic, basicReadings], [advanced, advancedReadings], [device, deviceReadings]]) {
        screen.readings = summary.pages;
    }
    // Smart Devices is a chooser, independent of the GEN port's Smart Load.
    gen.readings = genReadings.pages;
    const accessories = ["Smart CT", "Smart Switch", "Smart EV Charger", "Smart TX"];
    const sdValue = (name, en, uk, x, y, w, demo, h = 23) => (Object.assign(Object.assign({}, field("sd_" + name, en, uk, x, y, w, h, demo)), { font: 2.96 }));
    const sdFlag = (name, en, uk, x, y, w, font = 2.96) => (Object.assign(Object.assign({}, check("sd_" + name, en, uk, x, y, w, 23, false)), { font }));
    const sdHead = (en, uk, x, w, y = 88) => label(en, uk, x, y, w, "center", 14, 2.75);
    const sdOff = (name, x, y) => (Object.assign(Object.assign({}, sdValue(name, "Switch", "Перемикач", x, y, 54, "OFF")), { off: true }));
    const sdHours = (prefix, i, y) => ["Start", "End"].map((en, j) => sdValue(prefix + i + "_" + j, en + " " + i, (j ? "Кінець " : "Початок ") + i, 9 + j * 54, y, 49, "00:00"));
    const smart = live("smart", "Smart Devices", "Смартпристрої", [
        page(null, pair("Smart", "Смарт"), accessories.map((name, i) => ({
            kind: "accessory", target: i + 1, label: pair(name, name), x: i % 2 ? 249 : 50, y: i < 2 ? 85 : 151, w: 100, h: 40
        }))),
        page(null, pair("CT", "CT"), [0, 1].flatMap(i => [
            Object.assign(Object.assign({}, sdValue("ct" + i, "CT" + (i + 1), "CT" + (i + 1), 9 + i * 190, 85, 107, "", 28)), { prefix: "CT" + (i + 1) + ": " }),
            Object.assign(Object.assign({}, sdFlag("ct_on" + i, "Enable", "Увімк.", 125 + i * 190, 85, 81)), { h: 28 })
        ])),
        page(null, pair("Switch", "Реле"), [
            Object.assign(Object.assign({}, sdValue("switch_sn", "Switch SN", "Серійний номер реле", 9, 47, 108, "")), { prefix: "SN01: " }),
            sdFlag("enabled", "Enable", "Увімк.", 124, 47, 68),
            sdFlag("timer", "Time Mode", "За часом", 194, 47, 96),
            sdFlag("manual", "Manual Mode", "Вручну", 290, 47, 108),
            Object.assign(Object.assign({}, box(302, 70, 21, 24)), { wire: true }),
            sdOff("manual_state", 323, 82),
            sdHead("Start-T", "Початок", 9, 49), sdHead("End-T", "Кінець", 63, 49),
            box(115, 88, 166, 137), label("ON-SOC", "Увімк. %", 116, 88, 45, "center", 14, 2.44), label("OFF-SOC", "Вимк. %", 161, 88, 50, "center", 14, 2.44),
            ...[1, 2, 3, 4].flatMap((i, k) => {
                const y = 102 + 30 * k;
                return [...sdHours("sw", i, y), sdValue("on" + i, "ON-SOC " + i, "Увімк. " + i, 119, y, 41, "0%"),
                    sdValue("off" + i, "OFF-SOC " + i, "Вимк. " + i, 165, y, 41, "0%"), sdOff("state" + i, 215, y)];
            }),
            sdFlag("offgrid", "off grid-sw off", "Вимк. без мережі", 288, 109, 111, 2.42),
            sdHead("Week", "Тиждень", 8, 55, 222),
            ...["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"].map((day, i) => sdFlag("day" + i, day, ["Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Нд"][i], 9 + 54 * i, 237, 53, 2.79))
        ]),
        page(null, pair("EV", "EV"), [
            Object.assign(Object.assign({}, sdValue("ev_sn", "EV Charger SN", "Серійний номер зарядки", 9, 47, 107, "")), { prefix: "SN: " }),
            Object.assign(Object.assign({}, sdFlag("ev_enabled", "Enable charger", "Увімкнути зарядку", 126, 47, 24)), { compact: true }),
            ...["Plug and play", "Time of charge"].map((en, i) => (Object.assign(Object.assign({}, radio("sd_ev_mode", String(i), en, i ? "За розкладом" : "При під’єднанні", 197, 39 + i * 37, 119)), { demo: "0", font: i ? 3.48 : 2.98 }))),
            sdFlag("free", "Free work", "Вільно", 316, 53, 83, 2.49),
            label("Start-Time", "Початок", 6, 90, 54, "center", 14, 2.49), label("End-Time", "Кінець", 61, 90, 52, "center", 14, 2.49), sdHead("Charge", "Заряд", 114, 43, 90),
            ...[1, 2, 3, 4].flatMap((i, k) => {
                const y = 105 + 30 * k;
                return [...sdHours("ev", i, y), Object.assign(Object.assign({}, sdFlag("charge" + i, "Charge " + i, "Заряд " + i, 124, y, 24)), { compact: true })];
            }),
            Object.assign(Object.assign({}, sdFlag("solar", "Solar energy only (SOC>95%)", "Лише сонячна енергія (SOC>95%)", 166, 105, 230)), { demoOnly: true }),
            Object.assign(Object.assign({}, sdFlag("solar", "Solar energy only", "Лише сонячна енергія", 166, 105, 230)), { demoOnly: false }),
            sdFlag("stop", "Off grid EV Charge off", "Без мережі вимк.", 166, 135, 148, 2.79),
            sdValue("soc", "Off grid SOC", "SOC без мережі", 316, 135, 40, ">95%"),
            sdHead("Off grid", "Автон.", 357, 42, 133), sdHead("SOC", "SOC", 357, 42, 145),
            sdFlag("grid", "EV charger connected to Grid port", "Зарядка EV на порту Grid", 166, 165, 230),
            sdFlag("load", "EV charger connected to LD port", "Зарядка EV на порту LD", 166, 195, 230),
            sdValue("watts", "Max charge power", "Макс. потужність заряду", 9, 226, 64, "3000W"),
            label("Max charge power", "Макс. потужність заряду", 77, 226, 147, "start", 23, 2.94)
        ]),
        page(null, pair("TX", "TX"), [
            Object.assign(Object.assign({}, sdFlag("reset", "Reset Smart TX", "Скинути Smart TX", 10, 51, 256)), { h: 28 }),
            Object.assign(Object.assign({}, sdValue("channel", "Channel", "Канал", 10, 102, 124, "0", 28)), { prefix: pair("Channel: ", "Канал: ") })
        ])
    ]);
    const batt = settingsMenus[0].pages, work = settingsMenus[1].pages;
    batt[0].extended = [...batt[0].controls, Object.assign(Object.assign({}, radio("solar_only", "solar", "Solar supply only", "Лише сонце", 14, 188, 139)), { font: 3.05 })];
    const chk = (...a) => (Object.assign(Object.assign({}, toggle(...a)), { font: 2.94 }));
    batt[1].extended = [
        label("Start", "Пуск", 10, 46, 45), number("generator_start", "Gen Start", "Пуск GEN", 54, 42, 62),
        number("grid_start", "Grid Start", "Пуск від мережі", 123, 42, 62),
        chk("generator_force", "Gen Force", "Примус. пуск GEN", 194, 42, 153, 25),
        label("A", "А", 10, 76, 45), number("generator_charge_current", "Gen current", "Струм GEN", 54, 73, 62, "A"),
        number("grid_charge_current", "Grid current", "Струм мережі", 123, 73, 62, "A"),
        chk("generator_charge", "Gen Charge", "Заряд від GEN", 9, 104, 140, 25),
        chk("grid_charge", "Grid Charge", "Заряд від мережі", 151, 104, 196, 25),
        chk("generator_signal", "Gen Signal", "Сигнал GEN", 9, 135, 140, 25),
        chk("disable_tou_offgrid", "Disable TOU if grid off", "Без мережі вимк. TOU", 151, 135, 196, 25),
        chk("battery_grid_cut", "Batt @ grid cut", "АКБ без мережі", 9, 166, 140, 25),
        chk("grid_start_enabled", "Enable grid start value", "Поріг пуску мережі", 151, 166, 196, 25),
        label("Gen charge stop", "Стоп заряду GEN", 9, 197, 154, "center", 21, 3.15),
        label("Grid charge stop", "Стоп заряду мережі", 169, 197, 172, "center", 21, 3.15),
        number("gen_stop_pct", "Gen charge stop", "Стоп заряду GEN", 48, 221, 77, "%"),
        number("grid_stop_pct", "Grid charge stop", "Стоп заряду мережі", 218, 221, 77, "%")
    ];
    work[1].extended = [
        label("Charge", "Заряд", 7, 37, 84, "center", 21, 3.2),
        Object.assign(Object.assign({}, toggle("time_of_use", "Time Of Use", "Time Of Use", 133, 35, 197, 23)), { domain: ["switch", "select"] }),
        ...[["Grid", "Grid", 4, 31], ["Gen", "Gen", 36, 31], ["Sell", "Sell", 68, 31], ["Time", "Час", 100, 91],
            ["Power", "Вт", 193, 49], ["Batt", "АКБ", 244, 49], ["Gen", "Gen", 295, 49]].map(([en, uk, x, w]) => label(en, uk, x, 59, w, "center", 20, 3.03)),
        ...Array.from({ length: 6 }, (_, i) => {
            const n = i + 1, y = 82 + i * 30, pre = "tou_" + n + "_";
            return [
                toggle(pre + "grid_charge", "Grid " + n, "Мережа " + n, 5, y, 29),
                toggle(pre + "gen_charge", "Gen " + n, "Генератор " + n, 37, y, 29),
                toggle(pre + "sell", "Sell " + n, "Продаж " + n, 69, y, 29),
                time(pre + "start", "From " + n, "Початок " + n, 100, y, 45),
                Object.assign(Object.assign({}, time("tou_" + (n % 6 + 1) + "_start", "Until " + n, "Кінець " + n, 146, y, 45)), { alias: true }),
                number(pre + "power", "Power " + n, "Потужність " + n, 193, y, 49, "", 24),
                number(pre + "battery", "Batt " + n, "АКБ " + n, 244, y, 49, "%", 24),
                number(pre + "gen_pct", "Gen % " + n, "GEN % " + n, 295, y, 49, "%", 24)
            ].map(c => (Object.assign(Object.assign({}, c), { compact: true, font: 3.03 })));
        }).flat()
    ];
    window.SettingsLayouts = { battery: settingsMenus[0], work: settingsMenus[1], smart, grid, gen, basic, advanced, device };
})();
