#!/usr/bin/env python3
"""
Deye/Sunsynk Modbus Telemetry Parser
Supports LP1 (Single Phase) and LP3 (Three Phase) models.

Usage:
    python parse_telemetry.py <host> [port] [unit_id] [--model lp1|lp3]

Examples:
    python parse_telemetry.py 192.168.1.100
    python parse_telemetry.py 192.168.1.100 8899 1 --model lp3
    python parse_telemetry.py 192.168.1.100 502 1 --model lp1
"""

import sys
import argparse
import json
from typing import Dict, Any, Optional, List, Tuple
from pymodbus.client import ModbusTcpClient
from pymodbus.exceptions import ModbusException


# =============================================================================
# REGISTER MAPS
# =============================================================================

LP1_TELEMETRY = {
    # (address, count, scale, unit, name, decoder)
    "pv1_voltage": (109, 1, 0.1, "V", None),
    "pv1_current": (110, 1, 0.1, "A", None),
    "pv2_voltage": (111, 1, 0.1, "V", None),
    "pv2_current": (112, 1, 0.1, "A", None),
    "pv1_power": (186, 1, 1, "W", None),
    "pv2_power": (187, 1, 1, "W", None),
    "pv_today_kwh": (108, 1, 0.1, "kWh", None),
    "pv_total_kwh": (96, 2, 0.1, "kWh", "u32"),
    "battery_voltage": (183, 1, 0.01, "V", None),
    "battery_current": (191, 1, 0.01, "A", "battery_current"),
    "battery_power": (190, 1, 1, "W", None),
    "battery_soc": (184, 1, 1, "%", None),
    "battery_temp": (182, 1, 0.1, "°C", "temp"),
    "battery_charge_today": (70, 1, 0.1, "kWh", None),
    "battery_discharge_today": (71, 1, 0.1, "kWh", None),
    "grid_voltage": (150, 1, 0.1, "V", None),
    "grid_frequency": (79, 1, 0.01, "Hz", None),
    "grid_power": (169, 1, 1, "W", None),
    "grid_ct_power": (172, 1, 1, "W", None),
    "grid_import_today": (76, 1, 0.1, "kWh", None),
    "grid_export_today": (77, 1, 0.1, "kWh", None),
    "grid_import_total": (78, 2, 0.1, "kWh", "u32"),
    "grid_export_total": (81, 2, 0.1, "kWh", "u32"),
    "load_voltage": (156, 1, 0.1, "V", None),
    "load_inverter_power": (175, 1, 1, "W", None),
    "load_power": (178, 1, 1, "W", None),
    "load_today_kwh": (84, 1, 0.1, "kWh", None),
    "temp_dc": (90, 1, 0.1, "°C", "temp"),
    "temp_ac": (91, 1, 0.1, "°C", "temp"),
    "generator_power": (166, 1, 1, "W", None),
    "inverter_status": (59, 1, 1, "", "status"),
    "battery_status": (189, 1, 1, "", "battery_status"),
    "grid_connected": (194, 1, 1, "", "grid_relay"),
    "alarm_mask": (101, 2, 1, "", "u32"),
    "fault_mask": (103, 4, 1, "", "u64"),
}

