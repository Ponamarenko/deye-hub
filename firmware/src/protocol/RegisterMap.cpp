#include "RegisterMap.h"
#include <string.h>

const RegDescriptor RegisterMap::REGISTERS[] = {
  {0x0000, "device_type", nullptr, REG_U16, 1.0f, "", REG_READ, 0, 0, "Device Info"},
  {0x0003, "serial", "inverter_sn", REG_ASCII, 1.0f, "", REG_READ, 0, 0, "Device Info"},
  {0x003B, "status", "state", REG_U16, 1.0f, "", REG_READ, 0, 0, "Status"},
  {0x00BD, "battery_status", "battery_state", REG_U16, 1.0f, "", REG_READ, 0, 0, "Status"},
  {0x00C2, "grid_relay", "grid_connected", REG_BIT, 1.0f, "", REG_READ, 0, 0, "Status"},
  {0x00F8, "tou_enabled", "time_of_use", REG_BIT, 1.0f, "", REG_READ_WRITE, 0, 1, "Status"},
  {0x0118, "grid_peak_shaving", "grid_peak_shaving", REG_U16, 1.0f, "", REG_WRITE, 0, 1, "Status"},
  {0x006D, "pv1_v", "pv1_voltage", REG_U16, 0.1f, "V", REG_READ, 0, 0, "PV"},
  {0x006E, "pv1_a", "pv1_current", REG_U16, 0.1f, "A", REG_READ, 0, 0, "PV"},
  {0x006F, "pv2_v", "pv2_voltage", REG_U16, 0.1f, "V", REG_READ, 0, 0, "PV"},
  {0x0070, "pv2_a", "pv2_current", REG_U16, 0.1f, "A", REG_READ, 0, 0, "PV"},
  {0x00BA, "pv1_w", "pv1_power", REG_I16, 1.0f, "W", REG_READ, 0, 0, "PV"},
  {0x00BB, "pv2_w", "pv2_power", REG_I16, 1.0f, "W", REG_READ, 0, 0, "PV"},
  {0x006C, "pv_today_kwh", "pv_today", REG_U16, 0.1f, "kWh", REG_READ, 0, 0, "PV"},
  {0x0060, "pv_total_kwh", "pv_total", REG_U32, 0.1f, "kWh", REG_READ, 0, 0, "PV"},
  {0x00B7, "battery_voltage_v", "battery_voltage", REG_U16, 0.01f, "V", REG_READ, 0, 0, "Battery"},
  {0x00BF, "battery_current_a", "battery_current", REG_I16, 1.0f, "A", REG_READ, 0, 0, "Battery"},
  {0x00BE, "battery_power_w", "battery_power", REG_I16, 1.0f, "W", REG_READ, 0, 0, "Battery"},
  {0x00B8, "battery_soc", "soc", REG_U16, 1.0f, "%", REG_READ, 0, 0, "Battery"},
  {0x00B6, "battery_temp_c", "battery_temp", REG_U16, 0.1f, "°C", REG_READ, 0, 0, "Battery"},
  {0x0046, "today_charge_kwh", "battery_charge_today", REG_U16, 0.1f, "kWh", REG_READ, 0, 0, "Battery"},
  {0x0047, "today_discharge_kwh", "battery_discharge_today", REG_U16, 0.1f, "kWh", REG_READ, 0, 0, "Battery"},
  {0x0048, "total_charge_kwh", nullptr, REG_U32, 0.1f, "kWh", REG_READ, 0, 0, "Battery"},
  {0x004A, "total_discharge_kwh", nullptr, REG_U32, 0.1f, "kWh", REG_READ, 0, 0, "Battery"},
  {0x0096, "grid_voltage_v", "grid_voltage", REG_U16, 0.1f, "V", REG_READ, 0, 0, "Grid"},
  {0x004F, "grid_freq_hz", "grid_frequency", REG_U16, 0.01f, "Hz", REG_READ, 0, 0, "Grid"},
  {0x00A9, "grid_power_w", "grid_power", REG_I16, 1.0f, "W", REG_READ, 0, 0, "Grid"},
  {0x00AC, "ct_power_w", "grid_ct_power", REG_I16, 1.0f, "W", REG_READ, 0, 0, "Grid"},
  {0x004C, "today_import_kwh", "grid_import_today", REG_U16, 0.1f, "kWh", REG_READ, 0, 0, "Grid"},
  {0x004D, "today_export_kwh", "grid_export_today", REG_U16, 0.1f, "kWh", REG_READ, 0, 0, "Grid"},
  {0x004E, "total_import_kwh", "grid_import_total", REG_U32, 0.1f, "kWh", REG_READ, 0, 0, "Grid"},
  {0x0051, "total_export_kwh", "grid_export_total", REG_U32, 0.1f, "kWh", REG_READ, 0, 0, "Grid"},
  {0x009C, "load_voltage_v", "load_voltage", REG_U16, 0.1f, "V", REG_READ, 0, 0, "Load"},
  {0x00AF, "inverter_w", "load_inverter_power", REG_I16, 1.0f, "W", REG_READ, 0, 0, "Load"},
  {0x00B2, "load_power_w", "load_power", REG_I16, 1.0f, "W", REG_READ, 0, 0, "Load"},
  {0x0054, "load_today_kwh", "load_today", REG_U16, 0.1f, "kWh", REG_READ, 0, 0, "Load"},
  {0x005A, "dc_temp_c", "temp_dc", REG_U16, 0.1f, "°C", REG_READ, 0, 0, "Temperature"},
  {0x005B, "ac_temp_c", "temp_ac", REG_U16, 0.1f, "°C", REG_READ, 0, 0, "Temperature"},
  {0x00A6, "gen_w", "generator_power", REG_U16, 1.0f, "W", REG_READ, 0, 0, "Generator"},
  {0x0065, "alarm_mask", "alarm", REG_U32, 1.0f, "bitmask", REG_READ, 0, 0, "Alarms"},
  {0x0067, "fault_mask", "fault", REG_U64, 1.0f, "bitmask", REG_READ, 0, 0, "Alarms"},
  {0x00CE, "zero_export_w", "zero_export_power", REG_U16, 1.0f, "W", REG_READ_WRITE, 0, 1000, "Settings"},
  {0x00D2, "max_charge_a", "battery_max_charging_current", REG_U16, 1.0f, "A", REG_READ_WRITE, 0, 240, "Battery Settings"},
  {0x00D3, "max_discharge_a", "battery_max_discharging_current", REG_U16, 1.0f, "A", REG_READ_WRITE, 0, 240, "Battery Settings"},
  {0x00D9, "shutdown_soc", "battery_shutdown", REG_U16, 1.0f, "%", REG_READ_WRITE, 0, 100, "Battery Settings"},
  {0x00DA, "restart_soc", "battery_restart", REG_U16, 1.0f, "%", REG_READ_WRITE, 0, 100, "Battery Settings"},
  {0x00DB, "low_soc", "battery_low", REG_U16, 1.0f, "%", REG_READ_WRITE, 0, 100, "Battery Settings"},
  {0x00E5, "grid_charge_start_soc", "grid_charge_start_soc", REG_U16, 1.0f, "%", REG_READ_WRITE, 0, 100, "Battery Settings"},
  {0x00E6, "grid_charge_a", "grid_charge_current", REG_U16, 1.0f, "A", REG_READ_WRITE, 0, 240, "Battery Settings"},
  {0x00E7, "generator_charge", "generator_charge", REG_U16, 1.0f, "", REG_READ_WRITE, 0, 1, "Battery Settings"},
  {0x00E8, "grid_charge", "grid_charge", REG_U16, 1.0f, "", REG_READ_WRITE, 0, 1, "Battery Settings"},
  {0x00F3, "energy_pattern", "energy_pattern", REG_U16, 1.0f, "", REG_READ_WRITE, 0, 1, "Work Mode"},
  {0x00F4, "work_mode", "work_mode", REG_U16, 1.0f, "", REG_READ_WRITE, 0, 2, "Work Mode"},
  {0x00F5, "max_sell_w", "max_sell_power", REG_U16, 1.0f, "W", REG_READ_WRITE, 0, 30000, "Work Mode"},
  {0x0125, "grid_peak_shaving_power", "grid_peak_shaving_power", REG_U16, 1.0f, "W", REG_WRITE, 0, 30000, "Work Mode"},
  // Registers confirmed by register_scan.json on real board:
  {0x0128, "battery_rated_voltage", "battery_rated_voltage", REG_U16, 1.0f, "V", REG_READ, 0, 0, "Battery Settings"},
  {0x0129, "battery_rated_capacity", "battery_rated_capacity", REG_U16, 1.0f, "Ah", REG_READ, 0, 0, "Battery Settings"},
  {0x012A, "battery_max_voltage", "battery_max_voltage", REG_U16, 1.0f, "V", REG_READ, 0, 0, "Battery Settings"},
  {0x012B, "battery_min_voltage", "battery_min_voltage", REG_U16, 1.0f, "V", REG_READ, 0, 0, "Battery Settings"},
  {0x0130, "pv3_v", "pv3_voltage", REG_U16, 0.1f, "V", REG_READ, 0, 0, "PV"},
  {0x0131, "pv3_a", "pv3_current", REG_U16, 0.1f, "A", REG_READ, 0, 0, "PV"},
  {0x0132, "pv3_w", "pv3_power", REG_I16, 1.0f, "W", REG_READ, 0, 0, "PV"},
  {0x0133, "pv4_v", "pv4_voltage", REG_U16, 0.1f, "V", REG_READ, 0, 0, "PV"},
  {0x0134, "pv4_a", "pv4_current", REG_U16, 0.1f, "A", REG_READ, 0, 0, "PV"},
  {0x0135, "pv4_w", "pv4_power", REG_I16, 1.0f, "W", REG_READ, 0, 0, "PV"},
  {0x0140, "battery_soh", "battery_soh", REG_U16, 1.0f, "%", REG_READ, 0, 0, "Battery"},
  {0x0141, "battery_cycles", "battery_cycles", REG_U32, 1.0f, "", REG_READ, 0, 0, "Battery"},
};

const RegDescriptor* RegisterMap::find(uint16_t addr) {
  for (size_t i = 0; i < REGISTER_COUNT; i++) {
    if (REGISTERS[i].addr == addr) return &REGISTERS[i];
  }
  return nullptr;
}

const RegDescriptor* RegisterMap::findByName(const char* name) {
  if (!name) return nullptr;
  for (size_t i = 0; i < REGISTER_COUNT; i++) {
    if (strcmp(REGISTERS[i].name, name) == 0) return &REGISTERS[i];
  }
  return nullptr;
}

