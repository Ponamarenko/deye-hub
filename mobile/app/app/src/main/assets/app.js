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

let statusCache = null;
let statusCacheAt = 0;
function loadStatus() {
  if (!bridge) return null;
  const now = Date.now();
  if (statusCache && now - statusCacheAt < 30000) return statusCache;
  try {
    statusCache = JSON.parse(bridge.httpGet("/status"));
    statusCacheAt = now;
  } catch (e) {
    statusCache = null;
  }
  return statusCache;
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
    // If data are stale or missing, show why (transport error) from /status.
    if (payload.stale || !fields) {
      const st = loadStatus();
      if (st) {
        const err = (st.transport_error && String(st.transport_error).trim()) ||
          (st.poll && st.poll.last_error && String(st.poll.last_error).trim()) || "";
        if (err) meta.textContent += " · " + err;
        if (st.transport_connected === false) meta.textContent += " · нет связи с логгером";
      }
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

// ---- History chart -------------------------------------------------------

let historyPayload = null;

function chartWidth() {
  const canvas = el("chart");
  return canvas ? canvas.getBoundingClientRect().width : 0;
}

function drawChart() {
  const canvas = el("chart");
  if (!canvas || !historyPayload) return;
  if (historyPayload._error) {
    const ctx = canvas.getContext("2d");
    const width = canvas.getBoundingClientRect().width || 300;
    const height = 180;
    const dpr = window.devicePixelRatio || 1;
    canvas.width = Math.round(width * dpr);
    canvas.height = Math.round(height * dpr);
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, width, height);
    ctx.fillStyle = "#93a1b1";
    ctx.font = "12px -apple-system, sans-serif";
    ctx.fillText("Історія недоступна: " + historyPayload._error, 8, 24);
    return;
  }
  const width = canvas.getBoundingClientRect().width;
  const height = 180;
  if (width < 20) return;  // panel is closed

  const dpr = window.devicePixelRatio || 1;
  canvas.width = Math.round(width * dpr);
  canvas.height = Math.round(height * dpr);
  const ctx = canvas.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, width, height);

  const points = historyPayload.points || [];
  if (points.length < 2) {
    ctx.fillStyle = "#93a1b1";
    ctx.font = "12px -apple-system, sans-serif";
    ctx.fillText("Мало данных: плата копит точки раз в минуту.", 8, 24);
    return;
  }

  let pvMax = 1;
  for (const p of points) if (typeof p[1] === "number" && p[1] > pvMax) pvMax = p[1];

  const pad = 6;
  const w = width - pad * 2;
  const h = height - 24;
  const x = (i) => pad + (i / (points.length - 1)) * w;
  const yPv = (v) => 6 + h - (v / pvMax) * h;
  const ySoc = (v) => 6 + h - (v / 100) * h;

  ctx.strokeStyle = "#2a313a";
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(pad, 6 + h);
  ctx.lineTo(pad + w, 6 + h);
  ctx.stroke();

  function line(index, yFn, color) {
    ctx.strokeStyle = color;
    ctx.lineWidth = 1.6;
    ctx.beginPath();
    let open = false;
    for (let i = 0; i < points.length; i++) {
      const v = points[i][index];
      if (typeof v !== "number") { open = false; continue; }
      if (open) ctx.lineTo(x(i), yFn(v));
      else { ctx.moveTo(x(i), yFn(v)); open = true; }
    }
    ctx.stroke();
  }

  line(5, ySoc, "#4fc3f7");  // battery SOC, right scale 0..100
  line(1, yPv, "#f2b705");   // PV power, left scale 0..max

  ctx.fillStyle = "#93a1b1";
  ctx.font = "11px -apple-system, sans-serif";
  ctx.fillText(Math.round(pvMax) + " Вт", pad, height - 4);
  ctx.fillText("100 %", pad + w - 34, height - 4);
  const step = historyPayload.step_s || 60;
  const hours = Math.round((points.length * step) / 360) / 10;
  ctx.fillText(hours + " ч", pad + w / 2 - 8, height - 4);
}

