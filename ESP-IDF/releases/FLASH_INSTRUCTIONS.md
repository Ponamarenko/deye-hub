# Deye Hub ESP-IDF 3.0 - Test Firmware Flash Instructions

## 📦 Test Firmware Information
- **Version:** 3.0.0-M2-TEST
- **Target:** ESP32-S3 SuperMini (4MB Flash)
- **Status:** TEST - For development purposes only
- **Branch:** esp-idf-3.0

## ⚠️ Important Notes
- This is a TEST firmware for development purposes
- Not intended for production use
- Contains placeholder data for testing
- Use at your own risk

## 🔧 Required Tools
```bash
# Install esptool
pip install esptool

# Or use the pre-installed version
esptool.py --version
```

## 🔌 Hardware Connection
1. Connect ESP32-S3 to USB-UART converter:
   - GPIO 0 (BOOT) - Not connected (normal boot)
   - GPIO 3 (RX) -> TX converter
   - GPIO 1 (TX) -> RX converter
   - GND -> GND converter
   - 5V -> Power supply

## 📡 Flash Commands

### 1. Erase Flash
```bash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 erase_flash
```

### 2. Flash Firmware
```bash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash -z 0x0 firmware.bin
```

### 3. Verify Flash
```bash
# Check file size
ls -lh firmware.bin

# Expected size: ~1MB (1048576 bytes)
```

## 🌐 First Setup
1. After flashing, the device will boot in AP mode
2. Connect to WiFi network: `DeyeHub-Setup`
3. Password: `deye12345`
4. Open browser: `http://192.168.4.1`
5. Configure your WiFi network and inverter settings

## 🔍 Debugging
If the device doesn't boot:
1. Check power supply (5V stable)
2. Check USB-UART connection
3. Check GPIO connections
4. Try different serial port (/dev/ttyUSB1, /dev/ttyUSB2)
5. Monitor serial output:
```bash
minicom -b 115200 -D /dev/ttyUSB0
```

## 🔄 OTA Updates
After initial setup, OTA updates are available at:
`http://<device-ip>/ota`

---

**⚠️ Warning:** This is a test firmware. Use for development and testing only.
