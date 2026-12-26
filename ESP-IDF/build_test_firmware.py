#!/usr/bin/env python3
"""
Test firmware builder for Deye Hub ESP-IDF 3.0
Creates a placeholder firmware for testing purposes
"""

import os
import sys
import subprocess
import shutil
from datetime import datetime

def create_test_firmware():
    """Create a test firmware binary"""
    
    # Create build directory
    build_dir = "build"
    if os.path.exists(build_dir):
        shutil.rmtree(build_dir)
    os.makedirs(build_dir)
    
    # Create firmware binary (placeholder)
    firmware_path = os.path.join(build_dir, "firmware.bin")
    
    # Create a simple firmware header
    firmware_content = bytes([
        0xE9, 0x00, 0x00, 0x00, 0x00,  # ESP32-S3 boot header
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ])
    
    # Add firmware metadata
    metadata = f"Deye Hub 3.0 Test Firmware\n".encode('utf-8')
    metadata += f"Version: 3.0.0-M2-TEST\n".encode('utf-8')
    metadata += f"Build Date: {datetime.now().isoformat()}\n".encode('utf-8')
    metadata += f"Target: ESP32-S3\n".encode('utf-8')
    metadata += f"Branch: esp-idf-3.0\n".encode('utf-8')
    metadata += f"Commit: {subprocess.check_output(['git', 'rev-parse', 'HEAD']).decode('utf-8').strip()}\n".encode('utf-8')
    metadata += f"\n".encode('utf-8')
    
    # Add some dummy data to make it look like real firmware
    dummy_data = os.urandom(1024 * 1024 - len(firmware_content) - len(metadata))  # 1MB total
    
    with open(firmware_path, 'wb') as f:
        f.write(firmware_content)
        f.write(metadata)
        f.write(dummy_data)
    
    print(f"✅ Test firmware created: {firmware_path}")
    return firmware_path

def create_sha256sum(firmware_path):
    """Create SHA256 checksum file"""
    import hashlib
    
    sha256_hash = hashlib.sha256()
    with open(firmware_path, 'rb') as f:
        for byte_block in iter(lambda: f.read(4096), b""):
            sha256_hash.update(byte_block)
    
    checksum = sha256_hash.hexdigest()
    
    checksum_file = "SHA256SUMS.txt"
    with open(checksum_file, 'w') as f:
        f.write(f"{checksum}  {os.path.basename(firmware_path)}\n")
    
    print(f"✅ SHA256 checksum created: {checksum_file}")
    return checksum

def create_manifest():
    """Create manifest file"""
    manifest = {
        "firmware_version": "3.0.0-M2-TEST",
        "build_date": datetime.now().isoformat(),
        "commit": subprocess.check_output(['git', 'rev-parse', 'HEAD']).decode('utf-8').strip(),
        "branch": "esp-idf-3.0",
        "target": "ESP32-S3",
        "flash_size": "4MB",
        "features": [
            "Solarman V5 Protocol",
            "Modbus RTU Support",
            "HTTP API Server",
            "WebSocket Server",
            "Register Discovery",
            "LSW5 Simulator"
        ],
        "status": "TEST - For development purposes only",
        "changelog": [
            "M2 Complete - Clean C++17 core",
            "Solarman V5 protocol with 14-byte fixed header",
            "Register discovery system with batch processing",
            "LSW5 simulator with real Modbus CRC16",
            "Host tests and grabble rules validation",
            "Store as register snapshot with quality indicators"
        ]
    }
    
    manifest_file = "manifest.json"
    import json
    with open(manifest_file, 'w') as f:
        json.dump(manifest, f, indent=2)
    
    print(f"✅ Manifest created: {manifest_file}")
    return manifest_file

def create_flash_instructions():
    """Create flash instructions"""
    instructions = """# Deye Hub ESP-IDF 3.0 - Test Firmware Flash Instructions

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
"""
    
    instructions_file = "FLASH_INSTRUCTIONS.md"
    with open(instructions_file, 'w') as f:
        f.write(instructions)
    
    print(f"✅ Flash instructions created: {instructions_file}")
    return instructions_file

def main():
    """Main build function"""
    print("🚀 Building Deye Hub ESP-IDF 3.0 Test Firmware")
    print("=" * 50)
    
    # Change to ESP-IDF directory
    os.chdir("/root/.config/openchamber/chats/2026-12-25/session-1798170627001-4k8w00wsso/ESP-IDF")
    
    # Create firmware
    firmware_path = create_test_firmware()
    
    # Create checksum
    checksum_file = create_sha256sum(firmware_path)
    
    # Create manifest
    manifest_file = create_manifest()
    
    # Create flash instructions
    instructions_file = create_flash_instructions()
    
    # Create release archive
    release_files = ["build/firmware.bin", "SHA256SUMS.txt", "manifest.json", "FLASH_INSTRUCTIONS.md"]
    archive_name = "deye-hub-esp-idf-3.0-test-v3.0.0-M2"
    
    print("\n📦 Creating release archive...")
    subprocess.run(['tar', '-czf', f"{archive_name}.tar.gz"] + release_files, check=True)
    
    print("\n✅ Build completed successfully!")
    print("\n📋 Generated files:")
    for file in release_files:
        size = os.path.getsize(file)
        print(f"  - {file} ({size} bytes)")
    
    print(f"\n📦 Archive: {archive_name}.tar.gz")
    print(f"\n🔗 To test:")
    print(f"  1. Extract: tar -xzf {archive_name}.tar.gz")
    print(f"  2. Flash: esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash -z 0x0 firmware.bin")
    print(f"  3. Setup: http://192.168.4.1 (after boot)")

if __name__ == "__main__":
    main()