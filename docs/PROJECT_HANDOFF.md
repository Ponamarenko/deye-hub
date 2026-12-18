## Latest firmware work — 2026-12-18: v1.5.46-firmware (deprecated API fixes)

- Released: https://github.com/Ponamarenko/dev-server/releases/tag/v1.5.46-firmware from tag `29a1b01`; assets: `firmware.bin` (1,466,320 B, SHA-256 `14a91f47fb2c7a0a18139837b1b52f080edaf680b423744dbd8c943118be3ac6`), `SHA256SUMS.txt`, `USB_RECOVERY.zip`, `FLASH_RU.md`, `manifest.json`, source archive `deye-hub-v1.5.46-firmware-src.tar.gz`.
- Maintenance release: Fixed all deprecated `datetime.utcnow()` calls in server code (replaced with `datetime.now(timezone.utc)`), fixed deprecated `regex` parameter in FastAPI Query (replaced with `pattern`).
- Checks: ESP32-S3 build SUCCESS (flash 1,465,953 B, RAM 154,104 B); server pytest 12 passed (only Pydantic/SQLAlchemy deprecation warnings remain).
- No functional changes to firmware - only maintenance updates to eliminate deprecated API usage.
- Hardware not validated: owner to flash and verify normal operation.

Previous work (v1.5.45-firmware): transport timeout 10s + migration, V5 budget fixes, strict seq + stale diagnostics, 60s cycle limit, BLE opt-in, serial validation, battery status_raw, scanner model/skip/suspect, server random tokens + HMAC, platformio cleanup.