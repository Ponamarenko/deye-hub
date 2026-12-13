#!/usr/bin/env python3
"""
Deye/Sunsynk Modbus Setting Writer
Supports LP1 (Single Phase) and LP3 (Three Phase) models.

Usage:
    python write_setting.py <host> <register_name> <value> [port] [unit_id] [--model lp1|lp3]

Examples:
    python write_setting.py 192.168.1.100 max_charge_current 60
    python write_setting.py 192.168.1.100 work_mode 2 --model lp3
    python write_setting.py 192.168.1.100 tou_1_start 2330 --model lp1
    python write_setting.py 192.168.1.100 grid_charge 1
"""

import sys
import argparse
from typing import Dict, Tuple, Optional
from pymodbus.client import ModbusTcpClient
from pymodbus.exceptions import ModbusException


# =============================================================================
# WRITABLE REGISTERS (from WriteGuard whitelist)
# =============================================================================

# Format: "name": (address, min_val, max_val, unit, description)
LP1_WRITABLE = {
    "zero_export_power": (0x00CE, 0, 1000, "W", "Zero export power limit"),
    "max_charge_current": (0x00D2, 0, 240, "A", "Max battery charge current"),
    "max_discharge_current": (0x00D3, 0, 240, "A", "Max battery discharge current"),
    "shutdown_soc": (0x00D9, 0, 100, "%", "Battery shutdown SOC"),
    "restart_soc": (0x00DA, 0, 100, "%", "Battery restart SOC"),
    "low_soc": (0x00DB, 0, 100, "%", "Low battery SOC warning"),
    "grid_charge_start_soc": (0x00E5, 0, 100, "%", "Grid charge start SOC"),
    "grid_charge_current": (0x00E6, 0, 240, "A", "Grid charge current"),
    "generator_charge": (0x00E7, 0, 1, "", "Generator charge enable (0/1)"),
    "grid_charge": (0x00E8, 0, 1, "", "Grid charge enable (0/1)"),
    "energy_pattern": (0x00F3, 0, 1, "", "Energy pattern: 0=Batt First, 1=Load First"),
    "work_mode": (0x00F4, 0, 2, "", "Work mode: 0=Selling, 1=Zero Export Load, 2=Zero Export CT"),
    "max_sell_power": (0x00F5, 0, 30000, "W", "Max sell power limit"),
    "solar_sell": (0x00F7, 0, 1, "", "Solar sell enable (0/1)"),
    "tou_enable": (0x00F8, 0, 1, "", "TOU timer enable (0/1)"),
    "tou_1_start": (0x00FA, 0, 2359, "HHMM", "TOU slot 1 start time (HH*100+MM)"),
    "tou_2_start": (0x00FB, 0, 2359, "HHMM", "TOU slot 2 start time"),
    "tou_3_start": (0x00FC, 0, 2359, "HHMM", "TOU slot 3 start time"),
    "tou_4_start": (0x00FD, 0, 2359, "HHMM", "TOU slot 4 start time"),
    "tou_5_start": (0x00FE, 0, 2359, "HHMM", "TOU slot 5 start time"),
    "tou_6_start": (0x00FF, 0, 2359, "HHMM", "TOU slot 6 start time"),
    "tou_1_power": (0x0100, 0, 30000, "W", "TOU slot 1 power target"),
    "tou_2_power": (0x0101, 0, 30000, "W", "TOU slot 2 power target"),
    "tou_3_power": (0x0102, 0, 30000, "W", "TOU slot 3 power target"),
    "tou_4_power": (0x0103, 0, 30000, "W", "TOU slot 4 power target"),
    "tou_5_power": (0x0104, 0, 30000, "W", "TOU slot 5 power target"),
    "tou_6_power": (0x0105, 0, 30000, "W", "TOU slot 6 power target"),
    "tou_1_battery": (0x010C, 0, 100, "%", "TOU slot 1 target SOC"),
    "tou_2_battery": (0x010D, 0, 100, "%", "TOU slot 2 target SOC"),
    "tou_3_battery": (0x010E, 0, 100, "%", "TOU slot 3 target SOC"),
    "tou_4_battery": (0x010F, 0, 100, "%", "TOU slot 4 target SOC"),
    "tou_5_battery": (0x0110, 0, 100, "%", "TOU slot 5 target SOC"),
    "tou_6_battery": (0x0111, 0, 100, "%", "TOU slot 6 target SOC"),
    "tou_1_grid_charge": (0x0112, 0, 1, "", "TOU slot 1 grid charge (0/1)"),
    "tou_2_grid_charge": (0x0113, 0, 1, "", "TOU slot 2 grid charge (0/1)"),
    "tou_3_grid_charge": (0x0114, 0, 1, "", "TOU slot 3 grid charge (0/1)"),
    "tou_4_grid_charge": (0x0115, 0, 1, "", "TOU slot 4 grid charge (0/1)"),
    "tou_5_grid_charge": (0x0116, 0, 1, "", "TOU slot 5 grid charge (0/1)"),
    "tou_6_grid_charge": (0x0117, 0, 1, "", "TOU slot 6 grid charge (0/1)"),
    "grid_peak_shaving": (0x0118, 0, 1, "", "Grid peak shaving enable (0/1) - WRITE ONLY"),
    "grid_peak_shaving_power": (0x0125, 0, 30000, "W", "Grid peak shaving power limit - WRITE ONLY"),
}

