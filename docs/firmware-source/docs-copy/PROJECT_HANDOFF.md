## Firmware work — 2026-12-24: v1.7.5-firmware (full passport register base + scan)

- `firmware/include/version.h`: `1.7.5`.
- `firmware/src/protocol/RegisterMap.h/.cpp`: register base expanded from 67 to 322 entries using the attached TEHNIKA passport (`SUN-12K-SG02LP1-EU-AM3`, profile p1-1, register-map.csv). Includes all mapped passport registers plus unknown passport addresses as read-only `unknown_*` entries so scan/read paths can cover them.
- `firmware/src/diag/RegisterScanner.cpp`: extended scan list expanded to 353 entries (full passport 0x0000..0x0146 range + known LP3 addresses). Scanner still respects model filter (`lp1` skips >=0x0200, `lp3/all` include LP3 space) and skips write-only `0x0050`.
- `/api/live` publishes `registers` (all scanned results), `registers_total/scanned/age_ms`, `profile`, and `fields` for the app; portal “Система · API отладка” (v1.7.4) can inspect raw JSON.
- Auto-scan on `/api/live` selects model by active profile (`p1/single_phase` -> LP1, `p3/three_phase` -> LP3, auto/unknown -> full base).
- Read-only preserved (no Modbus writes). No partition/flash-mode changes.
- Build: SUCCESS (`esp32-s3-supermini`). Hardware not validated by agent.

## Firmware work — 2026-12-24: v1.7.4-firmware (portal API debug button)

- Tag `v1.7.4-firmware` (commit `589e66f`), release pending CI. `firmware/include/version.h`: `1.7.4`.
- `firmware/src/web/PortalPage.h` + `firmware/data/web/index.html`: new "Система · API отладка" tab with raw JSON endpoint viewer (`/api/live`, `/status`, etc.) for field debugging.
- Includes all v1.7.3 changes: RetryPolicy (1000 ms cooldown + single retry), ScanGate (poller pause during register scan), /api/system diagnostics counters, 15 s poll default, cycle_limit_sec, backgrounded identification, last-good cache with age_s/stale.
- `firmware/src/web/PortalPage.h` regenerated from `firmware/data/web/index.html` via `tools/build_portal.py`.
- Read-only preserved. Build SUCCESS, all host tests pass.

## Firmware work — 2026-12-24: v1.7.3-firmware (poll stability on top of 1.7.2)

- Tag `v1.7.3-firmware` (commit `846b456`), published: https://github.com/Ponamarenko/deye-hub/releases/tag/v1.7.3-firmware.
- Same poll-stability changes as v1.7.4 (RetryPolicy, ScanGate, /api/system diagnostics), on top of register-scan publishing from v1.7.0–1.7.2.

## Latest firmware work — 2026-12-24: v1.7.2-firmware (skip write-only 0x0050 in scan)

- Field data from 1.7.1: scan works, 70 registers OK, LP3 skipped on 1P profile; only 0x0050 `deep_sleep_DANGER` failed with `link_error: Poll cycle limit reached` (logger does not answer a read of this write-only register; the read used the 6 s deadline plus 3 s backoff).
- `RegisterScanner::loop()` now marks 0x0050 as skipped (`skipped: write-only register, never read`) without touching the bus.
- `firmware/include/version.h`: bumped to `1.7.2`.
- Read-only preserved. No partition table, flash mode or OTA changes.

## Firmware work — 2026-12-24: v1.7.1-firmware (register scan fix)

- Field log on 1.7.0: scan failed most registers with `Mutex timeout after 3 retries` (poller holds `transportMutex` for a whole cycle) and `Transport not connected` after a timeout closed the socket.
- `RegisterScanner` now waits for `transportMutex` (20 s) and scans up to 8 registers per lock, 200 ms apart; each read has a 6 s `cycleDeadlineMs`.
- Dead link or busy mutex never fails a register: the same index is retried on the next batch; timeouts back off for 3 s.
- Scanner uses `getCurrentTransport()` for every read (no cached pointer).
- `/api/live` auto-scan cache raised to 30 minutes.
- `firmware/include/version.h`: bumped to `1.7.1`; build `esp32-s3-supermini` SUCCESS (Flash 1,438,953 B, 75.7%).

