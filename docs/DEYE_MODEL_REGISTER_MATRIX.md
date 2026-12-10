# Deye model-to-register-profile matrix (research export)

Research snapshot: 2026-12-10.

This matrix combines (1) the TEXHiKA 0.9.27-alpha build 58 profile catalog committed
to this repository, (2) the independent `deye_hybrid.yaml` and `deye_p3.yaml`
definitions, (3) the repository's Deye V1.19 protocol document and existing
compatibility audit, and (4) official Deye product manuals/specifications.

**This is a register-map research catalogue, not a statement that every model below
has been physically validated.** The selected family map must still be checked against
the inverter's identity, phase count, MPPT count and firmware. Unknown/unsupported
models remain identity-only in production firmware.

## 1. Model family matrix

| Model family from selector | Candidate profile | Evidence level | What can safely be concluded |
|---|---|---|---|
| `SUN-xxK-SG01LP1-EU` | `p1-{mod}` / `deye_hybrid.yaml` | Family candidate | Covered by generic SG0*LP1 map; no exact SKU-specific test record in the sources reviewed. |
| `SUN-xxK-SG02LP1-EU-AM2` | `p1-{mod}` / `deye_hybrid.yaml` | Family candidate | SG02LP1 family is covered; do not assume AM2 and AM3 have identical scales. |
| `SUN-xxK-SG02LP1-EU-AM3` | `p1-{mod}` / `deye_hybrid.yaml` | Reported family support; exact map incomplete | TEXHiKA and independent projects list the LP1 family. AM3 has 3 MPPT on 10/12 kW models; use detected MPPT count. Exact AM3 Modbus scales are not confirmed by the official user manual. |
| `SUN-xxK-SG03LP1-EU` | `p1-{mod}` / `deye_hybrid.yaml` | Family candidate | Included by the broad SG0*LP1 family definition; exact SKU-specific test not located. |
| `SUN-xxK-SG05LP1-EU` | `p1-{mod}` / `deye_hybrid.yaml` | Strong family evidence | Independent project reports testing on SUN-6K-SG05LP1-EU-AM2-P; still verify exact suffix/firmware before production activation. |
| `SUN-xxK-SG04LP1-EU-SM1 / SM2` | `p1-{mod}` / `deye_hybrid.yaml` | Provisional family candidate | Generic LP1 map is a starting point only; exact SM1/SM2 register compatibility is not established in the reviewed sources. |
| `SUN-xxK-SG06LP1-EU-SM1 / SM2` | `p1-{mod}` / `deye_hybrid.yaml` | Provisional family candidate | Newer LP1 family; no exact register-map test located. Do not activate beyond identity until verified. |
| `SUN-xxK-SG01LP1-US` | **No automatic p1 activation** | Unknown / regional variant | US split-phase product variant must not be assumed equivalent to the EU single-phase LP1 map. Keep identity-only until a matching protocol profile is confirmed. |
| `SUN-xxK-SG04LP3-EU` | `p3-0` / `deye_p3.yaml` | Family evidence; source-tested | The independent YAML explicitly names SG04LP3 and reports testing on a 12K-SG04LP3. Three-phase LV profile. |
| `SUN-xxK-SG05LP3-EU-SM2` | `p3-0` / `deye_p3.yaml` | Reported family support | Independent local-integration project reports SG05LP3-SM2 working; exact model/firmware still needs validation. |
| `SUN-xxK-SG01HP3-EU-AM2` | `p3-1` / `deye_p3.yaml` | Family evidence; source-tested | The independent YAML explicitly names SG01HP3 AM2 and reports testing on a 25K-SG01HP3. Three-phase HV profile; read-only until exact SKU confirmation. |
| `SUN-xxK-SG02HP3-EU-AM3` | `p3-1` / `deye_p3.yaml` | Provisional family candidate | Same broad HP3 family definition, but no exact SG02HP3-AM3 test or model-specific Modbus document located. Keep read-only/identity-only pending verification. |

