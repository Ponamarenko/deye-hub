# Entity catalog from the ТЕХНІКА app

The Android app `ua.tehnika.monitor` (ТЕХНІКА Deye) v0.9.27-alpha build 58 ships a logical
catalog in `assets/entity-catalog.js`. Each entry maps a Home-Assistant-style entity to the
Modbus holding registers it reads.

This folder turns that file into data you can read and diff:

| File | Content |
|---|---|
| [`../data/entity_catalog.json`](../data/entity_catalog.json) | All five profile variants, plus statistics and field descriptions. |
| [`../data/entity_catalog.csv`](../data/entity_catalog.csv) | Flat table: one row per entity per distinct variant (1447 rows). |
| [`../scripts/extract_entity_catalog.js`](../scripts/extract_entity_catalog.js) | Generator for both files. |

Generate or regenerate from the repository root `deye-hub/`:

```bash
node modbus-registers/scripts/extract_entity_catalog.js \
  mobile/app/app/src/main/assets/entity-catalog.js
```

The script takes the source path as its only argument. The default path is the same file.

## Profiles and variants

The source file holds five variants. The script keeps all five and reports which ones are
byte-identical. It never merges a variant away.

| Variant | Family | Entities | Identical to |
|---|---|---:|---|
| `p1-0` | single phase | 199 | `p1-1`, `p1-2` |
| `p1-1` | single phase | 199 | `p1-0`, `p1-2` |
| `p1-2` | single phase | 199 | `p1-0`, `p1-1` |
| `p3-0` | three phase (LV) | 624 | — |
| `p3-1` | three phase (HV) | 624 | — |

`p3-0` and `p3-1` differ in two entries only:

| Entity | `p3-0` registers | `p3-1` registers |
|---|---|---|
| `today_losses_sensor` | 520, 529, 515, 521, 526, 514 | adds 536 |
| `total_losses_sensor` | 522, 523, 534, 535, 518, 519, 524, 525, 527, 528, 516, 517 | adds 537, 538 |

The CSV keeps one copy per distinct definition: `p1-0`, `p3-0`, `p3-1`.

## Entity fields

| Field | Meaning |
|---|---|
| `id` | Logical entity id in snake_case. |
| `name` | Human-readable name. |
| `group` | UI group: Info, PV, Grid, Load, Battery 1..20, Meter, Settings, Work Mode, BMS, Control, ... |
| `platform` | Home-Assistant platform: `sensor`, `number`, `switch`, `select`, `binary_sensor`, `datetime`, `time`. |
| `unit` | Display unit (`W`, `V`, `A`, `kWh`, `%`, `°C`, `Hz`, ...). Empty when dimensionless. |
| `registers` | Modbus holding-register addresses in decimal. |
| `rule` | Decoding rule id from the generated catalog. `0` means not decoded. It is **not** a scale factor. |
| `code` | Modbus function code. `3` in every row of this catalog (read holding registers). |
| `l` | Minimum device phase count (1 or 2). The entry does not apply below this value. |
| `mppt` | Minimum MPPT count (0..4). The entry does not apply below this value. |
| `disabled` | `true` when the app disables the entity by default. No entry in this catalog is disabled. |
| `pack` | Register pack index used by the app. |

## Statistics

Single phase (`p1-0`, 199 entities, registers 0..326):

- Platforms: sensor 99, number 60, select 16, switch 13, time 6, binary_sensor 4, datetime 1.
- Largest groups: Work Mode 53, Settings 38, Load 25, Meter 18, Grid 14, PV 13, BMS 12, Info 11.
- Two entries have no register address.

Three phase (`p3-0`, 624 entities, registers 0..10785):

- Platforms: sensor 479, number 62, binary_sensor 45, select 17, switch 14, time 6, datetime 1.
- Multi-battery: groups `Battery 1` to `Battery 20`, 19 entities each.
- Other large groups: Work Mode 55, Settings 38, PV 25, Grid 23, Meter 18, Info 13, BMS 13.
- Five entries have no register address.

## What this catalog does and does not give

- It gives logical names, units, groups and register addresses. Use it to find which register
  holds which value.
- It does not give the scale, signedness, word order or bit layout. The `rule` id points to a
  generator rule that is not in this repository. Read the value with the rules in
  [`SCALING.md`](SCALING.md) and the per-register rows in [`MODBUS_MAP.md`](MODBUS_MAP.md).
- It is a family map. It does not prove that an entry applies to a given suffix, power rating,
  hardware revision or firmware build. Check device type, phase count and MPPT count first.
- Every row is read-only reference. This catalog does not enable any write. `number`, `select`,
  `switch` and `time` entries describe settings the original app can write. Deye Hub keeps
  writes off until exact model evidence exists.

## Known conflict

Decimal 189 (`0x00BD`) is PV4 power in some ТЕХНІКА and independent LP1 sources, and battery
status in the legacy Deye Hub decoder. Do not decode it as battery status without
model-specific proof. See [`../../docs/PROJECT_HANDOFF.md`](../../docs/PROJECT_HANDOFF.md).
