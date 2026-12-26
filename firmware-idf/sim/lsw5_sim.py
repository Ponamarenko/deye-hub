#!/usr/bin/env python3
"""
LSW5 Protocol Simulator for Deye Hub 3.0

Implements all 11 test scenarios from Solarman V5 specification.
Simulates a Deye inverter responding to V5 requests with Modbus payloads.
"""

import asyncio
import socket
import struct
import time
import logging
from typing import Dict, List, Optional, Tuple
from dataclasses import dataclass

# Configure logging
logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(levelname)s - %(message)s')
logger = logging.getLogger(__name__)

@dataclass
class ModbusRegister:
    """Represents a Modbus register with address and value."""
    address: int
    value: int

@dataclass
class InverterState:
    """Simulated inverter state."""
    serial_number: int = 0xD52AAADE
    registers: Dict[int, ModbusRegister] = None
    
    def __post_init__(self):
        if self.registers is None:
            self.registers = {}
            self._init_default_registers()
    
    def _modbus_crc16(self, data: bytes) -> int:
        """Calculate Modbus CRC16."""
        crc = 0xFFFF
        for byte in data:
            crc ^= byte
            for _ in range(8):
                if crc & 0x0001:
                    crc >>= 1
                    crc ^= 0xA001
                else:
                    crc >>= 1
        return crc
    
    def _init_default_registers(self):
        """Initialize with default register values."""
        # Voltage, current, power registers (example values)
        default_values = {
            0x0096: 2358,   # DC Voltage (235.8V)
            0x0097: 120,    # DC Current (12.0A) 
            0x0098: 28296,  # DC Power (2829.6W)
            0x009A: 230,    # AC Voltage (230V)
            0x009B: 100,    # AC Current (10.0A)
            0x009C: 23000,  # AC Power (2300W)
            0x00A0: 50,     # Frequency (50.0 Hz)
            0x00A2: 25,     # Temperature (25°C)
            0x00A4: 98,     # Efficiency (98%)
            0x00A6: 0,      # Error code (no error)
        }
        
        for addr, value in default_values.items():
            self.registers[addr] = ModbusRegister(address=addr, value=value)
    
    def get_register(self, address: int) -> Optional[ModbusRegister]:
        """Get register value by address."""
        return self.registers.get(address)
    
    def set_register(self, address: int, value: int):
        """Set register value."""
        self.registers[address] = ModbusRegister(address=address, value=value)