function loadHistory() {
  if (!bridge) return;
  try {
    historyPayload = JSON.parse(bridge.httpGet("/api/history?points=240"));
    if (historyPayload) historyPayload._error = null;
  } catch (e) {
    historyPayload = { points: [], _error: String(e) };
  }
  drawChart();
}

el("history").addEventListener("toggle", (e) => {
  if (!e.target.open) return;
  loadHistory();
});

window.addEventListener("resize", drawChart);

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

// ---- Expert / developer menus -------------------------------------------

function storageGet(key, fallback) {
  try { return localStorage.getItem(key) || fallback; } catch (e) { return fallback; }
}
function storageSet(key, value) {
  try { localStorage.setItem(key, value); } catch (e) {}
}

const EXPERT_PASS = "5555";
const DEV_PASS = "5552";
const MAX_ATTEMPTS = 5;
const LOCK_MS = 30000;

function gateState(role) {
  return {
    attempts: parseInt(storageGet(role + "_attempts", "0"), 10) || 0,
    lockUntil: parseInt(storageGet(role + "_lock_until", "0"), 10) || 0,
    unlocked: storageGet(role + "_unlocked", "") === "true"
  };
}

function setGate(role, patch) {
  if (patch.attempts !== undefined) storageSet(role + "_attempts", String(patch.attempts));
  if (patch.lockUntil !== undefined) storageSet(role + "_lock_until", String(patch.lockUntil));
  if (patch.unlocked !== undefined) storageSet(role + "_unlocked", patch.unlocked ? "true" : "false");
}

function tryPassword(role, password, pass, onSuccess) {
  const st = gateState(role);
  const now = Date.now();
  if (now < st.lockUntil) {
    const sec = Math.ceil((st.lockUntil - now) / 1000);
    return { ok: false, text: "Зачекайте " + sec + " с." };
  }
  if (password === pass) {
    setGate(role, { attempts: 0, lockUntil: 0, unlocked: true });
    onSuccess();
    return { ok: true };
  }
  const attempts = st.attempts + 1;
  if (attempts >= MAX_ATTEMPTS) {
    setGate(role, { attempts: 0, lockUntil: now + LOCK_MS });
    return { ok: false, text: "Неправильний пароль. Після 5 спроб зачекай 30 секунд." };
  }
  setGate(role, { attempts: attempts });
  return { ok: false, text: "Неправильний пароль." };
}

// Expert password dialog
const expertBtn = el("expertBtn");
const expertPasswordDialog = el("expertPasswordDialog");
const expertDialog = el("expertDialog");
const devBtn = el("devBtn");
const devDialog = el("devDialog");

let expertAuthPending = false;

function openExpertPassword() {
  const st = gateState("expert");
  if (st.unlocked) { openExpertDialog(); return; }
  el("expertPassword").value = "";
  el("expertPasswordError").textContent = "";
  if (!expertPasswordDialog.open) expertPasswordDialog.showModal();
  el("expertPassword").focus();
}

expertBtn.addEventListener("click", openExpertPassword);

document.getElementById("expertPasswordForm").addEventListener("submit", (e) => {
  e.preventDefault();
  if (expertAuthPending) return;
  const password = el("expertPassword").value;
  if (!password) return;
  expertAuthPending = true;
  el("unlockExpert").disabled = true;
  el("expertPassword").value = "";
  const res = tryPassword("expert", password, EXPERT_PASS, () => {
    expertPasswordDialog.close();
    openExpertDialog();
  });
  expertAuthPending = false;
  el("unlockExpert").disabled = false;
  if (!res.ok) {
    el("expertPasswordError").textContent = res.text || "Неправильний пароль";
    el("expertPassword").focus();
  }
});

document.getElementById("closeExpertPassword").addEventListener("click", () => expertPasswordDialog.close());
expertPasswordDialog.addEventListener("cancel", (e) => { e.preventDefault(); expertPasswordDialog.close(); });

function openExpertDialog() {
  if (!expertDialog.open) expertDialog.showModal();
  loadExpertSettings();
}

