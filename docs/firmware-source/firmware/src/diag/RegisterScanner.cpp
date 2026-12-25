#include "RegisterScanner.h"
#include "RegisterDecode.h"
#include "RuntimeStats.h"
#include "../../include/ScanGate.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_task_wdt.h>
#include <stdlib.h>
#include <string.h>

RegisterScanner registerScanner;

extern SemaphoreHandle_t transportMutex;

// Complete register map from modbus-registers/data/registers.json (LP1 + LP3)
const RegisterScanner::ExtReg RegisterScanner::EXTENDED_REGISTERS[] = {
  {0x0000, "reserved_0", "UINT16", 1, "", 1, "(raw)", "System"},
  {0x0001, "reserved_1", "UINT16", 1, "", 1, "(raw)", "System"},
  {0x0002, "reserved_2", "UINT16", 1, "", 1, "(raw)", "System"},
  {0x0003, "serial", "ASCII_U16", 1, "", 5, "ASCII", "Device Info"},
  {0x0008, "device_rated_phase_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0009, "device_chip_type_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x000A, "device_communication_board_firmware_version_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x000B, "device_control_board_firmware_version_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x000C, "device_control_board_firmware_version_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x000D, "device_control_board_firmware_version_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x000E, "device_communication_board_firmware_version_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x000F, "reg_15", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0010, "device_rated_power_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0011, "device_rated_power_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0012, "device_mppts_sensor_device_phases_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0013, "reg_19", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0014, "reg_20", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0015, "self_check_time_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0016, "date_time_datetime", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0017, "date_time_datetime", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0018, "date_time_datetime", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0019, "reg_25", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x001A, "reg_26", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x001B, "reg_27", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x001C, "reg_28", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x001D, "reg_29", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x001E, "reg_30", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x001F, "reg_31", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0020, "reg_32", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0021, "reg_33", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0022, "reg_34", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0023, "reg_35", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0024, "reg_36", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0025, "reg_37", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0026, "reg_38", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0027, "reg_39", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0028, "reg_40", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0029, "reg_41", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x002A, "reg_42", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x002B, "_switch", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x002C, "reg_44", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x002D, "reg_45", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x002E, "reg_46", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x002F, "reg_47", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0030, "reg_48", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0031, "reg_49", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0032, "reg_50", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0033, "reg_51", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0034, "reg_52", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0035, "pv_power_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0036, "reg_54", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0037, "reg_55", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0038, "reg_56", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0039, "reg_57", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x003A, "reg_58", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x003B, "status", "UINT16", 1, "", 1, "0=Standby,2=Normal,4=Fault", "Status"},
  {0x003C, "today_energy_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x003D, "reg_61", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x003E, "generator_energy_today_sensor_today_losses_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x003F, "total_energy_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0040, "total_energy_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0041, "reg_65", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0042, "reg_66", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0043, "reg_67", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0044, "reg_68", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0045, "reg_69", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0046, "today_charge_kwh", "UINT16", 0.1, "kWh", 1, "raw*0.1", "Battery"},
  {0x0047, "today_discharge_kwh", "UINT16", 0.1, "kWh", 1, "raw*0.1", "Battery"},
  {0x0048, "total_charge_kwh", "UINT32", 0.1, "kWh", 2, "(lo<<16|hi)*0.1", "Battery"},
  {0x0049, "total_battery_charge_sensor_total_losses_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x004A, "total_discharge_kwh", "UINT32", 0.1, "kWh", 2, "(lo<<16|hi)*0.1", "Battery"},
  {0x004B, "total_battery_discharge_sensor_total_losses_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x004C, "today_import_kwh", "UINT16", 0.1, "kWh", 1, "raw*0.1", "Grid"},
  {0x004D, "today_export_kwh", "UINT16", 0.1, "kWh", 1, "raw*0.1", "Grid"},
  {0x004E, "total_import_kwh", "UINT16", 0.1, "kWh", 1, "raw*0.1 (0x004F is grid freq)", "Grid"},
  {0x004F, "grid_freq_hz", "UINT16", 0.01, "Hz", 1, "raw*0.01", "Grid"},
  {0x0050, "deep_sleep_DANGER", "UINT16", 1, "", 1, "(raw)", "System"},
  {0x0051, "total_export_kwh", "UINT32", 0.1, "kWh", 2, "(lo<<16|hi)*0.1", "Grid"},
  {0x0052, "total_energy_export_sensor_total_losses_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0053, "reg_83", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0054, "load_today_kwh", "UINT16", 0.1, "kWh", 1, "raw*0.1", "Load"},
  {0x0055, "total_load_consumption_sensor_total_losses_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0056, "total_load_consumption_sensor_total_losses_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0057, "reg_87", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0058, "reg_88", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0059, "reg_89", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x005A, "dc_temp_c", "INT16", 0.1, "°C", 1, "(raw-1000)*0.1", "Temperature"},
  {0x005B, "ac_temp_c", "INT16", 0.1, "°C", 1, "(raw-1000)*0.1", "Temperature"},
  {0x005C, "generator_energy_sensor_total_losses_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x005D, "reg_93", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x005E, "reg_94", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x005F, "generator_energy_sensor_total_losses_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0060, "pv_total_kwh", "UINT32", 0.1, "kWh", 2, "(lo<<16|hi)*0.1", "PV"},
  {0x0061, "total_losses_sensor_total_production_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0062, "reg_98", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0063, "reg_99", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0064, "reg_100", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0065, "alarm_mask", "UINT32", 1, "bitmask", 2, "hi<<16|lo", "Alarms"},
  {0x0066, "device_alarm_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0067, "fault_mask", "UINT64", 1, "bitmask", 4, "hi<<48|...", "Alarms"},
  {0x0068, "device_fault_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0069, "device_fault_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x006A, "device_fault_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x006B, "reg_107", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x006C, "pv_today_kwh", "UINT16", 0.1, "kWh", 1, "raw*0.1", "PV"},
  {0x006D, "pv1_v", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x006E, "pv1_a", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x006F, "pv2_v", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x0070, "pv2_a", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x0071, "pv3_voltage_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0072, "pv3_current_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0073, "reg_115", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0074, "reg_116", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0075, "reg_117", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0076, "reg_118", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0077, "reg_119", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0078, "reg_120", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0079, "reg_121", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x007A, "reg_122", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x007B, "reg_123", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x007C, "reg_124", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x007D, "reg_125", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x007E, "reg_126", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x007F, "reg_127", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0080, "reg_128", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0081, "reg_129", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0082, "reg_130", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0083, "reg_131", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0084, "reg_132", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0085, "reg_133", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0086, "reg_134", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0087, "reg_135", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0088, "reg_136", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0089, "reg_137", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x008A, "reg_138", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x008B, "reg_139", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x008C, "reg_140", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x008D, "reg_141", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x008E, "reg_142", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x008F, "reg_143", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0090, "reg_144", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0091, "reg_145", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0092, "reg_146", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0093, "reg_147", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0094, "reg_148", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0095, "reg_149", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0096, "grid_voltage_v", "UINT16", 0.1, "V", 1, "raw*0.1", "Grid"},
  {0x0097, "reg_151", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0098, "reg_152", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0099, "reg_153", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x009A, "output_l1_voltage_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x009B, "reg_155", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x009C, "load_voltage_v", "UINT16", 0.1, "V", 1, "raw*0.1", "Load"},
  {0x009D, "load_l1_voltage_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x009E, "reg_158", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x009F, "reg_159", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00A0, "grid_l1_current_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00A1, "reg_161", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00A2, "external_ct1_current_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00A3, "reg_163", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00A4, "load_l1_current_sensor_output_l1_current_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00A5, "reg_165", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00A6, "generator_power_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00A7, "grid_l1_power_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00A8, "reg_168", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00A9, "grid_power_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x00AA, "external_ct1_power_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00AB, "reg_171", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00AC, "ct_power_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x00AD, "output_l1_power_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00AE, "reg_174", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00AF, "inverter_power_w", "INT16", 1, "W", 1, "int16(raw)", "Load"},
  {0x00B0, "load_l1_power_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00B1, "reg_177", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00B2, "load_power_w", "INT16", 1, "W", 1, "int16(raw)", "Load"},
  {0x00B3, "reg_179", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00B4, "reg_180", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00B5, "generator_voltage_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00B6, "battery_temp_c", "UINT16", 0.1, "°C", 1, "(raw-1000)*0.1", "Battery"},
  {0x00B7, "battery_voltage_v", "UINT16", 0.01, "V", 1, "raw*0.01", "Battery"},
  {0x00B8, "battery_soc", "UINT16", 1, "%", 1, "raw", "Battery"},
  {0x00B9, "reg_185", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00BA, "pv1_w", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x00BB, "pv2_w", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x00BC, "pv3_power_sensor_pv_power_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00BD, "battery_status", "UINT16", 1, "", 1, "0=Stdby,1=Chrg,2=Dischrg", "Status"},
  {0x00BE, "battery_power_w", "INT16", 1, "W", 1, "int16(raw)", "Battery"},
  {0x00BF, "battery_current_a", "INT16", 0.1, "A", 1, "int16(raw)*0.1", "Battery"},
  {0x00C0, "load_frequency_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00C1, "output_frequency_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00C2, "grid_relay", "BIT", 1, "", 1, "raw&1", "Status"},
  {0x00C3, "generator_binary_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00C4, "generator_frequency_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x00C5, "reg_197", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00C6, "reg_198", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00C7, "reg_199", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00C8, "battery_control_mode_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00C9, "battery_equalization_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00CA, "battery_absorption_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00CB, "battery_float_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00CC, "battery_capacity_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00CD, "battery_empty_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00CE, "zero_export_w", "UINT16", 1, "W", 1, "raw", "Settings"},
  {0x00CF, "battery_equalization_cycle_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00D0, "battery_equalization_time_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00D1, "battery_temperature_compensation_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00D2, "max_charge_a", "UINT16", 1, "A", 1, "raw", "Battery Settings"},
  {0x00D3, "max_discharge_a", "UINT16", 1, "A", 1, "raw", "Battery Settings"},
  {0x00D4, "reg_212", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00D5, "battery_operation_mode_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00D6, "battery_wake_up_switch", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00D7, "battery_resistance_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00D8, "battery_charging_efficiency_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00D9, "shutdown_soc", "UINT16", 1, "%", 1, "raw", "Battery Settings"},
  {0x00DA, "restart_soc", "UINT16", 1, "%", 1, "raw", "Battery Settings"},
  {0x00DB, "low_soc", "UINT16", 1, "%", 1, "raw", "Battery Settings"},
  {0x00DC, "battery_shutdown_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00DD, "battery_restart_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00DE, "battery_low_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00DF, "generator_operating_time_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00E0, "generator_cooling_time_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00E1, "battery_generator_charging_start_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00E2, "battery_generator_charging_start_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00E3, "battery_generator_charging_current_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00E4, "battery_grid_charging_start_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00E5, "grid_charge_start_soc", "UINT16", 1, "%", 1, "raw", "Battery Settings"},
  {0x00E6, "grid_charge_a", "UINT16", 1, "A", 1, "raw", "Battery Settings"},
  {0x00E7, "generator_charge", "UINT16", 1, "", 1, "raw", "Battery Settings"},
  {0x00E8, "grid_charge", "UINT16", 1, "", 1, "raw", "Battery Settings"},
  {0x00E9, "reg_233", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00EA, "reg_234", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00EB, "io_mode_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00EC, "smartload_off_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00ED, "smartload_off_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00EE, "smartload_on_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00EF, "smartload_on_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00F0, "reg_240", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00F1, "generator_min_pv_power_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00F2, "charging_signal_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00F3, "energy_pattern", "UINT16", 1, "", 1, "raw", "Work Mode"},
  {0x00F4, "work_mode", "UINT16", 1, "", 1, "raw", "Work Mode"},
  {0x00F5, "max_sell_w", "UINT16", 1, "W", 1, "raw", "Work Mode"},
  {0x00F6, "reg_246", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00F7, "export_surplus_switch", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00F8, "tou_enabled", "BIT", 1, "", 1, "raw&1", "Work Mode"},
  {0x00F9, "reg_249", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00FA, "program_1_time_time", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00FB, "program_2_time_time", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00FC, "program_3_time_time", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00FD, "program_4_time_time", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00FE, "program_5_time_time", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x00FF, "program_6_time_time", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0100, "program_1_power_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0101, "program_2_power_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0102, "program_3_power_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0103, "program_4_power_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0104, "program_5_power_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0105, "program_6_power_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0106, "program_1_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0107, "program_2_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0108, "program_3_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0109, "program_4_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x010A, "program_5_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x010B, "program_6_voltage_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x010C, "program_1_soc_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x010D, "program_2_soc_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x010E, "program_3_soc_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x010F, "program_4_soc_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0110, "program_5_soc_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0111, "program_6_soc_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0112, "program_1_charging_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0113, "program_2_charging_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0114, "program_3_charging_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0115, "program_4_charging_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0116, "program_5_charging_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0117, "program_6_charging_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0118, "grid_peak_shaving", "UINT16", 1, "", 1, "raw", "Work Mode"},
  {0x0119, "off_grid_switch", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x011A, "grid_reconnection_time_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x011B, "reg_283", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x011C, "reg_284", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x011D, "grid_frequency_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x011E, "reg_286", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x011F, "grid_voltage_protection_high_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0120, "grid_voltage_protection_low_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0121, "grid_frequency_protection_high_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0122, "grid_frequency_protection_low_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0123, "generator_grid_side_switch", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0124, "generator_peak_shaving_number", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0125, "grid_peak_shaving_power", "UINT16", 1, "W", 1, "raw", "Work Mode"},
  {0x0126, "reg_294", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0127, "reg_295", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0128, "battery_rated_voltage", "UINT16", 1, "V", 1, "raw", "Battery Settings"},
  {0x0129, "battery_rated_capacity", "UINT16", 1, "Ah", 1, "raw", "Battery Settings"},
  {0x012A, "battery_max_voltage", "UINT16", 1, "V", 1, "raw", "Battery Settings"},
  {0x012B, "battery_min_voltage", "UINT16", 1, "V", 1, "raw", "Battery Settings"},
  {0x012C, "reg_300", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x012D, "reg_301", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x012E, "reg_302", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x012F, "reg_303", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0130, "pv3_v", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x0131, "pv3_a", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x0132, "pv3_w", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x0133, "pv4_v", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x0134, "pv4_a", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x0135, "pv4_w", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x0136, "reg_310", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0137, "reg_311", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0138, "battery_bms_charging_voltage_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0139, "battery_bms_discharging_voltage_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x013A, "battery_bms_charging_current_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x013B, "battery_bms_discharging_current_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x013C, "battery_bms_soc_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x013D, "battery_bms_voltage_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x013E, "battery_bms_current_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x013F, "reg_319", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0140, "battery_soh", "UINT16", 1, "%", 1, "raw", "Battery"},
  {0x0141, "battery_cycles", "UINT32", 1, "", 2, "hi<<16|lo", "Battery"},
  {0x0142, "battery_alarm_binary_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0143, "battery_fault_binary_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0144, "battery_bms_other_symbol_sensor", "UINT16", 0.1, "", 1, "raw*0.1", "Passport"},
  {0x0145, "battery_bms_type_select", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x0146, "ac_coupling_select_generator_force_switch_generator_switch_meter_switch", "UINT16", 1, "", 1, "raw", "Passport"},
  {0x024B, "battery_voltage_v_lp3", "UINT16", 0.01, "V", 1, "raw*0.01", "Battery"},
  {0x024C, "battery_soc_lp3", "UINT16", 1, "%", 1, "raw", "Battery"},
  {0x024E, "battery_power_w_lp3", "INT16", 1, "W", 1, "int16(raw)", "Battery"},
  {0x024F, "battery_current_a_lp3", "INT16", 0.01, "A", 1, "int16(raw)*0.01", "Battery"},
  {0x0256, "grid_l1_v", "UINT16", 0.1, "V", 1, "raw*0.1", "Grid"},
  {0x0257, "grid_l2_v", "UINT16", 0.1, "V", 1, "raw*0.1", "Grid"},
  {0x0258, "grid_l3_v", "UINT16", 0.1, "V", 1, "raw*0.1", "Grid"},
  {0x0261, "grid_freq_hz_lp3", "UINT16", 0.01, "Hz", 1, "raw*0.01", "Grid"},
  {0x0268, "ct_l1_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x0269, "ct_l2_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x026A, "ct_l3_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x026B, "ct_total_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x026E, "grid_l1_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x026F, "grid_l2_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x0270, "grid_l3_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x0271, "grid_total_w", "INT16", 1, "W", 1, "int16(raw)", "Grid"},
  {0x0284, "load_l1_v", "UINT16", 0.1, "V", 1, "raw*0.1", "Load"},
  {0x0285, "load_l2_v", "UINT16", 0.1, "V", 1, "raw*0.1", "Load"},
  {0x0286, "load_l3_v", "UINT16", 0.1, "V", 1, "raw*0.1", "Load"},
  {0x028A, "load_l1_w", "INT16", 1, "W", 1, "int16(raw)", "Load"},
  {0x028B, "load_l2_w", "INT16", 1, "W", 1, "int16(raw)", "Load"},
  {0x028C, "load_l3_w", "INT16", 1, "W", 1, "int16(raw)", "Load"},
  {0x028D, "load_total_w", "INT16", 1, "W", 1, "int16(raw)", "Load"},
  {0x0298, "gen_l1_w", "INT16", 1, "W", 1, "int16(raw)", "Generator"},
  {0x0299, "gen_l2_w", "INT16", 1, "W", 1, "int16(raw)", "Generator"},
  {0x029A, "gen_l3_w", "INT16", 1, "W", 1, "int16(raw)", "Generator"},
  {0x029B, "gen_total_w", "INT16", 1, "W", 1, "int16(raw)", "Generator"},
  {0x02A0, "pv1_w_lp3", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x02A1, "pv2_w_lp3", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x02A2, "pv3_w_lp3", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x02A3, "pv4_w_lp3", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x02A4, "pv1_v_lp3", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x02A5, "pv1_a_lp3", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x02A6, "pv2_v_lp3", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x02A7, "pv2_a_lp3", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x02A8, "pv3_v_lp3", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x02A9, "pv3_a_lp3", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x02AA, "pv4_v_lp3", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x02AB, "pv4_a_lp3", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x02B0, "battery_voltage_v_lp3_2", "UINT16", 0.01, "V", 1, "raw*0.01", "Battery"},
  {0x02B1, "battery_current_a_lp3_2", "INT16", 0.01, "A", 1, "int16(raw)*0.01", "Battery"},
  {0x02B2, "battery_power_w_lp3_2", "INT16", 1, "W", 1, "int16(raw)", "Battery"},
  {0x02B3, "battery_soc_lp3_2", "UINT16", 1, "%", 1, "raw", "Battery"},
  {0x02B4, "battery_temp_c_lp3", "UINT16", 0.1, "°C", 1, "(raw-1000)*0.1", "Battery"},
  {0x02B5, "battery_soh_lp3", "UINT16", 1, "%", 1, "raw", "Battery"},
  {0x02B6, "battery_cycles_lp3", "UINT32", 1, "", 2, "hi<<16|lo", "Battery"},
  {0x02C0, "pv1_v_lp3_2", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x02C1, "pv1_a_lp3_2", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x02C2, "pv1_w_lp3_2", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x02C3, "pv2_v_lp3_2", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x02C4, "pv2_a_lp3_2", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x02C5, "pv2_w_lp3_2", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x02C6, "pv3_v_lp3_2", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x02C7, "pv3_a_lp3_2", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x02C8, "pv3_w_lp3_2", "UINT16", 1, "W", 1, "raw", "PV"},
  {0x02C9, "pv4_v_lp3_2", "UINT16", 0.1, "V", 1, "raw*0.1", "PV"},
  {0x02CA, "pv4_a_lp3_2", "UINT16", 0.1, "A", 1, "raw*0.1", "PV"},
  {0x02CB, "pv4_w_lp3_2", "UINT16", 1, "W", 1, "raw", "PV"},
};

const size_t RegisterScanner::EXTENDED_COUNT = sizeof(EXTENDED_REGISTERS) / sizeof(EXTENDED_REGISTERS[0]);

// Implemented in main.cpp. The scanner always asks for the current transport:
// a cached pointer goes stale when the poller reconnects or switches transport.
IModbusTransport* getCurrentTransport();

void RegisterScanner::begin(IModbusTransport* t) {
  (void)t;
}

void RegisterScanner::setScanModel(const String& model) {
  if (model == "lp3") modelFilter = 2;
  else if (model == "lp1") modelFilter = 1;
  else if (model == "all") modelFilter = 3;
  else modelFilter = 1;  // auto/single-phase default
}

bool RegisterScanner::includeRegister(const ExtReg& reg) const {
  if (modelFilter == 2 || modelFilter == 3) return true;
  return reg.addr < 0x0200;  // 1P default: skip LP3 address space
}

bool RegisterScanner::isSuspectRegister(const ExtReg& reg) {
  // 0x00BD conflicts between battery status (legacy map) and PV4 power in
  // independent maps; never present it as confirmed (see docs matrix).
  return reg.addr == 0x00BD;
}

bool RegisterScanner::start() {
  if (state.running) return true;
  if (state.results) { free(state.results); state.results = nullptr; }
  const size_t cap = EXTENDED_COUNT;
  state.results = (RegScanResult*)ps_malloc(sizeof(RegScanResult) * cap);
  if (!state.results) state.results = (RegScanResult*)malloc(sizeof(RegScanResult) * cap);
  if (!state.results) { Serial.println("RegisterScanner: no memory for results"); return false; }
  memset(state.results, 0, sizeof(RegScanResult) * cap);
  state.running = true;
  state.stopRequested = false;
  state.linkUnhealthy = false;
  state.consecutiveTimeouts = 0;
  state.verifyMode = false;
  state.verifyPass = false;
  state.stableCount = 0;
  state.unstableCount = 0;
  state.skippedCount = 0;
  state.pauseUntilMs = 0;
  state.currentIndex = 0;
  state.totalRegisters = EXTENDED_COUNT < 256 ? EXTENDED_COUNT : 256;
  state.successCount = 0;
  state.failCount = 0;
  Serial.printf("RegisterScanner: started (%u registers)\n", (unsigned)state.totalRegisters);
  RuntimeStats::noteLog("RegisterScanner: started");
  // Pause poller during scan so both never hold transportMutex at once.
  ScanGate::begin();
  return true;
}

void RegisterScanner::startVerify() {
  if (state.running) return;
  state.verifyMode = true;
  if (!state.results || state.currentIndex == 0) { start(); state.verifyMode = true; return; }
  state.verifyPass = true;
  state.verifyIndex = 0;
  state.stableCount = 0;
  state.unstableCount = 0;
  state.stopRequested = false;
  state.linkUnhealthy = false;
  state.consecutiveTimeouts = 0;
  state.pauseUntilMs = 0;
  state.running = true;
  Serial.println("RegisterScanner: verify pass started");
  RuntimeStats::noteLog("RegisterScanner: verify pass started");
}

void RegisterScanner::stop() {
  state.stopRequested = true;
}

void RegisterScanner::loop() {
  if (!state.running) return;
  if (state.stopRequested) {
    state.running = false;
    Serial.println("RegisterScanner: stopped by user");
    RuntimeStats::noteLog("RegisterScanner: stopped by user");
    return;
  }
  if (!state.results) { state.running = false; return; }
  // Give the link time to recover after an error before the next batch.
  if (state.pauseUntilMs && (int32_t)(millis() - state.pauseUntilMs) < 0) return;
  // A dead link is not a failed register: wait for the poller to reconnect.
  IModbusTransport* tr = getCurrentTransport();
  if (!tr || !tr->isConnected()) {
    state.consecutiveTimeouts = 0;
    state.pauseUntilMs = millis() + 1000;
    return;
  }
  // The poller holds the mutex for a whole 10-20 s telemetry cycle. Wait for
  // the mutex instead of failing registers. One lock covers a small batch so
  // the poller is delayed only briefly and the scan still moves forward.
  if (transportMutex) {
    esp_task_wdt_reset();
    if (xSemaphoreTake(transportMutex, pdMS_TO_TICKS(20000)) != pdTRUE) return;
  }
  bool linkLost = false;
  for (int n = 0; n < 8 && state.running && !linkLost; n++) {
    tr = getCurrentTransport();
    if (!tr || !tr->isConnected()) { linkLost = true; break; }

    if (state.verifyPass) {
      while (state.verifyIndex < state.totalRegisters &&
             (!state.results[state.verifyIndex].success || state.results[state.verifyIndex].skipped)) state.verifyIndex++;
      if (state.verifyIndex >= state.totalRegisters) {
        state.running = false;
        state.lastFinishedMs = millis();
        ScanGate::end();
        Serial.printf("RegisterScanner: verify finished stable=%u unstable=%u\n", (unsigned)state.stableCount, (unsigned)state.unstableCount);
        RuntimeStats::noteLog("RegisterScanner: verify finished");
        break;
      }
      const size_t idx = state.verifyIndex;
      RegScanResult prev = state.results[idx];
      RegScanResult tmp{};
      scanRegister(EXTENDED_REGISTERS[idx], tmp);
      if (!tmp.success && tmp.error == "Transport not connected") {
        linkLost = true;  // retry this register on the next batch
        break;
      }
      state.verifyIndex++;
      if (!tmp.success) {
        state.results[idx].unstable = true;
        state.unstableCount++;
        if (tmp.error.startsWith("timeout") || tmp.error.startsWith("link_error")) state.consecutiveTimeouts++;
        else state.consecutiveTimeouts = 0;
        if (state.consecutiveTimeouts >= 5) {
          state.linkUnhealthy = true;
          state.running = false;
          state.lastFinishedMs = millis();
          state.pauseUntilMs = millis() + 5000;
          Serial.println("RegisterScanner: link_unhealthy in verify");
          break;
        }
      } else {
        state.consecutiveTimeouts = 0;
        bool same = tmp.count == prev.count;
        for (uint8_t j = 0; same && j < tmp.count; j++) if (tmp.rawValue[j] != prev.rawValue[j]) same = false;
        const bool unstable = !same || prev.unstable;
        state.results[idx] = tmp;
        state.results[idx].unstable = unstable;
        if (unstable) state.unstableCount++; else state.stableCount++;
      }
      vTaskDelay(pdMS_TO_TICKS(150));
      continue;
    }

    if (state.currentIndex >= state.totalRegisters) {
      if (state.verifyMode) {
        state.verifyPass = true; state.verifyIndex = 0; state.stableCount = 0; state.unstableCount = 0;
        Serial.println("RegisterScanner: main pass finished, starting verify pass");
        break;
      }
      state.running = false;
      state.lastFinishedMs = millis();
      ScanGate::end();
      Serial.printf("RegisterScanner: finished. OK=%u FAIL=%u\n", (unsigned)state.successCount, (unsigned)state.failCount);
      RuntimeStats::noteLog("RegisterScanner: finished");
      break;
    }

    const ExtReg& reg = EXTENDED_REGISTERS[state.currentIndex];
    RegScanResult& result = state.results[state.currentIndex];
    if (reg.addr == 0x0050) {
      // 0x0050 is write-only (deep sleep trigger). The logger does not answer
      // a read: it burned the 6 s deadline and stalled the scan. Never read it.
      result.addr = reg.addr;
      result.name = reg.name;
      result.category = reg.category;
      result.timestamp = millis();
      result.success = false;
      result.skipped = true;
      result.error = "skipped: write-only register, never read";
      state.skippedCount++;
      state.currentIndex++;
      continue;
    }
    if (!includeRegister(reg)) {
      result.addr = reg.addr;
      result.name = reg.name;
      result.category = reg.category;
      result.timestamp = millis();
      result.success = false;
      result.skipped = true;
      result.error = "skipped: LP3 profile not selected";
      state.skippedCount++;
      state.currentIndex++;
      continue;
    }

    scanRegister(reg, result);

    if (!result.success && result.error == "Transport not connected") {
      linkLost = true;  // retry this register on the next batch
      break;
    }

    if (result.success) {
      state.successCount++;
      state.consecutiveTimeouts = 0;
    } else {
      state.failCount++;
      { String _l = "RegisterScanner fail addr=0x" + String(reg.addr, HEX) + " len=" + String(reg.count) + " err=" + result.error; RuntimeStats::noteLog(_l.c_str()); }
      // A timeout means the link is in trouble. A Modbus exception (e.g.
      // illegal address) is a valid answer: the link itself is fine.
      if (result.error.startsWith("timeout") || result.error.startsWith("link_error")) state.consecutiveTimeouts++;
      else state.consecutiveTimeouts = 0;
    }
    state.currentIndex++;

    if (state.consecutiveTimeouts >= 5) {
      state.linkUnhealthy = true;
      state.running = false;
      state.lastFinishedMs = millis();
      state.pauseUntilMs = millis() + 5000;
      ScanGate::end();
      Serial.println("RegisterScanner: link_unhealthy (5 consecutive timeouts), stopping");
      break;
    }
    if (!result.success && (result.error.startsWith("timeout") || result.error.startsWith("link_error"))) {
      // Back off: let the poller use (and if needed reconnect) the link.
      state.pauseUntilMs = millis() + 3000;
      break;
    }
    // Pace requests like the poller does; the logger needs time between reads.
    vTaskDelay(pdMS_TO_TICKS(200));
    if (tr && !tr->isConnected()) linkLost = true;
  }
  if (transportMutex) xSemaphoreGive(transportMutex);
}

void RegisterScanner::scanRegister(const ExtReg& reg, RegScanResult& result) {
  result.addr = reg.addr;
  result.name = reg.name;
  result.unit = reg.unit;
  result.count = reg.count;
  result.timestamp = millis();
  result.success = false;
  result.scaledValue = NAN;
  result.calculatedValue = NAN;
  memset(result.rawValue, 0, sizeof(result.rawValue));
  result.error = "";
  result.unstable = false;
  result.skipped = false;
  result.suspect = isSuspectRegister(reg);
  result.formula = reg.formula;
  result.category = reg.category;
  
  IModbusTransport* tr = getCurrentTransport();
  if (!tr || !tr->isConnected()) {
    result.error = "Transport not connected";
    return;
  }
  // Bound one register read. Without a deadline the transport retries up to
  // 5 times and holds transportMutex for tens of seconds, which starves the
  // telemetry poller.
  tr->setCycleDeadlineMs(millis() + 6000);
  bool ok = tr->readHoldingRegisters(reg.addr, reg.count, result.rawValue, 8);
  tr->setCycleDeadlineMs(0);

  if (!ok) {
    String te = String(tr->getLastError());
    const char* cls = "link_error";
    if (te.indexOf("exception: 2") >= 0) cls = "illegal_address";
    else if (te.indexOf("exception: 3") >= 0) cls = "illegal_value";
    else if (te.indexOf("exception: 6") >= 0) cls = "device_busy";
    else if (te.indexOf("timeout") >= 0) cls = "timeout";
    else if (te.indexOf("CRC") >= 0) cls = "crc_error";
    result.error = String(cls) + ": " + te;
    return;
  }
  
  result.success = true;
  result.scaledValue = decodeValue(reg, result.rawValue);
  result.calculatedValue = calculateProperValue(reg, result.rawValue);
  // Range sanity: out-of-family values are flagged suspect, not hidden.
  const float v = result.calculatedValue;
  if (reg.unit && !isnan(v)) {
    if (strcmp(reg.unit, "%") == 0 && (v < 0 || v > 100)) result.suspect = true;
    else if (strcmp(reg.unit, "°C") == 0 && (v < -40 || v > 120)) result.suspect = true;
    else if (strcmp(reg.unit, "V") == 0 && (v < 0 || v > 1000)) result.suspect = true;
    else if (strcmp(reg.unit, "Hz") == 0 && (v < 40 || v > 70)) result.suspect = true;
    else if (strcmp(reg.unit, "W") == 0 && fabsf(v) > 100000.0f) result.suspect = true;
  }
}

float RegisterScanner::decodeValue(const ExtReg& reg, const uint16_t* raw) {
  using namespace RegisterDecode;
  if (strcmp(reg.type, "UINT16") == 0) {
    return scaleU16(raw[0], reg.scale);
  } else if (strcmp(reg.type, "INT16") == 0) {
    return scaleI16(raw[0], reg.scale);
  } else if (strcmp(reg.type, "UINT32") == 0) {
    if (strcmp(reg.name, "pv_total_kwh") == 0 || strcmp(reg.name, "total_charge_kwh") == 0 ||
        strcmp(reg.name, "total_discharge_kwh") == 0 || strcmp(reg.name, "total_export_kwh") == 0) {
      return u32LoFirst(raw, reg.scale);  // low word first (verified vs telemetry)
    }
    return u32HiFirst(raw, reg.scale);
  } else if (strcmp(reg.type, "UINT64") == 0) {
    return u64Be(raw, reg.scale);
  } else if (strcmp(reg.type, "ASCII_U16") == 0) {
    return raw[0];
  } else if (strcmp(reg.type, "BIT") == 0) {
    return bit0(raw[0]);
  }
  return NAN;
}

float RegisterScanner::calculateProperValue(const ExtReg& reg, const uint16_t* raw) {
  // Proper formulas based on register type and known Deye formulas.
  // Temperatures use (raw-1000)*0.1 instead of plain scaling; every other
  // type decodes exactly like decodeValue (see RegisterDecode.h).
  if (strcmp(reg.name, "dc_temp_c") == 0 ||
      strcmp(reg.name, "ac_temp_c") == 0 ||
      strcmp(reg.name, "battery_temp_c") == 0 ||
      strcmp(reg.name, "battery_temp_c_lp3") == 0) {
    return RegisterDecode::tempC(raw[0]);
  }
  return decodeValue(reg, raw);
}
