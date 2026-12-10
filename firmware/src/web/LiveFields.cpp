#include "LiveFields.h"
#include <ArduinoJson.h>

namespace {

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

}  // namespace

String buildLiveFields(const String& telemetryJson) {
  DynamicJsonDocument doc(3072);
  if (telemetryJson.isEmpty() || deserializeJson(doc, telemetryJson)) return String("null");

  const JsonVariantConst root = doc.as<JsonVariantConst>();

  DynamicJsonDocument outDoc(2048);
  JsonObject out = outDoc.to<JsonObject>();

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

  put(out, "grid_power", root["grid"]["power_w"]);
  put(out, "grid_voltage", root["grid"]["voltage_v"]);
  put(out, "grid_frequency", root["grid"]["freq_hz"]);
  putEither(out, "grid_energy_today", root["grid"]["import_today_kwh"],
            root["grid"]["today_import_kwh"]);
  putBool(out, "grid_connected", root["grid"]["relay"]);
  out["grid_current"] = nullptr;  // not read: no confirmed CT current register

  put(out, "battery_power", root["battery"]["power_w"]);
  put(out, "battery_soc", root["battery"]["soc"]);
  put(out, "battery_voltage", root["battery"]["voltage_v"]);
  put(out, "battery_current", root["battery"]["current_a"]);
  putEither(out, "battery_temperature", root["battery"]["temperature_c"],
            root["battery"]["temp_c"]);
  putText(out, "battery_state", root["battery"]["status"]);

  put(out, "load_power", root["load"]["power_w"]);
  put(out, "load_voltage", root["load"]["voltage_v"]);
  put(out, "load_energy_today", root["load"]["today_kwh"]);
  out["load_current"] = nullptr;  // not read

  put(out, "generator_power", root["load"]["gen_w"]);
  out["generator_voltage"] = nullptr;         // not read
  out["generator_current"] = nullptr;         // not read
  out["generator_energy_today"] = nullptr;    // not read

  putText(out, "inverter_status", root["state"]);
  putText(out, "serial_number", root["serial"]);

  String json;
  serializeJson(out, json);
  return json;
}
