# Protocol Details

## Modbus TCP

- **Port**: 8899 (default), 502 (standard)
- **Unit ID**: 1 (default), configurable
- **Function Codes**:
  - `0x03` — Read Holding Registers (all telemetry + settings)
  - `0x10` — Write Multiple Registers (whitelisted settings only)
- **Byte Order**: Big-endian (within a 16-bit word)
- **Word Order (U32/U64)**: Low-word first (register N = low, N+1 = high)
- **Register addressing**: 0-based (0x0000 = register 0)

### Read Request (FC 0x03)
```
Request:  [Unit ID] [0x03] [Start Addr Hi] [Start Addr Lo] [Count Hi] [Count Lo] [CRC]
Response: [Unit ID] [0x03] [Byte Count] [Data...] [CRC]
```

### Write Request (FC 0x10)
```
Request:  [Unit ID] [0x10] [Start Addr Hi] [Start Addr Lo] [Count Hi] [Count Lo] [Byte Count] [Data...] [CRC]
Response: [Unit ID] [0x10] [Start Addr Hi] [Start Addr Lo] [Count Hi] [Count Lo] [CRC]
```

### WriteGuard (Firmware Protection)
The firmware enforces a whitelist in `WriteGuard.cpp`. Only these addresses accept FC 0x10:
- 0x00CE, 0x00D2, 0x00D3, 0x00D9, 0x00DA, 0x00DB, 0x00E5, 0x00E6
- 0x00E7, 0x00E8, 0x00F3, 0x00F4, 0x00F5, 0x00F8, 0x0118, 0x0125

Any write to other addresses returns **Modbus Exception 0x02 (Illegal Data Address)**.

## SolarMan V5

The Android app uses SolarMan V5 for auto-discovery and communication.

### Key Points
- **Local LAN protocol** — no internet required
- **Port**: 8899 (same as Modbus TCP)
- **Discovery**: Broadcast/multicast to find loggers
- **Authentication**: Logger SN + challenge-response
- **Encryption**: None (plaintext on local network)

### Frame Structure (simplified)
```
Header:  0x55 0xAA (or 0xAA 0x55)
Length:  2 bytes
Seq:     2 bytes
Cmd:     1 byte (0x01=read, 0x02=write, 0x03=heartbeat...)
Data:    Variable
CRC:     2 bytes (Modbus CRC16)
End:     0x0D 0x0A
```

### Common Commands
| Cmd | Direction | Description |
|---|---|---|
| 0x01 | App→Logger | Read registers (FC03 wrapper) |
| 0x02 | App→Logger | Write registers (FC10 wrapper) |
| 0x03 | Logger→App | Heartbeat / Status |
| 0x04 | App→Logger | Login / Auth |
| 0x05 | Logger→App | Data push (telemetry) |

### Android App Usage
1. **Discovery**: `native('discover', port)` — scans LAN for SolarMan loggers
2. **Connect**: `native('connect', {...})` — authenticates, starts polling
3. **Telemetry**: Received via `window.onTelemetry` callback (JSON)
4. **Settings Read**: `native('readSettings')` — FC03 for settings registers
5. **Settings Write**: Not implemented in app (read-only UI)

## Connection Modes in Android App

### Simple Mode (SolarMan V5)
- Auto-discovery on LAN
- PIN-protected reconnection
- Automatic register polling
- No manual IP/port entry

### Advanced Mode (Modbus TCP)
- Manual IP, Port, Unit ID entry
- Direct Modbus TCP frames
- Same register map as Simple Mode

## Polling Intervals (from firmware)

| Data Type | Interval |
|---|---|
| Telemetry (PV, Battery, Grid, Load) | ~5-10 seconds |
| Settings (read once on connect) | On demand |
| Alarms/Faults | Every poll |
| Energy totals | Every poll |

## Error Handling

### Modbus Exceptions
| Code | Name | Meaning |
|---|---|---|
| 0x01 | Illegal Function | FC not supported |
| 0x02 | Illegal Data Address | Address not in map / WriteGuard reject |
| 0x03 | Illegal Data Value | Value out of range |
| 0x04 | Slave Device Failure | Inverter error |

### Common Issues
1. **Write returns 0x02** — Address not in WriteGuard whitelist
2. **Read returns 0x00 values** — Inverter not responding / wrong Unit ID
3. **Scale wrong** — Check model-specific scale for power registers
4. **U32/U64 word order** — Firmware uses low-word first

## Security Notes

- **No encryption** on Modbus TCP or SolarMan V5 (local LAN only)
- **No authentication** on Modbus TCP (anyone on LAN can read/write)
- **SolarMan V5** has weak challenge-response (SN-based)
- **Recommendation**: Isolate inverter on separate VLAN, firewall Modbus port