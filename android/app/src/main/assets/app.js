/* Deye Hub shell: poll the board and show the flat fields of /api/live. */

const bridge = window.Shell;
const POLL_MS = 5000;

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

function show(value, key) {
  const digits = DIGITS[key] !== undefined ? DIGITS[key] : 1;
  if (typeof value === "number" && isFinite(value)) return value.toFixed(digits);
  if (typeof value === "string" && value.trim() !== "") return value;
  return "—";
}

function renderFields(fields) {
  const keys = Object.keys(DIGITS).concat(["inverter_status"]);
  for (const key of keys) {
    const node = el(key);
    if (!node) continue;
    node.textContent = show(fields ? fields[key] : null, key);
  }
}

function render(payload) {
  document.body.classList.remove("stale");
  const state = el("state");
  const meta = el("meta");

  if (!payload) {
    state.textContent = "нет связи";
    meta.textContent = "Плата не ответила. Проверьте адрес и Wi-Fi.";
    renderFields(null);
    return;
  }
  if (payload.error) {
    state.textContent = "нет связи";
    meta.textContent = payload.error;
    renderFields(null);
    return;
  }

  const fields = payload.fields || null;
  renderFields(fields);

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

tick();
