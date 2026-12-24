#include "LiveFields.h"
#include <ArduinoJson.h>
#include <math.h>

namespace {

// Per-section last-good cache: when a cycle misses a block, /api/live still
// reports the last successful value plus its age, so the UI never shows empty.
struct SectionCache {
  String json;
  uint32_t stampMs = 0;
  bool valid = false;
};
SectionCache sectionCache[4];  // 0=pv, 1=battery, 2=grid, 3=load

// Map each section key to its cache slot index.
static int sectionSlot(const char* key) {
  if (!strcmp(key, "pv")) return 0;
  if (!strcmp(key, "battery")) return 1;
  if (!strcmp(key, "grid")) return 2;
  if (!strcmp(key, "load")) return 3;
  return -1;
}

// Every card field is always present, so a consumer sees a stable key set.
// An absent source value is written as null, never as 0.
void put(JsonObject& out, const char* key, JsonVariantConst src) {
  if (src.isNull()) {
    out[key] = nullptr;
    return;
  }
  out[key] = src.as<float>();
}

void putBool(JsonObject& out, const char* key, JsonVariantConst src) {
  if (src.isNull()) {
    out[key] = nullptr;
    return;
  }
  out[key] = src.as<bool>();
}

// The SG02 family snapshot and the legacy snapshot spell some keys differently
// (battery.temperature_c / battery.temp_c, grid.import_today_kwh /
// grid.today_import_kwh). Take the first one that exists.
void putEither(JsonObject& out, const char* key, JsonVariantConst first, JsonVariantConst second) {
  put(out, key, first.isNull() ? second : first);
}

void putText(JsonObject& out, const char* key, JsonVariantConst src) {
  if (src.isNull()) {
    out[key] = nullptr;
    return;
  }
  out[key] = src.as<const char*>();
}

// Derive a current from power and voltage when no dedicated CT current
// register is available. Returns null when either input is missing/zero.
void putDerivedCurrent(JsonObject& out, const char* key,
                       JsonVariantConst powerW, JsonVariantConst voltageV) {
  if (powerW.isNull() || voltageV.isNull()) {
    out[key] = nullptr;
    return;
  }
  const float v = voltageV.as<float>();
  if (!isfinite(v) || fabsf(v) < 1.0f) {
    out[key] = nullptr;
    return;
  }
  out[key] = powerW.as<float>() / v;
}

}  // namespace