LP3_WRITABLE = {
    "max_charge_current": (0x006C, 0, 240, "A", "Max battery charge current"),
    "max_discharge_current": (0x006D, 0, 240, "A", "Max battery discharge current"),
    "gen_charge_current": (0x007E, 0, 240, "A", "Generator charge current"),
    "gen_charge": (0x007F, 0, 1, "", "Generator charge enable (0/1)"),
    "grid_charge_current": (0x0080, 0, 240, "A", "Grid charge current"),
    "grid_charge": (0x0082, 0, 1, "", "Grid charge enable (0/1)"),
    "work_mode": (0x008E, 0, 2, "", "Work mode: 0=Selling, 1=Zero Export Load, 2=Zero Export CT"),
    "solar_sell": (0x0091, 0, 1, "", "Solar sell enable (0/1)"),
    "tou_config": (0x0092, 0, 255, "", "TOU config bitmask: Bit0=enable, Bits1-6=Mon-Sun"),
    "tou_1_start": (0x0094, 0, 2359, "HHMM", "TOU slot 1 start time"),
    "tou_2_start": (0x0095, 0, 2359, "HHMM", "TOU slot 2 start time"),
    "tou_3_start": (0x0096, 0, 2359, "HHMM", "TOU slot 3 start time"),
    "tou_4_start": (0x0097, 0, 2359, "HHMM", "TOU slot 4 start time"),
    "tou_5_start": (0x0098, 0, 2359, "HHMM", "TOU slot 5 start time"),
    "tou_6_start": (0x0099, 0, 2359, "HHMM", "TOU slot 6 start time"),
    "tou_1_power": (0x009A, 0, 30000, "W", "TOU slot 1 power target"),
    "tou_2_power": (0x009B, 0, 30000, "W", "TOU slot 2 power target"),
    "tou_3_power": (0x009C, 0, 30000, "W", "TOU slot 3 power target"),
    "tou_4_power": (0x009D, 0, 30000, "W", "TOU slot 4 power target"),
    "tou_5_power": (0x009E, 0, 30000, "W", "TOU slot 5 power target"),
    "tou_6_power": (0x009F, 0, 30000, "W", "TOU slot 6 power target"),
    "tou_1_battery": (0x00A6, 0, 100, "%", "TOU slot 1 target SOC"),
    "tou_2_battery": (0x00A7, 0, 100, "%", "TOU slot 2 target SOC"),
    "tou_3_battery": (0x00A8, 0, 100, "%", "TOU slot 3 target SOC"),
    "tou_4_battery": (0x00A9, 0, 100, "%", "TOU slot 4 target SOC"),
    "tou_5_battery": (0x00AA, 0, 100, "%", "TOU slot 5 target SOC"),
    "tou_6_battery": (0x00AB, 0, 100, "%", "TOU slot 6 target SOC"),
    "tou_1_grid_charge": (0x00AC, 0, 1, "", "TOU slot 1 grid charge (0/1)"),
    "tou_2_grid_charge": (0x00AD, 0, 1, "", "TOU slot 2 grid charge (0/1)"),
    "tou_3_grid_charge": (0x00AE, 0, 1, "", "TOU slot 3 grid charge (0/1)"),
    "tou_4_grid_charge": (0x00AF, 0, 1, "", "TOU slot 4 grid charge (0/1)"),
    "tou_5_grid_charge": (0x00B0, 0, 1, "", "TOU slot 5 grid charge (0/1)"),
    "tou_6_grid_charge": (0x00B1, 0, 1, "", "TOU slot 6 grid charge (0/1)"),
}


