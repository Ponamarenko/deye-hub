'use strict';
// Extract the logical entity catalog from the TEXHiKA Android app (assets/entity-catalog.js).
//
// The source file holds five profile variants: p1-0, p1-1, p1-2 (single phase) and
// p3-0, p3-1 (three phase). This script keeps every variant as it is and reports
// which variants are byte-identical, so no metadata is silently dropped.
//
// Usage (from the repository root deye-hub/):
//   node modbus-registers/scripts/extract_entity_catalog.js [path/to/entity-catalog.js]
//
// Output:
//   data/entity_catalog.json  full catalog, all profiles, plus statistics
//   data/entity_catalog.csv   flat table of the distinct variants only

const fs = require('fs');
const path = require('path');

const inputPath =
  process.argv[2] || path.join('mobile', 'app', 'app', 'src', 'main', 'assets', 'entity-catalog.js');
const outDir = path.join(__dirname, '..', 'data');

const src = fs.readFileSync(inputPath, 'utf8');
const code = src
  .replace('})();', 'global.__profiles = profiles;})();')
  .replace('window.DirectEntityCatalog', 'global.__DirectEntityCatalog');
eval(code);

const profiles = global.__profiles;
if (!profiles) {
  console.error('profiles not found in', inputPath);
  process.exit(1);
}

const FAMILIES = {
  p1: {
    label: 'Single phase (hybrid, 1-2 MPPTs)',
    variants: ['p1-0', 'p1-1', 'p1-2']
  },
  p3: {
    label: 'Three phase (3 phases, up to 4 MPPTs, multi-battery)',
    variants: ['p3-0', 'p3-1']
  }
};

// Find the variant that a given variant is byte-identical to (itself if unique).
function identicalTwin(key) {
  const json = JSON.stringify(profiles[key]);
  for (const other of Object.keys(profiles)) {
    if (other !== key && JSON.stringify(profiles[other]) === json) return other;
  }
  return null;
}

// List entity ids that differ between two variants.
function entityDifferences(a, b) {
  const objs = [profiles[a], profiles[b]];
  const count = Math.max(objs[0].length, objs[1].length);
  const out = [];
  for (let i = 0; i < count; i++) {
    const left = objs[0][i];
    const right = objs[1][i];
    if (JSON.stringify(left) !== JSON.stringify(right)) {
      out.push({
        index: i,
        id: (left && left.id) || (right && right.id) || null,
        registers: {
          [a]: left ? left.registers : null,
          [b]: right ? right.registers : null
        }
      });
    }
  }
  return out;
}

// Group profile keys into lists of byte-identical variants.
function groupIdenticalVariants() {
  const groups = [];
  for (const key of Object.keys(profiles)) {
    const json = JSON.stringify(profiles[key]);
    const hit = groups.find((g) => g.json === json);
    if (hit) hit.keys.push(key);
    else groups.push({ json, keys: [key] });
  }
  return groups.map((g) => g.keys);
}

function statistics(entities) {
  const sum = (map) => Object.fromEntries(Object.entries(map).sort((x, y) => y[1] - x[1]));
  const platform = {};
  const group = {};
  const rule = {};
  const unit = {};
  let disabled = 0;
  let noRegisters = 0;
  let minReg = Infinity;
  let maxReg = -1;
  for (const e of entities) {
    platform[e.platform] = (platform[e.platform] || 0) + 1;
    group[e.group] = (group[e.group] || 0) + 1;
    rule[e.rule] = (rule[e.rule] || 0) + 1;
    unit[e.unit || '(none)'] = (unit[e.unit || '(none)'] || 0) + 1;
    if (e.disabled) disabled += 1;
    if (!e.registers || e.registers.length === 0) {
      noRegisters += 1;
    } else {
      for (const r of e.registers) {
        if (r < minReg) minReg = r;
        if (r > maxReg) maxReg = r;
      }
    }
  }
  return {
    entity_count: entities.length,
    platforms: sum(platform),
    groups: sum(group),
    decode_rules: sum(rule),
    units: sum(unit),
    disabled_by_default: disabled,
    without_registers: noRegisters,
    register_range_decimal: noRegisters === entities.length ? null : [minReg, maxReg]
  };
}

