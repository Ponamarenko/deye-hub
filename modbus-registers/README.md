# Deye / Sunsynk Modbus Register Map & Tools

**Complete Modbus register map** for Deye (Sunsynk) hybrid inverters, extracted from:
- `deye-hub/firmware/src/protocol/DeyeProtocol.cpp` — readable registers (FC 0x03)
- `deye-hub/firmware/src/protocol/WriteGuard.cpp` — writable registers (FC 0x06/0x10 whitelist)
- Svitgrid ESP32 reverse engineering guides — LP1/LP3 full maps, TOU, SolarMan V5
- Android app `ua.tehnika.monitor` (ТЕХНІКА) — logical field names mapping

---

## 📋 Quick Stats

| Metric | Value |
|--------|-------|
| **LP1 Registers** | 112 (0–330) |
| **LP3 Registers** | 185 (Settings 100–200, Telemetry 500–685) |
| **Read-only (FC 0x03)** | All telemetry + most settings |
| **Read/Write (FC 0x06/0x10)** | 42 (LP1) + 30 (LP3) whitelisted |
| **Protocols** | Modbus RTU/TCP, SolarMan V5 (TCP 8899), MQTT TLS |
| **Transport** | RS485 9600 8N1 / Wi-Fi (SolarMan dongle) |
| **Slave ID** | 1 (default) |
| **Byte Order** | Big-endian |
| **Word Order (U32/U64)** | Hi-word first (register N = high, N+1 = low) |

---

## 📁 Repository Structure

```
modbus-registers/
├── README.md                      # This file
├── requirements.txt               # Python: pymodbus>=3.0.0
├── data/
│   ├── registers.json             # Complete register map (both models, machine-readable)
│   ├── lp1_registers.csv          # LP1 registers for Excel/Sheets
│   ├── lp3_registers.csv          # LP3 registers for Excel/Sheets
│   └── app_field_mapping.json     # Android app fields → Modbus addresses
├── docs/
│   ├── REGISTER_MAP_LP1.md        # LP1 detailed register documentation
│   ├── REGISTER_MAP_LP3.md        # LP3 detailed register documentation
│   ├── PROTOCOLS.md               # RS485, SolarMan V5, MQTT TLS protocols
│   └── SCALING.md                 # Scaling formulas, decoding, pitfalls
├── scripts/
│   ├── parse_telemetry.py         # Read all telemetry from inverter
│   └── write_setting.py           # Write settings (validated against whitelist)
└── examples/
    └── esp32_deye_modbus/         # ESP32 firmware (RS485 + SolarMan + MQTT TLS)
        ├── main.cpp
        └── platformio.ini
```

---

## 🚀 Quick Start

### Python Scripts

```bash
# Install dependencies
pip install -r requirements.txt

# Read telemetry (LP1 - single phase)
python scripts/parse_telemetry.py 192.168.1.100

# Read telemetry (LP3 - three phase)
python scripts/parse_telemetry.py 192.168.1.100 --model lp3

# Read telemetry + settings as JSON
python scripts/parse_telemetry.py 192.168.1.100 --settings --json

# Write a setting (with validation & verification)
python scripts/write_setting.py 192.168.1.100 max_charge_current 60

# Write LP3 setting
python scripts/write_setting.py 192.168.1.100 work_mode 2 --model lp3

# List all writable registers
python scripts/write_setting.py --list --model lp1
```

### ESP32 Firmware (PlatformIO)

```bash
cd examples/esp32_deye_modbus

# Configure in main.cpp:
# - WiFi credentials
# - MQTT broker (EMQX Cloud)
# - IS_THREE_PHASE_LP3 (true/false)
# - USE_SOLARMAN_WIFI (true/false)
# - RS485 pins or SolarMan logger IP/SN

# Build & upload
pio run -t upload

# Monitor
pio device monitor
```

---

## ⚡ Key Registers at a Glance

### LP1 (Single Phase: SG01LP1/SG03LP1/SG05LP1)

