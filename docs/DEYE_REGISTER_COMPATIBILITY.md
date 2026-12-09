# Deye register compatibility and firmware profile audit

Audit date: 2026-12-09  
Scope: ESP32-S3 firmware only. No inverter writes, no live probing, no server/mobile/web changes.

## Executive result

The firmware must not treat a single Deye register map as universal. The current code combines a generic single-phase decoder, a family-level register list, and settings/write addresses whose applicability is not established for every model.

The safe design is a profile registry plus an evidence-aware register catalog. A transport (BLE WiBLE, Solarman V5 TCP, or RS-485 RTU) carries Modbus frames only; it must never select register meaning, scaling, or write permission.

Until an exact profile is identified and supported by model-specific evidence:
- expose only identity fields and explicitly confirmed common read-only fields;
- report unknown fields as absent/unknown, never as zero;
- do not infer scale from power-balance heuristics;
- block every write, including generic register writes.

## Sources reviewed

### Deye Hub repository
- `docs/deye-protocol-and-registers.md`
- `firmware/src/protocol/DeyeProtocol.h/.cpp`
- `firmware/src/protocol/WriteGuard.h/.cpp`
- `firmware/src/transport/IModbusTransport.h`
- `firmware/src/transport/BleWibleTransport.h/.cpp`
- `firmware/src/transport/Rs485Transport.h/.cpp`
- `firmware/src/transport/SolarmanV5Transport.h/.cpp`
- `firmware/src/transport/TransportManager.h/.cpp`
- `modbus-registers/data/registers.json`, `registers.csv`
- `modbus-registers/docs/MODBUS_MAP.md`, `SCALING.md`

### SunLink repository
- `sunlink-svitgrid/docs/modbus-register-map.md`
- `sunlink-svitgrid/docs/stages/stage62-parameter-catalog.json`
- `sunlink-svitgrid/docs/stages/stage64-parameter-catalog.json`
- `sunlink-svitgrid/docs/stages/stage94-am3-register-evidence.md`
- `sunlink-svitgrid/docs/research/deye-am3-official-evidence.md`
- `sunlink-svitgrid/docs/research/deye-am3-manual-extract.txt`

The official AM3 user manual V3.3.0 applies to SUN-10K/12K-SG02LP1-EU-AM3, but contains no Modbus register map, function codes, scales, or register addresses. It confirms user-menu feature semantics only. Independent third-party maps are family-level evidence, not exact AM3 confirmation.

## Evidence classes

| Class | Meaning | Firmware policy |
|---|---|---|
| `CONFIRMED_MODEL` | Verified against official model-specific protocol documentation or repeatable physical evidence for exact model + firmware | May be enabled according to access policy |
| `CONFIRMED_FAMILY` | Strong evidence for a named model family, but not exact SKU/firmware | Read only when the selected family profile explicitly allows it; never inherit write permission |
| `INDEPENDENT_SOURCE` | Independent implementation/documentation agrees, but no model-specific confirmation | Candidate/read-only only; label as provisional |
| `CODE_ONLY` | Exists only in current code or an inherited legacy map | Disabled until corroborated |
| `UNKNOWN` | No reliable address/meaning/type/scale evidence | Do not query/decode |
| `CONFLICT` | Sources disagree on address, meaning, type, scale, or applicability | Hard-disabled; no reads for semantic decoding and no writes |

Evidence is per register property, not merely per address. Address, type, signedness, word order, scale, unit, meaning, model applicability, and access must each be traceable.

## Model/profile findings

### 1. Generic Deye single-phase hybrid map in Deye Hub

The current `DeyeProtocol` assumes a single-phase hybrid map:
- identity: device type at 0, serial ASCII at 3..7;
- status at 59;
- energy block at 70..84;
- PV total at 96..97;
- PV voltage/current and alarm block around 101..112;
- grid voltage block at 150;
- power block at 166;
- battery block at 182;
- settings block 206..248.

The protocol comment groups SG01/SG02/SG03LP1, but the code does not prove that these families share every field, scale, or setting. Treat this as a legacy candidate profile, not a universal Deye profile.

### 2. SG02LP1 family

