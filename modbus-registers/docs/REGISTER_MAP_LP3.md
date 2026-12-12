# Deye LP3 (Three Phase) Modbus Register Map

**Models**: SG04LP3, SG05LP3, HP3 (8K/10K/12K Three Phase)  
**Address Ranges**: 
- Settings/Control: 100–200
- Telemetry: 500–685  
**Protocol**: Modbus RTU/TCP, Holding Registers (FC 0x03/0x06/0x10)  
**Connection**: RS485 9600 8N1 / SolarMan V5 TCP 8899  
**Slave ID**: 1

---

## ⚠️ Critical Warnings

| Warning | Details |
|---------|---------|
| **NEVER write to registers 0–50** | System registers - may cause Deep Standby |
| **Max registers per read** | 16 registers per request |
| **Delay between requests** | 50–100 ms |
| **Register 146 is bitmask** | Bit 0=TOU enable, Bits 1-6=Mon-Sun, 255=all days |
| **Write verification** | Always read back after write to confirm |

---

## Part A: Settings & Control (100–200) — Read/Write

### Battery Settings
| Dec | Hex | Name | Type | Scale | Unit | Range |
|-----|-----|------|------|-------|------|-------|
| 108 | 0x006C | Max Charge Current | UINT16 | 1 | A | 0–240 |
| 109 | 0x006D | Max Discharge Current | UINT16 | 1 | A | 0–240 |
| 126 | 0x007E | Generator Charge Current | UINT16 | 1 | A | — |
| 127 | 0x007F | Generator Charge Enable | UINT16 | 1 | — | 0/1 |
| 128 | 0x0080 | Grid Charge Current | UINT16 | 1 | A | — |
| 130 | 0x0082 | Grid Charge Enable | UINT16 | 1 | — | 0/1 |

### Work Mode
| Dec | Hex | Name | Type | Scale | Unit | Values |
|-----|-----|------|------|-------|------|--------|
| 142 | 0x008E | Work Mode | UINT16 | 1 | — | 0=Selling First, 1=Zero Export to Load, 2=Zero Export to CT |
| 145 | 0x0091 | Solar Sell Enable | UINT16 | 1 | — | 0/1 |

### Time of Use (TOU) — Register 146 is Bitmask
**Register 146 (0x0092) - TOU Configuration Bitmask:**
- **Bit 0**: TOU Enable (0=Off, 1=On)
- **Bits 1–6**: Days of week (Bit 1=Mon, Bit 2=Tue, ..., Bit 6=Sun)
- **Value 255** (0xFF): TOU enabled all days

| Dec | Hex | Name | Type | Scale | Unit | Format |
|-----|-----|------|------|-------|------|--------|
| 146 | 0x0092 | TOU Config | UINT16 | 1 | — | Bitmask (see above) |
| 148 | 0x0094 | TOU Slot 1 Start | UINT16 | 1 | HHMM | HH×100+MM |
| 149 | 0x0095 | TOU Slot 2 Start | UINT16 | 1 | HHMM | HH×100+MM |
| 150 | 0x0096 | TOU Slot 3 Start | UINT16 | 1 | HHMM | HH×100+MM |
| 151 | 0x0097 | TOU Slot 4 Start | UINT16 | 1 | HHMM | HH×100+MM |
| 152 | 0x0098 | TOU Slot 5 Start | UINT16 | 1 | HHMM | HH×100+MM |
| 153 | 0x0099 | TOU Slot 6 Start | UINT16 | 1 | HHMM | HH×100+MM |
| 154 | 0x009A | TOU Slot 1 Power | UINT16 | 1 | W | — |
| 155 | 0x009B | TOU Slot 2 Power | UINT16 | 1 | W | — |
| 156 | 0x009C | TOU Slot 3 Power | UINT16 | 1 | W | — |
| 157 | 0x009D | TOU Slot 4 Power | UINT16 | 1 | W | — |
| 158 | 0x009E | TOU Slot 5 Power | UINT16 | 1 | W | — |
| 159 | 0x009F | TOU Slot 6 Power | UINT16 | 1 | W | — |
| 166 | 0x00A6 | TOU Slot 1 SOC | UINT16 | 1 | % | — |
| 167 | 0x00A7 | TOU Slot 2 SOC | UINT16 | 1 | % | — |
| 168 | 0x00A8 | TOU Slot 3 SOC | UINT16 | 1 | % | — |
| 169 | 0x00A9 | TOU Slot 4 SOC | UINT16 | 1 | % | — |
| 170 | 0x00AA | TOU Slot 5 SOC | UINT16 | 1 | % | — |
| 171 | 0x00AB | TOU Slot 6 SOC | UINT16 | 1 | % | — |
| 172 | 0x00AC | TOU Slot 1 Grid Charge | UINT16 | 1 | — | 0/1 |
| 173 | 0x00AD | TOU Slot 2 Grid Charge | UINT16 | 1 | — | 0/1 |
| 174 | 0x00AE | TOU Slot 3 Grid Charge | UINT16 | 1 | — | 0/1 |
| 175 | 0x00AF | TOU Slot 4 Grid Charge | UINT16 | 1 | — | 0/1 |
| 176 | 0x00B0 | TOU Slot 5 Grid Charge | UINT16 | 1 | — | 0/1 |
| 177 | 0x00B1 | TOU Slot 6 Grid Charge | UINT16 | 1 | — | 0/1 |

