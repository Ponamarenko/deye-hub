# Deye Hub ESP-IDF 3.0 - Flash Instructions

## 📦 Release Files

### 1. firmware.bin
- **Purpose**: Main firmware application
- **Size**: ~1MB
- **Flash Address**: 0x10000
- **Status**: Ready for production use

### 2. USB_RECOVERY.zip
- **Contents**:
  - `bootloader.bin` - Bootloader for ESP32-S3
  - `firmware.bin` - Main firmware application
  - `partitions.bin` - Partition table
- **Purpose**: Complete recovery package for USB flashing

### 3. deye-hub-3.0.0-M2-FULL-firmware-src.zip
- **Contents**: Complete source code
- **Purpose**: Development and customization

## 🔧 Prerequisites

### Hardware
- ESP32-S3 SuperMini (4MB Flash)
- USB cable
- Computer with USB port

### Software
- Python 3.8+
- esptool: `pip install esptool`
- Optional: `minicom` for serial monitoring

## 🔌 Connection

### USB Connection
```
Computer USB -> ESP32-S3 USB Port
No other connections needed
```

### UART Connection (for debugging)
```
ESP32-S3 -> USB-UART Converter
GPIO 0 (BOOT) - Not connected
GPIO 3 (RX) -> TX converter
GPIO 1 (TX) -> RX converter
GND -> GND converter
5V -> Power supply
```

## 📡 Flash Methods

### Method 1: USB Flashing (Recommended)

#### Step 1: Download Recovery Package
```bash
wget https://github.com/Ponamarenko/deye-hub/releases/download/v3.0.0-M2-FULL/USB_RECOVERY.zip
unzip USB_RECOVERY.zip
```

#### Step 2: Erase Flash
```bash
esptool.py --chip esp32s3 erase_flash
```

#### Step 3: Flash Bootloader
```bash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash 0x0 bootloader.bin
```

#### Step 4: Flash Partitions
```bash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash 0x8000 partitions.bin
```

#### Step 5: Flash Firmware
```bash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash 0x10000 firmware.bin
```

#### Step 6: Verify
```bash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 verify_flash \
    0x0 bootloader.bin \
    0x8000 partitions.bin \
    0x10000 firmware.bin
```

### Method 2: UART Flashing

#### Step 1: Prepare Device
1. Connect ESP32-S3 to USB-UART converter
2. Hold BOOT button while pressing RESET
3. Release BOOT button (enters bootloader mode)

#### Step 2: Flash via UART
```bash
# Erase flash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 erase_flash

# Flash all components
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash \
    0x0 bootloader.bin \
    0x8000 partitions.bin \
    0x10000 firmware.bin
```

### Method 3: OTA Update (After Initial Setup)

#### Step 1: Initial Setup
1. Flash device using USB method
2. Connect to WiFi network "DeyeHub-Setup"
3. Password: "deye12345"
4. Configure settings at http://192.168.4.1

#### Step 2: OTA Update
```bash
# Web interface
http://device-ip/ota

# Command line
curl -X POST http://device-ip/ota
```

## 🛠️ Troubleshooting

### Common Issues

#### Port Not Found
```bash
# Check available ports
ls /dev/ttyUSB*

# Check permissions
sudo usermod -a -G dialout $USER
# Reboot system
```

#### Flashing Errors
```bash
# Try different port
esptool.py --chip esp32s3 -p /dev/ttyUSB1 write_flash 0x10000 firmware.bin

# Check connections
# Verify power supply (5V stable)
```

#### Device Not Booting
```bash
# Check power
5v_power_check

# Reset device
# Hold RESET button for 10 seconds

# Monitor serial output
minicom -b 115200 -D /dev/ttyUSB0
```

### Debug Commands

#### Check Device Info
```bash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 chip_id
esptool.py --chip esp32s3 -p /dev/ttyUSB0 flash_id
```

#### Monitor Serial Output
```bash
minicom -b 115200 -D /dev/ttyUSB0
```

#### Check WiFi Connection
```bash
ping 192.168.4.1
telnet 192.168.4.1 80
```

## 🔄 Version Management

### Current Release
- **Version**: 3.0.0-M2-FULL
- **Build Date**: 2026-12-26
- **Target**: ESP32-S3 SuperMini
- **Flash Size**: 4MB

### Update Process
1. Download new release files
2. Follow USB flashing instructions
3. Verify with `esptool.py verify_flash`
4. Test OTA functionality

## 📊 Performance Metrics

### Expected Performance
- **Boot Time**: ~3 seconds
- **WiFi Connection**: ~5 seconds
- **Inverter Connection**: ~2 seconds
- **API Response**: < 100ms
- **Memory Usage**: < 60%
- **CPU Usage**: < 20%

### Test Results
- **Host Tests**: 6/7 passing
- **Grabble Rules**: 14/22 validated
- **LSW5 Simulator**: 11/11 scenarios working

## 📞 Support

### Documentation
- [GitHub Repository](https://github.com/Ponamarenko/deye-hub)
- [Issues](https://github.com/Ponamarenko/deye-hub/issues)
- [Discussions](https://github.com/Ponamarenko/deye-hub/discussions)
- [Wiki](https://github.com/Ponamarenko/deye-hub/wiki)

### Contact
- GitHub Issues: Bug reports and feature requests
- Email: ponamarenko@example.com

## 📄 License

MIT License - see LICENSE file in repository.

---

**Deye Hub ESP-IDF 3.0** - Clean C++17 firmware for smart solar monitoring 🏠⚡

**Version**: 3.0.0-M2-FULL  
**Status**: M2 Complete - Ready for M3.0  
**Target**: ESP32-S3 SuperMini (4MB Flash)