| Function | Register | Type | Scale | R/W |
|----------|----------|------|-------|-----|
| Battery SOC | 184 | UINT16 | 1 | R |
| Battery Voltage | 183 | UINT16 | 0.01 | R |
| Battery Power | 190 | INT16 | 1 | R |
| PV1 Power | 186 | UINT16 | 1 | R |
| PV2 Power | 187 | UINT16 | 1 | R |
| Grid Power | 169 | INT16 | 1* | R |
| Load Power | 178 | INT16 | 1* | R |
| Work Mode | 244 | UINT16 | 1 | R/W |
| Max Charge Current | 210 | UINT16 | 1 | R/W |
| Max Discharge Current | 211 | UINT16 | 1 | R/W |
| Grid Charge Enable | 232 | UINT16 | 1 | R/W |
| TOU Slots (1-6) | 250-279 | UINT16 | various | R/W |

> *Grid/Load power scale is model-dependent

### LP3 (Three Phase: SG04LP3/SG05LP3/HP3)

| Function | Register | Type | Scale | R/W |
|----------|----------|------|-------|-----|
| Battery SOC | 588 | UINT16 | 1 | R |
| Battery Voltage | 587 | UINT16 | 0.01 | R |
| Battery Power | 590 | INT16 | 1 | R |
| PV1 Power | 672 | UINT16 | 1 | R |
| PV2 Power | 673 | UINT16 | 1 | R |
| Grid L1/L2/L3 Voltage | 598/599/600 | UINT16 | 0.1 | R |
| CT Total Power | 619 | INT16 | 1 | R |
| Load Total Power | 653 | INT16 | 1 | R |
| Work Mode | 142 | UINT16 | 1 | R/W |
| Max Charge Current | 108 | UINT16 | 1 | R/W |
| Max Discharge Current | 109 | UINT16 | 1 | R/W |
| Grid Charge Enable | 130 | UINT16 | 1 | R/W |
| TOU Config | 146 | UINT16 | bitmask | R/W |
| TOU Slots (1-6) | 148-177 | UINT16 | various | R/W |

---

## ⚠️ Critical Safety Warnings

| Model | Register | Action | Consequence |
|-------|----------|--------|-------------|
| **LP1** | **80 (0x0050)** | Write | **Deep Standby** - inverter becomes unresponsive |
| **LP3** | **0–50** | Write | **Deep Standby** - system registers |
| Both | Any | Read >16 regs | Timeout/CRC errors |
| Both | Any | No delay | Controller overload |

**Always**: Read max 16 registers per request, 80ms delay between requests, verify writes by reading back.

---

## 🔧 Work Modes

| Value | Mode | Description |
|-------|------|-------------|
| 0 | **Selling First** | Export excess solar to grid |
| 1 | **Zero Export to Load** | Self-consumption priority (load first) |
| 2 | **Zero Export to CT** | CT-limited export (grid-tie limit) |

**Energy Pattern (LP1 only):**
- 0 = Battery First
- 1 = Load First

---

## 📊 TOU (Time of Use) Configuration

### LP1 (Registers 248–279)
| Register | Purpose | Format |
|----------|---------|--------|
| 248 | Enable | 0/1 |
| 250–255 | Slot 1–6 Start | HH×100+MM (e.g., 2330 = 23:30) |
| 256–261 | Slot 1–6 Power | Watts |
| 268–273 | Slot 1–6 SOC | % |
| 274–279 | Slot 1–6 Grid Charge | 0/1 |

### LP3 (Register 146 + 148–177)
**Register 146 is a bitmask:**
- Bit 0: TOU Enable
- Bits 1–6: Monday–Sunday
- Value 255 = Enabled all days

| Registers | Purpose |
|-----------|---------|
| 148–153 | Slot 1–6 Start (HHMM) |
| 154–159 | Slot 1–6 Power (W) |
| 166–171 | Slot 1–6 SOC (%) |
| 172–177 | Slot 1–6 Grid Charge (0/1) |

---

## 🌐 Protocols Supported

### 1. RS485 Modbus RTU (Recommended)
- Direct cable to inverter RJ45 (Pins 1/8 = B-, 2/7 = A+)
- 9600 8N1, Slave ID 1
- Most reliable, no Wi-Fi dependency