LP3_TELEMETRY = {
    "pv1_voltage": (676, 1, 0.1, "V", None),
    "pv1_current": (677, 1, 0.1, "A", None),
    "pv2_voltage": (678, 1, 0.1, "V", None),
    "pv2_current": (679, 1, 0.1, "A", None),
    "pv1_power": (672, 1, 1, "W", None),
    "pv2_power": (673, 1, 1, "W", None),
    "pv3_power": (674, 1, 1, "W", None),
    "pv4_power": (675, 1, 1, "W", None),
    "pv_today_kwh": (529, 1, 0.1, "kWh", None),
    "pv_total_kwh": (534, 2, 0.1, "kWh", "u32"),
    "battery_voltage": (587, 1, 0.01, "V", None),
    "battery_current": (591, 1, 0.01, "A", None),
    "battery_power": (590, 1, 1, "W", None),
    "battery_soc": (588, 1, 1, "%", None),
    "battery_temp": (586, 1, 0.1, "°C", "temp"),
    "grid_l1_voltage": (598, 1, 0.1, "V", None),
    "grid_l2_voltage": (599, 1, 0.1, "V", None),
    "grid_l3_voltage": (600, 1, 0.1, "V", None),
    "grid_frequency": (609, 1, 0.01, "Hz", None),
    "grid_ct_l1_power": (616, 1, 1, "W", None),
    "grid_ct_l2_power": (617, 1, 1, "W", None),
    "grid_ct_l3_power": (618, 1, 1, "W", None),
    "grid_ct_total_power": (619, 1, 1, "W", None),
    "grid_l1_power": (622, 1, 1, "W", None),
    "grid_l2_power": (623, 1, 1, "W", None),
    "grid_l3_power": (624, 1, 1, "W", None),
    "grid_total_power": (625, 1, 1, "W", None),
    "load_l1_voltage": (644, 1, 0.1, "V", None),
    "load_l2_voltage": (645, 1, 0.1, "V", None),
    "load_l3_voltage": (646, 1, 0.1, "V", None),
    "load_l1_power": (650, 1, 1, "W", None),
    "load_l2_power": (651, 1, 1, "W", None),
    "load_l3_power": (652, 1, 1, "W", None),
    "load_total_power": (653, 1, 1, "W", None),
    "gen_l1_power": (664, 1, 1, "W", None),
    "gen_l2_power": (665, 1, 1, "W", None),
    "gen_l3_power": (666, 1, 1, "W", None),
    "gen_total_power": (667, 1, 1, "W", None),
    "temp_dc": (540, 1, 0.1, "°C", "temp"),
    "temp_ac": (541, 1, 0.1, "°C", "temp"),
    "running_status": (500, 1, 1, "", "lp3_status"),
}

LP3_SETTINGS = {
    "max_charge_current": (108, 1, 1, "A"),
    "max_discharge_current": (109, 1, 1, "A"),
    "gen_charge_current": (126, 1, 1, "A"),
    "gen_charge_enable": (127, 1, 1, ""),
    "grid_charge_current": (128, 1, 1, "A"),
    "grid_charge_enable": (130, 1, 1, ""),
    "work_mode": (142, 1, 1, ""),
    "solar_sell": (145, 1, 1, ""),
    "tou_config": (146, 1, 1, ""),
}

LP1_SETTINGS = {
    "zero_export_power": (206, 1, 1, "W"),
    "max_charge_current": (210, 1, 1, "A"),
    "max_discharge_current": (211, 1, 1, "A"),
    "shutdown_soc": (217, 1, 1, "%"),
    "restart_soc": (218, 1, 1, "%"),
    "low_soc": (219, 1, 1, "%"),
    "grid_charge_start_soc": (229, 1, 1, "%"),
    "grid_charge_current": (230, 1, 1, "A"),
    "generator_charge": (231, 1, 1, ""),
    "grid_charge": (232, 1, 1, ""),
    "energy_pattern": (243, 1, 1, ""),
    "work_mode": (244, 1, 1, ""),
    "max_sell_power": (245, 1, 1, "W"),
    "solar_sell": (247, 1, 1, ""),
    "tou_enable": (248, 1, 1, ""),
    "grid_peak_shaving": (280, 1, 1, ""),
    "grid_peak_shaving_power": (293, 1, 1, "W"),
}


# =============================================================================
# DECODERS
# =============================================================================

STATUS_MAP_LP1 = {0: "Standby", 2: "Normal", 4: "Fault"}
STATUS_MAP_LP3 = {0: "Standby", 1: "SelfCheck", 2: "Normal", 3: "Alarm", 4: "Fault"}
BATTERY_STATUS_MAP = {0: "Standby", 1: "Charging", 2: "Discharging"}


def decode_u32(hi: int, lo: int) -> int:
    """Decode UINT32 from two registers (hi-word first)."""
    return (hi << 16) | lo


def decode_u64(w0: int, w1: int, w2: int, w3: int) -> int:
    """Decode UINT64 from four registers (hi-word first)."""
    return (w0 << 48) | (w1 << 32) | (w2 << 16) | w3


def decode_temp(raw: int) -> float:
    """Decode temperature: (raw - 1000) * 0.1"""
    return (raw - 1000) * 0.1


def decode_battery_current(raw: int, battery_status: int) -> float:
    """Decode battery current with sign from battery_status (LP1)."""
    current = raw * 0.01
    if battery_status == 1:  # Charging
        return -abs(current)
    elif battery_status == 2:  # Discharging
        return abs(current)
    return 0.0


def decode_grid_relay(raw: int) -> bool:
    """Decode grid relay from bit 0."""
    return bool(raw & 0x01)


