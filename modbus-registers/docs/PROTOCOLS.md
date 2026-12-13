# Communication Protocols for Deye Inverters

This document describes the three communication methods to interact with Deye inverters locally without cloud dependency.

---

## 1. RS485 Direct Connection (Recommended)

### Hardware Connection

**Deye RJ45 Port (Modbus or BMS 485):**
| RJ45 Pin | Signal | RS485 Module |
|----------|--------|--------------|
| 1, 8 | B- | B / B- |
| 2, 7 | A+ | A / A+ |

**ESP32 UART Pins (example):**
- RX: GPIO 16
- TX: GPIO 17
- DE/RE (if manual MAX485): GPIO 4

### Serial Parameters
| Parameter | Value |
|-----------|-------|
| Baud Rate | 9600 |
| Data Bits | 8 |
| Parity | None |
| Stop Bits | 1 |
| Flow Control | None |

### Modbus RTU Frame
```
Request:  [Slave ID] [FC] [Reg Hi] [Reg Lo] [Count Hi] [Count Lo] [CRC Lo] [CRC Hi]
Response: [Slave ID] [FC] [Byte Count] [Data...] [CRC Lo] [CRC Hi]
```

### Function Codes
| Code | Name | Use |
|------|------|-----|
| 0x03 | Read Holding Registers | All telemetry & settings |
| 0x06 | Write Single Register | Single setting change |
| 0x10 | Write Multiple Registers | Batch setting changes |

### Best Practices
```python
MAX_REGS_PER_REQUEST = 16
DELAY_BETWEEN_REQUESTS_MS = 80

def read_batch(client, start, count):
    if count > MAX_REGS_PER_REQUEST:
        raise ValueError(f"Max {MAX_REGS_PER_REQUEST} registers per request")
    result = client.read_holding_registers(start, count, slave=1)
    time.sleep(DELAY_BETWEEN_REQUESTS_MS / 1000)
    return result
```

---

## 2. SolarMan V5 over Wi-Fi (TCP 8899)

### Overview
The Deye Wi-Fi logger (dongle) opens TCP port 8899 locally. SolarMan V5 wraps standard Modbus RTU frames in a proprietary envelope.

### SolarMan V5 Frame Structure
```
Offset | Size | Field | Description
-------|------|-------|------------
0      | 1    | 0xA5  | Start byte
1-2    | 2    | Length | Payload length (LE), = 15 + modbus_rtu_len
3-4    | 2    | Control Code | 0x4510 (LE) for data request
5-6    | 2    | Sequence ID | Incrementing counter (LE)
7-10   | 4    | Logger SN | 32-bit logger serial (LE) - from dongle sticker
11     | 1    | Frame Type | 0x02 = Solar Inverter
12-13  | 2    | Sensor Type | 0x0000
14-25  | 12   | Timers | All zeros typically
26...  | N    | Modbus RTU | Standard Modbus RTU frame (with CRC16)
N+1    | 1    | V5 Checksum | Sum of bytes [1..N] & 0xFF
N+2    | 1    | 0x15 | End byte
```

### Modbus RTU Inside V5
The embedded Modbus RTU frame at offset 26:
```
[Slave ID] [FC] [Reg Hi] [Reg Lo] [Count Hi] [Count Lo] [CRC16 Lo] [CRC16 Hi]
```

### Response Parsing
In SolarMan V5 response, the Modbus RTU reply starts at **byte 25** (0-indexed) and ends before the last 2 bytes (V5 checksum + 0x15).

```python
def extract_modbus_from_v5(v5_response):
    # v5_response[0] == 0xA5
    # v5_response[-1] == 0x15
    # Modbus RTU at offset 25
    modbus_start = 25
    modbus_end = len(v5_response) - 2  # exclude V5 checksum + 0x15
    return v5_response[modbus_start:modbus_end]
```