---

## Part B: Telemetry (500–685) — Read Only

### System Status
| Dec | Hex | Name | Type | Scale | Unit | Values |
|-----|-----|------|------|-------|------|--------|
| 500 | 0x01F4 | Running Status | UINT16 | 1 | — | 0=Standby, 1=SelfCheck, 2=Normal, 3=Alarm, 4=Fault |

### PV / Solar
| Dec | Hex | Name | Type | Scale | Unit | Description |
|-----|-----|------|------|-------|------|-------------|
| 529 | 0x0211 | Today PV Energy | UINT16 | 0.1 | kWh | — |
| 534–535 | 0x0216–0x0217 | Total PV Energy | UINT32 | 0.1 | kWh | (hi<<16\|lo)×0.1 |
| 672 | 0x02A0 | PV1 Power | UINT16 | 1 | W | — |
| 673 | 0x02A1 | PV2 Power | UINT16 | 1 | W | — |
| 674 | 0x02A2 | PV3 Power | UINT16 | 1 | W | If 4 MPPT |
| 675 | 0x02A3 | PV4 Power | UINT16 | 1 | W | If 4 MPPT |
| 676 | 0x02A4 | PV1 Voltage | UINT16 | 0.1 | V | — |
| 677 | 0x02A5 | PV1 Current | UINT16 | 0.1 | A | — |
| 678 | 0x02A6 | PV2 Voltage | UINT16 | 0.1 | V | — |
| 679 | 0x02A7 | PV2 Current | UINT16 | 0.1 | A | — |

### Temperatures
| Dec | Hex | Name | Type | Scale | Unit | Formula |
|-----|-----|------|------|-------|------|---------|
| 540 | 0x021C | DC Heatsink Temp | INT16 | 0.1 | °C | (raw−1000)×0.1 |
| 541 | 0x021D | AC Heatsink Temp | INT16 | 0.1 | °C | (raw−1000)×0.1 |
| 586 | 0x024A | Battery Temp | INT16 | 0.1 | °C | (raw−1000)×0.1 |

### Battery
| Dec | Hex | Name | Type | Scale | Unit | Description |
|-----|-----|------|------|-------|------|-------------|
| 587 | 0x024B | Battery Voltage | UINT16 | 0.01 | V | — |
| 588 | 0x024C | Battery SOC | UINT16 | 1 | % | — |
| 590 | 0x024E | Battery Power | INT16 | 1 | W | +Discharge, -Charge |
| 591 | 0x024F | Battery Current | INT16 | 0.01 | A | — |

### Grid — Per Phase + Total
| Dec | Hex | Name | Type | Scale | Unit | Description |
|-----|-----|------|------|-------|------|-------------|
| 598 | 0x0256 | Grid L1 Voltage | UINT16 | 0.1 | V | — |
| 599 | 0x0257 | Grid L2 Voltage | UINT16 | 0.1 | V | — |
| 600 | 0x0258 | Grid L3 Voltage | UINT16 | 0.1 | V | — |
| 609 | 0x0261 | Grid Frequency | UINT16 | 0.01 | Hz | — |
| 616 | 0x0268 | CT L1 Power | INT16 | 1 | W | +Import, -Export |
| 617 | 0x0269 | CT L2 Power | INT16 | 1 | W | — |
| 618 | 0x026A | CT L3 Power | INT16 | 1 | W | — |
| 619 | 0x026B | CT Total Power | INT16 | 1 | W | +Import, -Export |
| 622 | 0x026E | Grid Terminal L1 Power | INT16 | 1 | W | — |
| 623 | 0x026F | Grid Terminal L2 Power | INT16 | 1 | W | — |
| 624 | 0x0270 | Grid Terminal L3 Power | INT16 | 1 | W | — |
| 625 | 0x0271 | Grid Terminal Total Power | INT16 | 1 | W | — |