`{mod}` is the profile scale variant index, not a user-facing model name. For LP1,
TEXHiKA exposes mod 0/1/2; its three catalogs have identical register addresses.
The model suffix alone is not enough evidence to assign a mod index for every LP1
generation. For three-phase profiles, TEXHiKA labels p3-0 as LV mod 0 and p3-1 as
HV mod 1.

## 2. Five source profiles exported from TEXHiKA

| Profile | Family | Rows | Unique addresses | Address range (decimal) | Notes |
|---|---|---:|---:|---:|---|
| p1-0 | 1-phase LP1, mod 0 | 199 | 209 | 0–326 | Same addresses as p1-1/p1-2 |
| p1-1 | 1-phase LP1, mod 1 | 199 | 209 | 0–326 | Same addresses as p1-0/p1-2 |
| p1-2 | 1-phase LP1, mod 2 | 199 | 209 | 0–326 | Same addresses as p1-0/p1-1 |
| p3-0 | 3-phase LV, mod 0 | 624 | 815 | 0–10785 | Includes battery-pack telemetry blocks |
| p3-1 | 3-phase HV, mod 1 | 624 | 815 | 0–10785 | Same primary layout; two derived loss rows differ |

CSV files are in `modbus-registers/data/profiles/`. These are rows/entities, not a
count of individual register words. Multi-register fields have multiple addresses in
one row.

## 3. Key LP1 register groups (decimal / hexadecimal)

| Function | Decimal | Hex | Type / scale from independent YAML | Notes |
|---|---:|---:|---|---|
| Device type | 0 | 0x0000 | U16 | 0x0300 / 0x0003 identifies single-phase hybrid family |
| Serial number | 3–7 | 0x0003–0x0007 | ASCII words | Inverter serial, not logger serial |
| Device state | 59 | 0x003B | U16 enum | 0 standby, 1 self-test, 2 normal, 3 alarm, 4 fault |
| PV daily energy | 108 | 0x006C | U16 ×0.1 kWh | |
| PV total energy | 96–97 | 0x0060–0x0061 | U32 ×0.1 kWh | Low-word-first in source protocol |
| PV1/PV2/PV3/PV4 power | 186–189 | 0x00BA–0x00BD | U16 ×1 W | MPPT applicability depends on detected device |
| PV1–PV4 voltage/current | 109–116 | 0x006D–0x0074 | U16 ×0.1 V/A | Not every SKU has four MPPTs |
| Battery temperature | 182 | 0x00B6 | U16, (raw−1000)×0.1 °C | |
| Battery voltage / SOC | 183 / 184 | 0x00B7 / 0x00B8 | U16 ×0.01 V / ×1% | |
| Battery power / current | 190 / 191 | 0x00BE / 0x00BF | S16 ×1 W / model mod scale | Current scale in source: 0.01/0.01/0.1 A by mod |
| Grid voltage / frequency | 150 / 79 | 0x0096 / 0x004F | U16 ×0.1 V / ×0.01 Hz | |
| Grid / CT / load power | 169 / 172 / 178 | 0x00A9 / 0x00AC / 0x00B2 | S16, source scale [1,10,10] W by mod | Do not infer the mod from power-balance heuristics |
| Battery daily charge/discharge | 70 / 71 | 0x0046 / 0x0047 | U16 ×0.1 kWh | |
| Battery total charge/discharge | 72–75 | 0x0048–0x004B | U32 ×0.1 kWh | |
| Grid daily import/export | 76 / 77 | 0x004C / 0x004D | U16 ×0.1 kWh | |
| Grid total import/export | 78,80 / 81–82 | 0x004E,0x0050 / 0x0051–0x0052 | U32 ×0.1 kWh | Import pair is non-consecutive |
| Load daily/total energy | 84 / 85–86 | 0x0054 / 0x0055–0x0056 | U16/U32 ×0.1 kWh | |

## 4. Key three-phase LV/HV register groups (decimal / hexadecimal)