# Aliases for user-friendly command names
ALIASES = {
    # Common aliases
    "charge_current": "max_charge_current",
    "discharge_current": "max_discharge_current",
    "battery_charge_current": "max_charge_current",
    "battery_discharge_current": "max_discharge_current",
    "grid_charge_enable": "grid_charge",
    "gen_charge_enable": "generator_charge",
    "sell_mode": "work_mode",
    "export_limit": "max_sell_power",
    "zero_export": "zero_export_power",
    "peak_shaving": "grid_peak_shaving",
    "peak_shaving_power": "grid_peak_shaving_power",
    
    # LP3 specific
    "gen_charge_current": "gen_charge_current",
    "gen_charge": "gen_charge",
}


def validate_tou_time(value: int) -> bool:
    """Validate TOU time format HHMM."""
    if value < 0 or value > 2359:
        return False
    hours = value // 100
    minutes = value % 100
    return 0 <= hours <= 23 and 0 <= minutes <= 59


def validate_tou_config(value: int) -> bool:
    """Validate LP3 TOU config bitmask."""
    return 0 <= value <= 255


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

    def read_holding_registers(self, address: int, count: int) -> Optional[list]:
        try:
            result = self.client.read_holding_registers(address=address, count=count, slave=self.unit_id)
            if result.isError():
                return None
            return result.registers
        except Exception:
            return None

    def write_register(self, address: int, value: int) -> bool:
        try:
            result = self.client.write_register(address=address, value=value, slave=self.unit_id)
            if result.isError():
                return False
            return True
        except Exception:
            return False


def print_usage(writable: Dict):
    print("\nAvailable writable registers:")
    print("=" * 80)
    for name, (addr, min_v, max_v, unit, desc) in sorted(writable.items()):
        range_str = f"{min_v}..{max_v}"
        if unit:
            range_str += f" {unit}"
        print(f"  {name:<30} (0x{addr:04X})  Range: {range_str:<15}  {desc}")
    print()


