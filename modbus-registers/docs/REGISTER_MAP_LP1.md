# Deye LP1 (Single Phase) Modbus Register Map

**Models**: SG01LP1, SG03LP1, SG05LP1  
**Address Range**: 0–330  
**Protocol**: Modbus RTU/TCP, Holding Registers (FC 0x03/0x06/0x10)  
**Connection**: RS485 9600 8N1 / SolarMan V5 TCP 8899  
**Slave ID**: 1

---

## ⚠️ Critical Warnings

| Warning | Details |
|---------|---------|
| **NEVER write to register 80** | Triggers Deep Standby mode - inverter becomes unresponsive |
| **Max registers per read** | 16 registers per request |
| **Delay between requests** | 50–100 ms |
| **Write verification** | Always read back after write to confirm |

---

## Register Categories

### Device Info (Read Only)
| Dec | Hex | Name | Type | Scale | Unit | Description |
|-----|-----|------|------|-------|------|-------------|
| 3–7 | 0x0003–0x0007 | Serial Number | 5×UINT16 ASCII | 1 | — | 10 character serial |

### Status (Read Only)
| Dec | Hex | Name | Type | Scale | Unit | Values |
|-----|-----|------|------|-------|------|--------|
| 59 | 0x003B | Inverter Status | UINT16 | 1 | — | 0=Standby, 2=Normal, 4=Fault |
| 189 | 0x00BD | Battery Status | UINT16 | 1 | — | 0=Standby, 1=Charge, 2=Discharge |
| 194 | 0x00C2 | Grid Relay | Bit 0 | 1 | — | 0=Disconnected, 1=Connected |

### PV / Solar (Read Only)
| Dec | Hex | Name | Type | Scale | Unit | Description |
|-----|-----|------|------|-------|------|-------------|
| 96–97 | 0x0060–0x0061 | Total PV Energy | UINT32 | 0.1 | kWh | (hi<<16\|lo)×0.1 |
| 108 | 0x006C | Today PV Energy | UINT16 | 0.1 | kWh | — |
| 109 | 0x006D | PV1 Voltage | UINT16 | 0.1 | V | — |
| 110 | 0x006E | PV1 Current | UINT16 | 0.1 | A | — |
| 111 | 0x006F | PV2 Voltage | UINT16 | 0.1 | V | — |
| 112 | 0x0070 | PV2 Current | UINT16 | 0.1 | A | — |
| 186 | 0x00BA | PV1 Power | UINT16 | 1 | W | — |
| 187 | 0x00BB | PV2 Power | UINT16 | 1 | W | — |

### Grid (Read Only)
| Dec | Hex | Name | Type | Scale | Unit | Description |
|-----|-----|------|------|-------|------|-------------|
| 79 | 0x004F | Grid Frequency | UINT16 | 0.01 | Hz | — |
| 150 | 0x0096 | Grid Voltage | UINT16 | 0.1 | V | L-N voltage |
| 169 | 0x00A9 | Grid Power | INT16 | 1* | W | +Import, -Export |
| 172 | 0x00AC | CT Power | INT16 | 1* | W | +Import, -Export |
| 76 | 0x004C | Today Import | UINT16 | 0.1 | kWh | — |
| 77 | 0x004D | Today Export | UINT16 | 0.1 | kWh | — |
| 78,80 | 0x004E–0x0050 | Total Import | UINT32 | 0.1 | kWh | (hi<<16\|lo)×0.1 |
| 81–82 | 0x0051–0x0052 | Total Export | UINT32 | 0.1 | kWh | (hi<<16\|lo)×0.1 |

> *Scale for grid power registers depends on inverter model. Check firmware.

### Load (Read Only)
| Dec | Hex | Name | Type | Scale | Unit | Description |
|-----|-----|------|------|-------|------|-------------|
| 156 | 0x009C | Load Voltage | UINT16 | 0.1 | V | — |
| 175 | 0x00AF | Inverter Power to Load | INT16 | 1 | W | — |
| 178 | 0x00B2 | Total Load Power | INT16 | 1* | W | — |
| 84 | 0x0054 | Today Load Energy | UINT16 | 0.1 | kWh | — |

### Battery (Read Only)
| Dec | Hex | Name | Type | Scale | Unit | Description |
|-----|-----|------|------|-------|------|-------------|
| 182 | 0x00B6 | Battery Temperature | UINT16 | 0.1 | °C | (raw−1000)×0.1 |
| 183 | 0x00B7 | Battery Voltage | UINT16 | 0.01 | V | — |
| 184 | 0x00B8 | Battery SOC | UINT16 | 1 | % | — |
| 190 | 0x00BE | Battery Power | INT16 | 1 | W | −Charge, +Discharge |
| 191 | 0x00BF | Battery Current | INT16 | 0.01 | A | Sign from battery_status |
| 70 | 0x0046 | Today Charge | UINT16 | 0.1 | kWh | — |
| 71 | 0x0047 | Today Discharge | UINT16 | 0.1 | kWh | — |
| 72–73 | 0x0048–0x0049 | Total Charge | UINT32 | 0.1 | kWh | — |
| 74–75 | 0x004A–0x004B | Total Discharge | UINT32 | 0.1 | kWh | — |