### 2. SolarMan V5 over Wi-Fi (TCP 8899)
- Uses Deye Wi-Fi dongle local API
- Wraps Modbus RTU in SolarMan V5 frame (0xA5 header, logger SN, checksum, 0x15)
- No internet required, fully local

### 3. MQTT TLS (Cloud Bridge)
- ESP32 → EMQX Cloud (port 8883)
- Topics: `deye/telemetry` (pub), `deye/command` (sub), `deye/ack` (pub)
- JSON command format: `{"cmd": "set_charge_current", "val": 60}`

---

## 📖 Documentation

| Document | Description |
|----------|-------------|
| [`docs/REGISTER_MAP_LP1.md`](docs/REGISTER_MAP_LP1.md) | Complete LP1 register reference with decoding |
| [`docs/REGISTER_MAP_LP3.md`](docs/REGISTER_MAP_LP3.md) | Complete LP3 register reference with decoding |
| [`docs/PROTOCOLS.md`](docs/PROTOCOLS.md) | RS485, SolarMan V5, MQTT TLS implementation details |
| [`docs/SCALING.md`](docs/SCALING.md) | All scaling formulas, status decoding, multi-register handling |
| [`data/registers.json`](data/registers.json) | Machine-readable complete register map |
| [`data/app_field_mapping.json`](data/app_field_mapping.json) | Android app field → Modbus address mapping |

---

## 🐍 Python Usage Examples

### Read Telemetry
```python
from pymodbus.client import ModbusTcpClient

client = ModbusTcpClient("192.168.1.100", port=8899)
client.connect()

# Read battery SOC (LP1: reg 184)
result = client.read_holding_registers(184, 1, slave=1)
soc = result.registers[0]  # Already in %

# Read PV1 Voltage (LP1: reg 109, scale 0.1)
result = client.read_holding_registers(109, 1, slave=1)
pv1_v = result.registers[0] * 0.1

# Read U32 total PV energy (LP1: regs 96-97)
result = client.read_holding_registers(96, 2, slave=1)
pv_total = ((result.registers[0] << 16) | result.registers[1]) * 0.1

client.close()
```

### Write Setting
```python
# Set max charge current to 50A (LP1: reg 210)
client.write_register(210, 50, slave=1)

# Verify
result = client.read_holding_registers(210, 1, slave=1)
assert result.registers[0] == 50
```

---

## 📱 Android App Mapping

The app `ua.tehnika.monitor` (ТЕХНІКА) uses logical field names. See [`data/app_field_mapping.json`](data/app_field_mapping.json) for complete mapping.

Example:
```json
"pv1_voltage": {"address_hex": "0x006D", "address_dec": 109, "scale": 0.1, "unit": "V"},
"battery_soc": {"address_hex": "0x00B8", "address_dec": 184, "scale": 1, "unit": "%"},
"work_mode": {"address_hex": "0x00F4", "address_dec": 244, "scale": 1, "unit": ""}
```

---

## 🔗 References & Sources

| Source | Description |
|--------|-------------|
| `deye-hub/firmware/src/protocol/DeyeProtocol.cpp` | Original firmware telemetry parsing |
| `deye-hub/firmware/src/protocol/WriteGuard.cpp` | Firmware write whitelist |
| Svitgrid ESP32 guides | Reverse engineered LP1/LP3 maps, SolarMan V5 |
| Svitgrid HA | https://github.com/svitgrid/home-assistant-svitgrid |
| ESPHome Deye | https://github.com/Lewa-Reka/esphome-deye-inverter |
| Modbus TCP for Deye | https://github.com/Imanol82/Modbus-TCP-for-Deye-Inverter |
| MarkLabs Register List | https://marklabs.pl/en/deye-modbus-complete-register-list/ |

---

## 📜 License

**MIT License** — Free to use for any Deye/Sunsynk integration projects.

---

## 🤝 Contributing

1. Fork the repository
2. Add register mappings for new models
3. Improve decoding/formulas
4. Submit PR with source references

**Note**: Only add registers verified against actual firmware or official documentation.