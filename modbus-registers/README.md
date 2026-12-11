# Deye / Sunsynk Modbus Register Map

**Complete Modbus register map** for Deye (Sunsynk) hybrid inverters, extracted from:
- `deye-hub/firmware/src/protocol/DeyeProtocol.cpp` — readable registers (FC 0x03)
- `deye-hub/firmware/src/protocol/WriteGuard.cpp` — writable registers (FC 0x10 whitelist)
- Android app `ua.tehnika.monitor` (ТЕХНІКА) — logical field names mapping

## 📋 Quick Stats
- **Total registers**: 55
- **Read-only (FC 0x03)**: 39
- **Writable (FC 0x10)**: 16 (R/W 14, W-only 2)
- **Protocol**: Modbus TCP (port 8899/502) / SolarMan V5
- **Unit ID**: 1 (default)
- **Byte order**: Big-endian
- **Word order (U32/U64)**: Low-word first (register N = low, N+1 = high)

## 📁 Repository Structure
```
.
├── data/
│   ├── registers.json          # Full register list (machine-readable)
│   ├── registers.csv           # Same as CSV
│   ├── app_field_mapping.json  # Android app field -> Modbus address
│   ├── register-profiles.json  # Model profile seeds and evidence classes
│   ├── entity_catalog.json     # Logical entities of the ТЕХНІКА app, all variants
│   ├── entity_catalog.csv      # Same, flat table (1447 rows)
│   └── profiles/               # Per-variant CSV exports p1-0..p3-1
├── docs/
│   ├── MODBUS_MAP.md           # Human-readable table
│   ├── SCALING.md              # Scaling formulas
│   ├── PROTOCOLS.md            # SolarMan V5 / Modbus TCP details
│   └── ENTITY_CATALOG.md       # ТЕХНІКА entity catalog reference
├── scripts/
│   ├── parse_telemetry.py      # Python example parser
│   ├── write_setting.py        # Python example writer
│   └── extract_entity_catalog.js  # Builds entity_catalog.json/.csv
└── README.md
```

## 📦 Firmware Read Blocks

The firmware reads registers in blocks (FC 0x03). Fast blocks every cycle, slow blocks about once a minute.

| Block | Start | Count | Registers (Hex) | Type |
|---|---|---|---|---|
| Status | 0x003B | 1 | 0x003B | fast |
| Grid voltage | 0x0096 | 16 | 0x0096-0x00A5 | fast |
| Gen / power | 0x00A6 | 16 | 0x00A6-0x00B5 | fast |
| Battery temp | 0x00B6 | 16 | 0x00B6-0x00C5 | fast |
| Energy | 0x0046 | 15 | 0x0046-0x0054 | slow |
| Temperatures | 0x005A | 2 | 0x005A-0x005B | slow |
| PV total | 0x0060 | 2 | 0x0060-0x0061 | slow |
| Alarm / PV | 0x0065 | 12 | 0x0065-0x0070 | slow |
| Settings | 0x00CE | 43 | 0x00CE-0x00F8 | on demand |
| Peak shaving | 0x0118, 0x0125 | 1 each | 0x0118, 0x0125 | on demand |

## 📊 Register Table

