# Deye Hub 3.0 Pinout and Hardware Configuration

## Overview

This document describes the pinout and hardware configuration for Deye Hub 3.0 firmware running on ESP32-S3 SuperMini.

## Hardware Specifications

- **MCU**: ESP32-S3 (RISC-V dual-core)
- **Flash**: 4MB (configurable)
- **PSRAM**: Not implemented yet (decision pending)
- **WiFi**: 802.11 b/g/n
- **Interfaces**: 
  - UART0 (GPIO 43, 44) - Debug console
  - UART1 (GPIO 17, 18) - RS485 for Modbus
  - GPIO 2 - Status LED
  - GPIO 34 - Boot button

## Pinout Diagram

```
ESP32-S3 SuperMini Pinout:

Top View:
┌─────────────────────────────────────┐
│        ESP32-S3 SuperMini           │
│                                     │
│  1 ┌─┐ 2 ┌─┐ 3 ┌─┐ 4 ┌─┐ 5 ┌─┐ 6 ┌─┐ │
│    │ │   │ │   │ │   │ │   │ │   │ │ │
│    │ │   │ │   │ │   │ │   │ │   │ │ │
│    │ │   │ │   │ │   │ │   │ │   │ │ │
│  7 ┌─┘ 8 ┌─┘ 9 ┌─┘ 10┌─┘ 11┌─┘ 12┌─┘ │
│    │     │     │     │     │     │     │
│    │     │     │     │     │     │     │
│    │     │     │     │     │     │     │
│ 13 ┌─┐ 14┌─┐ 15┌─┐ 16┌─┐ 17┌─┐ 18┌─┐ │
│    │ │   │ │   │ │   │ │   │ │   │ │ │
│    │ │   │ │   │ │   │ │   │ │   │ │ │
│    │ │   │ │   │ │   │ │   │ │   │ │ │
│ 19 ┌─┘ 20┌─┘ 21┌─┘ 22┌─┘ 23┌─┘ 24┌─┘ │
│    │     │     │     │     │     │     │
│    │     │     │     │     │     │     │
│    │     │     │     │     │     │     │
│ 25 ┌─┐ 26┌─┐ 27┌─┐ 28┌─┐ 29┌─┐ 30┌─┐ │
│    │ │   │ │   │ │   │ │   │ │   │ │ │
└─────────────────────────────────────┘
```

## Pin Assignment

### UART Interfaces

| Function | GPIO | Description |
|----------|------|-------------|
| UART0 TX | GPIO 43 | Debug console output |
| UART0 RX | GPIO 44 | Debug console input |
| UART1 TX | GPIO 17 | RS485 output (Modbus) |
| UART1 RX | GPIO 18 | RS485 input (Modbus) |

### Control Pins

| Function | GPIO | Description |
|----------|------|-------------|
| Status LED | GPIO 2 | System status indicator |
| Boot Button | GPIO 34 | Boot mode selection |

### Power Pins

| Pin | Description |
|-----|-------------|
| 3V3 | 3.3V power supply |
| GND | Ground |
| 5V | 5V power supply (optional) |

## UART Configuration

### UART0 (Debug Console)
- **Baud Rate**: 115200
- **Data Bits**: 8
- **Stop Bits**: 1
- **Parity**: None
- **Flow Control**: None
- **Purpose**: Debug output and system console

### UART1 (RS485 Modbus)
- **Baud Rate**: 9600 (configurable)
- **Data Bits**: 8
- **Stop Bits**: 1
- **Parity**: None
- **Flow Control**: None
- **Purpose**: Modbus RTU communication with inverter
- **Direction Control**: GPIO 35 (half-duplex)

## LED Status Indicators

| LED | GPIO | Status | Description |
|-----|------|--------|-------------|
| Status LED | GPIO 2 | OFF | System powered off |
| Status LED | GPIO 2 | Solid Green | System running normally |
| Status LED | GPIO 2 | Blinking Green | System starting up |
| Status LED | GPIO 2 | Solid Red | Error condition |
| Status LED | GPIO 2 | Blinking Red | Critical error |

## Boot Button

| Button State | Function |
|--------------|----------|
| Pressed during boot | Enter bootloader mode |
| Not pressed during boot | Normal boot |

## Hardware Setup

### Basic Connection

1. **Power Connection**:
   - Connect 3.3V or 5V power supply to VCC
   - Connect GND to ground
   - Ensure proper voltage regulation

2. **RS485 Connection**:
   - Connect UART1 TX (GPIO 17) to RS485 A+ line
   - Connect UART1 RX (GPIO 18) to RS485 B- line
   - Connect GPIO 35 to RS485 DE/RE pins for direction control
   - Ensure proper termination resistors (120Ω)

3. **Debug Connection**:
   - Connect UART0 TX (GPIO 43) to USB-to-serial adapter
   - Connect UART0 RX (GPIO 44) to USB-to-serial adapter
   - Use 115200 baud for debugging

### Inverter Connection

```
Deye Inverter <--> Deye Hub 3.0
---------------------------------
A+  <--> GPIO 17 (UART1 TX)
B-  <--> GPIO 18 (UART1 RX)
GND <--> GND
```

## Configuration

### SDK Configuration

Edit `sdkconfig` to configure hardware settings:

```ini
# UART Configuration
CONFIG_ESP_CONSOLE_UART_NUM=0
CONFIG_ESP_CONSOLE_UART_BAUDRATE=115200

# RS485 Configuration
CONFIG_DEYE_RS485_UART_NUM=1
CONFIG_DEYE_RS485_BAUD_RATE=9600
CONFIG_DEYE_RS485_TX_GPIO=17
CONFIG_DEYE_RS485_RX_GPIO=18
CONFIG_DEYE_RS485_DIR_GPIO=35

# LED Configuration
CONFIG_DEYE_LED_GPIO=2
CONFIG_DEYE_LED_ACTIVE_LEVEL=0

# Boot Button
CONFIG_BOOT_BUTTON_GPIO=34
```

## Troubleshooting

### Common Issues

1. **No Communication with Inverter**:
   - Check RS485 connections (A+ and B-)
   - Verify baud rate matches inverter settings
   - Check termination resistors
   - Verify ground connection

2. **Debug Console Not Working**:
   - Check UART0 connections
   - Verify baud rate is 115200
   - Check USB-to-serial driver

3. **LED Not Working**:
   - Check LED polarity
   - Verify GPIO configuration
   - Check LED current limiting resistor

### Hardware Testing

1. **UART Test**:
   ```bash
   # Connect to debug console
   minicom -b 115200 -D /dev/ttyUSB0
   ```

2. **LED Test**:
   ```bash
   # Test LED functionality
   echo "GPIO 2 should toggle"
   ```

## Safety Considerations

1. **Electrical Safety**:
   - Use proper voltage levels (3.3V/5V)
   - Ensure proper grounding
   - Use appropriate current limiting for LEDs

2. **Communication Safety**:
   - Use proper RS485 termination
   - Avoid ground loops
   - Use appropriate cable shielding

3. **Environmental Safety**:
   - Operate within specified temperature range
   - Ensure proper ventilation
   - Protect from moisture

## References

- [ESP32-S3 Technical Reference](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/)
- [RS485 Standard](https://en.wikipedia.org/wiki/RS-485)
- [Modbus Protocol](https://modbus.org/)

---

*This document will be updated as hardware requirements change.*