### Complete Read Example (FC 0x03)
```python
def solarman_read_registers(logger_ip, logger_port, logger_sn, reg_addr, count, slave=1):
    # Build Modbus RTU request
    modbus_pdu = bytes([
        slave, 0x03,
        (reg_addr >> 8) & 0xFF, reg_addr & 0xFF,
        (count >> 8) & 0xFF, count & 0xFF
    ])
    crc = crc16_modbus(modbus_pdu)
    modbus_rtu = modbus_pdu + bytes([crc & 0xFF, (crc >> 8) & 0xFF])
    
    # Build SolarMan V5 frame
    payload_len = 15 + len(modbus_rtu)
    seq = next_sequence()
    
    v5_frame = bytearray()
    v5_frame.append(0xA5)
    v5_frame.extend(payload_len.to_bytes(2, 'little'))
    v5_frame.extend(b'\x10\x45')  # Control code 0x4510
    v5_frame.extend(seq.to_bytes(2, 'little'))
    v5_frame.extend(logger_sn.to_bytes(4, 'little'))
    v5_frame.append(0x02)  # Frame type
    v5_frame.extend(b'\x00\x00')  # Sensor type
    v5_frame.extend(b'\x00' * 12)  # Timers
    v5_frame.extend(modbus_rtu)
    
    # V5 checksum
    checksum = sum(v5_frame[1:]) & 0xFF
    v5_frame.append(checksum)
    v5_frame.append(0x15)
    
    # Send via TCP
    with socket.create_connection((logger_ip, logger_port), timeout=5) as sock:
        sock.send(v5_frame)
        response = sock.recv(1024)
    
    # Extract Modbus response
    modbus_resp = extract_modbus_from_v5(response)
    return parse_modbus_response(modbus_resp, count)
```

### Required Information
- **Logger IP**: Local IP of Deye Wi-Fi dongle (find via router or network scan)
- **Logger Port**: 8899
- **Logger SN**: 10-digit serial on dongle sticker (convert to 32-bit uint)
- **Slave ID**: Usually 1

---

## 3. MQTT over TLS (Cloud Bridge)

### Architecture
```
ESP32 --(WiFi)--> Local Network --(Internet)--> EMQX Cloud (TLS 8883)
                                                    |
                                          +---------+---------+
                                          |                   |
                                    deye/telemetry      deye/command
                                    (publish)           (subscribe)
```

### Connection Parameters
| Parameter | Value |
|-----------|-------|
| Host | EMQX Cloud endpoint (e.g., `j177d124.aka.eu-central-1.emqxsl.com`) |
| Port | 8883 (TLS) |
| Username | Your MQTT username |
| Password | Your MQTT password |
| CA Cert | EMQX root CA or `setInsecure()` for testing |

### Topics

#### `deye/telemetry` (Publish, every 5s)
```json
{
  "bat_v": 51.23,
  "bat_soc": 85,
  "bat_a": -5.20,
  "bat_w": -2650,
  "grid_w": 1200,
  "grid_v": 230.5,
  "load_w": 3850,
  "pv1_w": 2500,
  "pv2_w": 1800,
  "mode": 1,
  "ts": 1702387200
}
```

#### `deye/command` (Subscribe, JSON commands)
```json
{"cmd": "set_charge_current", "val": 60}
{"cmd": "set_discharge_current", "val": 80}
{"cmd": "set_grid_charge", "val": 1}
{"cmd": "set_work_mode", "val": 2}
{"cmd": "set_solar_sell", "val": 1}
{"cmd": "write_reg", "reg": 210, "val": 50}
```

#### `deye/ack` (Publish, command acknowledgment)
```json
{"cmd": "set_charge_current", "val": 60, "ok": true}
```