SunLink's independent map and Deye Hub's generic map share several useful telemetry addresses:
- 183 battery voltage;
- 184 battery SOC;
- 186/187 PV1/PV2 power;
- 150 grid voltage L1;
- 96..97 total PV energy.

SunLink's SG02LP1 map additionally lists PV3 power at 188 (for 10/12 kW three-MPPT models), PV3 voltage/current at 113/114, and TOU groups 248..279.

These matches justify a dedicated SG02LP1 family profile candidate, but do not establish exact AM3 applicability or a universal Deye map.

### 3. Exact SUN-12K-SG02LP1-EU-AM3

The official Deye user manual V3.3.0 (document 30240301003929) applies to this exact model, but is not a Modbus map. The SunLink Stage 94 audit found no accessible official AM3 register protocol document.

The AM3 audit also records scale differences reported by an independent implementation: grid/CT/load power may use 10 W per LSB and battery current 0.1 A per LSB, unlike the documented AM2 assumptions. This is a warning requiring confirmation, not a confirmed AM3 scale.

Therefore the exact AM3 profile remains incomplete. Do not promote family evidence to `CONFIRMED_MODEL`.

## Critical address and scale conflicts

### TOU register block

Independent SG02LP1-family maps agree on this layout:
- 248: TOU master enable;
- 250..255: six slot times;
- 256..261: six slot powers;
- 262..267: six slot voltages;
- 268..273: six slot SOC targets;
- 274..279: six slot charge flags.

An older/legacy interpretation treated 256 as SOC. That is inconsistent with the independent TOU block, where 256 is slot-1 power and SOC slot 1 is 268. Because the exact AM3 register map is unavailable, the entire TOU block is `CONFLICT` for exact AM3 and write-forbidden. Do not resolve this by guessing.

### Settings 230 / 232 / 233

SunLink Stage 94 records a semantic conflict:
- legacy gateway: 230 = max solar power limit, 232 = max charge current, 233 = max discharge current;
- independent single-phase family map: 230 = grid charge current, 210 = max charge current, 211 = max discharge current; no corresponding single-phase max-solar-power control.

These addresses must not be enabled as generic write commands.

### Scale autodetection

The current decoder guesses coarse power/current scales from load balance and P/U relationships. Such heuristics can be distorted by CT orientation, export sign, generator input, meter topology, sampling skew, and model differences. Scale belongs in a selected model/family profile and must remain unknown if evidence is insufficient.

## Initial compatibility matrix

| Parameter | Deye Hub generic candidate | SG02LP1 family source | Exact AM3 | Decision |
|---|---:|---:|---|---|
| Device type | 0 | 0 | Not protocol-confirmed | Identity probe candidate only |
| Serial | 3..7 | 3..7 | Not protocol-confirmed | Identity probe candidate only |
| Battery voltage | 183 (0.01 V) | 183 (0.01 V) | Family evidence only | Read-only family candidate |
| Battery SOC | 184 (1%) | 184 (1%) | Family evidence only | Read-only family candidate |
| PV1 power | 186 (1 W) | 186 (1 W) | Family evidence only | Read-only family candidate |
| PV2 power | 187 (1 W) | 187 (1 W) | Family evidence only | Read-only family candidate |
| PV3 power | Not decoded as separate field | 188 (1 W; 10/12 kW 3 MPPT) | Family evidence only | Enable only on matching profile |
| Grid voltage L1 | 150 (0.1 V) | 150 (0.1 V) | Family evidence only | Read-only family candidate |
| Grid/CT/load power | 169/172/178 in generic block | 167/169 and 10 W scale warning | Scale unconfirmed | Profile-specific; no heuristic |
| Battery current | 191 (0.01/0.1 A heuristic) | 191 (0.01 A map) | 0.1 A reported for AM3 | Scale unresolved |
| Total PV energy | 96..97 (0.1 kWh) | 96..97 (0.1 kWh) | Family evidence only | Read-only family candidate |
| TOU enable | 248 | 248 | Exact model unconfirmed | Disabled for AM3 |
| TOU slot-1 power | 256 | 256 | Exact model unconfirmed | Conflict-sensitive; write disabled |
| TOU slot-1 SOC | Legacy conflict at 256 | 268 | Exact model unconfirmed | Do not alias 256 to SOC |
| Max charge current | 210 | 210 independent map | Exact model unconfirmed | No writes |
| Max discharge current | 211 | 211 independent map | Exact model unconfirmed | No writes |
| Grid charge current | 230 | 230 independent map | Exact model unconfirmed | No writes |
| Legacy 232/233 settings | 232/233 legacy | Conflicting meaning | Unconfirmed | Hard-disabled |

