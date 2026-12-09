#!/usr/bin/env python3
"""
Deye/Sunsynk Modbus Setting Writer
Usage: python write_setting.py <host> <register_name> <value> [port] [unit_id]

Writable registers (from WriteGuard whitelist):
  zero_export_power        (0x00CE)  0..1000 W
  max_charge_current       (0x00D2)  0..240 A
  max_discharge_current    (0x00D3)  0..240 A
  shutdown_soc             (0x00D9)  0..100 %
  restart_soc              (0x00DA)  0..100 %
  low_soc                  (0x00DB)  0..100 %
  grid_charge_start_soc    (0x00E5)  0..100 %
  grid_charge_current      (0x00E6)  0..240 A
  generator_charge         (0x00E7)  0/1
  grid_charge              (0x00E8)  0/1
  energy_pattern           (0x00F3)  0/1
  work_mode                (0x00F4)  0/1/2
  max_sell_power           (0x00F5)  0..30000 W
  time_of_use_enable       (0x00F8)  0/1
  grid_peak_shaving        (0x0118)  0/1
  grid_peak_shaving_power  (0x0125)  0..30000 W
"""

import sys
from pymodbus.client import ModbusTcpClient

WRITABLE_REGISTERS = {
    "zero_export_power": (0x00CE, 0, 1000),
    "max_charge_current": (0x00D2, 0, 240),
    "max_discharge_current": (0x00D3, 0, 240),
    "shutdown_soc": (0x00D9, 0, 100),
    "restart_soc": (0x00DA, 0, 100),
    "low_soc": (0x00DB, 0, 100),
    "grid_charge_start_soc": (0x00E5, 0, 100),
    "grid_charge_current": (0x00E6, 0, 240),
    "generator_charge": (0x00E7, 0, 1),
    "grid_charge": (0x00E8, 0, 1),
    "energy_pattern": (0x00F3, 0, 1),
    "work_mode": (0x00F4, 0, 2),
    "max_sell_power": (0x00F5, 0, 30000),
    "time_of_use_enable": (0x00F8, 0, 1),
    "grid_peak_shaving": (0x0118, 0, 1),
    "grid_peak_shaving_power": (0x0125, 0, 30000),
}

def main():
    if len(sys.argv) < 4:
        print(__doc__)
        sys.exit(1)
    
    host = sys.argv[1]
    reg_name = sys.argv[2]
    value = int(sys.argv[3])
    port = int(sys.argv[4]) if len(sys.argv) > 4 else 8899
    unit_id = int(sys.argv[5]) if len(sys.argv) > 5 else 1
    
    if reg_name not in WRITABLE_REGISTERS:
        print(f"Error: Unknown register '{reg_name}'")
        print("Available:", ", ".join(WRITABLE_REGISTERS.keys()))
        sys.exit(1)
    
    addr, min_val, max_val = WRITABLE_REGISTERS[reg_name]
    if not (min_val <= value <= max_val):
        print(f"Error: Value {value} out of range [{min_val}..{max_val}]")
        sys.exit(1)
    
    client = ModbusTcpClient(host, port=port, timeout=5)
    if not client.connect():
        print(f"Failed to connect to {host}:{port}")
        sys.exit(1)
    
    try:
        result = client.write_register(address=addr, value=value, slave=unit_id)
        if result.isError():
            print(f"Write failed: {result}")
            sys.exit(1)
        print(f"Successfully wrote {reg_name} (0x{addr:04X}) = {value}")
        
        # Verify by reading back
        read_result = client.read_holding_registers(address=addr, count=1, slave=unit_id)
        if not read_result.isError():
            print(f"Verified: register value = {read_result.registers[0]}")
    
    finally:
        client.close()

if __name__ == "__main__":
    main()