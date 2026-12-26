#!/usr/bin/env python3
"""Rewrite the flash parameters in an ESP32-S3 bootloader image header.

Arduino core 3.20017.0 ships prebuilt bootloaders only for 80/120 MHz, but the
Deye Hub board runs the flash at DIO / 40 MHz (80 MHz caused a boot loop).
esptool patches these bytes when you pass --flash-mode/--flash-freq to
write-flash; this script does the same to the release artifact, so the file in
the release is already correct.

Image header byte 2 is the flash mode, byte 3 is size (high nibble) and
frequency (low nibble). The image checksum covers only the segments, so these
two bytes can be changed in place.

Usage:
    py -3 tools/patch_bootloader.py bootloader.bin
"""

import sys

FLASH_MODE_DIO = 0x02
FREQ_40MHZ = 0x00


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2

    path = sys.argv[1]
    with open(path, "rb") as f:
        data = bytearray(f.read())

    if len(data) < 4 or data[0] != 0xE9:
        print("not an ESP image (magic byte is not 0xE9)")
        return 1

    print(f"before: mode=0x{data[2]:02x} size_freq=0x{data[3]:02x}")
    data[2] = FLASH_MODE_DIO
    data[3] = (data[3] & 0xF0) | FREQ_40MHZ
    with open(path, "wb") as f:
        f.write(data)
    print(f"after:  mode=0x{data[2]:02x} size_freq=0x{data[3]:02x}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
