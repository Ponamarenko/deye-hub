# Scaling Formulas Reference

## Per-Register Scaling

| Address | Name | Raw Type | Scale | Formula | Unit |
|---|---|---|---|---|---|
| 0x006D | pv1_v | U16 | 0.1 | `raw * 0.1` | V |
| 0x006E | pv1_a | U16 | 0.1 | `raw * 0.1` | A |
| 0x006F | pv2_v | U16 | 0.1 | `raw * 0.1` | V |
| 0x0070 | pv2_a | U16 | 0.1 | `raw * 0.1` | A |
| 0x00BA | pv1_w | int16 | 1 | `raw` | W |
| 0x00BB | pv2_w | int16 | 1 | `raw` | W |
| 0x006C | pv_today_kwh | U16 | 0.1 | `raw * 0.1` | kWh |
| 0x0060-0x0061 | pv_total_kwh | U32 | 0.1 | `(regs[1]<<16 | regs[0]) * 0.1` | kWh |
| 0x00B7 | battery_voltage_v | U16 | 0.01 | `raw * 0.01` | V |
| 0x00BF | battery_current_a | int16 | 0.01/0.1 (auto) | `raw * scale` | A |
| 0x00BE | battery_power_w | int16 | 1 | `raw` | W |
| 0x00B8 | battery_soc | U16 | 1 | `raw` | % |
| 0x00B6 | battery_temp_c | U16 | 0.1 | `(raw - 1000) * 0.1` | °C |
| 0x0046 | today_charge_kwh | U16 | 0.1 | `raw * 0.1` | kWh |
| 0x0047 | today_discharge_kwh | U16 | 0.1 | `raw * 0.1` | kWh |
| 0x0048-0x0049 | total_charge_kwh | U32 | 0.1 | `(regs[1]<<16 | regs[0]) * 0.1` | kWh |
| 0x004A-0x004B | total_discharge_kwh | U32 | 0.1 | `(regs[1]<<16 | regs[0]) * 0.1` | kWh |
| 0x0096 | grid_voltage_v | U16 | 0.1 | `raw * 0.1` | V |
| 0x004F | grid_freq_hz | U16 | 0.01 | `raw * 0.01` | Hz |
| 0x00A9 | grid_power_w | int16 | model-dependent | `raw * scale` | W |
| 0x00AC | ct_power_w | int16 | model-dependent | `raw * scale` | W |
| 0x004C | today_import_kwh | U16 | 0.1 | `raw * 0.1` | kWh |
| 0x004D | today_export_kwh | U16 | 0.1 | `raw * 0.1` | kWh |
| 0x004E, 0x0050 | total_import_kwh | U32 | 0.1 | `(reg_0x0050 << 16) | reg_0x004E) * 0.1` (skips 0x004F freq) | kWh |
| 0x0051-0x0052 | total_export_kwh | U32 | 0.1 | `(regs[1]<<16 | regs[0]) * 0.1` | kWh |
| 0x009C | load_voltage_v | U16 | 0.1 | `raw * 0.1` | V |
| 0x00AF | inverter_w | int16 | 1 | `raw` | W |
| 0x00B2 | load_power_w | int16 | model-dependent | `raw * scale` | W |
| 0x0054 | load_today_kwh | U16 | 0.1 | `raw * 0.1` | kWh |
| 0x005A | dc_temp_c | U16 | 0.1 | `(raw - 1000) * 0.1` | °C |
| 0x005B | ac_temp_c | U16 | 0.1 | `(raw - 1000) * 0.1` | °C |
| 0x00A6 | gen_w | U16 | 1 | `raw` | W |

## Status Decoding

### `status` (0x003B)
| Value | Meaning |
|---|---|
| 0 | standby |
| 1 | self_test |
| 2 | normal |
| 3 | alarm |
| 4 | fault |

### `battery_status` (0x00BD)
| Value | Meaning | Current Sign |
|---|---|---|
| 0 | Charge | Negative (consumption) |
| 1 | Standby | 0 |
| 2 | Discharge | Positive (production) |

### `grid_relay` (0x00C2, bit 0)
| Bit | Meaning |
|---|---|
| 0 | 0 = Grid disconnected, 1 = Grid connected |

### `work_mode` (0x00F4)
| Value | Mode | Description |
|---|---|---|
| 0 | Sell / Export First | Sell excess to grid |
| 1 | Zero Export to Load | Self-consumption priority |
| 2 | Zero Export to CT | CT-limited export |

### `energy_pattern` (0x00F3)
| Value | Pattern |
|---|---|
| 0 | Battery First |
| 1 | Load First |

## Multi-Register Values (U32/U64)

### U32 (2 registers, low-word first)
```python
def read_u32(client, addr):
    r = client.read_holding_registers(addr, 2, slave=1)
    return (r.registers[1] << 16) | r.registers[0]
```

Addresses: 0x0060-0x0061, 0x0048-0x0049, 0x004A-0x004B, 0x004E+0x0050 (non-consecutive, skips 0x004F), 0x0051-0x0052

### U64 (4 registers, low-word first)
```python
def read_u64(client, addr):
    r = client.read_holding_registers(addr, 4, slave=1)
    return (r.registers[3] << 48) | (r.registers[2] << 32) | (r.registers[1] << 16) | r.registers[0]
```

Addresses: 0x0067-0x006A (fault_mask)

## Bitmask Registers

### `alarm_mask` (0x0065-0x0066, U32)
- Bits correspond to specific alarm codes (need Deye documentation)

### `fault_mask` (0x0067-0x006A, U64)
- Bits correspond to specific fault codes (need Deye documentation)