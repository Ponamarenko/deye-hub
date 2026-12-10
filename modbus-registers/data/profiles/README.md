# Deye register profile exports

These CSV files are a structured export of the read-only entity metadata bundled with
**TEXHiKA Deye 0.9.27-alpha build 58** in
`mobile/test-apk/TEXHiKA-alfa/`.

| CSV | TEXHiKA profile | Source map | Entries |
|---|---|---|---:|
| `p1-0.csv` | 1-phase LP1, mod 0 | `deye_hybrid.yaml` | 199 |
| `p1-1.csv` | 1-phase LP1, mod 1 | `deye_hybrid.yaml` | 199 |
| `p1-2.csv` | 1-phase LP1, mod 2 | `deye_hybrid.yaml` | 199 |
| `p3-0.csv` | 3-phase LV, mod 0 | `deye_p3.yaml` | 624 |
| `p3-1.csv` | 3-phase HV, mod 1 | `deye_p3.yaml` | 624 |

## Column meanings

- `registers_decimal` / `registers_hex`: all register addresses listed for that entity.
  A semicolon separates multiple addresses.
- `decode_rule_id`: opaque rule number from TEXHiKA's generated catalog. It is **not**
  a scale factor. Use the referenced YAML definition to interpret type, signedness,
  scale, word order, validation and any multi-register formula.
- `function_code`: the TEXHiKA metadata marks these catalog rows for FC03.
- `phase_index` and `mppt_index`: applicability hints from the catalog.
- `catalog_access=READ_ONLY_REFERENCE`: this export never grants write permission.
  Settings/control rows are included for reference only.

## Important profile comparisons

- `p1-0`, `p1-1`, and `p1-2` contain exactly the same 199 entity definitions and
  register addresses. Their difference is the selected `mod` variant used by the
  source profile's scale arrays; they are not three different address maps.
- `p3-0` and `p3-1` contain the same main register layout. In this TEXHiKA export,
  only the two calculated "Today/Total Losses" rows differ. The source YAML selects
  LV/HV scale variants (for example PV and battery power [1, 10], battery voltage
  [0.01, 0.1]) using the profile mod.
- These are family maps, not a guarantee that every field applies to every suffix,
  power rating, hardware revision or firmware version. Check detected device type,
  phase count, MPPT count and exact SKU before polling optional fields.

## Source files

1. Uploaded application metadata:
   `mobile/test-apk/TEXHiKA-alfa/ТЕХНіКА.·.Deye.ver.0.9.27-alpha.build.58/assets/entity-catalog.js`
   and `profiles.js`.
2. Independent profile definitions:
   - https://github.com/davidrapan/ha-solarman/blob/main/custom_components/solarman/inverter_definitions/deye_hybrid.yaml
   - https://github.com/davidrapan/ha-solarman/blob/main/custom_components/solarman/inverter_definitions/deye_p3.yaml
3. Deye official manuals/product documentation are linked from
   https://www.deyeinverter.com/download/product-manual/

**Safety:** all rows in this export are reference/read-only. No FC10 writes, settings
writes, TOU writes, or automatic profile activation are authorized by these files.
