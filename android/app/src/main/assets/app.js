/*
 * Deye Hub shell.
 *
 * The board gives flat fields (GET /api/live -> fields). The card from
 * ТЕХНіКА expects Home Assistant: hass.states[entity_id] and a config that
 * maps each field to an entity id. This file builds both from one snapshot.
 * No Home Assistant is involved.
 */

const bridge = window.Shell;
const POLL_MS = 5000;

// [config key, source field, unit, domain]
const BINDINGS = [
  ["pv_power", "pv_power", "W", "sensor"],
  ["pv_energy_today", "pv_energy_today", "kWh", "sensor"],
  ["pv_energy_total", "pv_energy_total", "kWh", "sensor"],
  ["pv_1_voltage", "pv1_voltage", "V", "sensor"],
  ["pv_1_current", "pv1_current", "A", "sensor"],
  ["pv_1_power", "pv1_power", "W", "sensor"],
  ["pv_2_voltage", "pv2_voltage", "V", "sensor"],
  ["pv_2_current", "pv2_current", "A", "sensor"],
  ["pv_2_power", "pv2_power", "W", "sensor"],
  ["pv_3_voltage", "pv3_voltage", "V", "sensor"],
  ["pv_3_current", "pv3_current", "A", "sensor"],
  ["pv_3_power", "pv3_power", "W", "sensor"],
  ["grid_power", "grid_power", "W", "sensor"],
  ["grid_voltage", "grid_voltage", "V", "sensor"],
  ["grid_current", "grid_current", "A", "sensor"],
  ["grid_energy_today", "grid_energy_today", "kWh", "sensor"],
  ["grid_connected", "grid_connected", "", "binary_sensor"],
  ["battery_power", "battery_power", "W", "sensor"],
  ["battery_soc", "battery_soc", "%", "sensor"],
  ["battery_voltage", "battery_voltage", "V", "sensor"],
  ["battery_current", "battery_current", "A", "sensor"],
  ["battery_temperature", "battery_temperature", "°C", "sensor"],
  ["load_power", "load_power", "W", "sensor"],
  ["load_voltage", "load_voltage", "V", "sensor"],
  ["load_current", "load_current", "A", "sensor"],
  ["load_energy_today", "load_energy_today", "kWh", "sensor"],
  ["generator_power", "generator_power", "W", "sensor"],
  ["generator_voltage", "generator_voltage", "V", "sensor"],
  ["generator_current", "generator_current", "A", "sensor"],
  ["generator_energy_today", "generator_energy_today", "kWh", "sensor"],
  ["inverter_status", "inverter_status", "", "sensor"]
];

const STATES = {
  standby: "Ожидание",
  self_test: "Самопроверка",
  normal: "Норма",
  alarm: "Тревога",
  fault: "Ошибка"
};

const DIGITS = {
  pv_power: 0, grid_power: 0, load_power: 0, battery_power: 0,
  pv1_power: 0, pv2_power: 0, pv3_power: 0,
  battery_soc: 0,
  battery_voltage: 1, battery_current: 1, battery_temperature: 1,
  grid_voltage: 1, grid_frequency: 2, load_voltage: 1,
  pv1_voltage: 1, pv2_voltage: 1, pv3_voltage: 1,
  pv1_current: 1, pv2_current: 1, pv3_current: 1,
  pv_energy_today: 1, pv_energy_total: 1, load_energy_today: 1
};

const el = (id) => document.getElementById(id);

function entityId(key, domain) {
  return domain + ".deye_" + key;
}

function cardConfig() {
  const config = {
    type: "custom:deye-lcd-tehnika",
    language: "uk",
    lcd_theme: "classic",
    lcd_palette: "olive",
    lcd_appearance: "dark",
    lcd_motion: "on",
    lcd_particles: "dot",
    lcd_scene3d: "scene",
    inverter_model: "12",
    inverter_phases: "1",
    inverter_count: "1",
    battery_topology: "shared",
    battery_power_mode: "legacy",
    battery_power_x2: false,
    generator_power_mode: "total",
    pv_inputs: "3"
  };
  for (const [key, , , domain] of BINDINGS) config[key] = entityId(key, domain);
  return config;
}