document.getElementById("closeExpert").addEventListener("click", () => expertDialog.close());
expertDialog.addEventListener("cancel", (e) => { e.preventDefault(); expertDialog.close(); });

document.getElementById("expertRefresh").addEventListener("click", () => {
  if (!bridge) return;
  try { bridge.httpPost("/api/settings/refresh"); } catch (e) {}
  el("expertStatus").textContent = "Читання...";
  setTimeout(loadExpertSettings, 5000);
});

function loadExpertSettings() {
  if (!bridge) {
    el("expertFields").textContent = "Міст Android недоступний.";
    return;
  }
  try {
    const data = JSON.parse(bridge.httpGet("/api/settings"));
    const fields = el("expertFields");
    fields.replaceChildren();
    if (!data.available) {
      fields.textContent = "Налаштування ще не прочитані. Натисніть «Оновити».";
      el("expertStatus").textContent = "Немає даних";
      return;
    }
    if (data.settings) {
      for (const [k, v] of Object.entries(data.settings)) {
        const row = document.createElement("div");
        row.className = "expert-row";
        const key = document.createElement("span");
        key.className = "expert-key";
        key.textContent = k;
        const val = document.createElement("span");
        val.className = "expert-val";
        val.textContent = (v === null || v === undefined) ? "—" : String(v);
        row.appendChild(key);
        row.appendChild(val);
        fields.appendChild(row);
      }
    }
    el("expertStatus").textContent = data.age_sec >= 0 ? ("Прочитано " + data.age_sec + " с тому") : "—";
    el("expertProfile").textContent = "Профіль: " + (data.read_only ? "тільки читання" : "запис дозволено") +
      (data.local_lock ? " · локальне блокування" : "");
  } catch (e) {
    el("expertFields").textContent = "Помилка: " + e;
  }
}

// Developer dialog
const devPasswordDialog = el("devPasswordDialog");
let devAuthPending = false;

function openDevPassword() {
  const st = gateState("dev");
  if (st.unlocked) { openDevDialog(); return; }
  el("devPassword").value = "";
  el("devPasswordError").textContent = "";
  if (!devPasswordDialog.open) devPasswordDialog.showModal();
  el("devPassword").focus();
}

devBtn.addEventListener("click", openDevPassword);

document.getElementById("devPasswordForm").addEventListener("submit", (e) => {
  e.preventDefault();
  if (devAuthPending) return;
  const password = el("devPassword").value;
  if (!password) return;
  devAuthPending = true;
  el("unlockDev").disabled = true;
  el("devPassword").value = "";
  const res = tryPassword("dev", password, DEV_PASS, () => {
    devPasswordDialog.close();
    openDevDialog();
  });
  devAuthPending = false;
  el("unlockDev").disabled = false;
  if (!res.ok) {
    el("devPasswordError").textContent = res.text || "Неправильний пароль";
    el("devPassword").focus();
  }
});

document.getElementById("closeDevPassword").addEventListener("click", () => devPasswordDialog.close());
devPasswordDialog.addEventListener("cancel", (e) => { e.preventDefault(); devPasswordDialog.close(); });

function openDevDialog() {
  const info = el("devInfo");
  info.replaceChildren();
  const base = bridge ? bridge.getBaseUrl() : "—";
  const rows = [
    ["Адреса плати", base],
    ["Стан інвертора", el("state").textContent],
    ["Дані", el("meta").textContent],
    ["Версія додатку", "0.5.0"]
  ];
  for (const [k, v] of rows) {
    const div = document.createElement("div");
    const a = document.createElement("span"); a.textContent = k;
    const b = document.createElement("span"); b.textContent = v;
    div.appendChild(a); div.appendChild(b);
    info.appendChild(div);
  }
  if (!devDialog.open) devDialog.showModal();
}

document.getElementById("closeDev").addEventListener("click", () => devDialog.close());
devDialog.addEventListener("cancel", (e) => { e.preventDefault(); devDialog.close(); });

mountCard();
tick();