### Load / Backup Output — Per Phase + Total
| Dec | Hex | Name | Type | Scale | Unit | Description |
|-----|-----|------|------|-------|------|-------------|
| 644 | 0x0284 | Load L1 Voltage | UINT16 | 0.1 | V | Backup output |
| 645 | 0x0285 | Load L2 Voltage | UINT16 | 0.1 | V | — |
| 646 | 0x0286 | Load L3 Voltage | UINT16 | 0.1 | V | — |
| 650 | 0x028A | Load L1 Power | INT16 | 1 | W | — |
| 651 | 0x028B | Load L2 Power | INT16 | 1 | W | — |
| 652 | 0x028C | Load L3 Power | INT16 | 1 | W | — |
| 653 | 0x028D | Load Total Power | INT16 | 1 | W | — |

### Generator Input — Per Phase + Total
| Dec | Hex | Name | Type | Scale | Unit |
|-----|-----|------|------|-------|------|
| 664 | 0x0298 | Gen L1 Power | INT16 | 1 | W |
| 665 | 0x0299 | Gen L2 Power | INT16 | 1 | W |
| 666 | 0x029A | Gen L3 Power | INT16 | 1 | W |
| 667 | 0x029B | Gen Total Power | INT16 | 1 | W |

---

## Data Decoding Examples

### UINT32 (2 registers, hi-word first)
```python
def read_u32(hi, lo):
    return (hi << 16) | lo

pv_total = read_u32(regs[534], regs[535]) * 0.1  # kWh
```

### Temperature Decoding
```python
def decode_temp(raw):
    return (raw - 1000) * 0.1

dc_temp = decode_temp(regs[540])
ac_temp = decode_temp(regs[541])
batt_temp = decode_temp(regs[586])
```

### TOU Bitmask (Register 146)
```python
tou_config = regs[146]
tou_enabled = bool(tou_config & 0x01)
days = {
    'Mon': bool(tou_config & 0x02),
    'Tue': bool(tou_config & 0x04),
    'Wed': bool(tou_config & 0x08),
    'Thu': bool(tou_config & 0x10),
    'Fri': bool(tou_config & 0x20),
    'Sat': bool(tou_config & 0x40),
    'Sun': bool(tou_config & 0x80),
}
```

---

## Polling Strategy (LP3)

```python
# Settings (read once on startup)
settings_batches = [
    (108, 2),    # Max charge/discharge
    (126, 2),    # Gen/Grid charge current
    (127, 2),    # Gen/Grid charge enable
    (142, 4),    # Work mode, solar sell, TOU config, TOU start 1
    (148, 6),    # TOU start 1-6
    (154, 6),    # TOU power 1-6
    (166, 6),    # TOU SOC 1-6
    (172, 6),    # TOU grid charge 1-6
]

# Telemetry (poll every 5-10 seconds)
telemetry_batches = [
    (500, 1),    # Status
    (587, 5),    # Battery V, SOC, Power, Current
    (598, 3),    # Grid L1-L3 voltage
    (609, 1),    # Grid frequency
    (616, 4),    # CT L1-L3 + Total
    (622, 4),    # Grid terminal L1-L3 + Total
    (644, 3),    # Load L1-L3 voltage
    (650, 4),    # Load L1-L3 + Total power
    (664, 4),    # Gen L1-L3 + Total
    (672, 8),    # PV1-4 power, V1, I1, V2, I2
]
```

---

## Key Differences: LP1 vs LP3

| Feature | LP1 (Single Phase) | LP3 (Three Phase) |
|---------|-------------------|-------------------|
| Address range | 0–330 | 100–200 (settings), 500–685 (telemetry) |
| Grid voltage | 1 register (L-N) | 3 registers (L1, L2, L3) |
| Grid power | 1 register (total) | CT per phase + total, Grid terminal per phase + total |
| Load | 1 register (total) | Per phase + total |
| Generator | 1 register | Per phase + total |
| PV inputs | 2 (PV1, PV2) | 2–4 (PV1, PV2, PV3, PV4) |
| TOU config | Simple enable (reg 248) | Bitmask with days (reg 146) |
| Status values | 0,2,4 | 0,1,2,3,4 (includes SelfCheck, Alarm) |
| Battery power sign | -Charge, +Discharge | +Discharge, -Charge |