The `deye_p3.yaml` map uses a different address space from LP1. Do not reuse LP1
addresses for three-phase devices.

| Function | Decimal | Hex | Type / scale from independent YAML | Notes |
|---|---:|---:|---|---|
| Device type | 0 | 0x0000 | U16 | 0x0500 LV 3-phase hybrid; 0x0006 HV 3-phase hybrid |
| Serial number | 3–7 | 0x0003–0x0007 | ASCII words | |
| Device rated power | 20–21 | 0x0014–0x0015 | U32 ×0.1 W (per source YAML) | See source YAML |
| Device state | 500 | 0x01F4 | U16 enum | |
| Battery temperature | 586 | 0x024A | U16, (raw−1000)×0.1 °C | |
| Battery voltage / SOC | 587 / 588 | 0x024B / 0x024C | U16 ×0.01 V (LV) / ×0.1 V (HV); SOC ×1% | |
| Battery power | 590 | 0x024E | S16 ×1 W (LV) / ×10 W (HV) | |
| Battery current | 591 (and secondary 594) | 0x024F (0x0252) | S16 ×0.01 A | |
| Grid L1/L2/L3 voltage | 598–600 | 0x0256–0x0258 | U16 ×0.1 V | |
| Grid frequency | 609 | 0x0261 | U16 (see YAML scale) | |
| Grid total power | 625 + 690 | 0x0271 + 0x02B2 | S16 pair / rule 4 | Multi-register signed composition; use YAML decoder |
| PV1–PV4 power | 672–675 | 0x02A0–0x02A3 | U16 ×1 W (LV) / ×10 W (HV) | |
| PV5–PV8 power | 727–730 | 0x02D7–0x02DA | U16 ×1/×10 W | Only models with these MPPTs |
| PV1–PV4 voltage/current | 676–683 | 0x02A4–0x02AB | U16 ×0.1 V/A | |
| PV daily energy | 529 | 0x0211 | U16 ×0.1 kWh (source profile variants) | |
| PV total energy | 534–535 | 0x0216–0x0217 | U32 ×0.1 kWh (source profile variants) | |
| Grid daily import/export | 520 / 521 | 0x0208 / 0x0209 | U16 ×0.1 kWh | |
| Grid total import/export | 522–525 | 0x020A–0x020D | U32 ×0.1 kWh | |
| Battery daily charge/discharge | 514 / 515 | 0x0202 / 0x0203 | U16 ×0.1 kWh | |
| Battery total charge/discharge | 516–519 | 0x0204–0x0207 | U32 ×0.1 kWh | |
| Load / output powers | 636, 694; 643, 699 | 0x027C, 0x02B6; 0x0283, 0x02BB | S16 pairs / rule 4 | Distinct load/UPS paths in YAML |

The three-phase catalog also contains BMS telemetry blocks for up to 20 battery packs
(roughly 10,500+ decimal addresses). Those rows are present in the CSV, but must not
be polled wholesale: query only blocks supported by the actual BMS topology.

## 5. Register conflicts identified during cross-check

| Profile/address | Source A | Source B | Safe handling |
|---|---|---|---|
| LP1 `0x00BD` (decimal 189) | TEXHiKA's p1 catalog lists it as PV4 power. The independent LP1 YAML also lists PV4 at this address. | The current Deye Hub legacy decoder interprets the same word as battery status. The independent YAML derives battery state from battery power and does not use 0x00BD for that state. | **CONFLICT.** Do not decode this address as battery status. Treat PV4 as applicable only when the detected inverter actually has a fourth MPPT; otherwise leave it unused. Do not change the firmware decoder until the exact model profile is validated. |
| LP1 `0x0100–0x0117` (decimal 256–279) | Independent family maps describe the TOU block (slot power begins at 256; slot SOC begins at 268). | Older legacy material labels 256 as SOC. | **CONFLICT** for exact AM3. Keep all TOU semantics read-only/disabled pending exact protocol evidence. |
| LP1 `0x00E6 / 0x00E8` (decimal 230 / 232) | Independent LP1 map describes grid-charge current / grid-charge enable. | Legacy gateway documentation assigns different meanings to some nearby settings. | Do not enable writes or infer setting meaning from the address alone. |
| LP1 `0x00A9 / 0x00AC / 0x00B2` (decimal 169 / 172 / 178) | YAML gives scale arrays [1,10,10] by mod. | Older project notes sometimes treat scale as a simple 1-or-10 heuristic. | Use an evidence-selected mod only; no runtime power-balance autodetection. |