## Firmware architecture required

### Transport boundary
Each transport implements only:
- connect/disconnect/status;
- Modbus FC03 and FC10 frame transfer;
- framing/CRC/response validation;
- transport-specific payload limits and timeouts.

BLE, Solarman V5, and RS-485 must produce the same validated Modbus response bytes. They must not know register meanings or scales.

### Identification
Collect, where supported:
- device type;
- protocol version;
- inverter serial;
- logger serial separately from inverter serial;
- optional model string/fingerprint.

Identification must distinguish unknown, partial, and verified identities. A logger serial is not an inverter model identifier.

### Profile registry
Select exact SKU profile only when identity evidence is sufficient. Otherwise fall back to a family profile with an explicit limited read-only set. Unknown devices get identity-only safe mode. Do not silently fall back to a generic single-phase settings map.

### Register catalog
Each entry must contain:
- stable parameter ID;
- address and register count;
- wire type, signedness, word/byte order;
- scale and offset (or explicit unknown);
- unit and decoder;
- supported profile IDs;
- read permission and write permission;
- evidence class, source reference, notes, and conflicts.

### Writes
The current generic WriteGuard is not a substitute for profile authorization. A write must require all of:
1. exact model profile selected;
2. register entry marked writable for that exact profile;
3. `CONFIRMED_MODEL` write evidence;
4. validated range/mask and command semantics;
5. local lock/read-only gates and rate limiting;
6. FC10 response validation and delayed read-back verification.

Until these conditions are met, firmware-wide write capability remains disabled. No live write tests are part of this audit.

## Transport defects to fix before profile integration

1. **BLE notifications are not assembled.** `notifyCallback` is empty, so the current implementation cannot reliably complete `AT+DTYPE` or fragmented `AT+INVDATA` responses. Implement a bounded per-instance receive buffer, response-state reset, exact expected Modbus response length (including 5-byte exception frames), timeout, overflow handling, and synchronization. Do not assume newline terminates INVDATA replies.
2. **RS-485 connect recursion.** `connect()` calls `readHoldingRegisters()`, while `readHoldingRegisters()` calls `connect()` when disconnected. Separate physical UART initialization from a low-level probe or mark the link initialized before probing, with deterministic cleanup on failure.
3. **UART pin reinitialization.** `TransportManager` configures UART1 pins, but `Rs485Transport::connect()` calls `serial.begin(..., -1, -1)`, which can override the configured RX/TX pins. The transport must own an explicit UART configuration or leave the manager's configuration untouched.
4. **RS-485 RTU validation.** Validate exact response length, CRC, slave, function, byte count, and exception frames. Do not accept arbitrary trailing bytes as a valid frame.
5. **Transport selection.** Current manager selects one configured mode; it does not auto-discover all links. Keep a single active transport and never issue concurrent Modbus transactions over multiple physical paths to the same inverter. Automatic fallback, if added, must disconnect the old transport before opening the next.

## Implementation order

1. Land this evidence/catalog baseline.
2. Repair BLE and RS-485 transport framing/lifecycle, with host-side tests or deterministic test doubles.
3. Add profile registry and profile-bound register catalog; preserve the old decoder only behind an explicitly named legacy profile.
4. Refactor telemetry/settings decoding to consume catalog metadata; remove heuristic scale detection.
5. Gate every write through exact-profile evidence and leave all unverified model writes disabled.
6. Build firmware and run protocol unit tests. Hardware validation is separate and must be read-only first.

## Non-goals and safety

- No Home Assistant runtime dependency.
- No second Modbus master against a live inverter.
- No live inverter probing or writes in this change.
- No claim that every Deye model is supported merely because it shares a transport or a few register addresses.