def decode_lp3_status(raw: int) -> str:
    return STATUS_MAP_LP3.get(raw, f"Unknown({raw})")


def decode_lp1_status(raw: int) -> str:
    return STATUS_MAP_LP1.get(raw, f"Unknown({raw})")


def decode_battery_status(raw: int) -> str:
    return BATTERY_STATUS_MAP.get(raw, f"Unknown({raw})")


def decode_tou_config(raw: int) -> dict:
    """Decode LP3 TOU config register (146) bitmask."""
    return {
        "enabled": bool(raw & 0x01),
        "days": {
            "Mon": bool(raw & 0x02),
            "Tue": bool(raw & 0x04),
            "Wed": bool(raw & 0x08),
            "Thu": bool(raw & 0x10),
            "Fri": bool(raw & 0x20),
            "Sat": bool(raw & 0x40),
            "Sun": bool(raw & 0x80),
        }
    }


DECODERS = {
    "u32": lambda regs: decode_u32(regs[0], regs[1]),
    "u64": lambda regs: decode_u64(regs[0], regs[1], regs[2], regs[3]),
    "temp": lambda regs: decode_temp(regs[0]),
    "battery_current": lambda regs, ctx: decode_battery_current(regs[0], ctx.get("battery_status_raw", 0)),
    "status": lambda regs: decode_lp1_status(regs[0]),
    "lp3_status": lambda regs: decode_lp3_status(regs[0]),
    "battery_status": lambda regs: decode_battery_status(regs[0]),
    "grid_relay": lambda regs: decode_grid_relay(regs[0]),
    "tou_config": lambda regs: decode_tou_config(regs[0]),
}


# =============================================================================
# MODBUS CLIENT WRAPPER
# =============================================================================

class DeyeModbusClient:
    def __init__(self, host: str, port: int = 8899, unit_id: int = 1, timeout: float = 5.0):
        self.client = ModbusTcpClient(host, port=port, timeout=timeout)
        self.unit_id = unit_id
        self.connected = False

    def connect(self) -> bool:
        self.connected = self.client.connect()
        return self.connected

    def close(self):
        self.client.close()
        self.connected = False

    def read_holding_registers(self, address: int, count: int) -> Optional[List[int]]:
        try:
            result = self.client.read_holding_registers(address=address, count=count, slave=self.unit_id)
            if result.isError():
                print(f"[ERROR] Modbus error reading 0x{address:04X} ({count} regs): {result}", file=sys.stderr)
                return None
            return result.registers
        except ModbusException as e:
            print(f"[ERROR] Modbus exception reading 0x{address:04X}: {e}", file=sys.stderr)
            return None
        except Exception as e:
            print(f"[ERROR] Unexpected error reading 0x{address:04X}: {e}", file=sys.stderr)
            return None

    def write_register(self, address: int, value: int) -> bool:
        try:
            result = self.client.write_register(address=address, value=value, slave=self.unit_id)
            if result.isError():
                print(f"[ERROR] Modbus error writing 0x{address:04X}={value}: {result}", file=sys.stderr)
                return False
            return True
        except Exception as e:
            print(f"[ERROR] Exception writing 0x{address:04X}: {e}", file=sys.stderr)
            return False


# =============================================================================
# TELEMETRY PARSING
# =============================================================================

def read_telemetry(client: DeyeModbusClient, model: str) -> Dict[str, Any]:
    """Read all telemetry registers for the specified model."""
    telemetry_map = LP3_TELEMETRY if model == "lp3" else LP1_TELEMETRY
    data = {}
    context = {}

    for name, reg_info in telemetry_map.items():
        addr, count, scale, unit, decoder_name = reg_info
        regs = client.read_holding_registers(addr, count)
        
        if regs is None:
            data[name] = {"value": None, "unit": unit, "error": "read_failed"}
            continue

        # Store raw values for decoders that need context
        if name == "battery_status":
            context["battery_status_raw"] = regs[0]

        # Decode
        if decoder_name and decoder_name in DECODERS:
            decoder = DECODERS[decoder_name]
            if decoder_name == "battery_current":
                value = decoder(regs, context)
            else:
                value = decoder(regs)
        elif count == 1:
            value = regs[0] * scale if scale != 1 else regs[0]
        elif count == 2:
            value = decode_u32(regs[0], regs[1]) * scale
        elif count == 4:
            value = decode_u64(regs[0], regs[1], regs[2], regs[3])
        else:
            value = regs

        data[name] = {"value": value, "unit": unit, "raw": regs}

    # Add model identifier
    data["_model"] = {"value": model.upper(), "unit": ""}
    return data