def main():
    parser = argparse.ArgumentParser(
        description="Deye Modbus Setting Writer",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python write_setting.py 192.168.1.100 max_charge_current 60
  python write_setting.py 192.168.1.100 work_mode 2 --model lp3
  python write_setting.py 192.168.1.100 tou_1_start 2330 --model lp1
  python write_setting.py 192.168.1.100 grid_charge 1
  python write_setting.py 192.168.1.100 --list --model lp1
        """
    )
    parser.add_argument("host", nargs="?", help="Inverter/Logger IP address")
    parser.add_argument("register", nargs="?", help="Register name to write")
    parser.add_argument("value", nargs="?", type=int, help="Value to write")
    parser.add_argument("port", nargs="?", type=int, default=8899, help="Modbus TCP port (default: 8899)")
    parser.add_argument("unit_id", nargs="?", type=int, default=1, help="Modbus unit ID (default: 1)")
    parser.add_argument("--model", choices=["lp1", "lp3"], default="lp1", help="Inverter model (default: lp1)")
    parser.add_argument("--list", action="store_true", help="List all writable registers and exit")
    parser.add_argument("--verify", action="store_true", default=True, help="Verify write by reading back (default: True)")
    parser.add_argument("--no-verify", dest="verify", action="store_false", help="Skip read-back verification")
    
    args = parser.parse_args()

    # Select register map
    writable = LP3_WRITABLE if args.model == "lp3" else LP1_WRITABLE

    if args.list:
        print(f"\nDeye {args.model.upper()} Writable Registers (WriteGuard Whitelist)")
        print_usage(writable)
        return

    if not args.host or not args.register or args.value is None:
        parser.print_help()
        print_usage(writable)
        sys.exit(1)

    # Resolve alias
    reg_name = ALIASES.get(args.register, args.register)

    if reg_name not in writable:
        print(f"[ERROR] Unknown register: '{args.register}' (resolved to '{reg_name}')")
        print(f"Use --list to see available registers for {args.model.upper()}")
        sys.exit(1)

    addr, min_val, max_val, unit, desc = writable[reg_name]
    value = args.value

    # Special validation
    if reg_name.startswith("tou_") and reg_name.endswith("_start"):
        if not validate_tou_time(value):
            print(f"[ERROR] Invalid TOU time: {value}. Format: HHMM (0-2359), minutes 0-59")
            sys.exit(1)
    elif reg_name == "tou_config" and args.model == "lp3":
        if not validate_tou_config(value):
            print(f"[ERROR] Invalid TOU config: {value}. Range: 0-255 (bitmask)")
            sys.exit(1)
    elif not (min_val <= value <= max_val):
        print(f"[ERROR] Value {value} out of range [{min_val}..{max_val}]")
        sys.exit(1)

    # Safety warnings
    if args.model == "lp1" and addr == 0x0050:
        print("[ERROR] Register 0x0050 (80) triggers Deep Standby - BLOCKED!")
        sys.exit(1)
    if args.model == "lp3" and addr <= 50:
        print("[ERROR] Registers 0-50 are system registers on LP3 - BLOCKED!")
        sys.exit(1)

    print(f"\nWriting {reg_name} (0x{addr:04X}) = {value} {unit}")
    print(f"Description: {desc}")
    print(f"Target: {args.host}:{args.port}, Unit ID: {args.unit_id}")

    client = DeyeModbusClient(args.host, args.port, args.unit_id)
    
    if not client.connect():
        print(f"[ERROR] Failed to connect to {args.host}:{args.port}")
        sys.exit(1)

    try:
        # Write
        print("[WRITE] Sending FC 0x06...")
        if not client.write_register(addr, value):
            print("[ERROR] Write failed (Modbus exception or timeout)")
            sys.exit(1)
        
        print("[WRITE] Command sent successfully")

        # Verify
        if args.verify:
            print("[VERIFY] Reading back register...")
            import time
            time.sleep(0.1)  # Brief delay for inverter to process
            
            regs = client.read_holding_registers(addr, 1)
            if regs is not None and len(regs) > 0:
                readback = regs[0]
                if readback == value:
                    print(f"[VERIFY] SUCCESS: Register reads back {readback}")
                else:
                    print(f"[VERIFY] MISMATCH: Register reads {readback}, expected {value}")
                    sys.exit(1)
            else:
                print("[VERIFY] WARNING: Could not read back for verification")
        else:
            print("[VERIFY] Skipped (--no-verify)")

        print("\n[DONE] Write completed successfully")

    except KeyboardInterrupt:
        print("\n[INTERRUPTED]")
        sys.exit(130)
    except Exception as e:
        print(f"[ERROR] {e}")
        sys.exit(1)
    finally:
        client.close()


if __name__ == "__main__":
    main()