### Temperature (Read Only)
| Dec | Hex | Name | Type | Scale | Unit | Formula |
|-----|-----|------|------|-------|------|---------|
| 90 | 0x005A | DC Temperature | INT16 | 0.1 | °C | (raw−1000)×0.1 |
| 91 | 0x005B | AC Temperature | INT16 | 0.1 | °C | (raw−1000)×0.1 |

### Generator (Read Only)
| Dec | Hex | Name | Type | Scale | Unit |
|-----|-----|------|------|-------|------|
| 166 | 0x00A6 | Generator Power | UINT16 | 1 | W |

### Alarms/Faults (Read Only)
| Dec | Hex | Name | Type | Scale | Unit |
|-----|-----|------|------|-------|------|
| 101–102 | 0x0065–0x0066 | Alarm Mask | UINT32 | 1 | bitmask |
| 103–106 | 0x0067–0x006A | Fault Mask | UINT64 | 1 | bitmask |

---

## Writable Settings (FC 0x06/0x10)

### Battery Settings
| Dec | Hex | Name | Type | Scale | Unit | Range | Description |
|-----|-----|------|------|-------|------|-------|-------------|
| 206 | 0x00CE | Zero Export Power | UINT16 | 1 | W | 0–1000 | Zero export limit |
| 210 | 0x00D2 | Max Charge Current | UINT16 | 1 | A | 0–240 | Battery max charge |
| 211 | 0x00D3 | Max Discharge Current | UINT16 | 1 | A | 0–240 | Battery max discharge |
| 217 | 0x00D9 | Shutdown SOC | UINT16 | 1 | % | 0–100 | Battery shutdown |
| 218 | 0x00DA | Restart SOC | UINT16 | 1 | % | 0–100 | Battery restart |
| 219 | 0x00DB | Low SOC | UINT16 | 1 | % | 0–100 | Low battery warning |
| 229 | 0x00E5 | Grid Charge Start SOC | UINT16 | 1 | % | 0–100 | Grid charge trigger |
| 230 | 0x00E6 | Grid Charge Current | UINT16 | 1 | A | 0–240 | Grid charge rate |
| 231 | 0x00E7 | Generator Charge | UINT16 | 1 | — | 0/1 | Enable gen charge |
| 232 | 0x00E8 | Grid Charge | UINT16 | 1 | — | 0/1 | Enable grid charge |

### Work Mode Settings
| Dec | Hex | Name | Type | Scale | Unit | Values | Description |
|-----|-----|------|------|-------|------|--------|-------------|
| 243 | 0x00F3 | Energy Pattern | UINT16 | 1 | — | 0=Batt First, 1=Load First | Priority |
| 244 | 0x00F4 | Work Mode | UINT16 | 1 | — | 0=Selling, 1=Zero Export Load, 2=Zero Export CT | Main mode |
| 245 | 0x00F5 | Max Sell Power | UINT16 | 1 | W | 0–30000 | Export limit |
| 247 | 0x00F7 | Solar Sell | UINT16 | 1 | — | 0/1 | Allow export |
| 280 | 0x0118 | Grid Peak Shaving | UINT16 | 1 | — | 0/1 | **Write only** |
| 293 | 0x0125 | Peak Shaving Power | UINT16 | 1 | W | 0–30000 | **Write only** |

### Time of Use (TOU) Settings
| Dec | Hex | Name | Type | Scale | Unit | Format |
|-----|-----|------|------|-------|------|--------|
| 248 | 0x00F8 | TOU Enable | UINT16 | 1 | — | 0/1 |
| 250–255 | 0x00FA–0x00FF | TOU 1–6 Start | UINT16 | 1 | HHMM | HH×100+MM |
| 256–261 | 0x0100–0x0105 | TOU 1–6 Power | UINT16 | 1 | W | — |
| 268–273 | 0x010C–0x0111 | TOU 1–6 SOC | UINT16 | 1 | % | — |
| 274–279 | 0x0112–0x0117 | TOU 1–6 Grid Charge | UINT16 | 1 | — | 0/1 |

---

## Data Decoding Examples

### UINT32 (2 registers, hi-word first)
```python
def read_u32(reg_hi, reg_lo):
    return (reg_hi << 16) | reg_lo

# Example: Total PV Energy at 96-97
pv_total_kwh = read_u32(regs[96], regs[97]) * 0.1
```

### UINT64 (4 registers, hi-word first)
```python
def read_u64(r0, r1, r2, r3):
    return (r0 << 48) | (r1 << 32) | (r2 << 16) | r3

# Example: Fault Mask at 103-106
fault_mask = read_u64(regs[103], regs[104], regs[105], regs[106])
```

### Temperature Decoding
```python
def decode_temp(raw):
    return (raw - 1000) * 0.1

dc_temp = decode_temp(regs[90])
ac_temp = decode_temp(regs[91])
batt_temp = decode_temp(regs[182])
```

### Battery Current Sign
```python
# Battery status: 0=Standby, 1=Charge, 2=Discharge
battery_status = regs[189]
battery_current = regs[191] * 0.01

if battery_status == 1:  # Charging
    battery_current = -abs(battery_current)
elif battery_status == 2:  # Discharging
    battery_current = abs(battery_current)
```

---

## Polling Strategy (LP1)

```python
# Read in batches of max 16 registers with 80ms delay
batches = [
    (169, 16),  # Grid power, CT, load, battery V/SOC
    (186, 6),   # PV power, battery power/current
    (150, 1),   # Grid voltage
    (244, 1),   # Work mode
]
```