const familiesOut = {};
const csvVariants = [];
for (const [family, def] of Object.entries(FAMILIES)) {
  const variants = def.variants.filter((v) => profiles[v]);
  const missing = def.variants.filter((v) => !profiles[v]);
  const base = variants[0];
  const differing = {};
  for (const v of variants.slice(1)) {
    const diff = entityDifferences(base, v);
    if (diff.length) differing[v] = diff;
  }
  familiesOut[family] = {
    label: def.label,
    variants,
    missing_variants: missing,
    all_variants_identical: Object.keys(differing).length === 0,
    differences_from: { base, differing_variants: differing },
    statistics: statistics(profiles[base])
  };
  // CSV keeps one copy per distinct variant.
  for (const v of variants) {
    if (identicalTwin(v) && csvVariants.some((x) => JSON.stringify(profiles[x]) === JSON.stringify(profiles[v]))) {
      continue;
    }
    csvVariants.push(v);
  }
}

const meta = {
  source:
    'Android app ua.tehnika.monitor (ТЕХНІКА Deye) v0.9.27-alpha build 58, assets/entity-catalog.js',
  extracted_at: '2026-12-10',
  schema:
    'Home-Assistant-style logical entities mapped to Modbus holding-register addresses. ' +
    'Metadata only: never authorizes a write and never fabricates a live value.',
  profile_keys: Object.keys(profiles),
  profile_sizes: Object.fromEntries(Object.keys(profiles).map((k) => [k, profiles[k].length])),
  identical_variants: groupIdenticalVariants(),
  identical_variants_note: 'Each inner list holds variants with byte-identical entity definitions.',
  families: familiesOut,
  total_entities_distinct: csvVariants.reduce((n, v) => n + profiles[v].length, 0),
  field_descriptions: {
    id: 'Logical entity id (snake_case).',
    name: 'Human-readable entity name.',
    group: 'UI group (Info, PV, Battery, Grid, Load, Settings, Work Mode, BMS, Meter, ...).',
    platform:
      'Home-Assistant platform type: sensor, number, switch, select, binary_sensor, datetime, time.',
    unit: 'Display unit (W, V, A, kWh, %, °C, Hz, ...). Empty string when dimensionless.',
    registers: 'Modbus holding-register addresses (decimal) used by this entity.',
    rule: 'Decoding rule id from the generated catalog (0 = not decoded). Not a scale factor.',
    code: 'Modbus function code (3 = FC03 read holding registers).',
    l: 'Minimum device phase count (1 or 2). The entity does not apply below this value.',
    mppt: 'Minimum MPPT count (0..4). The entity does not apply below this value.',
    disabled: 'True when the source app disables the entity by default.',
    pack: 'Register pack index used by the source app.'
  },
  safety:
    'READ-ONLY reference. No FC10/FC06 write, no settings change and no automatic profile ' +
    'activation is authorized by this catalog. Write support must be verified per model and ' +
    'firmware separately.'
};

const out = {
  meta,
  profiles: Object.fromEntries(
    Object.keys(profiles).map((k) => [
      k,
      {
        entity_count: profiles[k].length,
        identical_to: identicalTwin(k),
        entities: profiles[k]
      }
    ])
  )
};

fs.mkdirSync(outDir, { recursive: true });
fs.writeFileSync(path.join(outDir, 'entity_catalog.json'), JSON.stringify(out, null, 2), 'utf8');

// Flat CSV of the distinct variants.
const header = [
  'profile',
  'id',
  'name',
  'group',
  'platform',
  'unit',
  'registers',
  'rule',
  'code',
  'l',
  'mppt',
  'disabled',
  'pack'
];
const escape = (value) => {
  const s = String(value);
  return /[",\n;]/.test(s) ? '"' + s.replace(/"/g, '""') + '"' : s;
};
const lines = [header.join(',')];
let rowCount = 0;
for (const key of csvVariants) {
  for (const e of profiles[key]) {
    lines.push(
      [
        key,
        e.id,
        e.name,
        e.group,
        e.platform,
        e.unit,
        e.registers.join(';'),
        e.rule,
        e.code,
        e.l,
        e.mppt,
        e.disabled,
        e.pack
      ]
        .map(escape)
        .join(',')
    );
    rowCount += 1;
  }
}
fs.writeFileSync(path.join(outDir, 'entity_catalog.csv'), lines.join('\n') + '\n', 'utf8');

console.log('Wrote', path.join(outDir, 'entity_catalog.json'));
console.log('Wrote', path.join(outDir, 'entity_catalog.csv'), '(' + rowCount + ' rows)');
console.log(
  'Profiles:',
  Object.keys(profiles)
    .map((k) => k + '=' + profiles[k].length)
    .join(', ')
);
for (const [family, info] of Object.entries(familiesOut)) {
  console.log(
    family + ':',
    'variants=' + info.variants.join('/'),
    'identical=' + info.all_variants_identical,
    'entities=' + info.statistics.entity_count,
    'register_range=' + JSON.stringify(info.statistics.register_range_decimal)
  );
}