def read_settings(client: DeyeModbusClient, model: str) -> Dict[str, Any]:
    """Read all writable settings registers for the specified model."""
    settings_map = LP3_SETTINGS if model == "lp3" else LP1_SETTINGS
    data = {}

    for name, (addr, count, scale, unit) in settings_map.items():
        regs = client.read_holding_registers(addr, count)
        if regs is None:
            data[name] = {"value": None, "unit": unit, "error": "read_failed"}
            continue
        
        value = regs[0] * scale if scale != 1 else regs[0]
        data[name] = {"value": value, "unit": unit, "raw": regs, "address": f"0x{addr:04X}"}

    return data


def print_telemetry(data: Dict[str, Any]):
    """Pretty print telemetry data."""
    print(f"\n=== Deye {data['_model']['value']} Telemetry ===")
    
    sections = {
        "PV / Solar": ["pv1_voltage", "pv1_current", "pv1_power", "pv2_voltage", "pv2_current", "pv2_power", 
                       "pv3_power", "pv4_power", "pv_today_kwh", "pv_total_kwh"],
        "Battery": ["battery_voltage", "battery_current", "battery_power", "battery_soc", "battery_temp",
                    "battery_charge_today", "battery_discharge_today"],
        "Grid": ["grid_voltage", "grid_l1_voltage", "grid_l2_voltage", "grid_l3_voltage",
                 "grid_frequency", "grid_power", "grid_ct_power", "grid_ct_l1_power", "grid_ct_l2_power",
                 "grid_ct_l3_power", "grid_ct_total_power", "grid_l1_power", "grid_l2_power", "grid_l3_power",
                 "grid_total_power", "grid_import_today", "grid_export_today", "grid_import_total", "grid_export_total"],
        "Load": ["load_voltage", "load_l1_voltage", "load_l2_voltage", "load_l3_voltage",
                 "load_inverter_power", "load_power", "load_l1_power", "load_l2_power", "load_l3_power",
                 "load_total_power", "load_today_kwh"],
        "Generator": ["generator_power", "gen_l1_power", "gen_l2_power", "gen_l3_power", "gen_total_power"],
        "Temperature": ["temp_dc", "temp_ac", "battery_temp"],
        "Status": ["inverter_status", "running_status", "battery_status", "grid_connected", "alarm_mask", "fault_mask", "tou_config"],
    }

    for section, keys in sections.items():
        items = [(k, data.get(k)) for k in keys if k in data and data[k].get("value") is not None]
        if not items:
            continue
        print(f"\n  {section}:")
        for key, val in items:
            v = val["value"]
            u = val["unit"]
            if isinstance(v, dict):
                print(f"    {key}: {json.dumps(v)}")
            else:
                print(f"    {key}: {v} {u}")


def main():
    parser = argparse.ArgumentParser(description="Deye Modbus Telemetry Parser")
    parser.add_argument("host", help="Inverter/Logger IP address")
    parser.add_argument("port", nargs="?", type=int, default=8899, help="Modbus TCP port (default: 8899)")
    parser.add_argument("unit_id", nargs="?", type=int, default=1, help="Modbus unit ID (default: 1)")
    parser.add_argument("--model", choices=["lp1", "lp3"], default="lp1", help="Inverter model (default: lp1)")
    parser.add_argument("--settings", action="store_true", help="Also read settings registers")
    parser.add_argument("--json", action="store_true", help="Output raw JSON")
    args = parser.parse_args()

    client = DeyeModbusClient(args.host, args.port, args.unit_id)
    
    if not client.connect():
        print(f"[ERROR] Failed to connect to {args.host}:{args.port}", file=sys.stderr)
        sys.exit(1)

    try:
        telemetry = read_telemetry(client, args.model)
        
        if args.json:
            print(json.dumps(telemetry, indent=2))
        else:
            print_telemetry(telemetry)
        
        if args.settings:
            settings = read_settings(client, args.model)
            if args.json:
                print(json.dumps(settings, indent=2))
            else:
                print(f"\n=== Deye {args.model.upper()} Settings ===")
                for key, val in settings.items():
                    if val.get("value") is not None:
                        print(f"  {key} (0x{val['address']}): {val['value']} {val['unit']}")
    
    finally:
        client.close()


if __name__ == "__main__":
    main()