# Scaling Formulas & Data Decoding Reference

Complete reference for converting raw Modbus register values to engineering units for Deye LP1 and LP3 inverters.

---

## Scaling Summary Table

| Register Type | Raw Type | Scale Factor | Formula | Unit |
|---------------|----------|--------------|---------|------|
| **Voltages** (PV, Grid, Battery, Load) | UINT16 | ×0.1 | `raw * 0.1` | V |
| **Battery Voltage** | UINT16 | ×0.01 | `raw * 0.01` | V |
| **Currents** (PV) | UINT16 | ×0.1 | `raw * 0.1` | A |
| **Battery Current** | INT16 | ×0.01 | `raw * 0.01` | A |
| **Frequencies** | UINT16 | ×0.01 | `raw * 0.01` | Hz |
| **Powers** (PV, Battery, Grid, Load, Gen) | INT16/UINT16 | ×1 | `raw` | W |
| **Energy** (Daily) | UINT16 | ×0.1 | `raw * 0.1` | kWh |
| **Energy** (Total) | UINT32 | ×0.1 | `(hi<<16\|lo) * 0.1` | kWh |
| **SOC / Percentages** | UINT16 | ×1 | `raw` | % |
| **Temperatures** | INT16/UINT16 | ×0.1 | `(raw - 1000) * 0.1` | °C |
| **Time (TOU)** | UINT16 | — | `HH*100 + MM` | HHMM |
| **Alarm/Fault Masks** | UINT32/UINT64 | ×1 | bitmask | — |

---

## Detailed Per-Register Scaling

### LP1 (Single Phase)

#### PV / Solar
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 109 | pv1_voltage | UINT16 | 0.1 | `raw * 0.1` | V |
| 110 | pv1_current | UINT16 | 0.1 | `raw * 0.1` | A |
| 111 | pv2_voltage | UINT16 | 0.1 | `raw * 0.1` | V |
| 112 | pv2_current | UINT16 | 0.1 | `raw * 0.1` | A |
| 186 | pv1_power | UINT16 | 1 | `raw` | W |
| 187 | pv2_power | UINT16 | 1 | `raw` | W |
| 108 | pv_today_kwh | UINT16 | 0.1 | `raw * 0.1` | kWh |
| 96-97 | pv_total_kwh | UINT32 | 0.1 | `(hi<<16\|lo) * 0.1` | kWh |

#### Battery
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 183 | battery_voltage | UINT16 | 0.01 | `raw * 0.01` | V |
| 191 | battery_current | INT16 | 0.01 | `raw * 0.01` | A |
| 190 | battery_power | INT16 | 1 | `raw` (sign from status) | W |
| 184 | battery_soc | UINT16 | 1 | `raw` | % |
| 182 | battery_temp | UINT16 | 0.1 | `(raw - 1000) * 0.1` | °C |
| 70 | today_charge_kwh | UINT16 | 0.1 | `raw * 0.1` | kWh |
| 71 | today_discharge_kwh | UINT16 | 0.1 | `raw * 0.1` | kWh |
| 72-73 | total_charge_kwh | UINT32 | 0.1 | `(hi<<16\|lo) * 0.1` | kWh |
| 74-75 | total_discharge_kwh | UINT32 | 0.1 | `(hi<<16\|lo) * 0.1` | kWh |

#### Grid
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 150 | grid_voltage | UINT16 | 0.1 | `raw * 0.1` | V |
| 79 | grid_frequency | UINT16 | 0.01 | `raw * 0.01` | Hz |
| 169 | grid_power | INT16 | model* | `raw * scale` | W |
| 172 | ct_power | INT16 | model* | `raw * scale` | W |
| 76 | today_import_kwh | UINT16 | 0.1 | `raw * 0.1` | kWh |
| 77 | today_export_kwh | UINT16 | 0.1 | `raw * 0.1` | kWh |
| 78,80 | total_import_kwh | UINT32 | 0.1 | `(hi<<16\|lo) * 0.1` | kWh |
| 81-82 | total_export_kwh | UINT32 | 0.1 | `(hi<<16\|lo) * 0.1` | kWh |

> *Grid power scale is model-dependent. Typical values: 1 for residential, 10 for commercial.

#### Load
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 156 | load_voltage | UINT16 | 0.1 | `raw * 0.1` | V |
| 175 | inverter_power | INT16 | 1 | `raw` | W |
| 178 | load_power | INT16 | model* | `raw * scale` | W |
| 84 | load_today_kwh | UINT16 | 0.1 | `raw * 0.1` | kWh |

#### Temperature
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 90 | dc_temp | INT16 | 0.1 | `(raw - 1000) * 0.1` | °C |
| 91 | ac_temp | INT16 | 0.1 | `(raw - 1000) * 0.1` | °C |

#### Generator
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 166 | gen_power | UINT16 | 1 | `raw` | W |

---

### LP3 (Three Phase)