String buildLiveFields(const String& telemetryJson) {
  DynamicJsonDocument doc(4096);
  if (telemetryJson.isEmpty() || deserializeJson(doc, telemetryJson)) return String("null");

  const uint32_t nowMs = millis();
  JsonObject root = doc.as<JsonObject>();

  // Task A4: last-good-value cache per section. When a block is not read this
  // cycle, reuse the last successful value and tag it with age_s + stale.
  for (int slot = 0; slot < 4; slot++) {
    const char* key = slot == 0 ? "pv" : slot == 1 ? "battery" : slot == 2 ? "grid" : "load";
    SectionCache& sc = sectionCache[slot];
    if (!root.containsKey(key)) {
      // Section missing this cycle: fall back to last good value if available.
      if (sc.valid) {
        DynamicJsonDocument cached(1024);
        DeserializationError err = deserializeJson(cached, sc.json);
        if (!err) {
          root[key] = cached.as<JsonVariant>();
          sc.stampMs = nowMs; // refresh age when served from cache
        }
      }
    } else {
      // Section present: update cache with this cycle's data.
      sc.valid = true;
      sc.stampMs = nowMs;
      String sectionJson;
      serializeJson(root[key], sectionJson);
      sc.json = sectionJson;
    }
  }

  DynamicJsonDocument outDoc(8192);
  JsonObject out = outDoc.to<JsonObject>();

  // Track which sections are present and their staleness for age_s output.
  bool sectionPresent[4] = {false, false, false, false};
  uint32_t sectionAgeMs[4] = {0, 0, 0, 0};
  for (int slot = 0; slot < 4; slot++) {
    const char* key = slot == 0 ? "pv" : slot == 1 ? "battery" : slot == 2 ? "grid" : "load";
    if (!root.containsKey(key)) continue;
    sectionPresent[slot] = true;
    SectionCache& sc = sectionCache[slot];
    if (sc.valid) sectionAgeMs[slot] = nowMs - sc.stampMs;
  }

  // PV power is the sum of the channels present in this snapshot. A channel
  // that was not read is skipped; if none was read the field stays null.
  float pvSum = 0.0f;
  bool hasPv = false;
  static const char* pvPowerKeys[] = {"pv1_w", "pv2_w", "pv3_w"};
  for (const char* key : pvPowerKeys) {
    const JsonVariantConst v = root["pv"][key];
    if (v.isNull()) continue;
    pvSum += v.as<float>();
    hasPv = true;
  }
  if (hasPv) {
    out["pv_power"] = pvSum;
  } else {
    out["pv_power"] = nullptr;
  }

  // ---- PV (legacy names kept for the board web UI, canonical aliases for the app) ----
  put(out, "pv_energy_today", root["pv"]["today_kwh"]);
  put(out, "pv_energy_total", root["pv"]["total_kwh"]);
  put(out, "pv1_voltage", root["pv"]["pv1_v"]);
  put(out, "pv1_current", root["pv"]["pv1_a"]);
  put(out, "pv1_power", root["pv"]["pv1_w"]);
  put(out, "pv2_voltage", root["pv"]["pv2_v"]);
  put(out, "pv2_current", root["pv"]["pv2_a"]);
  put(out, "pv2_power", root["pv"]["pv2_w"]);
  put(out, "pv3_voltage", root["pv"]["pv3_v"]);
  put(out, "pv3_current", root["pv"]["pv3_a"]);
  put(out, "pv3_power", root["pv"]["pv3_w"]);
  put(out, "pv4_voltage", root["pv"]["pv4_v"]);
  put(out, "pv4_current", root["pv"]["pv4_a"]);
  put(out, "pv4_power", root["pv"]["pv4_w"]);
  put(out, "today_production", root["pv"]["today_kwh"]);
  put(out, "total_production", root["pv"]["total_kwh"]);

  // ---- Grid ----
  put(out, "grid_power", root["grid"]["power_w"]);
  put(out, "grid_voltage", root["grid"]["voltage_v"]);
  put(out, "grid_frequency", root["grid"]["freq_hz"]);
  putEither(out, "grid_energy_today", root["grid"]["import_today_kwh"],
            root["grid"]["today_import_kwh"]);
  put(out, "grid_energy_export_today", root["grid"]["export_today_kwh"]);
  put(out, "grid_energy_import_total", root["grid"]["total_import_kwh"]);
  put(out, "grid_energy_export_total", root["grid"]["total_export_kwh"]);
  put(out, "grid_ct_power", root["grid"]["ct_power_w"]);
  putBool(out, "grid_connected", root["grid"]["relay"]);
  putDerivedCurrent(out, "grid_current", root["grid"]["power_w"], root["grid"]["voltage_v"]);

  // Canonical aliases expected by the phone application's indicator tiles.
  put(out, "today_energy_import", root["grid"]["import_today_kwh"]);
  put(out, "today_energy_export", root["grid"]["export_today_kwh"]);
  put(out, "total_energy_import", root["grid"]["total_import_kwh"]);
  put(out, "total_energy_export", root["grid"]["total_export_kwh"]);
  put(out, "external_power", root["grid"]["ct_power_w"]);
  put(out, "grid_tie_power", root["grid"]["power_w"]);
  if (!root["grid"]["relay"].isNull()) {
    out["grid_binary"] = root["grid"]["relay"].as<bool>();
  } else {
    out["grid_binary"] = nullptr;
  }

  // ---- Battery ----
  put(out, "battery_power", root["battery"]["power_w"]);
  put(out, "battery_soc", root["battery"]["soc"]);
  put(out, "battery_voltage", root["battery"]["voltage_v"]);
  put(out, "battery_current", root["battery"]["current_a"]);
  putEither(out, "battery_temperature", root["battery"]["temperature_c"],
            root["battery"]["temp_c"]);
  putText(out, "battery_state", root["battery"]["status"]);
  put(out, "battery_status_raw", root["battery"]["status_raw"]);
  putEither(out, "battery_charge_today", root["battery"]["charge_today_kwh"], root["battery"]["today_charge_kwh"]);
  putEither(out, "battery_discharge_today", root["battery"]["discharge_today_kwh"], root["battery"]["today_discharge_kwh"]);
  putEither(out, "battery_charge_total", root["battery"]["charge_total_kwh"], root["battery"]["total_charge_kwh"]);
  putEither(out, "battery_discharge_total", root["battery"]["discharge_total_kwh"], root["battery"]["total_discharge_kwh"]);
  put(out, "battery", root["battery"]["soc"]);
  put(out, "battery_temperature_c", root["battery"]["temperature_c"]);
  put(out, "battery_soh", root["battery"]["soh"]);
  put(out, "battery_cycles", root["battery"]["cycles"]);
  put(out, "battery_rated_voltage", root["battery"]["rated_voltage"]);
  put(out, "battery_rated_capacity", root["battery"]["rated_capacity"]);
  put(out, "battery_max_voltage", root["battery"]["max_voltage"]);
  put(out, "battery_min_voltage", root["battery"]["min_voltage"]);

  // ---- Load / generator ----
  put(out, "load_power", root["load"]["power_w"]);
  put(out, "load_voltage", root["load"]["voltage_v"]);
  put(out, "load_energy_today", root["load"]["today_kwh"]);
  put(out, "load_energy_total", root["load"]["total_kwh"]);
  put(out, "load_inverter_power", root["load"]["inverter_w"]);
  putDerivedCurrent(out, "load_current", root["load"]["power_w"], root["load"]["voltage_v"]);
  put(out, "generator_power", root["load"]["gen_w"]);
  out["generator_voltage"] = nullptr;         // not read: no confirmed register
  out["generator_current"] = nullptr;         // not read
  out["generator_energy_today"] = nullptr;    // not read

  put(out, "today_load_consumption", root["load"]["today_kwh"]);
  put(out, "total_load_consumption", root["load"]["total_kwh"]);
  put(out, "internal_power", root["load"]["inverter_w"]);

  // ---- Temperatures, alarms, state ----
  put(out, "ac_temperature", root["temp"]["ac_c"]);
  put(out, "dc_temperature", root["temp"]["dc_c"]);
  put(out, "temperature", root["temp"]["ac_c"]);
  putText(out, "alarm", root["alarm"]);
  putText(out, "fault", root["fault"]);
  putText(out, "device_alarm", root["alarm"]);
  putText(out, "device_fault", root["fault"]);
  put(out, "state_code", root["state_code"]);
  putText(out, "inverter_status", root["state"]);
  putText(out, "device_state", root["state"]);
  putText(out, "serial_number", root["serial"]);
  putText(out, "device_serial_number", root["serial"]);
  put(out, "coarse_scale", root["coarse_scale"]);
  putText(out, "scale_confidence", root["scale_confidence"]);

  // Task A4: per-section age_s and stale flag (3 × poll_interval or 60 s).
  JsonObject sectionAge = out.createNestedObject("age_s");
  JsonObject sectionStale = out.createNestedObject("stale");
  for (int slot = 0; slot < 4; slot++) {
    const char* key = slot == 0 ? "pv" : slot == 1 ? "battery" : slot == 2 ? "grid" : "load";
    if (!sectionPresent[slot]) {
      sectionAge[key] = nullptr;
      sectionStale[key] = true;
      continue;
    }
    sectionAge[key] = (double)sectionAgeMs[slot] / 1000.0;
    sectionStale[key] = sectionAgeMs[slot] > 60000;
  }

  String json;
  serializeJson(out, json);
  return json;
}
