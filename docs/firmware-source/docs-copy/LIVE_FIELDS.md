# Поля `/api/live` для карты и мобильной оболочки

`GET /api/live` возвращает три части:

```json
{
  "age_ms": 3200,
  "stale": false,
  "telemetry": { "pv": { ... }, "battery": { ... }, "grid": { ... }, "load": { ... }, "state": "normal" },
  "fields": { "pv_power": 1240.0, "battery_soc": 86, "grid_power": null }
}
```

- `telemetry` — снимок опроса в прежнем виде (вложенные группы, без изменений).
- `fields` — те же значения под плоскими именами, которые использует карта
  ТЕХНіКА (`deye-lcd-tehnika.js`) и профили `ha-solarman`
  (`deye_hybrid.yaml`, `deye_p3.yaml`). Имена взяты слагами из полей карты,
  поэтому кнопка «Авто» находит поля без правок самой карты.

Слой ничего не опрашивает заново: он только переименовывает уже прочитанный
снимок (`firmware/src/web/LiveFields.cpp`).

## Правило недостающих значений

Поле всегда есть в `fields`. Если регистр в этом снимке не прочитан, значение
`null`. Ноль вместо `null` не подставляется: карта показывает «нет данных».

## Таблица соответствия

| Поле `fields` | Источник в `telemetry` | Регистр | Единица |
|---|---|---|---|
| `pv_power` | сумма `pv.pv1_w` + `pv.pv2_w` + `pv.pv3_w` | 0x00BA–0x00BC (186–188) | Вт |
| `pv_energy_today` | `pv.today_kwh` | 0x006C (108) | кВт·ч |
| `pv_energy_total` | `pv.total_kwh` | 0x0060–0x0061 (96–97) | кВт·ч |
| `pv1_voltage` / `pv1_current` | `pv.pv1_v` / `pv.pv1_a` | 0x006D / 0x006E (109/110) | В / А |
| `pv2_voltage` / `pv2_current` | `pv.pv2_v` / `pv.pv2_a` | 0x006F / 0x0070 (111/112) | В / А |
| `pv3_voltage` / `pv3_current` | `pv.pv3_v` / `pv.pv3_a` | 0x0071 / 0x0072 (113/114) | В / А |
| `pv1_power` / `pv2_power` / `pv3_power` | `pv.pv1_w` / `pv.pv2_w` / `pv.pv3_w` | 0x00BA / 0x00BB / 0x00BC | Вт |
| `grid_power` | `grid.power_w` | 0x00A9 (169) | Вт |
| `grid_voltage` | `grid.voltage_v` | 0x0096 (150) | В |
| `grid_frequency` | `grid.freq_hz` | 0x004F (79) | Гц |
| `grid_energy_today` | `grid.import_today_kwh` или `grid.today_import_kwh` | 0x004C (76) | кВт·ч |
| `grid_connected` | `grid.relay` | 0x00C2 (194), бит 0 | да/нет |
| `grid_current` | не читается | — | А |
| `battery_power` | `battery.power_w` | 0x00BE (190) | Вт |
| `battery_soc` | `battery.soc` | 0x00B8 (184) | % |
| `battery_voltage` | `battery.voltage_v` | 0x00B7 (183) | В |
| `battery_current` | `battery.current_a` | 0x00BF (191) | А |
| `battery_temperature` | `battery.temperature_c` или `battery.temp_c` | 0x00B6 (182) | °C |
| `battery_state` | `battery.status` | 0x00BD (189) | текст |
| `load_power` | `load.power_w` | 0x00B2 (178) | Вт |
| `load_voltage` | `load.voltage_v` | 0x009C (156) | В |
| `load_energy_today` | `load.today_kwh` | 0x0054 (84) | кВт·ч |
| `load_current` | не читается | — | А |
| `generator_power` | `load.gen_w` | 0x00A6 (166) | Вт |
| `generator_voltage` / `generator_current` / `generator_energy_today` | не читаются | — | — |
| `inverter_status` | `state` | 0x003B (59) | текст |
| `serial_number` | `serial` | 0x0003–0x0007 | текст |

## Что реально заполнено на профиле AM3

Сейчас владелец использует профиль `deye_sg02lp1_family_candidate`
(семейная карта, только чтение). Он читает 59, 70–86, 96–97, 108–114, 150,
182 и 183–188. Поэтому на этой плате заполнены:

- `pv_power`, `pv1_power`–`pv3_power`, `pv1_voltage`–`pv3_voltage`,
  `pv1_current`–`pv3_current`, `pv_energy_today`, `pv_energy_total`;
- `battery_soc`, `battery_voltage`, `battery_temperature`;
- `grid_voltage`, `grid_energy_today`;
- `load_energy_today`;
- `inverter_status`, `serial_number`.

`grid_power`, `battery_power`, `load_power`, `grid_frequency`, `grid_current`,
`load_current`, напряжения и токи генератора остаются `null`: эти регистры
семейный профиль не опрашивает, пока их масштаб не подтверждён. См.
`docs/DEYE_REGISTER_COMPATIBILITY.md`.

## Пустой снимок

Пока опрос не дал ни одного успешного цикла, ответ такой:

```json
{ "age_ms": -1, "stale": true, "telemetry": null, "fields": null }
```

## Статус батареи и 0x00BD

Поле `battery.status_raw` отдаёт сырое слово регистра 0x00BD без
интерпретации. Текстовое `battery.status` (0=charge, 1=standby, 2=discharge)
оставлено предварительным и не изменено: в независимых картах 0x00BD также
описан как мощность PV4 (см. `docs/DEYE_MODEL_REGISTER_MATRIX.md`).
