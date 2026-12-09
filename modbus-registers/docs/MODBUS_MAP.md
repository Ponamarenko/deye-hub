# Detailed Modbus Map

| Address (Hex) | Address (Dec) | Firmware Name | App Field | Type | Scale | Unit | R/W | Category | Description |
|---|---|---|---|---|---|---|---|---|---|
| 0x0000 | 0 | device_type | - | U16 | 1 |  | R | Device Info | Тип устройства |
| 0x0003-0x0007 | 3-7 | serial | inverter_sn | 5xU16 ASCII | 1 |  | R | Device Info | Серийный номер (10 символов) |
| 0x003B | 59 | status | state | U16 (0..4) | 1 |  | R | Status | 0=Off, 1=On, 2=Fault, 3=Warning, 4=Standby |
| 0x00BD | 189 | battery_status | battery_state | U16 (0/1/2) | 1 |  | R | Status | 0=Standby, 1=Charge, 2=Discharge |
| 0x00C2 | 194 | grid_relay | grid_connected | Bit 0 | 1 |  | R | Status | Реле сети (0=отключено, 1=подключено) |
| 0x00F8 | 248 | tou_enabled | time_of_use | Bit 0 | 1 |  | R/W | Status | Time of Use включен |
| 0x0118 | 280 | grid_peak_shaving | grid_peak_shaving | U16 (0/1) | 1 |  | W | Status | Вкл. пиковое сглаживание (только запись) |
| 0x006D | 109 | pv1_v | pv1_voltage | U16 | 0.1 | V | R | PV | Напряжение PV1 |
| 0x006E | 110 | pv1_a | pv1_current | U16 | 0.1 | A | R | PV | Ток PV1 |
| 0x006F | 111 | pv2_v | pv2_voltage | U16 | 0.1 | V | R | PV | Напряжение PV2 |
| 0x0070 | 112 | pv2_a | pv2_current | U16 | 0.1 | A | R | PV | Ток PV2 |
| 0x00BA | 186 | pv1_w | pv1_power | U16 | 1 | W | R | PV | Мощность PV1 |
| 0x00BB | 187 | pv2_w | pv2_power | U16 | 1 | W | R | PV | Мощность PV2 |
| 0x006C | 108 | pv_today_kwh | pv_today | U16 | 0.1 | kWh | R | PV | Генерация за сегодня |
| 0x0060-0x0061 | 96-97 | pv_total_kwh | pv_total | U32 | 0.1 | kWh | R | PV | Общая генерация (hi<<16 \| lo) |
| 0x00B7 | 183 | battery_voltage_v | battery_voltage | U16 | 0.01 | V | R | Battery | Напряжение батареи |
| 0x00BF | 191 | battery_current_a | battery_current | U16 | 0.01 | A | R | Battery | Ток батареи (знак по battery_status) |
| 0x00BE | 190 | battery_power_w | battery_power | U16 | 1 | W | R | Battery | Мощность батареи (− заряд, + разряд) |
| 0x00B8 | 184 | battery_soc | soc | U16 | 1 | % | R | Battery | Заряд (State of Charge) |
| 0x00B6 | 182 | battery_temp_c | battery_temp | U16 | 0.1 | °C | R | Battery | Температура батареи: (raw-1000)*0.1 |
| 0x0046 | 70 | today_charge_kwh | battery_charge_today | U16 | 0.1 | kWh | R | Battery | Заряд за сегодня |
| 0x0047 | 71 | today_discharge_kwh | battery_discharge_today | U16 | 0.1 | kWh | R | Battery | Разряд за сегодня |
| 0x0048-0x0049 | 72-73 | total_charge_kwh | - | U32 | 0.1 | kWh | R | Battery | Общий заряд |
| 0x004A-0x004B | 74-75 | total_discharge_kwh | - | U32 | 0.1 | kWh | R | Battery | Общий разряд |
| 0x0096 | 150 | grid_voltage_v | grid_voltage | U16 | 0.1 | V | R | Grid | Напряжение сети |
| 0x004F | 79 | grid_freq_hz | grid_frequency | U16 | 0.01 | Hz | R | Grid | Частота сети |
| 0x00A9 | 169 | grid_power_w | grid_power | int16 | scale | W | R | Grid | Мощность сети (+ импорт, − экспорт) |
| 0x00AC | 172 | ct_power_w | grid_ct_power | int16 | scale | W | R | Grid | Мощность по CT датчику |
| 0x004C | 76 | today_import_kwh | grid_import_today | U16 | 0.1 | kWh | R | Grid | Импорт за сегодня |
| 0x004D | 77 | today_export_kwh | grid_export_today | U16 | 0.1 | kWh | R | Grid | Экспорт за сегодня |
| 0x004E-0x0050 | 78,80 | total_import_kwh | grid_import_total | U32 | 0.1 | kWh | R | Grid | Общий импорт |
| 0x0051-0x0052 | 81-82 | total_export_kwh | grid_export_total | U32 | 0.1 | kWh | R | Grid | Общий экспорт |
| 0x009C | 156 | load_voltage_v | load_voltage | U16 | 0.1 | V | R | Load | Напряжение нагрузки |
| 0x00AF | 175 | inverter_w | load_inverter_power | int16 | 1 | W | R | Load | Мощность от инвертора на нагрузку |
| 0x00B2 | 178 | load_power_w | load_power | int16 | scale | W | R | Load | Общая мощность нагрузки |
| 0x0054 | 84 | load_today_kwh | load_today | U16 | 0.1 | kWh | R | Load | Потребление за сегодня |
| 0x005A | 90 | dc_temp_c | temp_dc | U16 | 0.1 | °C | R | Temperature | Температура DC: (raw-1000)*0.1 |
| 0x005B | 91 | ac_temp_c | temp_ac | U16 | 0.1 | °C | R | Temperature | Температура AC: (raw-1000)*0.1 |
| 0x00A6 | 166 | gen_w | generator_power | U16 | 1 | W | R | Generator | Мощность генератора |
| 0x0065-0x0066 | 101-102 | alarm_mask | alarm | U32 | 1 | bitmask | R | Alarms | Маска алармов |
| 0x0067-0x006A | 103-106 | fault_mask | fault | U64 | 1 | bitmask | R | Alarms | Маска неисправностей |
| 0x00CE | 206 | zero_export_w | zero_export_power | U16 | 1 | W | R/W | Settings | Лимит нулевого экспорта (0..1000) |
| 0x00D2 | 210 | max_charge_a | battery_max_charging_current | U16 | 1 | A | R/W | Battery Settings | Макс. ток заряда (0..240) |
| 0x00D3 | 211 | max_discharge_a | battery_max_discharging_current | U16 | 1 | A | R/W | Battery Settings | Макс. ток разряда (0..240) |
| 0x00D9 | 217 | shutdown_soc | battery_shutdown | U16 | 1 | % | R/W | Battery Settings | SOC отключения (0..100) |
| 0x00DA | 218 | restart_soc | battery_restart | U16 | 1 | % | R/W | Battery Settings | SOC перезапуска (0..100) |
| 0x00DB | 219 | low_soc | battery_low | U16 | 1 | % | R/W | Battery Settings | SOC низкого заряда (0..100) |
| 0x00E5 | 229 | grid_charge_start_soc | grid_charge_start_soc | U16 | 1 | % | R/W | Battery Settings | SOC старта заряда от сети (0..100) |
| 0x00E6 | 230 | grid_charge_a | grid_charge_current | U16 | 1 | A | R/W | Battery Settings | Ток заряда от сети (0..240) |
| 0x00E7 | 231 | generator_charge | generator_charge | U16 (0/1) | 1 |  | R/W | Battery Settings | Заряд от генератора |
| 0x00E8 | 232 | grid_charge | grid_charge | U16 (0/1) | 1 |  | R/W | Battery Settings | Заряд от сети |
| 0x00F3 | 243 | energy_pattern | energy_pattern | U16 (0/1) | 1 |  | R/W | Work Mode | 0=Batt First, 1=Load First |
| 0x00F4 | 244 | work_mode | work_mode | U16 (0/1/2) | 1 |  | R/W | Work Mode | 0=Sell, 1=Load, 2=CT |
| 0x00F5 | 245 | max_sell_w | max_sell_power | U16 | 1 | W | R/W | Work Mode | Лимит продажи (0..30000) |
| 0x0125 | 293 | grid_peak_shaving_power | grid_peak_shaving_power | U16 | 1 | W | W | Work Mode | Лимит пикового сглаживания (0..30000) |
| 0x0118 | 280 | grid_peak_shaving | grid_peak_shaving | U16 (0/1) | 1 |  | W | Work Mode | Вкл. пиковое сглаживание (только запись) |