| Address (Hex) | Address (Dec) | Firmware Name | App Field | Type | Scale | Unit | R/W | Category | Description |
|---|---|---|---|---|---|---|---|---|---|
| 0x0000 | 0 | device_type | - | U16 | 1 |   | R | Device Info | Тип устройства |
| 0x0003-0x0007 | 3-7 | serial | inverter_sn | 5xU16 ASCII | 1 |   | R | Device Info | Серийный номер (10 символов) |
| 0x003B | 59 | status | state | U16 (0..4) | 1 |   | R | Status | 0=standby, 1=self_test, 2=normal, 3=alarm, 4=fault |
| 0x0046 | 70 | today_charge_kwh | battery_charge_today | U16 | 0.1 | kWh | R | Battery | Заряд за сегодня |
| 0x0047 | 71 | today_discharge_kwh | battery_discharge_today | U16 | 0.1 | kWh | R | Battery | Разряд за сегодня |
| 0x0048-0x0049 | 72-73 | total_charge_kwh | - | U32 | 0.1 | kWh | R | Battery | Общий заряд |
| 0x004A-0x004B | 74-75 | total_discharge_kwh | - | U32 | 0.1 | kWh | R | Battery | Общий разряд |
| 0x004C | 76 | today_import_kwh | grid_import_today | U16 | 0.1 | kWh | R | Grid | Импорт за сегодня |
| 0x004D | 77 | today_export_kwh | grid_export_today | U16 | 0.1 | kWh | R | Grid | Экспорт за сегодня |
| 0x004E-0x0050 | 78,80 | total_import_kwh | grid_import_total | U32 | 0.1 | kWh | R | Grid | Общий импорт |
| 0x004F | 79 | grid_freq_hz | grid_frequency | U16 | 0.01 | Hz | R | Grid | Частота сети |
| 0x0051-0x0052 | 81-82 | total_export_kwh | grid_export_total | U32 | 0.1 | kWh | R | Grid | Общий экспорт |
| 0x0054 | 84 | load_today_kwh | load_today | U16 | 0.1 | kWh | R | Load | Потребление за сегодня |
| 0x005A | 90 | dc_temp_c | temp_dc | U16 | 0.1 | °C | R | Temperature | Температура DC: (raw-1000)*0.1 |
| 0x005B | 91 | ac_temp_c | temp_ac | U16 | 0.1 | °C | R | Temperature | Температура AC: (raw-1000)*0.1 |
| 0x0060-0x0061 | 96-97 | pv_total_kwh | pv_total | U32 | 0.1 | kWh | R | PV | Общая генерация (hi<<16 \| lo) |
| 0x0065-0x0066 | 101-102 | alarm_mask | alarm | U32 | 1 | bitmask | R | Alarms | Маска алармов |
| 0x0067-0x006A | 103-106 | fault_mask | fault | U64 | 1 | bitmask | R | Alarms | Маска неисправностей |
| 0x006C | 108 | pv_today_kwh | pv_today | U16 | 0.1 | kWh | R | PV | Генерация за сегодня |
| 0x006D | 109 | pv1_v | pv1_voltage | U16 | 0.1 | V | R | PV | Напряжение PV1 |
| 0x006E | 110 | pv1_a | pv1_current | U16 | 0.1 | A | R | PV | Ток PV1 |
| 0x006F | 111 | pv2_v | pv2_voltage | U16 | 0.1 | V | R | PV | Напряжение PV2 |
| 0x0070 | 112 | pv2_a | pv2_current | U16 | 0.1 | A | R | PV | Ток PV2 |
| 0x0096 | 150 | grid_voltage_v | grid_voltage | U16 | 0.1 | V | R | Grid | Напряжение сети |
| 0x009C | 156 | load_voltage_v | load_voltage | U16 | 0.1 | V | R | Load | Напряжение нагрузки |
| 0x00A6 | 166 | gen_w | generator_power | U16 | 1 | W | R | Generator | Мощность генератора |
| 0x00A9 | 169 | grid_power_w | grid_power | int16 | scale | W | R | Grid | Мощность сети (+ импорт, − экспорт) |
| 0x00AC | 172 | ct_power_w | grid_ct_power | int16 | scale | W | R | Grid | Мощность по CT датчику |
| 0x00AF | 175 | inverter_w | load_inverter_power | int16 | 1 | W | R | Load | Мощность от инвертора на нагрузку |
| 0x00B2 | 178 | load_power_w | load_power | int16 | scale | W | R | Load | Общая мощность нагрузки |
| 0x00B6 | 182 | battery_temp_c | battery_temp | U16 | 0.1 | °C | R | Battery | Температура батареи: (raw-1000)*0.1 |
| 0x00B7 | 183 | battery_voltage_v | battery_voltage | U16 | 0.01 | V | R | Battery | Напряжение батареи |
| 0x00B8 | 184 | battery_soc | soc | U16 | 1 | % | R | Battery | Заряд (State of Charge) |
| 0x00BA | 186 | pv1_w | pv1_power | int16 | 1 | W | R | PV | Мощность PV1 |
| 0x00BB | 187 | pv2_w | pv2_power | int16 | 1 | W | R | PV | Мощность PV2 |
| 0x00BD | 189 | battery_status | battery_state | U16 (0/1/2) | 1 |   | R | Status | 0=charge, 1=standby, 2=discharge |
| 0x00BE | 190 | battery_power_w | battery_power | int16 | 1 | W | R | Battery | Мощность батареи (− заряд, + разряд) |
| 0x00BF | 191 | battery_current_a | battery_current | int16 | 0.01/0.1 (auto) | A | R | Battery | Ток батареи (знаковый, масштаб авто) |
| 0x00C2 | 194 | grid_relay | grid_connected | Bit 0 | 1 |   | R | Status | Реле сети (0=отключено, 1=подключено) |
| 0x00CE | 206 | zero_export_w | zero_export_power | U16 | 1 | W | R/W | Settings | Лимит нулевого экспорта (0..1000) |
| 0x00D2 | 210 | max_charge_a | battery_max_charging_current | U16 | 1 | A | R/W | Battery Settings | Макс. ток заряда (0..240) |
| 0x00D3 | 211 | max_discharge_a | battery_max_discharging_current | U16 | 1 | A | R/W | Battery Settings | Макс. ток разряда (0..240) |
| 0x00D9 | 217 | shutdown_soc | battery_shutdown | U16 | 1 | % | R/W | Battery Settings | SOC отключения (0..100) |
| 0x00DA | 218 | restart_soc | battery_restart | U16 | 1 | % | R/W | Battery Settings | SOC перезапуска (0..100) |
| 0x00DB | 219 | low_soc | battery_low | U16 | 1 | % | R/W | Battery Settings | SOC низкого заряда (0..100) |
| 0x00E5 | 229 | grid_charge_start_soc | grid_charge_start_soc | U16 | 1 | % | R/W | Battery Settings | SOC старта заряда от сети (0..100) |
| 0x00E6 | 230 | grid_charge_a | grid_charge_current | U16 | 1 | A | R/W | Battery Settings | Ток заряда от сети (0..240) |
| 0x00E7 | 231 | generator_charge | generator_charge | U16 (0/1) | 1 |   | R/W | Battery Settings | Заряд от генератора |
| 0x00E8 | 232 | grid_charge | grid_charge | U16 (0/1) | 1 |   | R/W | Battery Settings | Заряд от сети |
| 0x00F3 | 243 | energy_pattern | energy_pattern | U16 (0/1) | 1 |   | R/W | Work Mode | 0=Batt First, 1=Load First |
| 0x00F4 | 244 | work_mode | work_mode | U16 (0/1/2) | 1 |   | R/W | Work Mode | 0=Sell, 1=Load, 2=CT |
| 0x00F5 | 245 | max_sell_w | max_sell_power | U16 | 1 | W | R/W | Work Mode | Лимит продажи (0..30000) |
| 0x00F8 | 248 | tou_enabled | time_of_use | Bit 0 | 1 |   | R/W | Status | Time of Use включен |
| 0x0118 | 280 | grid_peak_shaving | grid_peak_shaving | U16 (0/1) | 1 |   | W | Status | Вкл. пиковое сглаживание (только запись) |
| 0x0125 | 293 | grid_peak_shaving_power | grid_peak_shaving_power | U16 | 1 | W | W | Work Mode | Лимит пикового сглаживания (0..30000) |

