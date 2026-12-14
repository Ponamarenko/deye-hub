# PlatformIO pre-build hook for Arduino ESP32-S3 2.0.17.
# The SDK does not ship bootloader_dio_40m.elf. The linker expects that
# filename when the board is configured for DIO/40 MHz, so provide an alias
# to the shipped QIO/80 MHz ELF. The generated bootloader BIN is patched
# after linking by tools/patch_bootloader.py; the application is compiled
# independently with the actual DIO/40 MHz image header.
Import("env")
from pathlib import Path
import shutil

platform = env.PioPlatform()
package_dir = platform.get_package_dir("framework-arduinoespressif32")
if not package_dir:
    raise RuntimeError("Arduino ESP32 framework package is not installed")

sdk_bin = Path(package_dir) / "tools" / "sdk" / "esp32s3" / "bin"
source = sdk_bin / "bootloader_qio_80m.elf"
target = sdk_bin / "bootloader_dio_40m.elf"
if not target.exists():
    if not source.is_file():
        raise RuntimeError(f"Expected SDK bootloader ELF not found: {source}")
    shutil.copy2(source, target)
    print("[Deye Hub] Created DIO/40 bootloader build alias from SDK QIO/80 ELF")
