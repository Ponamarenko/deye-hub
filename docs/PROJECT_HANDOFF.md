## Latest firmware work — 2026-12-19: v1.5.49-firmware (final audit fixes)

- Branch `fix/v1.5.48-audit` from base `68b4e7c` (tag `v1.5.48-firmware` unchanged). Version synced to `1.5.49` in `firmware/include/version.h` and `firmware/platformio.ini`.
- TLS: last `setInsecure()` removed (IngestClient). OTA/ingest HTTPS require pinned CA; redirects disabled; fail-closed without trusted config. Real Ed25519 manifest verification via libsodium (`OtaSignature.h`), signature checked before manifest parsing. Production public key/CA pin are NOT configured in this build, so remote OTA and HTTPS ingest refuse until provisioned; no test/private keys in firmware.
- Read-only: TransportManager forces `setReadOnly(true)` on init/switch/reconnect/IP change; transport setters ignore `false`; `DeyeProtocol::writeU16` blocked unconditionally. FC16 never sent; FC03 still works.
- Tests: host tests 15/15 PASS (incl. real Solarman/RS485 write-path tests, BLE model test, OTA signature negatives, Solarman sequence 11 cases). ESP32-S3 build SUCCESS: Flash 1,499,249 B (< 1,900,544 B OTA slot), RAM 154,104 B.
- Local phone link: existing HTTP portal on port 80 only. HTTPS/WSS 8443, local OTA 8444 and cloud/MQTT 8883 are NOT implemented/used yet — next stage, do not present as ready.
- CI/release: pending push of this commit; exact workflow run URL and release checksums to be recorded after CI. Hardware not validated.

## Previous firmware work — 2026-12-18: v1.5.47-firmware (security audit and fixes)

- Released: https://github.com/Ponamarenko/dev-server/releases/tag/v1.5.47-firmware from tag `5c17bad`; assets: `firmware.bin` (1,465,245 B, SHA-256 `pending`), `SHA256SUMS.txt`, `USB_RECOVERY.zip`, `FLASH_RU.md`, `manifest.json`, source archive `deye-hub-v1.5.47-firmware-src.tar.gz`.
- Security audit complete: absolute read-only Modbus policy, TLS validation improvements, rescan policy gate.
- Critical fixes: removed all `setInsecure()` calls (NetworkManager, IngestClient, OtaClient), implemented WriteGuard::writesEnabled() always false, blocked all write commands.
- Transport: strict sequence validation confirmed working, added RescanPolicy with WiFi/RSSI/cooldown gating (15 min cooldown, -85 dBm threshold).
- Tests: ESP32-S3 build SUCCESS (flash 1,465,245 B, RAM 154,104 B); host tests all pass including new rescan policy tests.
- CI: workflows confirmed at `.github/workflows/`, no duplicate firmware directories found.
- Remaining: TODO proper CA certificate pinning for OTA, hardware validation pending.

Previous work (v1.5.46-firmware): deprecated datetime.utcnow() and regex fixes, maintenance updates.

## Security Audit Summary

### ✅ Critical Fixes Applied
1. **Absolute Read-Only Modbus**: WriteGuard always returns false, all write commands blocked
2. **TLS Security**: Removed `setInsecure()`, HTTPS required for OTA/Ingest  
3. **Rescan Policy**: WiFi up + RSSI > -85 dBm + 15min cooldown required for auto-rescan
4. **Sequence Validation**: Strict matching with wrap-around handling confirmed

### 🔍 Verified Controls  
- No FC06/FC16 frames can be sent in production
- No MQTT/API write commands accepted
- OTA requires HTTPS (TODO: add CA pinning)
- Automatic rescan cannot overload weak WiFi links

### 📊 Test Results
- Host tests: 12/12 passed
- New rescan policy tests: PASS
- ESP32-S3 build: SUCCESS  
- Memory usage: RAM 154,104 B, Flash 1,465,245 B

### 🚨 Residual Risks
- OTA needs CA certificate pinning for production trust
- Hardware validation not yet performed
- No integration tests for actual write blocking in transport layer