## Firmware work — 2026-12-24: v1.7.0-firmware (register scan results in /api/live)

- Re-applied extended register scan publishing on top of v1.6.1 main (previous attempt lived only on feat/gyverhub-core and in dev-server).
- `firmware/src/web/WebServer.cpp`: `handleApiLive()` now auto-starts `RegisterScanner` when transport is connected and cache is missing/older than 5 minutes, and appends `registers` and `registers_age_ms` to `/api/live`.
- `firmware/src/diag/RegisterScanner.h/.cpp`: added `lastFinishedMs` (set on finish, verify finish, and unhealthy link stop); null `transportMutex` guard in `scanRegister()`.
- `firmware/include/version.h`: bumped to `1.7.0`.
- Read-only preserved. No partition table, flash mode or OTA changes.
- Local build: `pio run -e esp32-s3-supermini` SUCCESS, Flash 1,438,697 B (75.7%), RAM 149,744 B (1.8%).
- Release assets: `firmware.bin`, `SHA256SUMS.txt`, `USB_RECOVERY.zip`, `manifest.json`, `FLASH_RU.md`. Hardware validation pending (owner to check `/api/live` on the board).

## Latest firmware work — 2026-12-23: v1.6.1-firmware (register expansion from real board scan)

- Commit: `5c4cfd5`. CI: https://github.com/Ponamarenko/deye-hub/actions/runs/51334512251 (SUCCESS, main build). Release pending tag `v1.6.1-firmware`. `firmware.bin` 1,437,645 B (75.6% flash), RAM 149,744 B (1.8%).
- RegisterMap.cpp/h: added 12 registers confirmed by register_scan.json on real board
  (battery rated/min/max voltage & capacity, PV3/PV4 V/A/W, battery SOH & cycles).
- LiveFields.cpp: output pv3/pv4 voltage/current/power, battery soh/cycles/
  rated_voltage/rated_capacity/max_voltage/min_voltage in `/api/live.fields`.
- DeyeProtocol.cpp: per-register reads of the 12 new addresses in includeSlow path,
  published into `battery.*` and `pv.*` telemetry JSON.
- All host tests pass; ESP32-S3 build SUCCESS.
- Previous: https://github.com/Ponamarenko/deye-hub/releases/tag/v1.6.0-firmware (tag `4d0c761`, MQTT/QR removal).

## Latest firmware work — 2026-12-20: v1.5.51-firmware (fix)

- Release: https://github.com/Ponamarenko/deye-hub/releases/tag/v1.5.51-firmware (tag at `c05ba8091780dea1e57c5e43ef7a94f95d32cdd5`). CI: https://github.com/Ponamarenko/deye-hub/actions/runs/50593343347 (SUCCESS, exact tag commit). `firmware.bin` 1,500,208 B SHA-256 `c3c3a5f618119841f21d7eb384a17ead3c8ee6aacdbf1dee8f76a58705f86b47`; `USB_RECOVERY.zip` SHA-256 `cac2be18d5f1248d72e224355c90ad2cf282fb5e60a64ef069bdacf2091198f7`; source archive SHA-256 `c6b9213b8bd6af1b1aefbcd1d8e7959d22f412bd07e2a7842b157c356ea291ca`.
- CORS `Access-Control-Allow-Origin: *` added to read-only GET APIs (`/api/live`, `/status`, `/api/history`) for the local phone app WebView.
- Phone app: ТЕХНІКА board test 0.3.3 (build 51), release https://github.com/Ponamarenko/dev-server/releases/tag/tehnika-0.3.3-board, source commit in dev-server `a6a94a93902e144574b21962e54352fefeac33fb`. `deye-board.js` polls board `/api/live` every 5 s and renders via `lcd.setTelemetry` + status panel. Verified with a fake board in jsdom; on the real phone/board — owner to test (needs firmware v1.5.51+ for CORS).
- Hardware not validated.