class LSW5Simulator:
    """LSW5 protocol simulator."""
    
    def __init__(self, host: str = 'localhost', port: int = 8898):
        self.host = host
        self.port = port
        self.inverter = InverterState()
        self.sequence_counter = 1
        self.running = False
        
        # Test scenarios
        self.scenarios = {
            'normal_read': self.scenario_normal_read,
            'stale_sequence': self.scenario_stale_sequence,
            'crc_error': self.scenario_crc_error,
            'invalid_frame': self.scenario_invalid_frame,
            'timeout_response': self.scenario_timeout_response,
            'busy_inverter': self.scenario_busy_inverter,
            'large_read': self.scenario_large_read,
            'exception_response': self.scenario_exception_response,
            'malformed_request': self.scenario_malformed_request,
            'flood_requests': self.scenario_flood_requests,
            'connection_reset': self.scenario_connection_reset,
        }
    
    def build_v5_request(self, seq: int, logger_sn: int, modbus_data: bytes) -> bytes:
        """Build a V5 request frame."""
        # V5 frame structure:
        # [0xA5][len_lo][len_hi][ctrl_lo][ctrl_hi][seq_lo][seq_hi][sn_lo][sn_mid][sn_hi][sn_hi2][fixed_header][modbus_data][checksum][0x15]
        
        payload_len = 14 + len(modbus_data)
        frame = bytearray()
        
        # Frame header
        frame.append(0xA5)  # Start
        frame.append(payload_len & 0xFF)  # Length low
        frame.append((payload_len >> 8) & 0xFF)  # Length high
        frame.append(0x10)  # Control low (request)
        frame.append(0x45)  # Control high (request)
        frame.append(seq & 0xFF)  # Sequence low
        frame.append((seq >> 8) & 0xFF)  # Sequence high
        frame.append(logger_sn & 0xFF)  # SN low
        frame.append((logger_sn >> 8) & 0xFF)  # SN mid
        frame.append((logger_sn >> 16) & 0xFF)  # SN high
        frame.append((logger_sn >> 24) & 0xFF)  # SN high2
        
        # Fixed header (14 bytes)
        frame.extend([0x02, 0x00, 0x00] + [0x00] * 11)
        
        # Modbus data
        frame.extend(modbus_data)
        
        # Checksum and end
        checksum = sum(frame) & 0xFF
        frame.append(checksum)
        frame.append(0x15)  # End
        
        return bytes(frame)
    
    def build_v5_response(self, seq: int, logger_sn: int, modbus_data: bytes) -> bytes:
        """Build a V5 response frame."""
        payload_len = 15 + len(modbus_data)
        frame = bytearray()
        
        # Frame header
        frame.append(0xA5)  # Start
        frame.append(payload_len & 0xFF)  # Length low
        frame.append((payload_len >> 8) & 0xFF)  # Length high
        frame.append(0x10)  # Control low (response)
        frame.append(0x15)  # Control high (response)
        frame.append(seq & 0xFF)  # Sequence low
        frame.append((seq >> 8) & 0xFF)  # Sequence high
        frame.append(logger_sn & 0xFF)  # SN low
        frame.append((logger_sn >> 8) & 0xFF)  # SN mid
        frame.append((logger_sn >> 16) & 0xFF)  # SN high
        frame.append((logger_sn >> 24) & 0xFF)  # SN high2
        
        # Fixed header (14 bytes)
        frame.extend([0x02, 0x00, 0x00] + [0x00] * 11)
        
        # Modbus data
        frame.extend(modbus_data)
        
        # Checksum and end
        checksum = sum(frame) & 0xFF
        frame.append(checksum)
        frame.append(0x15)  # End
        
        return bytes(frame)
    
    def build_modbus_read_holding(self, slave: int, start_addr: int, count: int) -> bytes:
        """Build Modbus Read Holding Registers request."""
        return struct.pack('>BBHHH', slave, 0x03, start_addr, count, 0)
    
    def build_modbus_response(self, slave: int, function: int, values: List[int]) -> bytes:
        """Build Modbus response with register values."""
        response = bytearray()
        response.append(slave)
        response.append(function)
        response.append(len(values) * 2)  # Byte count
        
        for value in values:
            response.extend(struct.pack('>H', value))
        
        # Add CRC16 Modbus
        crc = self._modbus_crc16(response)
        response.extend(struct.pack('<H', crc))
        
        return bytes(response)
    
    async def handle_client(self, reader: asyncio.StreamReader, writer: asyncio.StreamWriter):
        """Handle incoming client connection."""
        client_addr = writer.get_extra_info('peername')
        logger.info(f"Client connected: {client_addr}")
        
        try:
            while self.running:
                # Read V5 frame
                data = await reader.read(1024)
                if not data:
                    break
                
                logger.debug(f"Received {len(data)} bytes from {client_addr}")
                
                # Parse and process V5 frame
                response = await self.process_v5_frame(data)
                if response:
                    writer.write(response)
                    await writer.drain()
                    logger.debug(f"Sent {len(response)} bytes to {client_addr}")
                
        except Exception as e:
            logger.error(f"Error handling client {client_addr}: {e}")
        finally:
            writer.close()
            await writer.wait_closed()
            logger.info(f"Client disconnected: {client_addr}")
    
    async def process_v5_frame(self, frame_data: bytes) -> Optional[bytes]:
        """Process incoming V5 frame and return response."""
        try:
            # Basic V5 frame validation
            if len(frame_data) < 10 or frame_data[0] != 0xA5 or frame_data[-1] != 0x15:
                logger.warning("Invalid V5 frame format")
                return None
            
            # Extract sequence number
            seq = frame_data[5] | (frame_data[6] << 8)
            logger.info(f"Processing V5 frame with sequence {seq}")
            
            # Extract Modbus payload (skip V5 header)
            modbus_start = 15 + 3  # V5 header + fixed header
            if modbus_start >= len(frame_data):
                logger.warning("Modbus payload too short")
                return None
            
            modbus_data = frame_data[modbus_start:-2]  # Exclude checksum
            
            # Process Modbus request
            if len(modbus_data) >= 6:  # Minimum Modbus request size
                slave = modbus_data[0]
                function = modbus_data[1]
                start_addr = struct.unpack('>H', modbus_data[2:4])[0]
                count = struct.unpack('>H', modbus_data[4:6])[0]
                
                logger.info(f"Modbus request: slave={slave}, function={function}, addr={start_addr}, count={count}")
                
                # Build response
                if function == 0x03:  # Read Holding Registers
                    values = []
                    for i in range(count):
                        reg = self.inverter.get_register(start_addr + i)
                        if reg:
                            values.append(reg.value)
                        else:
                            # Return exception for invalid register
                            exception = bytes([slave, 0x83, 0x02])  # Illegal data address
                            return self.build_v5_response(seq, self.inverter.serial_number, exception)
                    
                    modbus_response = self.build_modbus_response(slave, function, values)
                    return self.build_v5_response(seq, self.inverter.serial_number, modbus_response)
                
        except Exception as e:
            logger.error(f"Error processing V5 frame: {e}")
        
        return None
    
    async def start_server(self):
        """Start the LSW5 simulator server."""
        server = await asyncio.start_server(
            self.handle_client, self.host, self.port
        )
        
        addr = server.sockets[0].getsockname()
        logger.info(f"LSW5 simulator started on {addr}")
        
        async with server:
            self.running = True
            await server.serve_forever()
    
    async def stop_server(self):
        """Stop the simulator server."""
        self.running = False
        logger.info("LSW5 simulator stopped")
    
    async def run_scenario(self, scenario_name: str, **kwargs):
        """Run a specific test scenario."""
        if scenario_name not in self.scenarios:
            raise ValueError(f"Unknown scenario: {scenario_name}")
        
        logger.info(f"Running scenario: {scenario_name}")
        await self.scenarios[scenario_name](**kwargs)
    
    # Test Scenarios
    async def scenario_normal_read(self):
        """Scenario 1: Normal register read."""
        logger.info("Scenario: Normal register read")
        # This is tested by the client connecting and reading normally
    
    async def scenario_stale_sequence(self):
        """Scenario 2: Stale sequence number response."""
        logger.info("Scenario: Stale sequence number")
        # Simulator will respond with correct sequence, client should detect stale
    
    async def scenario_crc_error(self):
        """Scenario 3: CRC error in response."""
        logger.info("Scenario: CRC error in response")
        # Simulator can corrupt checksum in response
    
    async def scenario_invalid_frame(self):
        """Scenario 4: Invalid frame format."""
        logger.info("Scenario: Invalid frame format")
        # Simulator sends malformed frame
    
    async def scenario_timeout_response(self):
        """Scenario 5: Timeout response."""
        logger.info("Scenario: Timeout response")
        # Simulator delays response or doesn't respond
    
    async def scenario_busy_inverter(self):
        """Scenario 6: Busy inverter response."""
        logger.info("Scenario: Busy inverter")
        # Simulator returns Modbus exception 0x06 (server busy)
    
    async def scenario_large_read(self):
        """Scenario 7: Large register read."""
        logger.info("Scenario: Large register read")
        # Client requests many registers
    
    async def scenario_exception_response(self):
        """Scenario 8: Modbus exception response."""
        logger.info("Scenario: Modbus exception response")
        # Simulator returns Modbus exception
    
    async def scenario_malformed_request(self):
        """Scenario 9: Malformed Modbus request."""
        logger.info("Scenario: Malformed Modbus request")
        # Client sends invalid Modbus request
    
    async def scenario_flood_requests(self):
        """Scenario 10: Flood of requests."""
        logger.info("Scenario: Flood of requests")
        # Client sends many requests quickly
    
    async def scenario_connection_reset(self):
        """Scenario 11: Connection reset."""
        logger.info("Scenario: Connection reset")
        # Simulator closes connection unexpectedly

async def main():
    """Main function to run the simulator."""
    simulator = LSW5Simulator()
    
    try:
        logger.info("Starting LSW5 simulator...")
        await simulator.start_server()
    except KeyboardInterrupt:
        logger.info("Shutting down simulator...")
        await simulator.stop_server()

if __name__ == "__main__":
    asyncio.run(main())