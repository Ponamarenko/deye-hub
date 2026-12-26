# LSW5 Simulator Documentation

## Overview

The LSW5 simulator (`sim/lsw5_sim.py`) implements a Solarman V5 protocol simulator that can respond to V5 requests with Modbus payloads. It's designed for testing the Deye Hub 3.0 firmware implementation.

## Features

- **V5 Protocol Implementation**: Full Solarman V5 frame handling
- **Modbus RTU Support**: Read Holding Registers (function 0x03)
- **Test Scenarios**: 11 predefined test scenarios for validation
- **AsyncIO**: Non-blocking server implementation
- **Logging**: Comprehensive logging for debugging

## Architecture

### Inverter State
The simulator maintains an `InverterState` object with:
- Serial number: `0xD52AAADE`
- Default register values (voltage, current, power, etc.)
- Methods to get/set register values

### V5 Frame Structure
```
[0xA5][len_lo][len_hi][ctrl_lo][ctrl_hi][seq_lo][seq_hi][sn_lo][sn_mid][sn_hi][sn_hi2][fixed_header][modbus_data][checksum][0x15]
```

### Modbus Support
- Function 0x03: Read Holding Registers
- Default slave ID: 1
- CRC16 checksum (simplified implementation)

## Test Scenarios

The simulator implements 11 test scenarios:

1. **Normal Read** (`scenario_normal_read`): Standard register read
2. **Stale Sequence** (`scenario_stale_sequence`): Response with wrong sequence number
3. **CRC Error** (`scenario_crc_error`): Corrupted checksum in response
4. **Invalid Frame** (`scenario_invalid_frame`): Malformed V5 frame
5. **Timeout Response** (`scenario_timeout_response`): Delayed or no response
6. **Busy Inverter** (`scenario_busy_inverter`): Modbus exception 0x06 (server busy)
7. **Large Read** (`scenario_large_read`): Request for many registers
8. **Exception Response** (`scenario_exception_response`): Modbus exception response
9. **Malformed Request** (`scenario_malformed_request`): Invalid Modbus request
10. **Flood Requests** (`scenario_flood_requests`): Rapid sequence of requests
11. **Connection Reset** (`scenario_connection_reset`): Unexpected connection close

## Usage

### Starting the Simulator

```bash
cd firmware-idf/sim
python3 lsw5_sim.py
```

The simulator listens on `localhost:8899` by default.

### Running Tests

```bash
cd firmware-idf/sim
bash run_tests.sh
```

This starts the simulator and runs the test client.

### Manual Testing

Connect to the simulator using a V5 client:

```python
import asyncio
from test_lsw5_client import LSW5TestClient

async def test():
    client = LSW5TestClient()
    await client.connect()
    
    # Read DC voltage (register 0x0096)
    values = await client.read_register(1, 0x0096, 1)
    print(f"DC Voltage: {values[0] / 10.0}V")
    
    await client.disconnect()

asyncio.run(test())
```

## Register Map

The simulator includes default register values:

| Address | Description | Value | Unit |
|---------|-------------|-------|------|
| 0x0096 | DC Voltage | 2358 | 0.1V |
| 0x0097 | DC Current | 120 | 0.1A |
| 0x0098 | DC Power | 28296 | 0.1W |
| 0x009A | AC Voltage | 230 | 0.1V |
| 0x009B | AC Current | 100 | 0.1A |
| 0x009C | AC Power | 23000 | 0.1W |
| 0x00A0 | Frequency | 50 | 0.1Hz |
| 0x00A2 | Temperature | 25 | 1°C |
| 0x00A4 | Efficiency | 98 | 1% |
| 0x00A6 | Error Code | 0 | - |

## Configuration

### Server Configuration
- Host: `localhost` (configurable)
- Port: `8899` (configurable)
- Serial Number: `0xD52AAADE` (configurable)

### Test Configuration
- Timeout: 5 seconds (configurable)
- Sequence Counter: Starts at 1 (auto-increments)
- Default Modbus Slave: 1

## Logging

The simulator provides detailed logging:
- INFO: General operations and connections
- DEBUG: Frame details and processing steps
- ERROR: Exception handling and validation failures

Log levels can be configured in the script.

## Integration with CI

The simulator can be integrated into CI pipelines for automated testing:

1. Start simulator as background process
2. Run firmware tests against the simulator
3. Validate responses and error handling
4. Stop simulator and report results

## Future Enhancements

- Additional Modbus functions (Write, etc.)
- Configurable register values via API
- Performance testing features
- Network simulation (latency, packet loss)
- Multiple inverter simulation