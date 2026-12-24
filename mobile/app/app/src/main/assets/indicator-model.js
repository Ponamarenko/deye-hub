/* Display metadata only. Keep catalogue IDs, original names, units and values intact. */
window.IndicatorModel = (() => {
    'use strict';
    const titles = Object.create(null);
    function add(id, full, short = full) {
        titles[id] = [full, short];
    }
    // A short caption is printed under the number. The picker, preferences, accessibility
    // description and single-tap details all use the unabridged label.
    for (const [id, full, short] of [
        ['device', 'Тип інвертора', 'Тип інвертора'],
        ['device_modbus_address', 'Адреса пристрою Modbus', 'Адреса Modbus'],
        ['device_protocol_version', 'Версія протоколу', 'Версія прот.'],
        ['device_serial_number', 'Серійний номер інвертора', '№ інвертора'],
        ['device_rated_phase', 'Номінальна фазність інвертора', 'Фазність'],
        ['device_phases', 'Кількість фаз', 'К-сть фаз'],
        ['device_chip_type', 'Тип мікроконтролера', 'Тип контролера'],
        ['device_control_board_firmware_version', 'Версія прошивки плати керування', 'ПЗ керування'],
        ['device_communication_board_firmware_version', 'Версія прошивки плати зв’язку', 'ПЗ зв’язку'],
        ['device_rated_power', 'Номінальна потужність інвертора', 'Номінал'],
        ['device_mppts', 'Кількість трекерів MPPT', 'К-сть MPPT'],
        ['device_mcu_board_version', 'Версія плати мікроконтролера (MCU)', 'Плата MCU'],
        ['device_afci_version', 'Версія захисту від дугового пробою (AFCI)', 'Версія AFCI'],
        ['device_mcu_version', 'Версія мікроконтролера (MCU)', 'Версія MCU'],
        ['device_self_check', 'Самоперевірка інвертора', 'Самоперевірка'],
        ['device_state', 'Стан інвертора', 'Стан інвертора'],
        ['device_alarm', 'Попередження інвертора', 'Попер. інв.'],
        ['device_fault', 'Помилка інвертора', 'Помилка інв.'],
        ['device_relay', 'Стан реле інвертора', 'Реле інв.'],
        ['generator_binary', 'Стан генератора', 'Стан ген.'],
        ['grid_binary', 'Наявність мережі', 'Стан мережі'],
        ['generator_power', 'Потужність генератора', 'Генератор'],
        ['generator_voltage', 'Напруга генератора', 'Напруга ген.'],
        ['generator_frequency', 'Частота генератора', 'Частота ген.'],
        ['internal_power', 'Сумарна потужність за внутрішніми датчиками струму (CT)', 'Внутр. CT · P'],
        ['external_power', 'Сумарна потужність за зовнішніми датчиками струму (CT)', 'Зовн. CT · P'],
        ['grid_power_factor', 'Коефіцієнт потужності мережі', 'Коеф. потуж.'],
        ['grid_voltage', 'Напруга мережі', 'Напруга мер.'],
        ['grid_current', 'Струм мережі'],
        ['grid_power', 'Потужність мережі', 'Мережа'],
        ['grid_frequency', 'Частота мережі', 'Частота мер.'],
        ['load_frequency', 'Частота на навантаженні', 'Частота нав.'],
        ['load_voltage', 'Напруга навантаження', 'Напруга нав.'],
        ['load_current', 'Струм навантаження', 'Струм нав.'],
        ['load_power', 'Потужність навантаження', 'Навантаження'],
        ['output_frequency', 'Вихідна частота інвертора', 'Частота вих.'],
        ['output_voltage', 'Вихідна напруга інвертора', 'Напруга вих.'],
        ['output_current', 'Вихідний струм інвертора', 'Струм вих.'],
        ['power', 'Вихідна потужність інвертора', 'Потуж. вих.'],
        ['power_losses', 'Втрати потужності', 'Втрати потуж.'],
        ['load_consumption_power', 'Потужність споживання', 'Споживання'],
        ['load_ups_power', 'Потужність навантаження виходу ДБЖ', 'Вихід ДБЖ'],
        ['pv_power', 'Сумарна потужність сонячних панелей (PV)', 'Потужність PV'],
        ['temperature', 'Температура радіатора', 'Темп. радіатора'],
        ['ac_temperature', 'Температура радіатора', 'Темп. радіатора'],
        ['dc_temperature', 'Температура кола постійного струму (DC)', 'Темп. DC'],
        ['battery_temperature', 'Температура акумулятора', 'Темп. АКБ'],
        ['battery', 'Рівень заряду акумулятора (SOC)', 'Заряд АКБ'],
        ['battery_state', 'Стан акумулятора', 'Стан АКБ'],
        ['battery_voltage', 'Напруга акумулятора', 'Напруга АКБ'],
        ['battery_current', 'Струм акумулятора', 'Струм АКБ'],
        ['battery_power', 'Потужність акумулятора', 'Потужн. АКБ'],
        ['battery_capacity', 'Енергоємність акумулятора', 'Енергоєм. АКБ'],
        ['battery_soh', 'Технічний стан акумулятора (SOH)', 'Стан АКБ · SOH'],
        ['battery_corrected_capacity', 'Скоригована ємність акумулятора', 'Скор. ємн. АКБ'],
        ['battery_bms_charging_voltage', 'Напруга заряду за даними BMS', 'BMS · U зар.'],
        ['battery_bms_discharging_voltage', 'Напруга розряду за даними BMS', 'BMS · U розр.'],
        ['battery_bms_charging_current', 'Ліміт струму заряду за даними BMS', 'BMS · I зар.'],
        ['battery_bms_discharging_current', 'Ліміт струму розряду за даними BMS', 'BMS · I розр.'],
        ['battery_bms_soc', 'Рівень заряду АКБ за даними BMS (SOC)', 'Заряд за BMS'],
        ['battery_bms_voltage', 'Напруга АКБ за даними BMS', 'Напруга BMS'],
        ['battery_bms_current', 'Струм АКБ за даними BMS', 'Струм BMS'],
        ['battery_bms_max_charging_current', 'Максимальний струм заряду за даними BMS', 'Макс. зар. BMS'],
        ['battery_bms_max_discharging_current', 'Максимальний струм розряду за даними BMS', 'Макс. розр. BMS'],
        ['battery_bms_other_symbol', 'Додатковий код BMS', 'Код BMS'],
        ['battery_alarm_binary', 'Попередження акумулятора', 'Попер. АКБ'],
        ['battery_fault_binary', 'Помилка акумулятора', 'Помилка АКБ']
    ])
        add(id + '_sensor', full, short);
    for (const row of [
        ['date_time_datetime', 'Дата й час інвертора', 'Дата й час'],
        ['self_check_time_number', 'Тривалість самоперевірки', 'Час перевірки'],
        ['battery_control_mode_select', 'Спосіб керування акумулятором', 'Керування АКБ'],
        ['battery_operation_mode_select', 'Режим роботи акумулятора', 'Режим АКБ'],
        ['battery_capacity_number', 'Задана ємність акумулятора', 'Ємність АКБ'],
        ['battery_equalization_number', 'Напруга вирівнювального заряду АКБ', 'Вирівнювання'],
        ['battery_absorption_number', 'Напруга абсорбції АКБ', 'Абсорбція'],
        ['battery_float_number', 'Напруга підтримувального заряду АКБ', 'Підтримка АКБ'],
        ['battery_empty_number', 'Напруга повністю розрядженої АКБ', 'Розрядж. АКБ'],
        ['battery_equalization_cycle_number', 'Інтервал між вирівнювальними зарядами', 'Інтервал вир.'],
        ['battery_equalization_time_number', 'Тривалість вирівнювального заряду', 'Час вирівн.'],
        ['battery_temperature_compensation_number', 'Температурна компенсація напруги АКБ', 'Термокомп.'],
        ['battery_max_charging_current_number', 'Максимальний струм заряду АКБ', 'Макс. I заряду'],
        ['battery_max_discharging_current_number', 'Максимальний струм розряду АКБ', 'Макс. I розр.'],
        ['battery_wake_up_switch', 'Пробудження акумулятора', 'Пробудж. АКБ'],
        ['battery_resistance_number', 'Опір акумулятора', 'Опір АКБ'],
        ['battery_charging_efficiency_number', 'Ефективність заряджання АКБ', 'ККД заряду'],
        ['battery_shutdown_soc_number', 'Рівень заряду АКБ для вимкнення', 'Вимк. · заряд'],
        ['battery_restart_soc_number', 'Рівень заряду АКБ для перезапуску', 'Пуск · заряд'],
        ['battery_low_soc_number', 'Поріг низького заряду АКБ', 'Низький заряд'],
        ['battery_shutdown_voltage_number', 'Напруга АКБ для вимкнення', 'Вимк. · напруга'],
        ['battery_restart_voltage_number', 'Напруга АКБ для перезапуску', 'Пуск · напруга'],
        ['battery_low_voltage_number', 'Поріг низької напруги АКБ', 'Низька напруга'],
        ['generator_operating_time_number', 'Час роботи генератора', 'Час роботи ген.'],
        ['generator_cooling_time_number', 'Час охолодження генератора', 'Охолодж. ген.'],
        ['generator_switch', 'Увімкнення генератора', 'Увімк. ген.'],
        ['generator_force_switch', 'Примусовий запуск генератора', 'Примус. пуск'],
        ['io_mode_select', 'Режим порту генератора (GEN)', 'Режим GEN'],
        ['smartload_off_voltage_number', 'Напруга АКБ для вимкнення керованого навантаження (Smart Load)', 'Вимк. нав. · U'],
        ['smartload_on_voltage_number', 'Напруга АКБ для ввімкнення керованого навантаження (Smart Load)', 'Увімк. нав. · U'],
        ['smartload_off_number', 'Рівень заряду АКБ для вимкнення керованого навантаження (Smart Load)', 'Вимк. нав. · %'],
        ['smartload_on_number', 'Рівень заряду АКБ для ввімкнення керованого навантаження (Smart Load)', 'Увімк. нав. · %'],
        ['generator_min_pv_power_number', 'Мінімальна потужність панелей (PV) для генератора', 'Мін. PV · ген.'],
        ['charging_signal_select', 'Джерело сигналу заряджання', 'Сигнал заряду'],
        ['grid_voltage_select', 'Номінальна напруга мережі', 'Ном. напруга'],
        ['grid_frequency_select', 'Номінальна частота мережі', 'Ном. частота'],
        ['energy_pattern_select', 'Пріоритет використання енергії', 'Пріоритет'],
        ['work_mode_select', 'Режим роботи інвертора', 'Режим роботи'],
        ['zero_export_power_number', 'Задана потужність у режимі нульового експорту', 'Нуль експорту'],
        ['export_surplus_power_number', 'Ліміт потужності експорту надлишку', 'Ліміт експ.'],
        ['export_surplus_switch', 'Експорт надлишкової енергії', 'Експ. надл.'],
        ['pv_power_number', 'Ліміт потужності сонячних панелей (PV)', 'Ліміт PV'],
        ['time_of_use_select', 'Дні роботи за розкладом (TOU)', 'Розклад TOU'],
        ['microinverter_export_cut_off_switch', 'Блокування експорту з мікроінвертора', 'Блок. експ. МІ'],
        ['generator_peak_shaving_switch', 'Обмеження пікового навантаження на генератор', 'Піки ген.'],
        ['grid_peak_shaving_switch', 'Обмеження пікового навантаження на мережу', 'Піки мережі'],
        ['generator_on_grid_switch', 'Робота генератора за наявності мережі', 'Ген. з мережею'],
        ['off_grid_switch', 'Автономний режим', 'Автономно'],
        ['grid_reconnection_time_number', 'Затримка повторного підключення до мережі', 'Час повтору'],
        ['grid_voltage_protection_high_number', 'Верхній поріг захисту за напругою мережі', 'Макс. U мер.'],
        ['grid_voltage_protection_low_number', 'Нижній поріг захисту за напругою мережі', 'Мін. U мер.'],
        ['grid_frequency_protection_high_number', 'Верхній поріг захисту за частотою мережі', 'Макс. частота'],
        ['grid_frequency_protection_low_number', 'Нижній поріг захисту за частотою мережі', 'Мін. частота'],
        ['generator_grid_side_switch', 'Генератор на вході мережі', 'Ген. на вході'],
        ['generator_peak_shaving_number', 'Ліміт пікової потужності генератора', 'Ліміт піку ген.'],
        ['grid_peak_shaving_number', 'Ліміт пікової потужності мережі', 'Ліміт піку мер.'],
        ['meter_switch', 'Використання лічильника', 'Лічильник'],
        ['ac_coupling_select', 'Підключення за змінним струмом (AC Coupling)', 'Зв’язок за AC'],
        ['export_asymmetry_switch', 'Асиметричний експорт за фазами', 'Асим. експ.'],
        ['mppt_multi_point_scanning_switch', 'Багатоточкове сканування MPPT', 'Пошук MPPT'],
        ['grid_max_export_power_number', 'Максимальна потужність експорту в мережу', 'Макс. експорт'],
        ['grid_max_import_power_number', 'Максимальна потужність імпорту з мережі', 'Макс. імпорт'],
        ['battery_bms_type_select', 'Протокол зв’язку з BMS', 'Протокол BMS']
    ])
        add(...row);
    for (const [id, source, abbr] of [['grid', 'мережі', 'мер.'], ['generator', 'генератора', 'ген.']]) {
        const p = 'battery_' + id + '_charging';
        add(p + '_start_voltage_number', 'Напруга АКБ для початку заряду від ' + source, 'Старт U · ' + abbr);
        add(p + '_start_number', 'Рівень заряду АКБ для початку заряду від ' + source, 'Старт % · ' + abbr);
        add(p + '_current_number', 'Струм заряду АКБ від ' + source, 'Струм від ' + abbr);
        add(p + '_switch', 'Заряджання АКБ від ' + source, 'Заряд від ' + abbr);
    }
    for (const [id, full, abbr] of [
        ['energy', 'Енергія', 'Енергія'], ['energy_import', 'Імпорт із мережі', 'Імпорт'],
        ['energy_export', 'Експорт у мережу', 'Експорт'], ['battery_charge', 'Енергія заряду АКБ', 'Заряд'],
        ['battery_discharge', 'Енергія розряду АКБ', 'Розряд'], ['load_consumption', 'Споживання', 'Спожив.'],
        ['losses', 'Втрати енергії', 'Втрати'], ['production', 'Сонячна генерація', 'Генерація'],
        ['battery_life_cycles', 'Кількість циклів АКБ', 'Цикли'], ['generator', 'Енергія генератора', 'Ген.']
    ]) {
        const gen = id === 'generator';
        add(gen ? 'generator_energy_today_sensor' : 'today_' + id + '_sensor', full + ' за день', abbr + ' за день');
        add(gen ? 'generator_energy_sensor' : 'total_' + id + '_sensor', full + ' за весь час', abbr + ' загалом');
    }
    const metrics = { voltage: ['Напруга', 'U'], current: ['Струм', 'I'], power: ['Потужність', 'P'] };
    for (const [kind, [metric, symbol]] of Object.entries(metrics)) {
        for (let n = 1; n <= 8; n++)
            add('pv' + n + '_' + kind + '_sensor', metric + ' сонячного входу PV' + n, metric + ' PV' + n);
        for (let n = 1; n <= 3; n++) {
            for (const [source, full, abbr] of [
                ['grid', 'мережі', 'Мережа'], ['generator', 'генератора', 'Ген.'], ['output', 'виходу інвертора', 'Вихід'],
                ['load', 'навантаження', 'Навант.'], ['load_ups', 'на виході ДБЖ', 'ДБЖ'], ['load_consumption', 'споживання', 'Спожив.']
            ])
                add(source + '_l' + n + '_' + kind + '_sensor', metric + ' ' + full + ' L' + n, abbr + ' L' + n + ' · ' + symbol);
            for (const [type, adj, abbr] of [['internal', 'внутрішнім', 'Внутр.'], ['external', 'зовнішнім', 'Зовн.']]) {
                add(type + '_ct' + n + '_' + kind + '_sensor', metric + ' за ' + adj + ' датчиком струму CT' + n, abbr + ' CT' + n + ' · ' + symbol);
            }
        }
    }
    for (let n = 1; n <= 6; n++) {
        for (const [field, full, abbr] of [
            ['time_time', 'Час', 'час'], ['power_number', 'Потужність', 'потуж.'], ['voltage_number', 'Напруга АКБ', 'напруга'],
            ['soc_number', 'Цільовий заряд АКБ (SOC)', 'заряд'], ['charging_select', 'Джерело заряджання', 'джерело']
        ])
            add('program_' + n + '_' + field, 'Період ' + n + ' (TOU) · ' + full, 'TOU ' + n + ' · ' + abbr);
    }
    const packFields = [
        ['serial_number', 'Серійний номер', 'сер. №'], ['voltage', 'Напруга', 'напруга'], ['current', 'Струм', 'струм'],
        ['max_cell_temperature', 'Найвища температура комірки', 'макс. t°'],
        ['min_cell_temperature', 'Найнижча температура комірки', 'мін. t°'],
        ['mos_temperature', 'Температура транзисторів MOS', 't° MOS'], ['temperature', 'Температура', 'темп.'],
        ['', 'Рівень заряду (SOC)', 'заряд'], ['soh', 'Технічний стан (SOH)', 'SOH'], ['capacity', 'Ємність', 'ємність'],
        ['imbalance', 'Різниця напруг комірок', 'ΔU'],
        ['max_cell_voltage', 'Найвища напруга комірки', 'макс. U'], ['min_cell_voltage', 'Найнижча напруга комірки', 'мін. U'],
        ['cycles', 'Кількість циклів', 'цикли'], ['mos', 'Стан транзисторів MOS', 'стан MOS'],
        ['alarm_binary', 'Попередження', 'попер.'], ['fault_binary', 'Помилка', 'помилка'],
        ['software_version', 'Версія програмного забезпечення', 'версія ПЗ'], ['hardware_version', 'Апаратна версія', 'апар. вер.']
    ];
    for (let n = 1; n <= 20; n++) {
        for (const [suffix, full, abbr] of packFields) {
            const prefix = 'АКБ ' + n + ' · ';
            add('battery_' + n + (suffix ? '_' + suffix : '') + '_sensor', prefix + full, prefix + abbr);
        }
    }
    function title(item, short = false) {
        var _a, _b;
        if (item.id === 'load_l1_current_sensor' && ((_a = item.name) === null || _a === void 0 ? void 0 : _a.includes('off-grid'))) {
            return short ? 'Без мер. L1 · I' : 'Струм виходу L1 за відсутності мережі';
        }
        if (item.id === '_switch' || item.id === '_binary_sensor') {
            const reg = (item.registers || []).join(', ');
            // Unnamed catalogue entries have no verified semantic label.
            return (short ? 'Рег. ' : 'Регістр ') + (reg || '—');
        }
        return ((_b = titles[item.id]) === null || _b === void 0 ? void 0 : _b[Number(short)]) || '';
    }
    // Translate only the displayed values of known enumerations. Inverter strings,
    // firmware identifiers, diagnostic codes and the inputs to the decoder stay raw.
    const terms = {
        Unknown: 'Невідомо', 'String Inverter': 'Стрінговий інвертор', 'Single-Phase Hybrid Inverter': 'Однофазний гібридний інвертор',
        Microinverter: 'Мікроінвертор', 'LV 3-Phase Hybrid Inverter': 'Трифазний гібридний інвертор LV',
        'HV 3-Phase Hybrid Inverter': 'Трифазний гібридний інвертор HV', 'HV 3-Phase Inverter 6-15kw': 'Трифазний інвертор HV 6–15 кВт',
        'HV 3-Phase Inverter 20-50kw': 'Трифазний інвертор HV 20–50 кВт', 'Off-Grid Inverter': 'Автономний інвертор',
        'Energy Storage System': 'Система накопичення енергії', 'Single-Phase': 'Однофазний', 'Three-Phase': 'Трифазний',
        'Single-Phase Storage': 'Однофазний накопичувач', Standby: 'Очікування', 'Self-test': 'Самоперевірка',
        Normal: 'Норма', Alarm: 'Попередження', Fault: 'Помилка', Problem: 'Несправність',
        'Fan failure': 'Несправність вентилятора', 'Grid phase failure': 'Помилка фази мережі',
        'Meter communication failure': 'Помилка зв’язку з лічильником', 'Battery loss': 'Немає зв’язку з АКБ',
        'Parallel communication quality': 'Якість зв’язку між інверторами', 'DC/DC Soft Start failure': 'Помилка плавного пуску DC/DC',
        'Auxiliary power supply failure': 'Помилка допоміжного живлення', 'Working mode changed': 'Режим роботи змінено',
        'AC Over-current failure': 'Перевищення струму AC', 'Tz_Integ_Fault failure': 'Помилка Tz_Integ_Fault',
        'DC Over-current failure': 'Перевищення струму DC', 'AC current leakage failure': 'Витік струму AC',
        'Temperature is too high': 'Зависока температура',
        'Lead-Battery, four-stage charging method': 'Свинцева АКБ, чотири етапи заряду', Lithium: 'Літієва АКБ',
        Voltage: 'За напругою', Capacity: 'За зарядом', 'No Battery': 'Без АКБ', Generator: 'Генератор',
        SmartLoad: 'Кероване навантаження (Smart Load)', Grid: 'Мережа', Load: 'Навантаження', Both: 'Обидва джерела',
        'Battery First': 'Пріоритет АКБ', 'Load First': 'Пріоритет навантаження', 'Export First': 'Пріоритет експорту',
        'Selling First': 'Пріоритет продажу', 'Zero Export To Load': 'Нульовий експорт до навантаження',
        'Zero Export To CT': 'Нульовий експорт за CT', Disabled: 'Вимкнено', Enabled: 'Увімкнено',
        '50 Hz': '50 Гц', '60 Hz': '60 Гц', Inverter: 'Інвертор', Off: 'Вимкнено', 'Inverter-Grid': 'Інвертор і мережа',
        'Inverter-Gen': 'Інвертор і генератор', 'Grid-Generator': 'Мережа й генератор',
        'Inv-Grid-Gen': 'Інвертор, мережа й генератор', 'Power Supply': 'Живлення',
        Weekdays: 'Будні', Weekend: 'Вихідні', Week: 'Увесь тиждень'
    };
    for (const [day, name, omit] of [
        ['Monday', 'Понеділок', 'понеділка'], ['Tuesday', 'Вівторок', 'вівторка'], ['Wednesday', 'Середа', 'середи'],
        ['Thursday', 'Четвер', 'четверга'], ['Friday', 'П’ятниця', 'п’ятниці'], ['Saturday', 'Субота', 'суботи'], ['Sunday', 'Неділя', 'неділі']
    ]) {
        terms[day] = name;
        terms['Week -' + day] = 'Усі дні, крім ' + omit;
    }
    function textValue(id, v) {
        if (Array.isArray(v))
            return v.map(x => textValue(id, x)).join(' · ');
        if (typeof v !== 'string')
            return v;
        if (id === 'grid_voltage_select')
            return v.replace(/^LN:(\d+)VAC LL:(\d+)VAC$/, 'Фазна $1 В, лінійна $2 В');
        if (!/^(?:device(?:_rated_phase|_state|_alarm|_fault|_self_check|_relay)?_sensor|(?:battery_control_mode|battery_operation_mode|io_mode|charging_signal|energy_pattern|work_mode|time_of_use|program_[1-6]_charging|grid_frequency|ac_coupling)_select)$/.test(id))
            return v;
        return Object.prototype.hasOwnProperty.call(terms, v) ? terms[v] : v;
    }
    const positive = v => Number.isFinite(v) && v > 0;
    // All power samples and nominal ratings are compared in W. Scale endpoints
    // are display references, never protection thresholds or inferred readings.
    function spec(item, ctx = {}) {
        var _a;
        if (!item || item.selectable === false)
            return null;
        const { id, unit } = item;
        if (unit === '%' || id === 'battery_sensor')
            return { kind: 'percent', span: 100, unit: '%' };
        if (unit === '°C')
            return { kind: 'temperature', span: id.startsWith('battery_') ? 60 : 90, unit };
        if (!/^(W|kW|V|A|Hz)$/.test(unit))
            return null;
        const read = ctx.read || (() => null);
        const ac = /^(grid|load|generator|output|load_ups|load_consumption)_(?:l[1-3]_)?(voltage|frequency|current)_sensor$/.test(id);
        const ct = /^(?:internal|external)_ct[1-3]_(?:power|current)_sensor$/.test(id);
        const phase = ct || /_l[123]_/.test(id);
        const watts = phase ? ctx.phaseWatts : ctx.watts;
        const signed = /^(?:grid_|battery_|internal_|external_)/.test(id);
        if (unit === 'W' || unit === 'kW') {
            const power = /^(?:(?:grid|load|load_ups|load_consumption|generator|output|battery|internal|external|pv[1-8]?)_(?:l[1-3]_)?)?power_sensor$/.test(id);
            if (!(power || ct || id === 'power_losses_sensor') || !positive(watts))
                return null;
            return { kind: 'power', signed, phase, span: watts, unit: 'W', factor: unit === 'kW' ? 1000 : 1 };
        }
        if (unit === 'Hz' && ac) {
            const center = read('grid_frequency_select') === '60 Hz' ? 60 : 50;
            return { kind: 'frequency', center, span: 2, unit };
        }
        if (ac || ct) {
            const ln = String(read('grid_voltage_select') || '').match(/^LN:(100|120|133|220|230|240)VAC\b/);
            const center = ln ? Number(ln[1]) : 230;
            if (unit === 'V' && /^grid_(?:l[1-3]_)?voltage_sensor$/.test(id)) {
                // Never infer the nominal voltage from a live reading (including a sag or zero).
                return { kind: 'gridVoltage', min: 150, span: 150, nominal: center, unit };
            }
            if (unit === 'V' && ac)
                return { kind: 'voltage', center, span: 40, unit };
            // The reference is the current equivalent of rated power, never a CT limit.
            if (unit === 'A' && positive(ctx.phaseWatts)) {
                return { kind: 'acCurrent', signed, span: ctx.phaseWatts / center, unit, volts: center };
            }
        }
        if (unit === 'A') {
            if (/^battery_(?:max_charging|max_discharging|generator_charging|grid_charging)_current_number$/.test(id)
                && ((_a = item.range) === null || _a === void 0 ? void 0 : _a.min) === 0 && positive(item.range.max)) {
                // Only these four settings have 1:1 raw units in all supported profiles.
                return { kind: 'settingCurrent', span: item.range.max, unit };
            }
            if (id === 'battery_current_sensor' || id === 'battery_bms_current_sensor') {
                const prefix = id === 'battery_current_sensor' ? 'battery_max_' : 'battery_bms_';
                const suffix = id === 'battery_current_sensor' ? '_current_number' : '_current_sensor';
                const neg = read(prefix + 'charging' + suffix), span = read(prefix + 'discharging' + suffix);
                if (positive(neg) && positive(span))
                    return { kind: 'batteryCurrent', signed: true, neg, span, unit };
            }
        }
        return null;
    }
    function geometry(s, value) {
        if (!s || !Number.isFinite(value))
            return null;
        if (s.kind === 'gridVoltage') {
            const fraction = v => (v - s.min) / s.span;
            const level = Math.max(0, Math.min(1, fraction(value)));
            const mark = fraction(s.nominal);
            return { level, left: 0, width: level * 100, marker: mark >= 0 && mark <= 1 ? mark * 100 : null,
                state: value === 0 ? 'zero' : value < s.min ? 'below' : value > s.min + s.span ? 'above' : 'in' };
        }
        const centered = !!s.signed || s.center !== undefined;
        const offset = s.center !== undefined ? (value === 0 ? 0 : value - s.center) : value * (s.factor || 1);
        const span = offset < 0 && s.neg ? s.neg : s.span;
        const level = Math.min(1, (s.kind === 'temperature' || s.kind === 'percent' ? Math.max(0, offset) : Math.abs(offset)) / span);
        const length = level * (centered ? 50 : 100);
        // Use a small visible mark for a real non-zero reading. A zero has no fill.
        const width = length ? Math.max(2, length) : 0;
        return { level, width, left: centered ? (offset < 0 ? 50 - width : 50) : 0, positive: offset > 0 };
    }
    const unitUk = { d: 'дн.', 'mV/*C': 'мВ/°C', 'mΩ': 'мОм', V: 'В', A: 'А', W: 'Вт', kW: 'кВт', kWh: 'кВт·год', Hz: 'Гц', Ah: 'А·год', s: 'с', min: 'хв', h: 'год' };
    function describe(s, item, uk) {
        const tr = (a, b) => uk ? a : b;
        if (!s && /^battery_(?:bms_)?current_sensor$/.test(item.id)) {
            return tr('Для шкали потрібні актуальні ліміти струму заряду й розряду.', 'The scale needs recent readings of both charge and discharge limits.');
        }
        if (!s)
            return tr('Для цього показника немає визначеного діапазону шкали.', 'No scale range is available for this reading.');
        const num = new Intl.NumberFormat(uk ? 'uk-UA' : 'en-US', { maximumFractionDigits: 2, useGrouping: false });
        const value = (n, u = s.unit) => num.format(n) + ' ' + (uk ? unitUk[u] || u : u);
        const amount = n => s.kind === 'power' && n >= 1000 ? value(n / 1000, 'kW') : value(n);
        const lines = [];
        if (s.kind === 'gridVoltage') {
            const max = s.min + s.span;
            const range = value(s.min) + ' – ' + value(max) + '. ';
            const mark = s.nominal >= s.min && s.nominal <= max;
            return range + (mark ? tr('Риска — ', 'Marker at ') + value(s.nominal) + '. ' :
                tr('Номінал поза шкалою. ', 'Nominal voltage outside scale. ')) +
                tr('Стрілка означає вихід за межі шкали. При 0 В смуга порожня. Прочерк — немає даних.', 'An arrow means the reading is outside the scale. At 0 V the bar is empty. A dash means no data.');
        }
        if (s.center !== undefined) {
            return tr('Центр шкали — ', 'Scale center is ') + value(s.center) + ' (±' + value(s.span) + ').';
        }
        if (s.signed) {
            if (item.id.startsWith('battery_'))
                lines.push(tr('Ліворуч — заряд, праворуч — розряд.', 'Charging to the left, discharging to the right.'));
            else if (item.id.startsWith('grid_') && s.kind === 'power')
                lines.push(tr('Ліворуч — у мережу, праворуч — з мережі.', 'Export to the left, import to the right.'));
            else
                lines.push(tr('Ліворуч — від’ємні значення, праворуч — додатні.', 'Negative values to the left, positive to the right.'));
        }
        const from = s.signed ? '−' + amount(s.neg || s.span) : '0';
        lines.push(tr('Шкала від ', 'Scale from ') + from + tr(' до ', ' to ') + amount(s.span) + '.');
        if (s.kind === 'power')
            lines.push(s.phase ? tr('Орієнтир — номінальна потужність на одну фазу.', 'Based on rated power per phase.') :
                tr('Орієнтир — номінальна потужність інвертора або групи.', 'Based on the rated power of the inverter or group.'));
        if (s.kind === 'acCurrent')
            lines.push(tr('Орієнтир — струм за номінальної потужності фази й напруги ', 'Reference based on rated power per phase at ') + value(s.volts, 'V') + '.');
        if (s.kind === 'settingCurrent')
            lines.push(tr('Межі налаштування за профілем.', 'Setting range for this profile.'));
        if (s.kind === 'batteryCurrent')
            lines.push(tr('Межі відповідають зчитаним лімітам заряду й розряду.', 'Based on the reported charge and discharge limits.'));
        return lines.join(' ');
    }
    return { title, textValue, unitUk, spec, geometry, describe };
})();