### Supported Commands
| Command | Parameters | LP1 Register | LP3 Register | Description |
|---------|------------|--------------|--------------|-------------|
| `set_charge_current` | `val` (A) | 210 | 108 | Max battery charge current |
| `set_discharge_current` | `val` (A) | 211 | 109 | Max battery discharge current |
| `set_grid_charge` | `val` (0/1) | 232 | 130 | Enable grid charge |
| `set_gen_charge` | `val` (0/1) | 231 | 127 | Enable generator charge |
| `set_work_mode` | `val` (0/1/2) | 244 | 142 | 0=Selling, 1=Zero Export Load, 2=Zero Export CT |
| `set_solar_sell` | `val` (0/1) | 247 | 145 | Allow export to grid |
| `set_gen_charge_current` | `val` (A) | — | 126 | Generator charge current |
| `write_reg` | `reg`, `val` | any | any | Direct register write |

---

## 4. Security Considerations

| Protocol | Encryption | Auth | Risk |
|----------|------------|------|------|
| RS485 Modbus | None | None | Physical access required |
| SolarMan V5 | None | Logger SN | LAN only, SN on sticker |
| MQTT TLS | TLS 1.2+ | User/Pass | Internet exposed |

### Recommendations
1. **Isolate inverter network** - Separate VLAN, no internet access for inverter
2. **Firewall Modbus ports** - Block 502, 8899 from untrusted networks
3. **Use TLS for MQTT** - Never use plaintext MQTT over internet
4. **Rotate credentials** - Change MQTT passwords periodically
5. **Monitor for unauthorized writes** - Log all FC 0x06/0x10 commands

---

## 5. Error Handling

### Modbus Exception Codes
| Code | Name | Meaning |
|------|------|---------|
| 0x01 | Illegal Function | FC not supported |
| 0x02 | Illegal Data Address | Register not mapped / WriteGuard reject |
| 0x03 | Illegal Data Value | Value out of range |
| 0x04 | Slave Device Failure | Inverter internal error |

### Common Issues & Fixes
| Symptom | Cause | Fix |
|---------|-------|-----|
| Write returns 0x02 | Address not in WriteGuard whitelist | Only write to documented R/W registers |
| Read returns zeros | Wrong Slave ID / inverter offline | Check Slave ID=1, wiring, power |
| Wrong scale on power | Model-specific scaling | Check `grid_power_w` scale factor |
| U32/U64 word order wrong | Expecting little-endian words | Firmware uses hi-word first (big-endian words) |
| SolarMan V5 timeout | Wrong Logger SN / IP | Verify SN from sticker, IP from router |

---

## 6. Reference Implementations

| Language | Library | Link |
|----------|---------|------|
| C++ (ESP32) | ModbusMaster, PubSubClient | This repo: `examples/esp32_rs485_mqtt/` |
| Python | pymodbus | `scripts/parse_telemetry.py`, `scripts/write_setting.py` |
| ESPHome | Native | https://github.com/Lewa-Reka/esphome-deye-inverter |
| Home Assistant | Modbus integration | https://github.com/svitgrid/home-assistant-svitgrid |
| Node.js | modbus-serial | Community implementations |

---

## 7. Firmware Reverse Engineering

To analyze Deye/Svitgrid ESP32 firmware:

### Quick String Extraction
```bash
strings -n 6 firmware.bin | grep -E "http|mqtt|ws:|modbus|deye|svitgrid|register|topic"
```

### Convert .bin to .elf for Ghidra
```bash
# ESP32-S3
python3 esp32s3_image_parser.py show_partitions firmware.bin
python3 esp32s3_image_parser.py create_elf firmware.bin -o firmware.elf -p ota_0

# Generic ESP-Firmware-Toolbox
python3 -m esp_firmware_toolbox firmware.bin --output firmware.elf
```

### Ghidra Analysis
1. Import `.elf` → Auto Analyze
2. Window → Defined Strings → Search "modbus", "register", "0x"
3. XREF from strings to find polling functions
4. Decompile to C for register maps and protocol logic

**Tools:**
- esp32s3_image_parser: https://github.com/marcel-cd/esp32s3_image_parser
- ESP-Firmware-Toolbox: https://github.com/wilco375/ESP-Firmware-Toolbox
- Ghidra 11+: https://ghidra-sre.org (Xtensa for ESP32/ESP32-S3, RISC-V for ESP32-C3/C6)