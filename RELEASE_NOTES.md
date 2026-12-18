## Firmware v1.5.46-firmware

- Fixed deprecated datetime.utcnow() calls in server code (all replaced with timezone-aware datetime.now(timezone.utc)).
- Fixed deprecated regex parameter in FastAPI Query (replaced with pattern).
- Server tests pass: 12 passed, 3 warnings (only Pydantic/SQLAlchemy deprecation warnings remain).
- ESP32-S3 build SUCCESS (flash 1,465,953 B, RAM 154,104 B).
- No functional changes to firmware - only maintenance updates to eliminate deprecated API usage.
- Hardware not validated - owner to flash and verify normal operation.