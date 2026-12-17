# Deye Hub firmware v1.5.29

- CA certificate in QR config: `/api/cloud/qr-config` now includes `ca` field when TLS enabled; QR code contains full MQTT config + CA
- CA export: "Экспорт CA сертификата" button in QR tab downloads CA from `/api/cloud/qr-config`
- OTA version display: running/fallback partitions show firmware version (not esp-idf version)
- Scanner model select: dropdown in "Шлюз · Регистры" for LP1/LP3/Auto register scanning
- FLASH_RU.md: full esptool commands for all partitions (bootloader 0x0, partitions 0x8000, app0 0x20000, app1 0x1F0000)
- Release pipeline: publishes to Ponamarenko/dev-server/releases with all assets
- Build: v1.5.29 (1,461,717 bytes Flash)
- Local PASS: ESP32-S3 build. Hardware validation pending.