## 6. Model-specific facts and limits

- Official Deye product documentation identifies the SG02LP1 AM2/AM3 lineup and its
  2/3 MPPT variants. In the 10/12 kW AM3 models, the datasheet specifies three MPPTs;
  therefore PV4 rows in the generic LP1 catalog are inapplicable to those devices.
- Official user manuals are product manuals, not Modbus protocol maps. They establish
  product features and electrical specifications, but do not prove register addresses,
  signedness, word order or Modbus scales.
- The source LP1 YAML explicitly gives model-mod scale arrays. For example,
  grid/CT/load power uses [1,10,10] W and battery current [0.01,0.01,0.1] A.
  The exact AM3 mod index must not be guessed from a displayed value.
- The source P3 YAML explicitly combines LP3 and HP3 in one file, using scale arrays
  such as [1,10] for PV/battery power and [0.01,0.1] for battery voltage. TEXHiKA
  labels the two variants p3-0 (LV mod 0) and p3-1 (HV mod 1).
- Existing Deye Hub audit still applies: exact AM3 Modbus map is not confirmed by the
  official manual; TOU 256–279 and settings 230/232/233 have conflicts. These settings
  remain read-only/disabled. This catalogue does not resolve those conflicts.

## 7. Firmware integration policy

1. Identify device type, rated phase count, MPPT count, and model/SKU before selecting
   a telemetry map. Do not select from the model dropdown label alone.
2. LP1: use the p1 family table only after identity is consistent; select a supported
   mod variant from device evidence, not power-balance heuristics.
3. LP3: p3-0 candidate; HP3: p3-1 candidate. Keep HP3 read-only until exact model
   validation. For new/unverified SM/AM suffixes, start identity-only.
4. Respect `phase_index` and `mppt_index` in the CSV; do not request nonexistent
   phases or MPPT channels.
5. Unknown register meaning, type, signedness, scale, word order or applicability =
   unknown. Never replace unknown with zero.
6. No register writes are enabled by these CSVs. FC10/write paths, TOU scheduling,
   grid/charge limits and work-mode controls remain blocked unless separately proven
   against the exact model and firmware.

## 8. Sources

- TEXHiKA Deye 0.9.27-alpha build 58, supplied by the repository owner:
  `mobile/test-apk/TEXHiKA-alfa/...`
- Independent LP1 family definition (source states SG0*LP1):
  https://github.com/davidrapan/ha-solarman/blob/main/custom_components/solarman/inverter_definitions/deye_hybrid.yaml
- Independent three-phase LP3/HP3 definition (source lists SG04LP3 and SG01HP3,
  references Modbus RTU V105.1 and V104.3.1, and reports test devices):
  https://github.com/davidrapan/ha-solarman/blob/main/custom_components/solarman/inverter_definitions/deye_p3.yaml
- Deye official SG02LP1 AM2/AM3 product page:
  https://www.deyeinverter.com/product/hybrid-inverter-1/sun7-6-8-10-12ksg02lp1euam2-am3-7-612kw-single-phase-2-mppt-hybrid-inverter-lv-battery-supported.html
- Deye official manuals index:
  https://www.deyeinverter.com/download/product-manual/
- Existing project audit:
  `docs/DEYE_REGISTER_COMPATIBILITY.md` and `docs/deye-protocol-and-registers.md`.