## 🔧 Scaling Formulas

| Register Type | Scale | Formula |
|---|---|---|
| Voltages (PV, Grid, Battery, Load) | ×0.1 | `value * 0.1` |
| Currents (PV, Battery) | ×0.1 / ×0.01 | `value * 0.1` или `value * 0.01` |
| Frequency | ×0.01 | `value * 0.01` |
| SOC / Percentages | ×1 | `value` |
| Powers (W) | ×1 | `value` |
| Energy (kWh) | ×0.1 | `value * 0.1` |
| Temperatures | (raw−1000)×0.1 | `(value - 1000) * 0.1` |
| U32 (total_energy) | ×0.1 | `(hi << 16 \| lo) * 0.1` |
| U64 (fault_mask) | ×1 | `(hi << 32 \| mid_hi << 16 \| mid_lo << 8 \| lo)` |

## 🔑 Writable Registers (FC 0x10 Whitelist)

Only these registers can be written (enforced by `WriteGuard.cpp`):

| Address | Name | Range | Description |
|---|---|---|---|
| 0x00CE | zero_export_power | 0..1000 W | Лимит нулевого экспорта |
| 0x00D2 | max_charge_current | 0..240 A | Макс. ток заряда |
| 0x00D3 | max_discharge_current | 0..240 A | Макс. ток разряда |
| 0x00D9 | shutdown_soc | 0..100 % | SOC отключения |
| 0x00DA | restart_soc | 0..100 % | SOC перезапуска |
| 0x00DB | low_soc | 0..100 % | SOC низкого заряда |
| 0x00E5 | grid_charge_start_soc | 0..100 % | SOC старта заряда от сети |
| 0x00E6 | grid_charge_current | 0..240 A | Ток заряда от сети |
| 0x00E7 | generator_charge | 0/1 | Вкл. заряд от генератора |
| 0x00E8 | grid_charge | 0/1 | Вкл. заряд от сети |
| 0x00F3 | energy_pattern | 0/1 | 0=Batt First, 1=Load First |
| 0x00F4 | work_mode | 0/1/2 | 0=Sell, 1=Load, 2=CT |
| 0x00F5 | max_sell_power | 0..30000 W | Лимит продажи |
| 0x00F8 | time_of_use_enable | 0/1 | Вкл. Time of Use |
| 0x0118 | grid_peak_shaving | 0/1 | Вкл. пиковое сглаживание |
| 0x0125 | grid_peak_shaving_power | 0..30000 W | Лимит пикового сглаживания |