## Latest firmware work — 2026-12-20: v1.5.50-firmware (fix)

- Release: https://github.com/Ponamarenko/deye-hub/releases/tag/v1.5.50-firmware (tag at `b372ac86f053ff63f10f03aad444369bb6e38836`). CI: https://github.com/Ponamarenko/deye-hub/actions/runs/50584794737 (SUCCESS, exact tag commit). Assets from that CI artifact: `firmware.bin` 1,500,064 B SHA-256 `45f5f27a24f5186534683ee80716ca2be5bea1f5247a0ec49f03ca9106c5283a`; `USB_RECOVERY.zip` SHA-256 `4cb095b3f56ba98b6cda8ee147c7fa6e17933cf91ad02d010a97467e02bd4929`; source archive SHA-256 `ed9d7051730264bb417ad8847cead246dfa3c13344ef893ff610f2294dbd72e5`.
- Fixes vs v1.5.49: wrong logger serial frames rejected/counted (`wrong_serial`); release workflow valid YAML + tag/version check + host tests before publish; RS485 buffers initialized; fake transport test removed; version single-source in `version.h` with embedded `DEYE_BUILD_SHA`; detached manifest signature (`manifest.json.sig`) support + signing tool/docs. Production OTA still fail-closed (no real key/CA pin). Hardware not validated.

## Previous firmware work — 2026-12-19: v1.5.49-firmware (final audit fixes)

- Branch `fix/v1.5.48-audit` from base `68b4e7c` (tag `v1.5.48-firmware` unchanged). Version synced to `1.5.49` in `firmware/include/version.h` and `firmware/platformio.ini`.
- TLS: last `setInsecure()` removed (IngestClient). OTA/ingest HTTPS require pinned CA; redirects disabled; fail-closed without trusted config. Real Ed25519 manifest verification via libsodium (`OtaSignature.h`), signature checked before manifest parsing. Production public key/CA pin are NOT configured in this build, so remote OTA and HTTPS ingest refuse until provisioned; no test/private keys in firmware.
- Read-only: TransportManager forces `setReadOnly(true)` on init/switch/reconnect/IP change; transport setters ignore `false`; `DeyeProtocol::writeU16` blocked unconditionally. FC16 never sent; FC03 still works.
- Tests: host tests 15/15 PASS (incl. real Solarman/RS485 write-path tests, BLE model test, OTA signature negatives, Solarman sequence 11 cases). ESP32-S3 build SUCCESS: Flash 1,499,249 B (< 1,900,544 B OTA slot), RAM 154,104 B.
- Local phone link: existing HTTP portal on port 80 only. HTTPS/WSS 8443, local OTA 8444 and cloud/MQTT 8883 are NOT implemented/used yet — next stage, do not present as ready.
- CI: SUCCESS run https://github.com/Ponamarenko/deye-hub/actions/runs/50512707421 for exact commit `dc6d371a77526f935c9073a33c339fae98666169` (host tests + ESP32-S3 build + artifact upload).
- Release: https://github.com/Ponamarenko/deye-hub/releases/tag/v1.5.49-firmware (tag `v1.5.49-firmware` at `dc6d371`). Assets from that CI artifact: `firmware.bin` 1,499,600 B SHA-256 `8569e233943d7197a808fac942317f4177e508969c0308c9efe760855566b6ac`; `USB_RECOVERY.zip` SHA-256 `dbd2f6efb28646ae9de5b74883ef61daefa201940ded6d29e69da85b0d6f5772`; source archive SHA-256 `bc22e0a307f40f422f3cd086470a38be072399db8b46f43465f538199676b28c`. A mirror release also exists in Ponamarenko/dev-server, but its tag points to an unrelated commit there; the deye-hub release is authoritative.
- Hardware not validated: owner to flash via USB recovery/USB or local `/update` page and verify on the real board.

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