// A fresh states map on every poll: the card compares state objects by
// identity, so each update is seen as a change.
function cardHass(fields) {
  const states = {};
  for (const [key, source, unit, domain] of BINDINGS) {
    const raw = fields ? fields[source] : undefined;
    const id = entityId(key, domain);
    let state;
    if (domain === "binary_sensor") {
      state = raw === true ? "on" : raw === false ? "off" : "unavailable";
    } else if (typeof raw === "number" && isFinite(raw)) {
      state = String(raw);
    } else if (typeof raw === "string" && raw.trim() !== "") {
      state = raw;
    } else {
      state = "unavailable";
    }
    states[id] = {
      entity_id: id,
      state: state,
      attributes: {
        unit_of_measurement: unit,
        friendly_name: key.replace(/_/g, " "),
        last_updated: new Date().toISOString()
      }
    };
  }
  return { states: states, user: { id: "local" }, language: "uk" };
}

let card = null;
let cardBroken = false;

function mountCard() {
  const host = el("card-host");
  if (!customElements.get("deye-lcd-tehnika")) {
    cardBroken = true;
    el("card-error").hidden = false;
    el("card-error").textContent = "Карта ТЕХНіКА не загрузилась (card.js).";
    return;
  }
  try {
    card = document.createElement("deye-lcd-tehnika");
    card.setConfig(cardConfig());
    card.hass = cardHass(null);
    host.appendChild(card);
  } catch (e) {
    cardBroken = true;
    el("card-error").hidden = false;
    el("card-error").textContent = "Ошибка карты: " + e;
  }
}

function show(value, key) {
  const digits = DIGITS[key] !== undefined ? DIGITS[key] : 1;
  if (typeof value === "number" && isFinite(value)) return value.toFixed(digits);
  if (typeof value === "string" && value.trim() !== "") return value;
  return "—";
}

// The card is drawn at a fixed LCD width (see style.css) and scaled down to
// the phone screen. The frame keeps the scaled height in the page flow.
const CARD_WIDTH = 780;

function fitCard() {
  const frame = el("card-frame");
  const host = el("card-host");
  if (!card || !host || !frame) return;
  // A wide table inside the page can stretch the frame, so also check the
  // real page width (body has 12 px padding on each side).
  const pageWidth = document.documentElement.clientWidth - 24;
  const available = Math.min(frame.clientWidth || pageWidth, pageWidth);
  if (available <= 0) return;
  const scale = Math.min(1, available / CARD_WIDTH);
  host.style.transform = "scale(" + scale + ")";
  frame.style.height = host.offsetHeight * scale + "px";
}

window.addEventListener("resize", fitCard);

function renderFields(fields) {
  for (const key of Object.keys(DIGITS)) {
    const node = el(key);
    if (node) node.textContent = show(fields ? fields[key] : null, key);
  }
}

function render(payload) {
  document.body.classList.remove("stale");
  const state = el("state");
  const meta = el("meta");
  let fields = null;

  if (!payload) {
    state.textContent = "нет связи";
    meta.textContent = "Плата не ответила. Проверьте адрес и Wi-Fi.";
  } else if (payload.error) {
    state.textContent = "нет связи";
    meta.textContent = payload.error;
  } else {
    fields = payload.fields || null;
    const code = fields && fields.inverter_status;
    state.textContent = STATES[code] || code || "нет данных";

    if (payload.stale) document.body.classList.add("stale");
    if (payload.age_ms < 0 || payload.age_ms === null || payload.age_ms === undefined) {
      meta.textContent = "Плата ещё не прочитала инвертор.";
    } else {
      const seconds = Math.round(payload.age_ms / 1000);
      meta.textContent = "Данные " + seconds + " с назад" + (payload.stale ? " · устарели" : "");
    }
  }

  renderFields(fields);
  if (card && !cardBroken) {
    fitCard();
    try {
      card.hass = cardHass(fields);
    } catch (e) {
      cardBroken = true;
      console.error(e);
    }
  }
}

function tick() {
  let payload = null;
  if (bridge) {
    try {
      payload = JSON.parse(bridge.httpGet("/api/live"));
    } catch (e) {
      payload = { error: String(e) };
    }
  } else {
    payload = { error: "Мост Android недоступен" };
  }
  render(payload);
  setTimeout(tick, POLL_MS);
}

function openSetup() {
  el("setup").hidden = false;
  el("base").value = bridge ? bridge.getBaseUrl() : "";
  el("base").focus();
}

el("settings").addEventListener("click", openSetup);
el("cancel").addEventListener("click", () => { el("setup").hidden = true; });
el("save").addEventListener("click", () => {
  if (!bridge) return;
  bridge.setBaseUrl(el("base").value);
  el("setup").hidden = true;
  tick();
});

mountCard();
tick();