#### PV / Solar
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 676 | pv1_voltage | UINT16 | 0.1 | `raw * 0.1` | V |
| 677 | pv1_current | UINT16 | 0.1 | `raw * 0.1` | A |
| 678 | pv2_voltage | UINT16 | 0.1 | `raw * 0.1` | V |
| 679 | pv2_current | UINT16 | 0.1 | `raw * 0.1` | A |
| 672 | pv1_power | UINT16 | 1 | `raw` | W |
| 673 | pv2_power | UINT16 | 1 | `raw` | W |
| 674 | pv3_power | UINT16 | 1 | `raw` | W |
| 675 | pv4_power | UINT16 | 1 | `raw` | W |
| 529 | pv_today_kwh | UINT16 | 0.1 | `raw * 0.1` | kWh |
| 534-535 | pv_total_kwh | UINT32 | 0.1 | `(hi<<16\|lo) * 0.1` | kWh |

#### Battery
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 587 | battery_voltage | UINT16 | 0.01 | `raw * 0.01` | V |
| 591 | battery_current | INT16 | 0.01 | `raw * 0.01` | A |
| 590 | battery_power | INT16 | 1 | `raw` (+discharge, -charge) | W |
| 588 | battery_soc | UINT16 | 1 | `raw` | % |
| 586 | battery_temp | INT16 | 0.1 | `(raw - 1000) * 0.1` | °C |

#### Grid (Per Phase + Total)
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 598 | grid_l1_v | UINT16 | 0.1 | `raw * 0.1` | V |
| 599 | grid_l2_v | UINT16 | 0.1 | `raw * 0.1` | V |
| 600 | grid_l3_v | UINT16 | 0.1 | `raw * 0.1` | V |
| 609 | grid_freq | UINT16 | 0.01 | `raw * 0.01` | Hz |
| 616 | ct_l1_w | INT16 | 1 | `raw` | W |
| 617 | ct_l2_w | INT16 | 1 | `raw` | W |
| 618 | ct_l3_w | INT16 | 1 | `raw` | W |
| 619 | ct_total_w | INT16 | 1 | `raw` | W |
| 622 | grid_l1_w | INT16 | 1 | `raw` | W |
| 623 | grid_l2_w | INT16 | 1 | `raw` | W |
| 624 | grid_l3_w | INT16 | 1 | `raw` | W |
| 625 | grid_total_w | INT16 | 1 | `raw` | W |

#### Load (Per Phase + Total)
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 644 | load_l1_v | UINT16 | 0.1 | `raw * 0.1` | V |
| 645 | load_l2_v | UINT16 | 0.1 | `raw * 0.1` | V |
| 646 | load_l3_v | UINT16 | 0.1 | `raw * 0.1` | V |
| 650 | load_l1_w | INT16 | 1 | `raw` | W |
| 651 | load_l2_w | INT16 | 1 | `raw` | W |
| 652 | load_l3_w | INT16 | 1 | `raw` | W |
| 653 | load_total_w | INT16 | 1 | `raw` | W |

#### Generator (Per Phase + Total)
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 664 | gen_l1_w | INT16 | 1 | `raw` | W |
| 665 | gen_l2_w | INT16 | 1 | `raw` | W |
| 666 | gen_l3_w | INT16 | 1 | `raw` | W |
| 667 | gen_total_w | INT16 | 1 | `raw` | W |

#### Temperature
| Address | Name | Raw Type | Scale | Formula | Unit |
|---------|------|----------|-------|---------|------|
| 540 | dc_temp | INT16 | 0.1 | `(raw - 1000) * 0.1` | °C |
| 541 | ac_temp | INT16 | 0.1 | `(raw - 1000) * 0.1` | °C |

---

## Status Decoding

### LP1 Inverter Status (Register 59)
| Value | Label | Description |
|-------|-------|-------------|
| 0 | Standby | Waiting for conditions |
| 2 | Normal | Normal operation |
| 4 | Fault | Error condition |

### LP3 Running Status (Register 500)
| Value | Label | Description |
|-------|-------|-------------|
| 0 | Standby | Waiting |
| 1 | SelfCheck | Self-test running |
| 2 | Normal | Normal operation |
| 3 | Alarm | Warning active |
| 4 | Fault | Error condition |

### Battery Status (LP1 Register 189)
| Value | Label | Current Sign |
|-------|-------|--------------|
| 0 | Standby | 0 |
| 1 | Charging | Negative |
| 2 | Discharging | Positive |

### Grid Relay (LP1 Register 194, Bit 0)
| Bit | Meaning |
|-----|---------|
| 0 | 0 = Disconnected, 1 = Connected |

### Work Mode (LP1: 244, LP3: 142)
| Value | Mode | Description |
|-------|------|-------------|
| 0 | Selling First | Export excess to grid |
| 1 | Zero Export to Load | Self-consumption priority |
| 2 | Zero Export to CT | CT-limited export |

### Energy Pattern (LP1: 243)
| Value | Pattern |
|-------|---------|
| 0 | Battery First |
| 1 | Load First |

---

## Multi-Register Decoding

