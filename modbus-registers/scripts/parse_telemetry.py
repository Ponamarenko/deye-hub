#!/usr/bin/env python3
"""
Deye/Sunsynk Modbus Telemetry Parser
Usage: python parse_telemetry.py <host> [port] [unit_id]
"""

import sys
from pymodbus.client import ModbusTcpClient
from typing import Dict, Any, Optional

# Register map (subset for telemetry)
TELEMETRY_REGISTERS = {
    # PV
    "pv1_voltage": (0x006D, 1, 0.1, "V"),
    "pv1_current": (0x006E, 1, 0.1, "A"),
    "pv2_voltage": (0x006F, 1, 0.1, "V"),
    "pv2_current": (0x0070, 1, 0.1, "A"),
    "pv1_power": (0x00BA, 1, 1, "W", lambda x: x if x < 32768 else x - 65536),  # int16
    "pv2_power": (0x00BB, 1, 1, "W", lambda x: x if x < 32768 else x - 65536),  # int16
    "pv_today": (0x006C, 1, 0.1, "kWh"),
    "pv_total": (0x0060, 2, 0.1, "kWh"),  # U32
    
    # Battery
    "battery_voltage": (0x00B7, 1, 0.01, "V"),
    "battery_current": (0x00BF, 1, 0.01, "A", lambda x: (x if x < 32768 else x - 65536) * 0.01),  # int16, signed; scale auto 0.01/0.1 (default 0.01)
    "battery_power": (0x00BE, 1, 1, "W", lambda x: x if x < 32768 else x - 65536),  # int16
    "battery_soc": (0x00B8, 1, 1, "%"),
    "battery_temp": (0x00B6, 1, 0.1, "°C", lambda x: (x - 1000) * 0.1),
    "battery_charge_today": (0x0046, 1, 0.1, "kWh"),
    "battery_discharge_today": (0x0047, 1, 0.1, "kWh"),
    
    # Grid
    "grid_voltage": (0x0096, 1, 0.1, "V"),
    "grid_frequency": (0x004F, 1, 0.01, "Hz"),
    "grid_power": (0x00A9, 1, 1, "W", lambda x: x if x < 32768 else x - 65536),  # int16; scale model-dependent (1 or 10)
    "grid_ct_power": (0x00AC, 1, 1, "W", lambda x: x if x < 32768 else x - 65536),  # int16; scale model-dependent
    "grid_import_today": (0x004C, 1, 0.1, "kWh"),
    "grid_export_today": (0x004D, 1, 0.1, "kWh"),
    "grid_import_total": (0x004E, 3, 0.1, "kWh"),  # U32 (low word at 0x004E, high at 0x0050)
    "grid_export_total": (0x0051, 2, 0.1, "kWh"),  # U32
    
    # Load
    "load_voltage": (0x009C, 1, 0.1, "V"),
    "load_inverter_power": (0x00AF, 1, 1, "W", lambda x: x if x < 32768 else x - 65536),  # int16
    "load_power": (0x00B2, 1, 1, "W", lambda x: x if x < 32768 else x - 65536),  # int16; scale model-dependent
    "load_today": (0x0054, 1, 0.1, "kWh"),
    
    # Temperatures
    "temp_dc": (0x005A, 1, 0.1, "°C", lambda x: (x - 1000) * 0.1),
    "temp_ac": (0x005B, 1, 0.1, "°C", lambda x: (x - 1000) * 0.1),
    
    # Status
    "inverter_status": (0x003B, 1, 1, ""),
    "battery_status": (0x00BD, 1, 1, ""),
    "grid_connected": (0x00C2, 1, 1, ""),
    
    # Alarms
    "alarm_mask": (0x0065, 2, 1, ""),  # U32
    "fault_mask": (0x0067, 4, 1, ""),  # U64
}

STATUS_MAP = {0: "standby", 1: "self_test", 2: "normal", 3: "alarm", 4: "fault"}
BATTERY_STATUS_MAP = {0: "charge", 1: "standby", 2: "discharge"}

def read_register(client: ModbusTcpClient, addr: int, count: int, slave: int = 1) -> Optional[list]:
    """Read holding registers with error handling."""
    try:
        result = client.read_holding_registers(address=addr, count=count, slave=slave)
        if result.isError():
            return None
        return result.registers
    except Exception as e:
        print(f"Error reading 0x{addr:04X}: {e}", file=sys.stderr)
        return None

def decode_u32(regs: list) -> int:
    """Decode U32 from 2 registers (low-word first)."""
    return (regs[1] << 16) | regs[0]

def decode_u64(regs: list) -> int:
    """Decode U64 from 4 registers (low-word first)."""
    return (regs[3] << 48) | (regs[2] << 32) | (regs[1] << 16) | regs[0]

def parse_telemetry(host: str, port: int = 8899, unit_id: int = 1) -> Dict[str, Any]:
    client = ModbusTcpClient(host, port=port, timeout=5)
    if not client.connect():
        raise ConnectionError(f"Failed to connect to {host}:{port}")
    
    try:
        data = {}
        
        for name, reg_info in TELEMETRY_REGISTERS.items():
            addr, count, scale, unit = reg_info[:4]
            custom_decode = reg_info[4] if len(reg_info) > 4 else None
            
            regs = read_register(client, addr, count, unit_id)
            if regs is None:
                data[name] = None
                continue
            
            if count == 1:
                raw = regs[0]
                if custom_decode:
                    value = custom_decode(raw)
                else:
                    value = raw * scale if scale != 1 else raw
            elif count == 2:
                raw = decode_u32(regs)
                value = raw * scale if scale != 1 else raw
            elif count == 3:
                raw = (regs[2] << 16) | regs[0]
                value = raw * scale if scale != 1 else raw
            elif count == 4:
                raw = decode_u64(regs)
                value = raw
            else:
                value = raw
            
            # Post-process status fields
            if name == "inverter_status":
                value = STATUS_MAP.get(value, f"Unknown({value})")
            elif name == "battery_status":
                value = BATTERY_STATUS_MAP.get(value, f"Unknown({value})")
            elif name == "grid_connected":
                value = bool(value & 0x01)
            
            data[name] = {"value": value, "unit": unit, "raw": regs}
        
        # Battery current is signed in the raw register (scale auto 0.01/0.1).
        return data
    
    finally:
        client.close()

def main():
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <host> [port] [unit_id]")
        sys.exit(1)
    
    host = sys.argv[1]
    port = int(sys.argv[2]) if len(sys.argv) > 2 else 8899
    unit_id = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    
    import json
    try:
        data = parse_telemetry(host, port, unit_id)
        print(json.dumps(data, indent=2, ensure_ascii=False))
    except Exception as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)

if __name__ == "__main__":
    main()