## 📱 Android App Field Mapping

The Android app `ua.tehnika.monitor` (ТЕХНІКА) uses logical field names. See [`data/app_field_mapping.json`](data/app_field_mapping.json) for complete mapping.

Example:
```json
"pv1_voltage": {"address_hex": "0x006D", "address_dec": 109, "scale": 0.1, "unit": "V"},
"battery_soc": {"address_hex": "0x00B8", "address_dec": 184, "scale": 1, "unit": "%"},
"work_mode": {"address_hex": "0x00F4", "address_dec": 244, "scale": 1, "unit": ""}
```

## 🧩 Entity Catalog (ТЕХНІКА)

The app `ua.tehnika.monitor` (ТЕХНІКА Deye) v0.9.27-alpha build 58 carries a catalog of logical
entities. [`data/entity_catalog.json`](data/entity_catalog.json) holds all five profile
variants, statistics and field descriptions. [`data/entity_catalog.csv`](data/entity_catalog.csv)
holds the distinct variants as a flat table.

| Variant | Family | Entities | Identical to |
|---|---|---:|---|
| `p1-0`, `p1-1`, `p1-2` | single phase | 199 | each other |
| `p3-0` | three phase LV | 624 | — |
| `p3-1` | three phase HV | 624 | — |

`p3-0` and `p3-1` differ in two entries only: `today_losses_sensor` and `total_losses_sensor`
carry extra HV registers (536; 537, 538).

Rebuild both files from the repository root `deye-hub/`:

```bash
node modbus-registers/scripts/extract_entity_catalog.js \
  mobile/app/app/src/main/assets/entity-catalog.js
```

Field meanings, per-family statistics and limits: [`docs/ENTITY_CATALOG.md`](docs/ENTITY_CATALOG.md).
Every row is read-only reference; the catalog enables no write.

## 🐍 Python Usage Example

```python
from pymodbus.client import ModbusTcpClient

client = ModbusTcpClient("192.168.1.100", port=8899, unit=1)
client.connect()

# Read battery SOC (0x00B8)
result = client.read_holding_registers(address=0x00B8, count=1, slave=1)
soc = result.registers[0]  # already in %

# Read PV1 Voltage (0x006D) - scale ×0.1
result = client.read_holding_registers(address=0x006D, count=1, slave=1)
pv1_v = result.registers[0] * 0.1

# Read U32 total PV energy (0x0060-0x0061)
result = client.read_holding_registers(address=0x0060, count=2, slave=1)
pv_total = ((result.registers[1] << 16) | result.registers[0]) * 0.1

# Write max charge current (0x00D2) - 50A
client.write_register(address=0x00D2, value=50, slave=1)

client.close()
```

## ⚠️ Notes

1. **Word order**: U32/U64 are low-word first (register N = low, N+1 = high).
2. **Signed integers**: pv1_w, pv2_w, battery_power_w, battery_current_a, grid_power_w, ct_power_w, load_power_w, inverter_w are signed int16.
3. **Battery current scale**: auto 0.01 or 0.1 A/LSB, detected from energy balance.
4. **Grid/CT/load power scale**: model-dependent, 1 or 10 W/LSB, detected from energy balance.
5. **Non-consecutive U32**: total_import_kwh uses 0x004E (low) and 0x0050 (high); 0x004F is grid frequency.
6. **Temperatures**: (raw - 1000) * 0.1 °C.
7. **TOU registers** (slots 1-6) are NOT in this map — likely in a different region.
8. **Alarm/Fault bitmasks**: bit meanings need Deye documentation.
9. **Battery profiles** (Lithium mode, BMS profile) are read-only in this map.

## 📄 Sources

- `deye-hub/firmware/src/protocol/DeyeProtocol.cpp` — telemetry parsing
- `deye-hub/firmware/src/protocol/WriteGuard.cpp` — write whitelist
- `ТЕХНІКА.ver.0.1.19.build.20.apk` — Android app reverse engineering

## 📜 License

MIT — Free to use for any Deye/Sunsynk integration projects.