### UINT32 (2 registers, Hi-word first)
```python
def decode_u32(hi_word, lo_word):
    """Big-endian word order: register N = high, N+1 = low"""
    return (hi_word << 16) | lo_word

# Usage examples:
pv_total = decode_u32(regs[96], regs[97]) * 0.1          # LP1
pv_total = decode_u32(regs[534], regs[535]) * 0.1        # LP3
total_import = decode_u32(regs[78], regs[80]) * 0.1      # LP1 (note: 78,80 not sequential!)
```

### UINT64 (4 registers, Hi-word first)
```python
def decode_u64(w0, w1, w2, w3):
    return (w0 << 48) | (w1 << 32) | (w2 << 16) | w3

# Fault mask at LP1 103-106
fault_mask = decode_u64(regs[103], regs[104], regs[105], regs[106])
```

### Battery Current Sign Correction
```python
# LP1: Register 189 determines sign
battery_status = regs[189]  # 0=Standby, 1=Charge, 2=Discharge
battery_current = regs[191] * 0.01

if battery_status == 1:  # Charging
    battery_current = -abs(battery_current)
elif battery_status == 2:  # Discharging
    battery_current = abs(battery_current)

# LP3: Power sign indicates direction (reg 590)
# +discharge, -charge per LP3 docs
battery_power = regs[590]  # Already signed correctly
```

### Temperature Decoding
```python
def decode_temp(raw):
    """All Deye temps use offset -1000, scale 0.1"""
    return (raw - 1000) * 0.1

# LP1
dc_temp = decode_temp(regs[90])
ac_temp = decode_temp(regs[91])
batt_temp = decode_temp(regs[182])

# LP3
dc_temp = decode_temp(regs[540])
ac_temp = decode_temp(regs[541])
batt_temp = decode_temp(regs[586])
```

### TOU Time Decoding
```python
def decode_tou_time(raw):
    """Format: HH*100 + MM, e.g., 2330 = 23:30"""
    hours = raw // 100
    minutes = raw % 100
    return f"{hours:02d}:{minutes:02d}"

# LP1: registers 250-255
# LP3: registers 148-153
```

---

## Python Helper Functions

```python
def scale_register(raw, scale, offset=0):
    """Apply scale and offset"""
    return raw * scale + offset

def decode_u32(hi, lo):
    return (hi << 16) | lo

def decode_u64(w0, w1, w2, w3):
    return (w0 << 48) | (w1 << 32) | (w2 << 16) | w3

def decode_temp(raw):
    return (raw - 1000) * 0.1

def decode_tou_time(raw):
    return f"{raw//100:02d}:{raw%100:02d}"

def decode_battery_current(raw_current, battery_status):
    """LP1: correct sign based on status"""
    current = raw_current * 0.01
    if battery_status == 1:  # Charging
        return -abs(current)
    elif battery_status == 2:  # Discharging
        return abs(current)
    return 0.0

# Complete telemetry decode example
def decode_lp1_telemetry(regs):
    return {
        'pv1_voltage': regs[109] * 0.1,
        'pv1_current': regs[110] * 0.1,
        'pv2_voltage': regs[111] * 0.1,
        'pv2_current': regs[112] * 0.1,
        'pv1_power': regs[186],
        'pv2_power': regs[187],
        'pv_today_kwh': regs[108] * 0.1,
        'pv_total_kwh': decode_u32(regs[96], regs[97]) * 0.1,
        'battery_voltage': regs[183] * 0.01,
        'battery_soc': regs[184],
        'battery_current': decode_battery_current(regs[191], regs[189]),
        'battery_power': regs[190],
        'battery_temp': decode_temp(regs[182]),
        'grid_voltage': regs[150] * 0.1,
        'grid_frequency': regs[79] * 0.01,
        'grid_power': regs[169],
        'ct_power': regs[172],
        'load_power': regs[178],
        'load_voltage': regs[156] * 0.1,
        'dc_temp': decode_temp(regs[90]),
        'ac_temp': decode_temp(regs[91]),
        'status': {0: 'Standby', 2: 'Normal', 4: 'Fault'}.get(regs[59], 'Unknown'),
        'battery_status': {0: 'Standby', 1: 'Charge', 2: 'Discharge'}.get(regs[189], 'Unknown'),
    }
```

---

## Common Pitfalls

| Pitfall | Symptom | Solution |
|---------|---------|----------|
| Wrong word order for U32 | Values 65536x too large/small | Use `(hi<<16)\|lo`, not `(lo<<16)\|hi` |
| Missing temp offset | Temps show ~1000°C | Always subtract 1000 first |
| Battery current sign | Always positive | Use battery_status register to determine sign |
| Grid power scale | Values 10x off | Check model-specific scale factor |
| TOU time format | 2330 read as 23.30 | It's HH*100+MM, not decimal hours |
| Register 80 write | Inverter goes to deep sleep | NEVER write to register 80 (LP1) or 0-50 (LP3) |
| Too many registers | Timeout/CRC error | Max 16 per request, 80ms delay |