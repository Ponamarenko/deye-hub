#!/usr/bin/env python3
"""
Test client for LSW5 simulator.

Connects to the simulator and tests various scenarios.
"""

import asyncio
import struct
import logging
from typing import List, Optional

logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(levelname)s - %(message)s')
logger = logging.getLogger(__name__)

class LSW5TestClient:
    """Test client for LSW5 simulator."""
    
    def __init__(self, host: str = 'localhost', port: int = 8899):
        self.host = host
        self.port = port
        self.reader = None
        self.writer = None
        self.next_seq = 1
    
    async def connect(self):
        """Connect to the simulator."""
        self.reader, self.writer = await asyncio.open_connection(self.host, self.port)
        logger.info(f"Connected to {self.host}:{self.port}")
    
    async def disconnect(self):
        """Disconnect from the simulator."""
        if self.writer:
            self.writer.close()
            await self.writer.wait_closed()
            logger.info("Disconnected from simulator")
    
    def build_v5_request(self, modbus_data: bytes) -> bytes:
        """Build a V5 request frame."""
        payload_len = 15 + len(modbus_data)
        frame = bytearray()
        
        # Frame header
        frame.append(0xA5)  # Start
        frame.append(payload_len & 0xFF)  # Length low
        frame.append((payload_len >> 8) & 0xFF)  # Length high
        frame.append(0x10)  # Control low (request)
        frame.append(0x45)  # Control high (request)
        frame.append(self.next_seq & 0xFF)  # Sequence low
        frame.append((self.next_seq >> 8) & 0xFF)  # Sequence high
        frame.append(0xDE)  # SN low
        frame.append(0xAA)  # SN mid
        frame.append(0x2A)  # SN high
        frame.append(0xD5)  # SN high2
        
        # Fixed header (15 bytes)
        frame.extend([0x02, 0x00, 0x00] + [0x00] * 12)
        
        # Modbus data
        frame.extend(modbus_data)
        
        # Checksum and end
        checksum = sum(frame) & 0xFF
        frame.append(checksum)
        frame.append(0x15)  # End
        
        # Increment sequence for next request
        self.next_seq += 1
        
        return bytes(frame)
    
    def build_modbus_read_holding(self, slave: int, start_addr: int, count: int) -> bytes:
        """Build Modbus Read Holding Registers request."""
        return struct.pack('>BBHHH', slave, 0x03, start_addr, count, 0)
    
    async def send_request(self, modbus_data: bytes, timeout: float = 5.0) -> Optional[bytes]:
        """Send a V5 request and return response."""
        request = self.build_v5_request(modbus_data)
        logger.debug(f"Sending request: {request.hex()}")
        
        self.writer.write(request)
        await self.writer.drain()
        
        # Set timeout
        self.reader.feed_eof()  # This is a workaround for timeout
        try:
            response = await asyncio.wait_for(self.reader.read(1024), timeout=timeout)
            logger.debug(f"Received response: {response.hex()}")
            return response
        except asyncio.TimeoutError:
            logger.warning("Request timed out")
            return None
    
    async def read_register(self, slave: int, address: int, count: int = 1) -> Optional[List[int]]:
        """Read registers from the simulator."""
        modbus_request = self.build_modbus_read_holding(slave, address, count)
        response = await self.send_request(modbus_request)
        
        if not response:
            return None
        
        # Parse V5 response to get Modbus payload
        if len(response) < 25:  # Minimum V5 response size
            logger.warning("Response too short")
            return None
        
        # Extract Modbus payload (skip V5 header)
        modbus_start = 15 + 3
        if modbus_start >= len(response):
            logger.warning("Modbus payload too short")
            return None
        
        modbus_data = response[modbus_start:-2]  # Exclude checksum
        
        # Parse Modbus response
        if len(modbus_data) < 3:
            logger.warning("Modbus response too short")
            return None
        
        slave_resp = modbus_data[0]
        function = modbus_data[1]
        byte_count = modbus_data[2]
        
        if function == 0x83:  # Exception
            exception_code = modbus_data[3]
            logger.error(f"Modbus exception: code {exception_code}")
            return None
        
        if byte_count != count * 2:
            logger.error(f"Invalid byte count: expected {count * 2}, got {byte_count}")
            return None
        
        # Extract register values
        values = []
        for i in range(count):
            start = 3 + i * 2
            if start + 1 >= len(modbus_data):
                break
            value = struct.unpack('>H', modbus_data[start:start+2])[0]
            values.append(value)
        
        return values

async def test_normal_read():
    """Test normal register reading."""
    logger.info("=== Test: Normal Register Read ===")
    
    client = LSW5TestClient()
    await client.connect()
    
    try:
        # Read DC voltage register (0x0096)
        values = await client.read_register(1, 0x0096, 1)
        if values:
            logger.info(f"DC Voltage: {values[0] / 10.0}V")
        else:
            logger.error("Failed to read DC Voltage")
        
        # Read multiple registers
        values = await client.read_register(1, 0x0096, 3)
        if values:
            logger.info(f"Registers 0x0096-0x0098: {values}")
        else:
            logger.error("Failed to read multiple registers")
            
    finally:
        await client.disconnect()

async def test_stale_sequence():
    """Test stale sequence handling."""
    logger.info("=== Test: Stale Sequence ===")
    
    client = LSW5TestClient()
    await client.connect()
    
    try:
        # Send request with sequence 1
        modbus_request = client.build_modbus_read_holding(1, 0x0096, 1)
        request1 = client.build_v5_request(modbus_request)
        
        # Send request with sequence 2 (should be stale)
        modbus_request = client.build_modbus_read_holding(1, 0x0097, 1)
        request2 = client.build_v5_request(modbus_request)
        
        # Send both quickly
        client.writer.write(request1)
        client.writer.write(request2)
        await client.writer.drain()
        
        # Read responses
        response1 = await client.reader.read(1024)
        response2 = await client.reader.read(1024)
        
        logger.info(f"Response 1: {response1.hex() if response1 else 'None'}")
        logger.info(f"Response 2: {response2.hex() if response2 else 'None'}")
        
    finally:
        await client.disconnect()

async def main():
    """Run all tests."""
    logger.info("Starting LSW5 simulator tests...")
    
    # Test normal read
    await test_normal_read()
    
    # Test stale sequence
    await test_stale_sequence()
    
    logger.info("All tests completed")

if __name__ == "__main__":
    asyncio.run(main())