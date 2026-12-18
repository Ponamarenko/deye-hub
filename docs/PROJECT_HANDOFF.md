## Latest firmware work — 2026-12-18: v1.5.45-firmware (tasks 1-12 audit fixes)

- Released: https://github.com/Ponamarenko/dev-server/releases/tag/v1.5.45-firmware from tag `48d5d51`; assets: `firmware.bin` (1,466,320 B, SHA-256 `d8fb98691b3ee26d12d557c4bcd3a20d4438755ce598cf6f63cf18f6a203ebcb`), `SHA256SUMS.txt`, `USB_RECOVERY.zip` (SHA-256 `df7192f6b59a3a1a04acc4318034c8fb200560e1489271386dd4de1ddd330136`), `FLASH_RU.md`, `manifest.json`, source archive `deye-hub-v1.5.45-firmware-src.tar.gz` (SHA-256 `4aaa99b15289d3ae09ae822432606807f66a85a0b1c2bcbb383c43ac9147672c`). Root `firmware.bin`/`SHA256SUMS.txt` synced.
- Firmware: timeout default 10 s + cfg_schema migration; V5/raw budget helper with host tests 500..10000; strict seq DEYE_STRICT_SEQ=1 with seq=0 fix, stale counters/log caps and 0-byte/3-timeout reconnect; drain 2 KB/20 ms; hard 60 s poll-cycle deadline with mutex release + reconnect under the same mutex.
- BLE opt-in toggle (ble_enabled default false, NimBLE not initialized when off, BLE APIs 409); unified inverter serial validation; battery status_raw + 0x00BD docs; PSRAM/heap diagnostics in /status and /api/system.
- Scanner: model selector (auto/lp1/lp3), LP3 skip on single-phase default, mutex timeout retries, suspect/skipped flags in API/CSV/JSON/UI. Search apply only for verified candidates with confirmation/IP/SN guards.
- Server: random per-device bearer tokens, HMAC-SHA256 hash stored in DB (token_hash/token_created_at), admin returns token once, ingest verifies; server tests 12 passed. platformio cleanup: removed ineffective brownout define, NimBLE pinned 1.4.3, poll default macro, DEYE_WDT_PANIC=0 explicit.
- Checks: ESP32-S3 build SUCCESS (flash 1,465,953 B, RAM 154,104 B); host tests all pass; server pytest 12 passed.
- Not validated on hardware: owner to flash and verify QR CA/export, OTA versions, BLE toggle, scanner and long-run transport/reconnect behaviour.

# Deye Hub — shared agent handoff

## Latest firmware work — 2026-12-17: v1.5.29-firmware released

- **Released**: https://github.com/Ponamarenko/dev-server/releases/tag/v1.5.29-firmware
- **CA in QR + Export**: 
  - QR config now includes CA certificate in `/api/cloud/qr-config` (field `ca`) when TLS enabled
  - "Экспорт CA сертификата" button in QR tab downloads CA from `/api/cloud/qr-config`
  - CA certificate included in QR code alongside MQTT settings
- **OTA version display fixed**: 
  - Running partition shows firmware version (e.g., "Основной (app0) Версия: 1.5.29")
  - Fallback partition shows its firmware version (e.g., "Аварийный (app1) Версия: 1.5.27")
  - No more "esp-idf: v4.4.7..." confusion
- **Scanner model select**: Added dropdown in "Шлюз · Регистры" to choose LP1/LP3/Auto for register scanning
- **FLASH_RU.md**: Fixed with full esptool commands for all partitions
- **Release workflow**: Publishes to https://github.com/Ponamarenko/dev-server/releases (all assets: firmware.bin, SHA256SUMS.txt, USB_RECOVERY.zip, FLASH_RU.md, manifest.json)
- **Build**: Firmware v1.5.29 (1,461,717 bytes Flash)

## Latest firmware work — 2026-12-17: feature/mqtt-bridge enhancements + FLASH_RU.md fix

- **FLASH_RU.md**: Fixed flashing commands in release workflow with correct ESP32-S3 addresses and DIO/40MHz mode
- **Force-read API**: Added POST `/api/force-read` endpoint with button in Overview tab for manual telemetry refresh
- **QR config CA field**: Extended `/api/cloud/qr-config` to include `ca` field with CA certificate when TLS enabled
- **CA export**: Added "Экспорт CA сертификата" button in QR tab to download CA certificate
- **OTA version display**: Enhanced OTA status page to show firmware versions for both running and fallback partitions (e.g., "Основной (app0) Версия: 1.5.24" / "Аварийный (app1) Версия: 1.5.22")
- **Build verified**: Firmware v1.4.50 builds successfully (1,460,853 bytes Flash, 154,088 bytes RAM)
- All changes in `feature/mqtt-bridge` branch, ready for merge

## Latest firmware work — 2026-12-17: MQTT bridge stability (v1.5.24)

- Publish queue from poller to network task (single-threaded PubSubClient); telemetry retained; offline ring of 8 snapshots flushed on reconnect; status extra fields (poll_ok, last_ok_age_s, logger_sn, inverter_sn); /api/cloud/status counters; MQTT write_register/ota_update disabled, `remote_write_enabled` gate (default false); release assets now include FLASH_RU.md and USB_RECOVERY.zip (bootloader.bin, partitions.bin, firmware.bin). Tasks list in docs/PROJECT_STATUS_AND_ROADMAP.md.


Last updated: 2026-12-17 (v1.5.28-firmware released: force-read API, QR CA field, CA export, OTA version display, FLASH_RU.md fix)

## Latest firmware work — 2026-12-16: MQTT Bridge dual-topic publishing (feature/mqtt-bridge)

- Implemented dual-topic MQTT bridge: keeps legacy `deye/{device_id}/...` topics, adds new `deyehub/v1/{deviceId}/...` contract
- Config: `mqtt_bridge_enabled` (default true), `mqtt_bridge_device_id` (optional override for bridge prefix)
- NetworkManager: publishes telemetry, settings, status, cmd_ack to both topic sets; subscribes to bridge command topics
- LWT on both legacy and bridge status topics
- Web UI: bridge settings section under MQTT tab; topic list shows both legacy and bridge topics
- API: `/api/cloud/config` returns bridge config; `/api/cloud/qr-config` includes bridge deviceId
- PR #47 open on `feature/mqtt-bridge`, CI green (build + host tests PASS)
- Version 1.5.23 base. Next: implement command validation whitelist, remote_write_enabled gate, counters in /api/cloud/status per prompt 1.

## Latest firmware work — 2026-12-16: DEYE_STRICT_SEQ=0 forced, 10s timeout (v1.5.23)

- Owner logs on 1.5.22 showed Solarman strict seq dropping 99% of logger replies as "stale reply dropped". LSW5 replies in 3-5s, seq drifts, strict mode dropped all replies causing infinite timeout loops.
- Fix: DEYE_STRICT_SEQ forced to 0 in code (macro removed, accepts any of last 8 seq). Transport timeout 5000->10000 ms for very slow LSW5. Removed strict seq macro entirely.
- Version 1.5.23. Local PASS: ESP32-S3 build, host tests. Hardware check owner-only: flash 1.5.23, watch Serial — "stale reply dropped" should be zero, no more "timeout after 0 bytes" loops.

## Latest firmware work — 2026-12-16: DEYE_STRICT_SEQ=0 default, 8s timeout (v1.5.22)

- Owner logs on 1.5.21 showed Solarman strict seq dropping 90%+ of logger replies as "stale reply dropped (seq X, expected Y)". The LSW5 logger replies slowly (3-4s), sequence numbers drift, strict seq dropped almost all replies as stale, causing "timeout after 0 bytes" forever.
- Fix: DEYE_STRICT_SEQ=0 by default (accept any of last 8 seq, as pre-1.5.15). Added auto-disable: if >50% of last 20 replies dropped as stale, strict mode auto-disables with log "AUTO-DISABLING strict seq". Transport timeout 5000->8000 ms for slow LSW5.
- Version 1.5.22. Local PASS: ESP32-S3 build, host tests. PR #46 CI + release recorded after checksum verification. Hardware check owner-only: flash 1.5.22, watch Serial for "stale reply dropped" (should be rare/zero) and no more "timeout after 0 bytes" loops.

---

- Owner screenshots on 1.5.20: PV and battery SOC/voltage/temperature display correctly, but Grid and Load are `—` everywhere (state card and animated screen), battery amps also `—`. Root cause in `readSg02FamilyTelemetry`: the family-candidate map deliberately never queried the scale-dependent power registers (0x00A9 grid, 0x00AC CT, 0x00AF inverter, 0x00B2 load, 0x00BE battery power, 0x00BF battery current, 0x00BD status, 0x00C2 relay), so `grid.power_w`/`load.power_w`/`battery.power_w`/`battery.current_a` stayed null and LiveFields/portal rendered `—` (honest nulls, no invented values).
- Fix: family profile now reads the same two contiguous blocks as the legacy profile — battery 182..194 (temp/V/SOC/PV1-3/status/power/current/relay) and power 166..178 (gen/grid/CT/inverter/load) — and feeds the shared `scaleDetector` exactly like the legacy path (energy-balance power scale ×1/×10, battery-current scale by implied current, NVS-persisted, manual `power_scale` override respected). Publishes grid power/CT/relay, load power/inverter/gen, battery power/current/status; battery temperature now comes from the fast block instead of the slow-cycle single read. Block accounting updated (5 fast / 7 slow). Read-only unchanged; exact AM3 map still labelled unconfirmed in `profile_note`.
- Version 1.5.21. Local PASS: ESP32-S3 build, host tests. PR #46 CI green (push run 49745804853 on `50ad472`); release `v1.5.21-firmware` published from tag `50ad472` (release run 49746115862, checksum-verified): `firmware.bin` 1,454,240 B, SHA-256 `a50785577dce317d53fce6a14027ec026ffe742b2c36814785dc57bafbd8a116`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.20 bundle, patched DIO/40; zip firmware verified identical) and `deye-hub-firmware-v1.5.21-source.zip`. Root `firmware.bin` on `main` synced by the workflow. Reference folder in main stays at v1.5.19 until the owner confirms 1.5.21 on hardware. Hardware check owner-only: compare Grid/Load/Battery-amps on the overview against the inverter display and the Registers scanner (0x00A9/0x00B2/0x00BE raw) — sign/scale sanity at known conditions (e.g. PV surplus vs night import); adjust detector/manual scale if readings come out ×10 off.

## Latest firmware work — 2026-12-16: board drops off network — internal heap exhausted after boot (v1.5.20)

- Owner classified the 1.5.19 instability: board freezes, web/ping gone until power-cycle, on both 1.5.16 and 1.5.19 (backend-identical, so not the portal diff). Boot Serial log he attached is decisive: `Free heap: 200 KB` is printed before tasks/Wi-Fi/TLS exist; by first search scheduling free heap is 16776 B (16K and 8K task stacks fail allocation, 6K squeaks through), then `WARNING: Low heap: 6664 bytes` during the sweep. Settled internal heap is genuinely tiny, and large transient allocations (12K status JSON, 16K HTTP bodies, telemetry strings) plus per-reconnect WiFiClient contexts fragment/starve it until lwIP cannot allocate — ping/web die while tasks keep running.
- Contributing churn found: `ConfigManager::get()` builds a full Config copy (~40 Strings) on every call, is invoked from hot loops in several tasks, and Serial.printf'd on every call (the log spam). `SolarmanV5Transport::connect()` retried on previously failed WiFiClient contexts without `stop()`.
- Fix (1.5.20, on the 1.5.19 baseline): `heap_caps_malloc_extmem_enable(2048)` at end of setup — allocations ≥2KB (JSON docs, HTTP bodies, telemetry strings) go to PSRAM, internal heap reserved for stacks/client contexts; removed both Serial prints from `ConfigManager::get()`; `tcpClient.stop()` before every connect attempt; poller stack 24576→16384; poller heartbeat live-log line now carries `heap=<free>` for trend visibility without Serial.
- Version 1.5.20. Local PASS: ESP32-S3 build, host tests. PR #46 CI green (push run 49742342921 on `177aa19`; no separate PR run was created for that head); release `v1.5.20-firmware` published from tag `177aa19` (release run 49742743000, checksum-verified): `firmware.bin` 1,453,632 B, SHA-256 `fc1c315570fd8b1ff5f94110f4411887bb237827e17bce44311ebcff3da6d579`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.19 bundle, patched DIO/40; zip firmware verified identical) and `deye-hub-firmware-v1.5.20-source.zip`. Root `firmware.bin` on `main` synced by the workflow. Reference folder in main stays at v1.5.19 until the owner confirms 1.5.20 on hardware. Hardware check owner-only: search + 10 min polling — heartbeat heap should stay comfortably above the 1.5.19-era ~6–17K floor and web/ping must survive a full search; report the heartbeat heap trend either way.

## Latest firmware work — 2026-12-16: v1.5.19 merged as the new baseline; instability under diagnosis

- Owner decision: release `v1.5.19-firmware` (portal commits `85ab222`/`76a5ff6`/`494488d` on top of `5ba11dc`, i.e. 1.5.16 backend + overview redesign) is the new starting point. Merged into `fork/esp32-portal` (`3049935`; only conflict was PROJECT_HANDOFF.md, resolved keeping both lines' entries). Backend C++ is byte-identical to 1.5.16 — the 1.5.17–1.5.19 diff touches only `index.html`/`PortalPage.h`, version, release notes and the root binary copy, so board-level instability cannot come from that diff; portal-side load (heavier page, overview polling on all three overview tabs, always-on SVG flow animations) or pre-existing intermittents (logger single-session, strict-seq drops, heap fragmentation) remain the suspects.
- Reference baseline in `main` moved accordingly: `reference/v1.5.19/` (commit `26d4d80`, branch `reference/v1.5.19`) replaces the v1.5.16 folder with the full firmware tree from tag `v1.5.19-firmware` plus updated OPISANIE.md; snapshot verified to build standalone. v1.5.16 baseline remains in git history/tag.
- Diagnosis method agreed with owner: classify the symptom first (self-reboot/uptime reset vs freeze until power cycle vs web-only lag vs stale telemetry with web alive); A/B 10 min on 1.5.16 vs 1.5.19 with identical settings counting live-log `Poller fail`/heartbeat/`Supervisor` lines; USB Serial capture from boot through the incident is ground truth for panics (`Guru Meditation`/assert/WDT lines, `stale reply dropped` counts); `/status` fields `reboot_count_30min`, `supervisor_reason`, `heap_internal`, `wifi_reconnects`/`wifi_quality` and direct `/api/system` separate heap/Wi-Fi causes. Live-log ring is RAM-only, so post-reboot it cannot show the pre-crash tail.
- Open: owner to describe the exact instability symptom (reboots? search hangs? portal jank? values flicker?) — next fix targets that class, upward from 1.5.19.

## Latest firmware work — 2026-12-16: overview layout fix (v1.5.19)

- Owner clarified: sidebar (sandwich menu) keeps the submenu under «1. Обзор» with «Состояние устройства» and «История мощности»; the main overview page shows only the animated inverter screen block. Tabs: overview (screen only), overview-state (two info cards), overview-history (chart). Sidebar «1. Обзор» is clickable (data-tab=overview) and its submenu stays open while in overview section.
- version.h 1.5.19, PortalPage.h regenerated; regression, node --check, preview verified.

## Latest firmware work — 2026-12-16: overview UI polish (v1.5.18)

- Inverter screen SVG shrunk by 20% (width 80%, centered; 100% on mobile <=768px).
- Flow arrows on all four lines always present (dimmed at rest); grid/battery arrow flips to marker-start on negative power.
- Sidebar "1. Обзор" is now a group with two tabs: overview-state ("Состояние устройства") and overview-history ("История мощности"). Old #overview hash opens overview-state.
- overview-state: inverter screen + two cards. Left: PV total/PV1/PV2/PV3 (W), battery %/temp/volts/amps, grid W, load W. Right: inverter state, serials, firmware, transport, board IP, data age, PV/grid-import/load kWh today. History chart moved to its own tab.
- version.h 1.5.18, PortalPage.h regenerated. Checks: build_portal.py, portal_security_regression.py, node --check inline JS, pio build, preview with mocked /api/live.

## Previous — v1.5.17 portal UI on v1.5.16

## Latest firmware work — 2026-12-16: visual portal on v1.5.16 base (v1.5.17)

- Owner asked to take release v1.5.16-firmware as the base and port the visual portal (v1-portal line: dark inverter screen SVG, live values moved to device card, rated inverter power setting, no notice under screen) on top of it. All 1.5.6–1.5.16 firmware/portal features (register scanner page, split net-wifi/net-ap tabs, HTTP identity texts) kept.
- Port: firmware/data/web/index.html from v1.5.16 + 3-way apply of the v1-portal UI diff (2c65aed..v1-portal); one conflict in refreshOverview resolved to the new deye-screen JS, m-* rows kept. Model select spans 2 columns in the 3-column form so rated power sits to its right, poll interval/timeout on the next row. version.h 1.5.17, PortalPage.h regenerated with firmware/tools/build_portal.py.
- Checks: node --check inline scripts ok; portal_security_regression.py passed; pio run -e esp32-s3-supermini SUCCESS (bin 1,452,800 B, sha256 e62ac8e8b6f66b35c5be89a7f34d67fa75e60cb757304ea635c1da4ab0b4dc85); preview checked with mocked /api/live: 6 kW -> PV 2400 W = 60, grid 600 W = 90, load 1900 W = 68.33, battery 72% = 28, battery arrow reversed at -900 W; rated field not marking form dirty; no notice text in DOM. Not checked on real hardware.

## Latest firmware work — 2026-12-16: v1.5.16 hardware-verified; reference baseline in main (owner decision)

- Owner hardware confirmation on 1.5.16 (screenshot): search finds 192.168.25.14 (`TCP 8899 · Solarman V5`), logger SN 3576343262, inverter serial 2507245705 and MAC 74:E9:D8:40:47:12 all displayed, board on main app0 slot, Deye transport connected, Wi-Fi −67 dBm. Cloud MQTT still shows no connection on that screenshot — separate broker/cloud topic, not claimed fixed.
- Owner decision: v1.5.16 becomes the reference/baseline — all future development goes upward from it (1.5.17+), not from parallel branches. Performed: `reference/v1.5.16/` added to `main` (commit `383a5e1`, also branch `reference/v1.5.16`) containing the full `firmware/` tree from tag `v1.5.16-firmware` plus `OPISANIE.md` (full description + technical section + build-from-this-folder instructions). The snapshot was verified to build standalone (`pio run -e esp32-s3-supermini` inside `reference/v1.5.16/firmware` — SUCCESS, flash 76.2%); partitions/code identical to the release tag. Release `v1.5.16-firmware` remains the installable artifact; the reference folder is the development baseline marker in-tree.
=======
Last updated: 2026-12-16 (fork/esp32-portal: heap exhaustion fixes on the 1.5.19 baseline, v1.5.20)

## Latest firmware work — 2026-12-16: overview layout fix (v1.5.19)

- Owner clarified: sidebar (sandwich menu) keeps the submenu under «1. Обзор» with «Состояние устройства» and «История мощности»; the main overview page shows only the animated inverter screen block. Tabs: overview (screen only), overview-state (two info cards), overview-history (chart). Sidebar «1. Обзор» is clickable (data-tab=overview) and its submenu stays open while in overview section.
- version.h 1.5.19, PortalPage.h regenerated; regression, node --check, preview verified.

## Latest firmware work — 2026-12-16: overview UI polish (v1.5.18)

- Inverter screen SVG shrunk by 20% (width 80%, centered; 100% on mobile <=768px).
- Flow arrows on all four lines always present (dimmed at rest); grid/battery arrow flips to marker-start on negative power.
- Sidebar "1. Обзор" is now a group with two tabs: overview-state ("Состояние устройства") and overview-history ("История мощности"). Old #overview hash opens overview-state.
- overview-state: inverter screen + two cards. Left: PV total/PV1/PV2/PV3 (W), battery %/temp/volts/amps, grid W, load W. Right: inverter state, serials, firmware, transport, board IP, data age, PV/grid-import/load kWh today. History chart moved to its own tab.
- version.h 1.5.18, PortalPage.h regenerated. Checks: build_portal.py, portal_security_regression.py, node --check inline JS, pio build, preview with mocked /api/live.

## Previous — v1.5.17 portal UI on v1.5.16

## Latest firmware work — 2026-12-16: visual portal on v1.5.16 base (v1.5.17)

- Owner asked to take release v1.5.16-firmware as the base and port the visual portal (v1-portal line: dark inverter screen SVG, live values moved to device card, rated inverter power setting, no notice under screen) on top of it. All 1.5.6–1.5.16 firmware/portal features (register scanner page, split net-wifi/net-ap tabs, HTTP identity texts) kept.
- Port: firmware/data/web/index.html from v1.5.16 + 3-way apply of the v1-portal UI diff (2c65aed..v1-portal); one conflict in refreshOverview resolved to the new deye-screen JS, m-* rows kept. Model select spans 2 columns in the 3-column form so rated power sits to its right, poll interval/timeout on the next row. version.h 1.5.17, PortalPage.h regenerated with firmware/tools/build_portal.py.
- Checks: node --check inline scripts ok; portal_security_regression.py passed; pio run -e esp32-s3-supermini SUCCESS (bin 1,452,800 B, sha256 e62ac8e8b6f66b35c5be89a7f34d67fa75e60cb757304ea635c1da4ab0b4dc85); preview checked with mocked /api/live: 6 kW -> PV 2400 W = 60, grid 600 W = 90, load 1900 W = 68.33, battery 72% = 28, battery arrow reversed at -900 W; rated field not marking form dirty; no notice text in DOM. Not checked on real hardware.


## Latest firmware work — 2026-12-16: serials empty in search results — HTTP identity gating + config SN display (v1.5.16)

- Owner screenshot (board on emergency app1 partition, uptime 2 min): search completes, compact candidate rows render (owner logger .14 on 8899 `V5 timeout`, .15 on 502, many :80 web hosts) but logger SN / inverter serial / MAC are all `—`, error `Response timeout after 0 bytes`. Two gaps in the verify chain: (1) HTTP identity only ran when the configured/requested SN was 0 or the candidate was TCP80-only, so a 8899 candidate with a configured SN never got its web-page identity (MAC/inverter serial) fetched, and its diagnostic SN stayed empty whenever V5 failed before the failure-branch fill; (2) with SN unknown, V5 frames carry SN=0 and the logger stays silent — no actionable hint in the log.
- Fix: HTTP identity now also runs when the candidate diagnostic SN is still unknown (existing caps unchanged: ≤6 attempts/search, 8 s budget, heap>25000 guard); the configured SN is preset into the diagnostic row for the saved IP so the table shows it even before verification; silent-V5 with unknown SN writes an actionable live-log hint (`enter logger web login/password or SN manually`).
- Owner-side prerequisites (unchanged, stated in release notes): enter the LSW5 web login/password (or the logger SN from the sticker) in the manual form and save before searching — with neither, no firmware can learn the SN from a silent logger. Screenshot also shows the board running from the emergency app1 slot: owner should check the sidebar version; if the last OTA rolled back, re-flash and report the boot result.
- Version 1.5.16. Local PASS: ESP32-S3 build, host tests. PR #46 CI green (runs 49724983901/49724975790 on `5ba11dc`); release `v1.5.16-firmware` published from tag `5ba11dc` (release run 49725275270, checksum-verified): `firmware.bin` 1,447,888 B, SHA-256 `06846e9ba50a525310fa3aed7de3c0dcaf5e908eedda8b50fa20692897b8a615`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.15 bundle, patched DIO/40; zip firmware verified identical) and `deye-hub-firmware-v1.5.16-source.zip` (firmware-only source snapshot + updated OPISANIE.md). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: enter credentials/SN, search, screenshot candidate .14 row (serials filled from the web page) and the live-log hint line if V5 stays silent.

## Latest firmware work — 2026-12-15: external stability patch reviewed and cherry-picked (strict seq, serial confirm, supervisor fixes) (v1.5.15)

- Owner forwarded an external audit (`deye-stability-fixes.patch` + patched source zip) diagnosing garbage-whose-serial intermittency, task races around the inverter socket, and dead watchdog/supervisor paths. Every claim was verified against this tree before applying anything. **The patch as-is is NOT applicable**: its DeyeProtocol.cpp hunk deletes the definitions of `readIdentityOnly`/`readSg02FamilyTelemetry`/`readSg04Lp3Telemetry` while the header declarations and `readTelemetry` dispatch remain — applying it wholesale breaks SG02LP1/LP3 telemetry at link time. Only the verified hunks were cherry-picked; profile functions untouched.
- Applied: (1) strict V5 sequence matching in `readResponse` (`DEYE_STRICT_SEQ=1` default, `0` restores last-8 acceptance) — stale replies to earlier, wider blocks can no longer be taken as the current block's answer; (2) `identifyInverter` accepts a serial only if plausible (8–10 alphanumerics) and two consecutive reads agree, otherwise stays unidentified; (3) poller identification now runs under `transportMutex`, raw-register dump removed; (4) watchdog stack 2048→4096, supervisor transport reconnect delegated to the poller via `supervisorReconnectRequested` flag (watchdog no longer touches the socket or calls `network.loop()`), supervisor now also covers never-polled-since-boot (with target-IP/Wi-Fi/not-searching guards) and resets its NVS reboot counter after 30 min healthy; `esp_task_wdt_init` panic behaviour macro-gated `DEYE_WDT_PANIC` (default 0 = log only, unchanged); (5) `TransportManager::setInverterIP` adopts the newly saved SN into the live transport; (6) `build_type=release`, `CORE_DEBUG_LEVEL=INFO`; four literal `\n` Serial.printf fixes. Partitions layout unchanged (verified identical to the patched zip).
- Owner-side advice carried into release notes: poll interval 15–30 s / timeout 5000 ms for LSW5, close other logger clients (Solarman app/HA/scripts), enter logger SN manually from the sticker, flash release assets from one build (OTA preferred over manual offsets).
- Version 1.5.15. Local PASS: release ESP32-S3 build (flash 85.9%→76.2%), host tests. PR #46 CI green (runs 49721095711/49721088977); release `v1.5.15-firmware` published from tag `34d2094` (release run 49721363718, checksum-verified): `firmware.bin` 1,447,632 B (release build), SHA-256 `8f5140fbd91e11bdeef9e093c42845ca66a8f64c07ead7df044f335a3284de71`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.14 bundle, patched DIO/40; zip firmware verified identical) and `deye-hub-firmware-v1.5.15-source.zip` (firmware-only source snapshot + updated OPISANIE.md). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: watch Serial/live log for `stale reply dropped` and `Implausible/Unstable inverter serial` lines; if a logger ever fails strict-seq entirely, rebuild flag `DEYE_STRICT_SEQ=0` is the documented rollback. The author then published a corrected patch/zip admitting the profile-deletion mistake; owner forwarded it and it was diffed against this tree on 2026-12-16 — all code files are identical to the 1.5.15 cherry-pick (only version.h/RELEASE_NOTES.md and one blank line in DeyeProtocol.cpp differ), profile definitions present, so no new build is needed.

## Latest firmware work — 2026-12-15: search task would not start — 16K stack allocation failure (v1.5.14)

- Owner report: portal shows `Не удалось запустить задачу поиска...` and the scanner/search stopped starting at all. That string comes only from the `xTaskCreatePinnedToCore(...) != pdPASS` branch in `startLoggerAutoConfig` (main.cpp:671 pre-fix). Likely trigger: 1.5.11 raised the autoConfigTask stack 8192→16384; on the board's fragmented internal heap (after sweeps/HTTP churn and crash-reboot cycles) a contiguous 16K stack allocation fails where 8K used to succeed.
- Fix: creation retries with stack depths 16384 → 8192 → 6144 (original 8192 was the long-standing working size); on total failure the error text now includes the current free heap (`Не удалось запустить задачу поиска (heap N)`) and the same line goes to `/api/log`, so a recurrence is self-diagnosing from a screenshot.
- Version 1.5.14. Local PASS: ESP32-S3 build, host tests. PR #46 CI green (runs 49584325427/49584306600); release `v1.5.14-firmware` published from tag `40e36fb` (release run 49584745276, checksum-verified): `firmware.bin` 1,678,400 B, SHA-256 `b70af376c2504036faef1a2a1dd99d913bf2a56191981d9a6a5085e7c13197a0`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.13 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: press search — task should start; if it still refuses, the error now shows the heap number to report.

## Latest firmware work — 2026-12-15: poller stuck on a zombie logger socket (0-byte timeouts forever) (v1.5.13)

- Owner live-log excerpt: `WiFi: sta_connected`, `MQTT connected`, then repeated `Poller fail: Failed to read serial: Response timeout after 0 bytes`, then search paused the poller. Board itself was alive (log accessible) — the failure is the transport session, which matches the earlier «board hangs on inverter access, only power reboot helps» reports once combined with the 1.5.12 drain issue.
- Code cause in `SolarmanV5Transport::readHoldingRegisters`: on silent-peer failures the socket was kept — `timeoutAndReset()` sets `connected = tcpClient.connected()`, the UNKNOWN-wireMode path returns immediately, and `connect()` at entry reuses the socket while `connected && tcpClient.connected()`. A half-open session (logger dropped it, or frames carry a wrong logger SN that the logger silently ignores) therefore persists forever: every cycle writes into the void and reads 0 bytes, until the 10-minute supervisor escalation or a manual power cycle.
- Fix: when a read exhausts its attempts with `timeout after 0 bytes` as the final error (both V5 and raw framings already tried on that socket within the attempt), `disconnect()` is called before returning false — both at the UNKNOWN early-return and after the attempt loop — so the next poll cycle reconnects fresh. Responding loggers are unaffected; the in-attempt raw fallback on the same socket is preserved (disconnect only after it ran).
- Caveat recorded for the owner: if the configured logger SN is wrong (or 0 with a logger that ignores SN-less frames), the logger stays silent on every fresh connection too — reconnect loops will show the same 0-byte timeouts; correct SN (bench: 3576343262) is required, obtainable via search/HTTP identity.
- Version 1.5.13. Local PASS: ESP32-S3 build, host tests. PR #46 CI green (runs 49581958576/49581936142); release `v1.5.13-firmware` published from tag `04d2e4a` (release run 49582424447, checksum-verified): `firmware.bin` 1,678,160 B, SHA-256 `1d81a83b2880c29de9cd02fac9b7632ec3bd147d36144c0ab98cbf0447f6bc02`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.12 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: watch the live log — after a silent-timeout cycle the log should show disconnect/reconnect instead of endless identical serial-read failures; if 0-byte timeouts persist across fresh connections, check the configured logger SN. Owner serial excerpt after flashing showed a preceding panic (`esp_core_dump_flash: No core dump partition found!` at boot) and `TCP connection failed` to 192.168.25.14:8899 with the correct SN 3576343262 configured, MQTT TLS rc=-4 — logger-side reachability/session issue at that moment, not SN; core-dump partition is absent by design (partition layout fixed).

## Latest firmware work — 2026-12-15: board hangs on inverter access — unbounded stale-drain in transport (v1.5.12)

- Owner asks why the board hangs when accessing the inverter and only a physical reboot helps. Code audit of `SolarmanV5Transport`: `readResponse` is properly bounded by a hard per-request deadline (shared `start`/`budgetMs` across all `readN` calls, 5 attempts in `readHoldingRegisters`), but the pre-request stale flush at `sendFrame`/`sendRawFrame` was `while (tcpClient.available()) tcpClient.read();` — no deadline, no byte cap, no yield, no watchdog feed, byte-at-a-time. A logger streaming junk, or a reset socket that keeps reporting `available()>0` while `read()` errors, spins that loop forever at poller/verify priority: lwIP/WiFi processing starves, ping and web die, tasks never progress — recovery requires power-cycle (or WDT where subscribed). Secondary bounded-but-long stalls: 5 attempts × 5 s per register block holding `transportMutex`, and lwIP socket pressure from the three-port sweeps (mitigated in 1.5.10/1.5.11).
- Fix: new `drainStaleInput()` — chunked 128 B reads, ≤2048 B and ≤100 ms per flush, stops on read error; `readN` yields 1 tick instead of busy-spinning when `read()` returns ≤0 with data supposedly available. No protocol/framing changes; read-only path untouched.
- Version 1.5.12. Local PASS: ESP32-S3 build, host tests. PR #46 CI green (runs 49580599679/49580582521); release `v1.5.12-firmware` published from tag `642474d` (release run 49581032598, checksum-verified): `firmware.bin` 1,678,048 B, SHA-256 `670cb226eb9b425b99cf0b6f275441a49f3fbac249905ce652afa24d6df3c71e`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.11 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: repeat search + a few minutes of normal polling; if it still wedges, note whether the board self-reboots within ~60 s (WDT) or stays dead, and send the live-log lines after restart — that distinguishes drain-spin (now bounded) from lwIP/driver wedge.

## Latest firmware work — 2026-12-15: candidates too stretched; board loses network during verification (v1.5.11)

- Owner report on 1.5.10: candidates render very stretched out; during verification the board drops off the network entirely (ping/web gone until manual power-cycle), so serials never display. Fixes are UI-compaction plus verify-loop survivability; no discovery semantics changed.
- Portal: candidate cards (IP block, meta grid, full-width buttons) replaced with one compact row per candidate — IP, protocol pill, `SN логг.: … · SN инв.: … · MAC: …`, inline truncated error, small Apply/Web buttons right-aligned.
- Board no longer candidates itself: the :80 sweep found the board's own web server (own STA IP) and put it in the verify list. Own IP is now filtered out of the candidate list in `autoConfigTask` (after UDP merge).
- Verify loop hardening: extra-port candidates capped (total list 12, 8899 sweep priority preserved), 150 ms breather + `esp_task_wdt_reset()` per candidate, free-heap printed per candidate (`stage=v5_verify … free_heap=…`), HTTP identity skipped when `ESP.getFreeHeap()<=25000`. `httpGetStatusPage` reads in 512-byte chunks instead of byte-at-a-time String appends.
- `autoConfigTask` stack 8192→16384 and subscribed to the task watchdog (`esp_task_wdt_add(NULL)` after the mutex is taken, `esp_task_wdt_delete(NULL)` before the final `vTaskDelete`): a genuinely stuck verify now reboots the board within ~60 s instead of hanging until a manual power-cycle. Longest legitimate segment between resets (HTTP budget 8 s + V5 rounds 15 s + FC03 ~4 s, sweeps reset internally) stays well under the 60 s WDT.
- Version 1.5.11. Local PASS: ESP32-S3 build, host tests, portal JS/structure, regression. PR #46 CI green (runs 49579038479/49579016403 on `026f48c`); release `v1.5.11-firmware` published from tag `026f48c` (release run 49579510039, checksum-verified): `firmware.bin` 1,677,920 B, SHA-256 `676b661d439ba38d1c8d598035a2242283bf730a6e3dcf0c22c1ce39ee21460e`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.10 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: full search — compact candidate rows, serials appearing during verification, board responsive throughout; if it still drops off the network, screenshot + note whether it self-reboots (WDT) within a minute.

## Latest firmware work — 2026-12-15: board hung during logger search — bounded HTTP identity + gate covers whole sweep (v1.5.10)

- Owner report on 1.5.9: starting logger search hung the board (manual power-cycle needed); portal fetch failed with `NetworkError when attempting to fetch resource` (screenshot: search stuck at «Верификация», 252/252, no candidates rendered). Also «запустил сканер» with the same status error wording from the discovery page.
- Root causes found in the verify path (all introduced/amplified by the 502/80 additions): (1) `fetchHttpIdentity` worst case was 3 paths × (unauth + retry + 2 creds × retry) ≈ 18 page fetches ≈ up to ~100 s per silent candidate, holding `transportMutex` the whole search; 1.5.9 additionally ran it for every port-80 candidate even with a known SN. (2) `DiscoveryGate` initial pause was 120 s, but 8899+502+80 sweeps can exceed that — the poller then woke mid-search and reconnected to the logger, stealing its single session (consistent with the V5 `timeout after 0 bytes` seen since 1.5.7). (3) Extra-port sweeps had no pressure pause and uncapped candidate growth (every :80 host in the LAN).
- Fixes: `fetchHttpIdentity` gained a total budget (8 s from the verify loop, 12 s default), credentials are tried only after a 401 (previously on any non-200, including timeouts — pure stall), response buffer reserved once (16 KiB); verify loop caps HTTP attempts at 6 per search and only runs it when SN is unknown or the candidate is TCP80-only. Initial `DiscoveryGate::begin` 120 s → 300 s (per-candidate refresh unchanged). Extra sweeps: budgets 30 s/20 s, 500 ms batch deadline, 200 ms pause on socket pressure (mirrors the main sweep), candidates from extra ports capped by total list size 40. Portal maps fetch NetworkError to a human «плата временно недоступна (идёт поиск)…» status instead of the raw browser message.
- Version 1.5.10. Local PASS: ESP32-S3 build, host tests, portal JS/structure, regression. PR #46 CI green (runs 49569423655/49569408124); release `v1.5.10-firmware` published from tag `943450b` (release run 49569934984, checksum-verified): `firmware.bin` 1,678,304 B, SHA-256 `6c392a3b03bc09e34e9657e44738dfb4070b2c32cc8cfa3c0e4ee202d7f660fb`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.9 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: run a full search — board must stay web-responsive throughout (status pill keeps updating), search must finish by itself within ~3 minutes; screenshot if it still stalls, plus live-log lines around the stall.

## Latest firmware work — 2026-12-15: page restructure (Wi-Fi/AP split), board card removed, port 80 search, overview fields (v1.5.9)

- Owner requests after 1.5.8 screenshots (search confirmed working — «поиск работает и находит»): (1) fix or remove «Плата и память» — in the merged portal graphics the card came back but `switchTab('sys-service')` never called `loadSystemInfo`, so it hung on skeletons; removed entirely again (card, function, refs; `/api/system` backend kept). (2) Move «Скачать конфиг JSON / Восстановить JSON / Полный /status» from the OTA card to «Система · QR-конфиг». (3) Split the combined Wi-Fi tab into separate items `net-wifi` («Wi-Fi и адресация») and `net-ap` («Аварийная точка (AP)») under «3. Сеть» — nav buttons, `sectionTabs.net`, tabTitles, switchTab hooks, `#net-ap` hash; CI tabs superset + regression tuple updated.
- Discovery port 80: third batched sweep pass (30 s budget) after 8899/502 (the 502 block generalized into a per-port loop). `ScanDiagnostics.open80`, candidate `port80` flag + JSON, `tcp="tcp80"`/`port=80` when only the web page is open. Verify loop: HTTP identity now also runs for port80 candidates with a known SN (fills MAC/inverter serial in diagnostics); V5 rounds are skipped when 8899 is known-closed (`tryV5` from diag port/udp) — 502-only candidates go straight to FC03, 80-only end as `not_tried` with HTTP-filled identity. Portal candidate cards show «Веб-интерфейс · TCP 80» and an «Открыть веб-страницу» button (`http://<ip>:80/`, new tab) whenever `port80` is set; search card text mentions all three ports.
- Overview: previously-unused `/api/live` fields now displayed — today energies in KPI subs (PV/import/load) and new device-state rows (PV/import/load per day), battery temperature in the battery sub. Flow animation threshold lowered from >20 W to any present non-zero value (null still means no animation — no invented telemetry; grid/battery/load powers remain `—` when the SG02LP1 family profile does not read them, raw registers remain checkable on the Registers page). Note: screenshot showed grid_voltage 766.6 V from profile reg 0x96 — profile question, untouched here.
- Version 1.5.9. Local PASS: ESP32-S3 build, host tests, portal JS/structure (10 tabs, no board refs), regression. PR #46 CI green (runs 49564380639/49564365119); release `v1.5.9-firmware` published from tag `21c2303` (release run 49564894474, checksum-verified): `firmware.bin` 1,677,760 B, SHA-256 `5d15b40adbc5a2150e29a712a420c8e360e55943fd083c6662966a1ee669825e`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.8 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: search screenshot (port-80 candidate + open button), overview screenshot, QR page buttons, separate Wi-Fi/AP items.

## Latest firmware work — 2026-12-15: discovery probes 8899 and 502, FC03-verified candidates (v1.5.8)

- Owner screenshot on 1.5.7: search completes 252/252 `not_found`; candidate `192.168.25.14` has 8899 open but V5 verify times out (`Response timeout after 0 bytes`), SN/MAC/inverter-serial all empty (HTTP identity also produced nothing this run). Owner directive: probe two Modbus TCP ports (8899 and 502); an open port alone is not proof — a verification FC03 read follows selection.
- Implemented in `LoggerDiscovery::scanTcpCandidates`: after the 8899 sweep, a second batched sweep (batch 6, 600 ms connect deadline, 45 s budget, cancel-aware, pressure-adaptive) probes 502 on hosts where 8899 stayed closed; hits go to the same candidate list and to new `ScanDiagnostics::open502`. Slow 1800 ms retry remains only when nothing was found on either port.
- Candidate diagnostics gained `port`/`port502` (JSON additive in `/api/discover/all`); `tcp="tcp502"` when only 502 is open. Verify loop (`main.cpp` autoConfigTask): V5 path unchanged; on V5 failure with 502 open, new `LoggerDiscovery::verifyRawModbusTcp` does a raw MBAP FC03 read (unit 1, regs 3..7) under the held `transportMutex` while the poller is DiscoveryGate-paused — plausible ASCII serial (≥4 alnum chars, no padding) ⇒ `v5="raw502_ok"`, inverter serial filled, same auto-apply/SN-keep semantics as V5 (logger SN kept from config/UDP/HTTP when known, else 0 = learned at runtime). Both failures keep the V5 classification plus `; FC03/502: <error>` in the candidate error. No second poller/client added (short-lived probe inside the existing verify loop, same pattern as HTTP identity); FC03 only, no writes. Portal (new graphics) shows the real port and `Modbus TCP 502 · FC03 OK` pill; search card text updated to 8899+502.
- Version 1.5.8. Local PASS: ESP32-S3 build, host tests, autoconfig g++ test (`raw502_ok` added to validV5Status), portal JS/structure, regression. PR #46 CI green (runs 49559159846/49559143304); release `v1.5.8-firmware` published from tag `bed765b` (release run 49559574939, checksum-verified): `firmware.bin` 1,677,072 B, SHA-256 `421bab6f87892417fab85e9f27583062fc51f28379dc7db60e2b2ace3ee175f8`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.7 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: rerun search and screenshot — whether his LSW5 answers on 502 and whether FC03 verification passes (live log lines `FC03/502 verified …`); note the V5-timeout root cause on 8899 may be environmental (single-client logger) and is not claimed fixed.

## Latest firmware work — 2026-12-15: new base = v1.5.5-portal graphics; search re-audited, Registers re-added (v1.5.7)

- Owner decision: `v1.5.5-portal-firmware` (parallel xAnder/Codebuff commit `599dcfd` + notes `2c65aed`, branched from our 1.5.4 `a91334f`, tag-only — no remote branch contains it) becomes the new base graphics. Merged into `fork/esp32-portal` (`3af7fb7`); conflicts in index.html/PortalPage.h/version.h/RELEASE_NOTES.md resolved by taking the portal-graphics page wholesale, regenerating PortalPage.h, version → 1.5.7, workflow auto-merge kept both the `4. Система` title assert (theirs) and the `link-registers` tabs superset (ours).
- Owner report: logger/inverter search stopped working in `v1.5.6-firmware`. Audit on the new base: discovery frontend chain intact (nav `link-search`, manual form ids, `startDiscover`→POST `/api/discover`, `loadDiscover` polling via switchTab timer, candidate cards, `applyCandidate` via postSave; no missing `$()` refs, no duplicate ids); discovery backend byte-identical to the last hardware-confirmed build (`git diff a91334f -- LoggerDiscovery.*` = 0; WebServer diff vs 1.5.4 is only the scanner ascii/start-gate changes). Hardening applied anyway: progress-bar elements in `loadDiscover` are null-guarded so their absence can never abort candidate rendering, and a successful discover start re-arms the 3 s polling timer if needed. No discovery logic changes — if search still fails on hardware it is environmental (logger single-client/visibility), and the live log + `/api/discover/all` state will show it.
- Registers re-added on the new graphics (absent in `599dcfd`): nav-sub after «Связь с Deye», `sectionTabs.link` + `tabTitles` entries for mobile subnav, tab page before net-wifi, switchTab poll/clear hooks, `#link-registers` hash, same JS as 1.5.6 (visible start errors, report card with heap). Backend scanner fixes from 1.5.5/1.5.6 were already on this side of the merge (theirs touched portal files only).
- Version 1.5.7 (note parallel same-number releases `v1.5.5-firmware` vs `v1.5.5-portal-firmware`). Local PASS: ESP32-S3 build, host tests, portal JS/structure (9 tabs), regression. PR #46 CI green (runs 49556841449/49556831725); release `v1.5.7-firmware` published from tag `4d11a3d` (release run 49557241179, checksum-verified): `firmware.bin` 1,674,256 B, SHA-256 `f22264ea1f0a80b31debae79e75992876e92e52ffe11d962cf0ed3793c7ca79c`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.6 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: logger search on «Логгер» and a register scan on «Регистры», screenshots of both.

## Latest firmware work — 2026-12-15: scanner would not start — swallowed start errors + heap gate (v1.5.6)

- Owner screenshot on 1.5.5 (RSSI −78 dBm, transport connected, uptime 1 min): Registers page stuck at «0/0 Готово», scan never starts, no reason shown. Owner noted mid-builds a few days ago verified and showed results (1.4.45 scanner verify/report era; handler identical there — start gates date to v1.4.44 `3ce0383`, not a backend regression).
- Root cause in the restored UI: `startScan()` catch called `pollScan()`, which immediately overwrote the error text with `0/0 (0%)…` — any gate rejection (transport 409 / RSSI 503 / heap 503) looked like a dead button. Old v1.4.51 UI did not poll in catch.
- Fix: frontend keeps the error visible (+ toast, pill «Ошибка старта», buttons resynced) for both start and verify; backend start/verify rejections now return measured values and `noteLog` them (`RegisterScanner start rejected: transport not connected` / `Wi-Fi RSSI N dBm` / `internal heap N B`), successful start logs `RegisterScanner: started`. Heap floor 30000→10000 B (results buffer is PSRAM `ps_malloc`; internal heap only carries Strings/JSON). `RegisterScanner::start()` now returns bool — OOM is an honest 503 instead of `started:true` with a dead scanner; verify checks `isRunning()` likewise. Report card now shows `heap_internal`. Details: addendum in `docs/stages/register-read-restore.md`.
- Version 1.5.6. Local PASS: ESP32-S3 build, host tests, portal JS/structure, regression. PR #46 CI green (runs 49538057229/49538047336); release `v1.5.6-firmware` published from tag `68d1ffc` (release run 49538466543, checksum-verified): `firmware.bin` 1,633,744 B, SHA-256 `b8285f93e57aa4d5b1503beb1e7307c3b6d70f00b618c54277db0d9d83865bea`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.5 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware check owner-only: press start; if rejected, screenshot the page error + the `RegisterScanner start rejected` line (with RSSI/heap numbers) from the live log.

## Latest firmware work — 2026-12-15: register scanner page restored under «2. ШЛЮЗ · Регистры» (v1.5.5)

- Owner TZ: restore the inverter register-read block and add a «Регистры» item under «2. ШЛЮЗ · Связь с Deye». History dig (TZ step 1): scanner added in `cdaff17`, full LP1+LP3 map/export in `db387cc`, verify pass + `/api/diagnostic/report` in `19127a7`; UI survived into the combined portal (v1.4.51, `c92342f`) and was cut only from the page in constructor step 1 (`a50b564`, v1.4.52) — backend (`RegisterScanner`, `scannerTask`, `/api/diagnostic/*` routes) stayed live the whole time. TZ deviation: implemented on `fork/esp32-portal` (the Gateway menu exists only there), not a fresh `feature/restore-register-read` branch off `main`; rationale + was/is/restored table in `docs/stages/register-read-restore.md`.
- Portal: new subpage `link-registers` (nav item after «Связь с Deye», title, `#link-registers` hash, polling cleaned up on tab switch like discover). Adapted from the v1.4.51 UI: start/stop/verify, progress bar + counters, results table newest-first (prefers `calculated` over `scaled` — old UI showed wrong temperatures), text filter + «only errors», CSV/JSON export links, serial ASCII from reg 0x0003, plus an anchors report card from `/api/diagnostic/report` (candidate hint only, profile never auto-switched). CI tabs superset + `portal_security_regression.py` updated with `link-registers`.
- Backend per TZ: new pure `firmware/src/diag/RegisterDecode.h` (UINT16/INT16 scale+sign, UINT32 lo-first for verified energy counters / hi-first otherwise, UINT64, temp `(raw-1000)*0.1`, BIT, ASCII hi-byte-first with trailing NUL/space trim); `decodeValue/calculateProperValue` refactored onto it with identical outputs; both `/api/diagnostic/scan` and export now build the serial via `asciiU16`. `RegisterScanner::loop()` logs each failed register to `/api/log` (`addr/len/err`) and keeps going (stops only after 5 consecutive timeouts, as before). Requests are 1–5 registers (≤16), 150 ms apart, under the shared `transportMutex` — no second client, FC03 only, no write paths touched. `/api/live` unchanged (no new fields).
- Version 1.5.5. Local PASS: ESP32-S3 build, host tests incl. new `test_register_decode` (scale/sign/word-order/U64/temp/BIT/ASCII trim), portal JS syntax + structure/ID checks, portal regression. PR #46 CI green (runs 49535660660/49535650262); release `v1.5.5-firmware` published from tag `9849212` (release run 49536078877, checksum-verified): `firmware.bin` 1,631,824 B, SHA-256 `a98190299bf54934f8ca70d928cac1e2f1d6b90ed5ab20960a894cd3d251c041`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.4 bundle, patched DIO/40; zip firmware verified identical to the release asset). Root `firmware.bin` on `main` synced by the workflow. Hardware validation owner-only: open «Регистры», run a scan, screenshot the table (serial 0x0003 + any `RegisterScanner fail` lines in the live log).

## Latest firmware work — 2026-12-15: portal UI polish — forms, live log, QR, save parsing (v1.5.4)

- Owner hardware screenshots on v1.5.3, root causes fixed: (1) inputs without a `type` attribute (IP/SN/login/SSID/…) rendered white because the CSS selector only matched `input[type=…]` — selector now covers every non-checkbox/radio/file input, plus `color-scheme: dark` and a dark `input[type=file]` rule; (2) save showed `Unexpected token 'O', "OK" is not valid JSON` — `saveDeviceConfig` called `r.json()` unguarded, now all three `/save` callers (forms, config import, apply-candidate) go through a lenient `postSave()` (text body, JSON if parseable, HTTP status decides otherwise).
- Layout per owner spec: Manual Logger in 2 columns (left IP→SN, right web login→password) and Deye Link in 3 columns (protocol→model | RS-485 speed→Slave ID | poll interval→timeout) via explicit grid placement (single-column stack on mobile); «Холодный блок» and «Масштаб мощности» removed from the form — backend preserves their stored values because `handleSave` only overwrites sent args, and JSON import still accepts the keys. Wi-Fi form is single-column with hints under each field.
- «Плата и память» card removed entirely (`sys-body`/`sys-state`/`loadSystemInfo` and the `switchTab` call); export/import-config and the `/status` link moved into the OTA card. Backend `/api/system` endpoint kept.
- Live log: console 240→520 px, pause/resume button, auto-scroll toggle, line counter; ring buffer 64→256 lines (`RuntimeStats`, `uint16_t` head/count); poller heartbeat `noteLog` once per minute (`cycle/dt/blocks/partial/transport`) so the log is useful while healthy, not only on failures.
- QR: 236 px square box, 208 px QR inside with 14 px white padding and pixelated scaling (was 150 px in a 150 px box with 8 px padding, overflowing the square).
- Version 1.5.4. Local checks PASS: PlatformIO ESP32-S3 build, host tests (`firmware/test/host/run.sh`), autoconfig g++ test, portal JS syntax + structure/ID-ref checks, `portal_security_regression.py`. PR #46 CI green (runs 49532975390/49532968139); release `v1.5.4-firmware` published from tag `a91334f` (release run 49533445148, checksum-verified against the release `SHA256SUMS.txt`): `firmware.bin` 1,622,800 B, SHA-256 `10f96a69b4ba6cd4bd331c86993114edbae1351808634144a76d574d53d40186`, + `USB_RECOVERY.zip` (bootloader/partitions byte-identical to the v1.5.3 bundle, patched DIO/40; zip firmware.bin verified identical to the release asset). Root `firmware.bin` on `main` synced by the release workflow (hash matches). Hardware validation owner-only (OTA from 1.5.3, same partition layout): screenshots of Manual Logger / Deye Link / Wi-Fi / Live Log / QR / Service pages requested.

## Latest firmware work — 2026-12-15: logger SN from its web page (owner TZ section 2, v1.5.3)

- Owner screenshot (v1.5.2): candidate `192.168.25.14` found via TCP sweep but SN/MAC/inverter-serial columns empty during «Верификация». Root cause per the updated TZ: this LSW5's web UI password is not the factory `admin/admin` (401), and with no configured SN the V5 verification cannot pass — HTTP identity was the missing link.
- Implemented the TZ web-page section: new persisted config fields `logger_http_user`/`logger_http_pass` (default `admin`/`admin`; password never exposed — `/api/config` returns only `logger_http_pass_set`, export-safe because export uses `/api/config`, never written to `/api/log`); portal fields on Шлюз→Поиск form (saved via the same full_config path, empty password = keep).
- `fetchHttpIdentity` reworked: tries open page, then saved pair, then `admin/admin` (base64 Basic built per attempt, 3 s timeout, one retry on transport failure); parses JS-quoted `cover_mid`/`webdata_sn`/`cover_sta_mac`/`cover_ver` (with the old `>digits<` fallback for `cover_mid`), trims spaces/NULs; failures return `http_401`/`http_unavailable`/`bad_sn` and the verify loop logs an owner-actionable hint (no credentials) to `/api/log`.
- Verify loop now fills candidate diag `sn`/`mac`/`inverterSerial` immediately after HTTP identity succeeds, so the table shows them during verification, not only after V5 completes.
- Version 1.5.3. PR #46 CI green (runs 49509442586/49509432399); release `v1.5.3-firmware` published from tag `ffb71e5` (run 49509806964, checksum-verified): `firmware.bin` 1,622,400 B, SHA-256 `bb5fd3c6253b5352d0555037e77a25be57a8c55794bb05000d8adf79180cd022`, + `USB_RECOVERY.zip`. Hardware check owner-only — enter the LSW5 web login/password once in the search form, then search.

## Latest firmware work — 2026-12-15: UDP logger discovery aligned to owner TZ (v1.5.2)

- Owner supplied a detailed TZ (2026-12-15) for UDP Solarman discovery. Applied on top of v1.5.1: strict reply validation (`parseUdpReply`: CR/LF trim, IPv4 via `IPAddress::fromString`, MAC exactly 12 hex, SN digits-only ≤10 chars fitting uint32, reject reasons counted in `UdpStats` and logged to `/api/log` as `sent/replies/rejected/last=`), 3 sends 300 ms apart to subnet broadcast AND unicast to the saved logger IP, dedupe by MAC.
- SN mismatch: `autoConfigTask` logs `SN mismatch config=.. udp=.. (config SN unchanged)` to the web log ring; portal table flags the row («⚠ в конфиге: …») comparing candidate SN with the manual SN field. Config SN is never auto-changed (apply is by button only).
- Diagnostics gained `mac`; status JSON exposes it; portal table columns now IP | Порт | Протокол (UDP+V5 / только UDP / Solarman V5 / TCP 8899 · V5 …) | MAC | DNS | SN | серийник | Применить. DNS stays «—» (no hostname source in either scan path).
- NOT adopted from the TZ: raw-Modbus fallback for UDP candidates — transport restricts raw fallback to the configured IP; with the UDP-learned SN the existing V5 verification is the intended path and write protections are untouched. Inverter serial reading (regs 3–7 ASCII) already existed in the verify loop and is unchanged.
- Version 1.5.2. PR #46 CI green (runs 49484053302/49484046147); release `v1.5.2-firmware` published from tag `1c3c537` (run 49484381772, checksum-verified): `firmware.bin` 1,617,792 B, SHA-256 `10e6233f0d5ac8fa38148cd962f2105b24befe64201e6ac1195919fa47482b0e`, + `USB_RECOVERY.zip`. TZ acceptance tests 1–7 remain hardware checks for the owner (logger at `192.168.25.14` historically silent on UDP/48899, so test 1 may still pass via TCP sweep; UDP path verified only in code).

## Latest firmware work — 2026-12-15: logger search table + UDP/48899 probe (v1.5.1)

- Owner hardware report: search page showed only «Идёт поиск … 252/252» with no candidate presentation; requested an info table (IP | Порт | Протокол | DNS имя) and a code change «so it finds», pointing at a generic prompt file whose discovery is UDP broadcast 48899 (`WIFIKIT-214028-READ`, reply `IP,MAC,SN`). That file's demo telemetry/endpoints were not adopted (foreign stub code); only the UDP probe idea was taken.
- Backend: `LoggerDiscovery::discoverUdp()` added (WiFiUDP broadcast ×2, 2.5 s window, csv parse, dedupe); `autoConfigTask` runs it before the TCP sweep, merges UDP IPs to the front of candidates with `tcp="udp48899"` and known SN in diagnostics (web-log line added), and seeds `probeSn` from the UDP SN when no configured/requested SN exists. Verification path unchanged (shared transport V5 read + HTTP identity fallback); header comment updated from «No UDP discovery» accordingly.
- Portal: candidates now render as a table (IP | Порт 8899/48899 | Протокол from diag tcp/v5 | DNS имя | SN | инвертор SN | Применить); DNS column is honestly «—» (neither TCP sweep nor HTTP identity yields hostnames); state pill shows «Верификация» while candidates are being verified after the sweep completes.
- Version 1.5.1. PR #46 CI green (runs 49480217304/49480212019); release `v1.5.1-firmware` published from tag `73c776f` (run 49480513404, checksum-verified): `firmware.bin` 1,615,952 B, SHA-256 `89f6e215f38cb26d72aa5d7585ff56e051a808f1730b1e861931aba66f6ff3cf`, + `USB_RECOVERY.zip`. Hardware validation owner-only (owner's LSW5 historically does not answer UDP/48899 — TCP sweep remains the primary finder, UDP is additive).

## Latest firmware work — 2026-12-15: constructor step 2 — Шлюз and Сеть menus (v1.5.0)

- Owner specified the next constructor step: groups «2. ШЛЮЗ (Настройки моста)» (Поиск и адрес логгера; Связь с Deye) and «3. СЕТЬ (Настройки моста)» (Wi-Fi/AP; MQTT) above the existing «4. СИСТЕМА». Sidebar groups are now generic (`toggleGroup('link'|'net'|'sys')`, `.submenu` class); 7 subpages total.
- Reused the combined-portal (v1-portal) bridge field ids and save flows, adapted to split forms: `loadDeviceConfig` (generic cfg_ fill from `/api/config`, password placeholder from `wifi_password_set`), generic `saveDeviceConfig(event)` posting present fields + `full_config=1` to `/save?format=json` (unchecked `inverter_auto` means false — verified in handleSave), `waitBack()` without the deleted settings loader, `scanWifi()`.
- New logger-search UI on real endpoints: manual IP/SN + auto-search toggle, `POST /api/discover` (optional `logger_sn`), polling `GET /api/discover/all` (state/result/scanned, candidates `{ip,tcp,v5,error,sn,inverter_serial}`), per-candidate «Применить» saving ip+sn via the same full_config path, cancel via `POST /api/discover/cancel`. Polling runs only while the search page is open (`discoverTimer` in switchTab).
- Wi-Fi page adds AP card from `GET /api/ap` (`active/ssid/ip/allowed/sta_connected/failures`) + `POST /api/ap/recover` (10-minute window). AP on/off toggles deliberately omitted: handleSave only ever sets `ap_always_on`/`fallback_ap` true when present (`hasArg`→true), so a UI toggle could not turn them off without a backend change.
- MQTT page restores `loadCloud`/`saveCloudConfig` (`/api/cloud/config`, `/cloud/save` incl. CA PEM/clear flags); topic list now also refreshes from `mqtt_client_id`. No JSON/Raw format setting exists in backend config — omitted rather than faked.
- CI tabs superset updated (workflow + regression). Version 1.5.0. PR #46 CI green (runs 49476728406/49476723256); release `v1.5.0-firmware` published from tag `cce7e18` (run 49477025457, checksum-verified): `firmware.bin` 1,614,000 B, SHA-256 `046c74b666ae10717ce06318c58abbfa4ccc0ce8a5821092306e9ee080fc9453`, + `USB_RECOVERY.zip`. Hardware validation owner-only via OTA from 1.4.54.

## Latest firmware work — 2026-12-15: constructor step 1 repairs — uptime, partition badge, /api/system, live log (v1.4.54)

- Owner hardware report on 1.4.53: uptime stuck at «—», «Плата и память» showed Ошибка/Загрузка…, «Живой лог» empty. Causes found in code: portal read `uptime_sec` while `/status` sends `uptime` (seconds); `/api/system` built pretty JSON in a 3072-byte document (board+storage+partitions overflow → truncated invalid JSON → browser parse error); the log ring buffer was fed only on poller failures (`main.cpp` `Poller fail` was the sole `noteLog` caller besides stats setters), so it was effectively empty.
- Fixes: `/api/system` doc 8192 + compact `serializeJson`; `noteLog` wired to poller fail→ok transition, transport init failure/reconnect, discovery pause, AutoConfig verified, Wi-Fi sta events, MQTT connect/fail (`main.cpp`, `NetworkManager.cpp`); portal uptime uses `s.uptime` with ч/мин formatting; new topbar badge «Раздел: Основной (app0)/Аварийный (app1)» from `/status` `partition_name`/`partition`; `loadSystemInfo` catch now writes the error into `sys-body` instead of leaving «Загрузка…». Version 1.4.54.
- Status: PR #46 CI green (runs 49475682644/49475675689); release `v1.4.54-firmware` published from tag `acd8d66` (run 49475924058, asset pair checksum-verified): `firmware.bin` 1,587,920 B, SHA-256 `1214a106cbe7b5cae7ad972eeb5ebbd25098ba7ac0430489af8c3d5fd5983c35`, + `USB_RECOVERY.zip` (app0 @ `0x20000`). Hardware recheck owner-only via OTA from 1.4.53.

## Latest firmware work — 2026-12-15: constructor step 1 — only the System menu (v1.4.52)

- Owner decided to rebuild the portal constructor-style from the bottom: remove all menu items, start with a single group «4. СИСТЕМА (Диагностика)» with three subitems (Живой лог / QR-конфиг / Обслуживание); Raw Modbus deliberately excluded. Sections will be added back one by one.
- Sidebar is now one expandable group (`toggleSysGroup`, subitems `sys-log`/`sys-qr`/`sys-service` via the existing `switchTab` mechanism). Overview/Inverter/Bridge sections and their JS (settings/cloud forms, diagnostics scan, history, security unlock) were removed from the page (63,749 → 30,642 B HTML); the QR card was moved out of the bridge tab into `sys-qr` (topics now derived from `/status` device_id in `loadQrTopics()`; `updateTopics`/cloud-save code deleted).
- Обслуживание gains JSON restore (`importConfig`): posts an exported `/api/config` JSON back through the existing `/save?format=json` full_config path; passwords are absent from exports and are not overwritten. OTA card (upload, slot switch, reboot) and board/memory + export card kept as-is.
- CI portal checks updated to the constructor contract (`.github/workflows/firmware-build.yml` + `portal_security_regression.py`; backend iterator/re-lock asserts unchanged). Version bumped to 1.4.52.
- Status: local build, host tests, autoconfig test, portal JS/structure checks pass; PR #46 CI green (runs 49471973431/49471985981). Release `v1.4.52-firmware` published from tag `a50b564` (release runs 49472311613 push + 49472322609 dispatch, asset pair checksum-verified): `firmware.bin` 1,586,880 B, SHA-256 `5c88771b3a771f4975e4460f37e8e1655554d9406e8046608b8a841b5163526a`, plus `SHA256SUMS.txt` and attached `USB_RECOVERY.zip` (DIO/40 bootloader, partitions app0 @ `0x20000`). Hardware validation owner-only: flash via OTA from the 1.4.51 portal (same partition layout) and check the single System menu with its three subitems. v1.4.52 flaw found on hardware screenshot: `importConfig` had been inserted after `</html>` by the surgery span logic (exportConfig was the last function), so the browser rendered its source as page text; fixed in v1.4.53 (commit `0f4ef64`, regression guard added to `portal_security_regression.py`), released as `v1.4.53-firmware` (firmware.bin 1,586,880 B, SHA-256 `2dc1d63a1ebb75d938cadfbe69fec5c18e7107bf5b6842fdf56752909c8b415a`, + `USB_RECOVERY.zip`).

## Latest firmware work — 2026-12-15: combined portal (fork/esp32-portal + v1-portal)

- A parallel agent branch `v1-portal` (`41119b8` portal, `81026f4` markup aligned to the original portal regression checks, `dc6a3cf` CI branch trigger, `4bf6e10` AutoConfigPolicy test fix; CI run 49467193646 green) built the same mockup visual but fully wired to v1 functionality: settings save (`/save?format=json`, full_config), security unlock, register-scanner diagnostics, cloud/QR, OTA status/switch, history chart. Per owner instruction the efforts are combined on `fork/esp32-portal`:
- Their `PortalPage.h` adopted wholesale as new source `firmware/data/web/index.html` (extracted verbatim, 63,749 B) and re-embedded via `firmware/tools/build_portal.py`; original CI portal checks restored (`.github/workflows/firmware-build.yml` from `v1-portal` with trigger renamed to `fork/esp32-portal`, `firmware/test/portal_security_regression.py` original); AutoConfigPolicy test fix cherry-picked (`4bf6e10`: `candidatesFound(2,0)` now expects `verifying` since v1.4.48 learns SN during verification — this also un-reds main-line CI).
- My visual-only portal (released as v1.4.50) is superseded by this combined build; version bumped to 1.4.51. The earlier read-only-disabled write controls are replaced by the v1-native gated flows (read_only re-lock on save, PIN unlock, WriteGuard unchanged in backend).
- Status: local build/tests pass; PR #46 CI fully green (runs 49469607542/49469614042, autoconfig fixed). Release `v1.4.51-firmware` published from tag `c92342f` via dispatch run 49470176897 (release workflow root-sync hardened in `419017e`: build the sync commit on `origin/main`, no rebase): `firmware.bin` 1,619,984 B, SHA-256 `92e4591b83a317d113d4faf631cb8ee25f4bf44548d10cca1990a8d1ab509c8a`, plus `SHA256SUMS.txt` and an attached `USB_RECOVERY.zip` (DIO/40 bootloader, partitions app0 @ `0x20000`). Supersedes the visual-only v1.4.50 release. Physical hardware validation still owner-only (v1.4.50 already booted on the owner's board; autoconfig found the logger at `192.168.25.14`).

## Latest firmware work — 2026-12-15: fork/esp32-portal — new ESP32 portal visual on the v1.4.49 line

- Owner decision (2026-12-15): the GyverHub v2 experiment is abandoned; nothing is taken from it. Fork branch `fork/esp32-portal` bases on `origin/main` (`b346bb4` = v1.4.49 `ae0399e` + SG04LP3 read-only profile). No Gyver* mentions in fork code (grep over `firmware/src`, `firmware/include`, `firmware/data/web`, workflows: clean).
- Backend unchanged: same single poller/transport, `partitions.csv`, board flash settings, read_only/WriteGuard. Only the portal page is replaced. v2 line note: `v2.0.7-firmware` was still published from the old v2 branch before the pivot (firmware.bin 1,204,272 B + `SHA256SUMS.txt` + `USB_RECOVERY.zip`, release workflow 49464032495); existing tags/releases untouched.
- New portal source: `firmware/data/web/index.html` (owner-provided mockup adapted), embedded into `firmware/src/web/PortalPage.h` by `firmware/tools/build_portal.py`. Four tabs: Обзор / Инвертор / Мост / Система.
- Data wiring (visual step): Overview cards + energy-flow SVG poll real `GET /api/live` fields (null stays "—", never invented); topbar badges from `/status` (transport, RSSI) and `/api/cloud/status` (MQTT/TLS); System log console polls `/api/log` (lines classified by keyword); OTA posts to existing `/update`; settings export downloads real `GET /api/settings`; reboot uses existing `GET /reboot`.
- Deliberately not wired yet (next steps): all inverter writes (work mode, battery limits, TOU, GEN port, Grid Charge, raw FC16) render disabled with a read-only banner — writes stay forbidden until a model-verified write map (AGENTS.md). Bridge/Wi-Fi/MQTT values are read-only; QR panel shows config readiness from `/api/cloud/qr-config` instead of the mockup's fake QR matrix; no demo telemetry anywhere (mockup `startDemo` removed).
- CI updated to the new portal contract: `.github/workflows/firmware-build.yml` portal validation (live/log/cloud endpoints, read-only banner, no demo mode, unique IDs, tab targets, `getElementById` refs) and `firmware/test/portal_security_regression.py` (backend iterator + re-lock asserts kept). Obsolete old-portal assertions (full_config form, unlockWrites wording, `page-`/`data-page` nav) removed for the fork.
- Version bumped to 1.4.50 (`firmware/include/version.h`). Local pio build and host tests pass (see commit). Release `v1.4.50-firmware` published 2026-12-15 from tag on `e0f6aec` via release workflow run 49466235690 (after fixing its shallow-checkout root-sync push, commit `603ed5e` on this branch; tag unchanged): `firmware.bin` 1,604,576 B, SHA-256 `6068016ba97da476e5a3deddcda34ae34a2ef8668e9bbcd47b8c093e00b977b7`, plus `SHA256SUMS.txt`; root `firmware.bin` synced to main by the workflow (`9e77c1d`). Build layout is this branch's `partitions.csv` (app0 @ `0x20000`, slot `0x1D0000`). Physical ESP32-S3 validation pending owner flash: AP association, then `http://192.168.4.1/` all four tabs.

## Latest firmware work — 2026-12-17: fixed manifest.json generation in release workflow

- Fixed manifest.json generation paths in release workflow: corrected firmware.bin paths from `firmware.bin` to `../firmware.bin` when generating checksums in release/ directory
- Added debug output to track manifest.json generation and file sizes
- manifest.json now properly published with releases for future OTA update checks
- Successfully built firmware v1.4.50 (1,604,576 bytes) with local PlatformIO build
- Test release v1.5.27-firmware created, workflow needs manual trigger via GitHub UI for final verification

## Latest firmware work — 2026-12-14: SG04LP3 read-only profile + block cold cadence

- Transferred the safe, read-only parts of FMDHET/deye-inverter-modbus-master into the existing DeyeProtocol poller. No eModbus dependency and no second Modbus client were added (`AGENTS.md` forbids a second poller/client).
- New profile `deye_sg04lp3_lv_readonly`: HOT 586..638 (53 regs), COLD 500..558 (59), COLD2 644..683 (40), serial 3..7. Decodes into the existing `pv`/`battery`/`grid`/`load`/`temp` JSON shape.
- It is read-only: `readSettings` and every write path still reject non-legacy profiles, so WriteGuard, the whitelist and read-back are untouched.
- Model selector: `sg04lp3_eu` and `sg05lp3_sm2` now select this profile instead of `identity_only`; other LP1/H3 models remain identity-only.
- Block cadence: `poll_cold_every` (0 = auto = once per 60 s, 1..100 = explicit cycles) drives HOT every cycle and COLD/COLD2 every N cycles. The web UI exposes it next to the poll interval; the default behaviour is unchanged.
- Transport capability: `IModbusTransport::maxBlockRegisters()` (default 64, BLE 16) lets `readBlockChunked()` split the wide LP3 blocks without changing LP1/BLE behaviour.
- Deliberately not done: FC06 writes. The FC10 block is a policy gate for unverified models, not a protocol limitation; adding FC06 would bypass it. The deployed unit is **SUN-12K-SG02LP1-EU-AM3** (single-phase LP1), while the FMDHET map is three-phase LP3, so its TOU/current registers must not be written to this inverter.
- MQTTS direct mode already exists in firmware (port 8883 with `/certs/ca.crt`, or explicit `mqtt_allow_insecure`). The Flutter app still has only REST/WS and no MQTT client dependency.
- **Not built, not flashed, not validated on hardware** — per the owner's request this change set was prepared without a PlatformIO build.

## Latest firmware work — 2026-12-13: v1.4.40 UI consolidation + Wi-Fi/Watchdog stability

- PR merged into `main` at `c1c3699`; release [`v1.4.38`](https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.38) published with `firmware.bin` (1,589,053 bytes) and `SHA256SUMS.txt` (79 bytes). Tag points to commit `c1c3699`.
- **SolarmanV5Transport**: Late reply filter (tracks last 8 sequence numbers; drops stale frames), SN adoption protection (requires 3 consecutive frames with same SN before adopting), RTT logging.
- **NetworkManager**: WiFi event handlers for reconnect/disconnect tracking with reasons; WiFi.setSleep(false) for Solarman V5 stability.
- **RuntimeStats**: Wi-Fi metrics (reconnects counter, quality classification: excellent/good/fair/weak/critical, last disconnect reason); heap metrics (internal free, PSRAM free, internal minimum, internal largest block).
- **WebServer /status**: Added heap_internal, heap_psram, heap_min_internal, heap_largest_internal, wifi_quality, wifi_reconnects, wifi_last_disconnect_reason, supervisor_reason, reboot_count_30min.
- **Watchdog**: Timeout increased to 60s to accommodate slow operations.
- **Host tests**: All passed (test_link, test_ota_boot, test_ota, test_scale, test_solarman_frames, test_wifi).
- **CI**: Firmware build SUCCESS (Actions run link needed after push).
- **Version**: 1.4.38 in `firmware/include/version.h` only. `partitions.csv`, flash mode/frequency unchanged.
- **⚠️ Not validated on hardware**: This build has not been tested on physical hardware with a real logger/inverter.
- Changed firmware files: `firmware/src/transport/SolarmanV5Transport.h/.cpp`, `firmware/src/network/NetworkManager.cpp`, `firmware/src/diag/RuntimeStats.h/.cpp`, `firmware/src/web/WebServer.cpp`, `firmware/src/main.cpp`, `firmware/include/version.h`, `RELEASE_NOTES.md`.

This file is the shared operational handoff for parallel agents. Read it before changing firmware, register maps, the web UI, OTA, or release automation. Update it in the same PR as any material project change.

## Latest firmware work — 2026-12-11: v1.4.28 unified dark Portal

- This feature branch was based on v1.4.27 `main` and has now incorporated the concurrent `main` commits through `d00580898c36` (Android shell 0.11.1). Android source changes and the updated Android release notes are preserved.
- PR [#31 — v1.4.28 native dark Portal](https://github.com/Ponamarenko/deye-hub/pull/31) merged into `main` at `09bc7bcb0a83a20e762aab89f56348988e7da935`; release [`v1.4.28-firmware`](https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.28-firmware) published with `firmware.bin` (1,563,056 bytes) and `SHA256SUMS.txt` (79 bytes) only. Tag points to the PR merge commit. Root `firmware.bin` synced to `main` by release workflow commit `d88a3bd5ae9cd8cc9c8426f81148a74a30a09984`.
- `PortalPage.h`: OTA and Cloud are native Portal sections; iframe and obsolete mobilebar are removed. OTA upload uses the existing POST /ota multipart endpoint and the existing inactive-slot validation/switch logic. Cloud form, status polling, TLS/CA and explicit QR generation are inside Portal.
- `WebServer.cpp`: GET /ota and /cloud redirect to Portal; POST upload remains intact. Added authenticated non-secret /api/cloud/config, authenticated /api/system, and authenticated /api/security/unlock. Cloud CA file changes are rolled back if config persistence fails. Captive provisioning, save/reboot responses and 404 use dark styling.
- Security unlock changes only read_only/local_lock and restarts to apply runtime transport state. The exact AM3 profile remains unverified for inverter writes; WriteGuard, whitelist, ranges and readback are not bypassed. No Modbus write code was added.
- Board diagnostics expose ESP32 model/revision, CPU, flash, sketch space, heap/PSRAM, LittleFS usage and all flash partitions. SD is not configured; SPIFFS is not mounted. Local clock uses browser time only; no hardware RTC was added.
- Version is `1.4.28` in `firmware/include/version.h` only. `partitions.csv`, flash mode/frequency, OTA rollback and OTA transport are unchanged.
- Validation: PR firmware CI [run 48739554856](https://github.com/Ponamarenko/deye-hub/actions/runs/48739554856) SUCCESS; main firmware CI [run 48739778151](https://github.com/Ponamarenko/deye-hub/actions/runs/48739778151) SUCCESS; release workflow [run 48739800713](https://github.com/Ponamarenko/deye-hub/actions/runs/48739800713) SUCCESS. ESP32-S3 build, rollback SDK config, host logic tests, g++ scanner tests, Portal JavaScript syntax, route/DOM checks all passed. No physical ESP32-S3, LSW5 or AM3 hardware test has been performed.
- Changed firmware/UI/CI files: `firmware/src/web/PortalPage.h`, `firmware/src/web/WebServer.cpp`, `firmware/src/web/WebServer.h`, `firmware/include/version.h`, `firmware/RELEASE_NOTES.md`, `.github/workflows/firmware-build.yml`. Root release notes and this handoff were merged with the concurrent Android 0.11.1 documentation updates.


## Product and hardware context

- Repository: `Ponamarenko/deye-hub`.
- Device used by the owner: **Deye SUN-12K-SG02LP1-EU-AM3**, single-phase LV hybrid, three MPPT.
- Controller/logger: ESP32-S3 with a Deye/Solarman LSW5 Wi-Fi logger; the owner installs firmware manually using the device's OTA web interface.
- Confirmed physical logger identity supplied by the owner: logger SN `3576343262`, firmware `LSW5_32_5406_SS_04_00.00.00.0D`, STA IP `192.168.25.14`, MAC `74:E9:D8:40:47:12`; inverter SN shown by the logger page: `2507245705`. Do not confuse the logger SN with inverter SN.
- Logger page also reports AP SSID `AP_DEYA`, AP IP `10.10.100.1`, router SSID `F4A`, signal quality 100%, Remote Server A connected and B not connected.
- Agents are expected to implement, build, test, document, and publish. They do not physically flash the controller.
- Do not introduce Home Assistant into the deployed architecture. Third-party projects may be used as protocol research sources only.

## Current state — 2026-12-10

### Model selector and profile routing

- PR [#3 — concise inverter model selector and profile routing](https://github.com/Ponamarenko/deye-hub/pull/3) was merged into `main`.
- Merge commit: `7ce01da3e28ee3a8bfebd8024730fe5964a970b9`.
- Owner has confirmed that the dropdown with inverter model choices is visible in the web UI and looks good.
- Model selection is persisted and mapped to a profile identifier. Do not assume every dropdown option has a fully validated register map: unconfirmed models must remain identity-only/read-only candidates.
- The exact AM3 owner device has three MPPT. Do not show a fabricated PV4 channel.

### Register catalogs and documentation

- PR #4 was merged earlier; model matrix: [`docs/DEYE_MODEL_REGISTER_MATRIX.md`](DEYE_MODEL_REGISTER_MATRIX.md).
- Source-derived profile CSVs and their explanation: [`modbus-registers/data/profiles/README.md`](../modbus-registers/data/profiles/README.md).
- Catalogs include p1-0, p1-1, p1-2, p3-0, and p3-1. They are reference data, not blanket authorization to activate every field for every SKU.
- Important unresolved collision: LP1 address `0x00BD` / decimal 189 is described as PV4 power in TEXHiKA and an independent LP1 YAML source, while the legacy Deye Hub decoder has treated it as battery status. Do not trust either semantic without exact model-specific validation; never silently decode it as confirmed battery status.
- LP1 p1-0/1/2 share address definitions but can differ in scaling. LP3/HP3 share much of the P3 layout but LV/HV scales and calculated fields differ. Do not collapse scale variants without evidence.
- Machine-readable entity catalog from the app: [`modbus-registers/data/entity_catalog.json`](../modbus-registers/data/entity_catalog.json) and `.csv` (1447 rows). Field meanings and statistics: [`modbus-registers/docs/ENTITY_CATALOG.md`](../modbus-registers/docs/ENTITY_CATALOG.md). Rebuild with `node modbus-registers/scripts/extract_entity_catalog.js mobile/app/app/src/main/assets/entity-catalog.js`.
- In the source catalog, p1-0/p1-1/p1-2 are byte-identical (199 entities each). p3-0 and p3-1 are not: they differ in `today_losses_sensor` (p3-1 adds register 536) and `total_losses_sensor` (p3-1 adds 537, 538). Keep both variants; do not merge them.

### OTA and latest firmware release

- OTA workflow supports tags matching `v*-firmware*` and manual dispatch with an explicit tag. It builds from the selected source, publishes `firmware.bin` plus `SHA256SUMS.txt`, and syncs the root `firmware.bin` to `main`.
- Latest release: [`v1.4.6-firmware`](https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.6-firmware), PR [#8](https://github.com/Ponamarenko/deye-hub/pull/8), merge commit `226b22b47c757592d4551818a2b85b9febb56305`.
- Firmware asset: [`firmware.bin`](https://github.com/Ponamarenko/deye-hub/releases/download/v1.4.6-firmware/firmware.bin), 1,468,736 bytes; SHA-256 `41bfd12c3a25dd161d7c9986a9bdb9a762090e67003651c585e29eb06bf20c65`.
- Checksum file: [`SHA256SUMS.txt`](https://github.com/Ponamarenko/deye-hub/releases/download/v1.4.6-firmware/SHA256SUMS.txt).
- OTA release workflow: [Actions run 48473278876](https://github.com/Ponamarenko/deye-hub/actions/runs/48473278876) — SUCCESS.
- Build + host tests on merge commit: [Actions run 48473271397](https://github.com/Ponamarenko/deye-hub/actions/runs/48473271397) — SUCCESS.
- Root `firmware.bin` sync commit: `5928bd5df8a4a35603c590944af3efdcefdf96bb`.
- Owner installed v1.4.6 through OTA. PV1/PV2/PV3 values are now visible and no longer disappear, but discovery still lists 192.168.25.14 (the known LSW5) and 192.168.25.1 as unverified TCP 8899 candidates with no MAC/SN. The .1 address is not classified as a logger; it is only an unverified open-port candidate.
- Owner reports occasional "Дані застаріли"; last good values should remain visible and must not be replaced with zero.
- v1.4.7 implementation in PR #9: alternate LSW5 HTTP identity paths, no selection of unverified candidates, and slow SG02LP1-family energy counters/temperature.

## Safety and implementation constraints

1. Keep all unconfirmed profile tables read-only. Existing write paths must remain gated; no FC06/FC16, TOU, work-mode, charge-current, or other inverter writes as part of this task.
2. Never infer exact register maps or scaling solely from a model-family label. Preserve confidence classifications and source evidence.
3. Preserve the single existing Modbus polling owner/client. Do not add a competing poller.
4. Missing/unavailable values remain null/unavailable, never synthetic zero.
5. Use the actual three-MPPT capability of the owner's 12 kW AM3 model; do not surface unsupported PV4.
6. Avoid destructive configuration migrations and changes to inverter settings. Back up before any approved production configuration change.

## Next engineering priorities

1. Owner installs [v1.4.6-firmware](https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.6-firmware) through the logger OTA web interface.
2. Verify the scan now identifies logger SN `3576343262`, MAC `74:E9:D8:40:47:12`, and inverter SN `2507245705` rather than leaving the device as an unverified TCP candidate.
3. Verify the newly exposed state, PV daily energy, and PV1–PV3 voltage/current values against the inverter page; report any absent or implausible field without substituting zeros.
4. Continue the AM3 register audit, keeping the 189 conflict, scale conflicts, TOU and writes disabled until exact evidence is available.
5. Build a profile-level test matrix: selected model → selected profile → enabled register groups → decoder/scaling → UI fields. Include negative tests for identity-only models and unsupported PV channels.

## Work log

### 2026-12-13 — v1.4.49 HTTP identity in discovery

- Owner data on 1.4.48: candidate 192.168.25.14 TCP ok, V5 probe SN=0 -> timeout 0 bytes. LSW5 fw5406 does not answer V5 frames with wrong/zero SN, so reply-learning cannot bootstrap. Restored HTTP identity (status.html/index_cn.html, Basic auth only after 401, cover_mid/webdata_sn parsing) from documented prior art, wired into verification + discoverAll, added optional SN input to discovery UI. Host tests passed. Not validated on hardware.

### 2026-12-13 — v1.4.48 discovery batching/serial probe

- Owner status on 1.4.47: TCP scan found 192.168.25.14 after 91 s, verification snapshot still v5=not_tried/state=need_sn. Fixed batch select to resolve all pending sockets until deadline, probe serial regs 0x0003 first for SN learning, candidatesFound always verifying. Host tests passed. Not validated on hardware.

### 2026-12-13 — v1.4.47 discovery hang fix

- Owner screenshot: Поиск логгера stuck at уже выполняется; settings block correctly reported transport not connected. Search could run many minutes (scan 60s + retry 120s + verify up to 5 candidates x 3 rounds x 25s) or wedge with autoConfigTaskRunning stuck. Added stale (>3min) cancellation, 90s verify budget, retry cap 60s, UI attaches polling to an already-running search. Host tests passed. Not validated on hardware.

### 2026-12-13 — v1.4.46 discovery button fixes

- Owner screenshot: Поиск логгера always rejected with generic message; Запросить settings silently queued with no transport. Root causes: MIN_SCAN_INTERVAL applied to manual searches too, retry pass stopped at first open port (router), settings refresh had no transport check. Fixed all three + UI polling of discovery status and settings result follow-up. Host tests passed. Not validated on hardware.

### 2026-12-13 — v1.4.45 discovery fix + scanner verify/report + log

- Discovery: 1000ms TCP timeout + 1800ms retry pass; verification accepts learned logger SN when configured SN=0 (3 probe rounds), extracts inverter serial from 0x0003-0x0007, exposes sn/inverter_serial on discovery candidates, saves learned SN+IP. Scanner: error classification, verify pass (stable/unstable), /api/diagnostic/report anchor scoring (candidate only). /api/log ring buffer (64 events). Docs: LOGGER_SINGLE_CLIENT.md + HA MQTT YAML example. Host tests passed, build 1,595,936 B SHA256 7ed53ce2...29f7. Not validated on hardware; owner to retest discovery on LAN.

### 2026-12-13 — v1.4.44 stability + scanner decoders

- Decoder fixes from owner scans (low-word-first totals, 0x004E not U32, battery current 0.1A, ASCII serial). Scanner count from sizeof (127), PSRAM results, 150ms pacing, 5-timeout stop, RSSI/heap start guards, export all rows. Separate scanner task. Transport counters + contention flag in /status.solarman. Supervisor escalation in watchdog with NVS reboot limit 3. UI: removed history/telemetry cards and Управление tab (cards moved to Диагностика). Host tests passed; build 1,588,416 bytes SHA256 370cf1e2...00550c. Not validated on hardware.

### 2026-12-13 — v1.4.43 fixed portal layout

- Root cause of stacked pages: extra `</div>` in inverter card in PortalPage.h closed `.shell` early. Fixed, merged transport/polling into inverter tab and cloud into server tab, removed empty Плата/Журнал pages. Verified div balance and no duplicate ids. Host tests passed. Not validated on hardware; user to flash and confirm `/status` fw_version 1.4.43.

### 2026-12-13 — v1.4.39 Transport stability fixes

- PR merged into `main` at `9a95655`; release [`v1.4.39`](https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.39) published with `firmware.bin` (1,589,097 bytes) and `SHA256SUMS.txt` (79 bytes). Tag points to commit `9a95655`.
- **SolarmanV5Transport**: Increased read attempts from 3 to 5 with progressive delay (100ms, 200ms, 300ms, 400ms, 500ms); increased V5 response budget from 1500ms to 2500ms for slow LSW5 logger responses.
- **Config**: Default transport timeout increased from 1500ms to 5000ms.
- **Host tests**: All passed (test_link, test_ota_boot, test_ota, test_scale, test_solarman_frames, test_wifi).
- **Version**: 1.4.39 in `firmware/include/version.h` only. `partitions.csv`, flash mode/frequency unchanged.
- **⚠️ Not validated on hardware**: This build has not been tested on physical hardware with a real logger/inverter.
- Changed firmware files: `firmware/src/config/ConfigManager.h`, `firmware/src/transport/SolarmanV5Transport.cpp`, `firmware/include/version.h`, `RELEASE_NOTES.md`.

### 2026-12-11 — v1.4.29 security/partition maintenance (PR pending)

- Based on current main after incorporating concurrent commits through d1b339d1b1013a9bb5d7dcdfdb8f501c6c4ff20c; no Android changes were overwritten.
- /api/system now retains the original esp_partition_find() iterator and releases it with esp_partition_iterator_release(originalIterator) after enumeration. This API is documented in ESP-IDF v4.4. Source: https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-reference/storage/spi_flash.html
- Security combined action label changed to “Снять read_only / local_lock”. UI explicitly states that regular Portal saves containing full_config set read_only=true again; this policy is intentionally unchanged in this patch.
- AM3 sg02lp1_am3 profile remains unverified for writes. No profile gate, WriteGuard, whitelist, register map, Modbus write path, partitions.csv, flash settings, or OTA rollback behavior changed.
- Added firmware/test/portal_security_regression.py and a CI step. It checks source-level iterator release, preserved full_config behavior, and UI wording. It cannot prove runtime heap stability; repeated /api/system GET/heap observation requires the physical ESP32-S3 and remains pending.
- Version 1.4.29 in firmware/include/version.h. No firmware release has been published for this patch. CI/PR links will be added after Actions completes.


### 2026-12-11 — android-shell 0.11.2: відновлено міст window.Native, камера, кнопка конфігурації

- Владелец повідомив: камера все ще не запитує дозвіл і не знаходить інвертор у сканері; на головному екрані зникла кнопка конфігурації.
- Корінь: Android-міст вводився під ім’ям `DeyeHub`, а `deye-hub-extras.js` шукав `window.DeyeHubNative`. Через це `bridge` був `null`, і кожен виклик `window.Native.*` (зокрема `scanQr` і `connect`) нічого не робив.
- Виправлено: міст вводиться під `DeyeHubNative` (і додатково під `DeyeHub`); `extras.js` шукає міст ліниво при кожному виклику.
- Сканер: запит дозволу на камеру відкладено до прив’язки `PreviewView` (`post`), щоб діалог дозволу з’являвся стабільно.
- Версія: `versionName` 0.11.2, `versionCode` 15.
- Перевірено: `node --check deye-hub-extras.js` — OK; `./gradlew assembleDebug` — BUILD SUCCESSFUL. На телефоні, камері та логері не перевірено.
- Реліз: https://github.com/Ponamarenko/deye-hub/releases/tag/v0.11.2-android, файл `app-debug.apk`.

### 2026-12-11 — android-shell 0.11.1: сканер — камера, дозвіл, галерея, розпізнавання QR

- Владелец повідомив: камера не відкривається і навіть не запитує дозвіл; просить додати вибір уже збереженого фото з галереї; щось зламалось у механізмі розпізнавання.
- `QrScanActivity.kt`: запит дозволу переведено на `ActivityResultContracts.RequestPermission()` (стабільніше, ніж `requestPermissions`); якщо дозвіл вже є — камера відкривається одразу; при помилці відкриття показується текст помилки.
- Додано кнопку «Вибрати фото з галереї» (`ActivityResultContracts.GetContent`); фото розпізнається тією ж моделлю ML Kit через `InputImage.fromFilePath` (EXIF враховується).
- Виправлено обробку зображення з камери: `InputImage.fromMediaImage` з урахуванням повороту; помилки розпізнавання тепер показуються.
- Версія: `versionName` 0.11.1, `versionCode` 14.
- Перевірено: `node --check deye-hub-extras.js` — OK; `./gradlew assembleDebug` — BUILD SUCCESSFUL. На телефоні, камері та галереї не перевірено.
- Реліз: https://github.com/Ponamarenko/deye-hub/releases/tag/v0.11.1-android, файл `app-debug.apk`.

### 2026-12-11 — android-shell 0.11.0: прямое подключение возвращено, свой сканер QR

- Владелец сообщил: сканер QR не открывает камеру, и что в 0.10.0 я заменил родное прямое подключение на настройки MQTT. Попросил вернуть прямое подключение, а Deye Hub добавить отдельным пунктом.
- Причина: в `deye-hub-extras.js` `window.Native.connect` открывал диалог Deye Hub, поэтому кнопка «Підключитися» не запускала обмен с логером.
- `Native.connect(form)` снова передаёт форму в мост. Новый `DirectLink.kt`: read-only опрос логера по FC 0x03 (0x003B/0x0096/0x00A6/0x00B6), два транспорта — SolarMan V5 (0xA5…0x15, Modbus RTU + CRC16, 3 попытки на сокет) и Modbus TCP (MBAP). Карта регистров и разбор кадров перенесены из `firmware/src/protocol/DeyeProtocol.cpp` и `firmware/src/transport/SolarmanV5Transport.cpp`. Отдаёт штатные `onActiveDevice`/`onTelemetry` каждые 5 с; последнее прямое подключение повторяется после перезапуска (`source_kind=direct`).
- Deye Hub теперь отдельный пункт: кнопка «Deye Hub · плата або сервер MQTT» после штатных трёх вариантов в диалоге «Підключення». Мост: `hubConfig`/`hubSave`/`hubConnect` для Deye Hub, `connect` — только прямое подключение.
- QR: вместо `play-services-code-scanner` свой экран `QrScanActivity` (CameraX + встроенная модель ML Kit `barcode-scanning`), дозвіл `CAMERA` в манифесте. Разбор QR-данных платы остался прежним (`applyQr`).
- Версия: `versionName` 0.11.0, `versionCode` 13.
- Проверено: `node --check deye-hub-extras.js` — OK; `./gradlew assembleDebug` — BUILD SUCCESSFUL; headless Chrome с заглушкой: `Native.connect` передаёт форму, пункт Deye Hub отдельный и вызывает только `hubConfig`, ошибок JS нет. На телефоне, логере и брокере не проверено. Масштаб мощности (×1/×10) и точность значений регистров не сверялись.
- Релиз: https://github.com/Ponamarenko/deye-hub/releases/tag/v0.11.0-android, файл `app-debug.apk` (31 384 650 байт).

### 2026-12-11 — android-shell 0.10.0: база ТЕХНІКА 0.9.27 без правок

- Владелец сообщил, что в сборке 0.9.x не работала ни одна кнопка, и попросил взять приложение из `mobile/test-apk/TEXHiKA-alfa` и не менять в нём ничего.
- `mobile/app/app/src/main/assets/` целиком заменён файлами из APK ТЕХНІКА 0.9.27-alpha build 58 (`diff -rq` без разницы). Удалены `native-bridge.js`, `connections-extra.js`, `style.css` и все правки в `index.html`/`app.js` — именно они ломали инициализацию страницы.
- Новый файл `assets/deye-hub-extras.js`: диалог «Deye Hub · MQTT» (плата по HTTP и брокер MQTT, поля пустые, импорт из QR) и `window.Native` только с теми методами, которые оболочка реально умеет. Файлы ТЕХНІКА не редактируются.
- `MainActivity.kt` переписан: WebView, `WebViewAssetLoader`, вставка `deye-hub-extras.js` через `WebViewCompat.addDocumentStartJavaScript` (фолбэк на `evaluateJavascript` в `onPageStarted`/`onPageFinished`), мост `DeyeHub.call`, чтение `/api/live` + `/status`, постоянный MQTT-сеанс, поиск устройств по TCP, QR через ML Kit.
- Версия: `versionName` 0.10.0, `versionCode` 12.
- Проверено: `node --check deye-hub-extras.js` — OK; `./gradlew assembleDebug` — BUILD SUCCESSFUL; страница в headless Chrome с заглушкой моста — `window.Native` создан, диалог Deye Hub и штатный диалог «Нові підключення» открываются, ошибок JS нет. На телефоне, плате и брокере не проверено.

### 2026-12-11 — android-shell 0.9.1: пустая заготовка MQTT

- Владелец попросил не привязывать приложение к EMQX Cloud и оставить поля пустыми: адрес, логин и пароль он вводит вручную или получает из QR-кода платы.
- Из `index.html` и `connections-extra.js` убраны все упоминания EMQX. Подсказки описывают MQTT 3.1.1 в общем виде.
- Добавлено поле «Префікс теми» (`mqttTopic`, по умолчанию `deye`). `readForm()` передаёт его как `mqttTopicPrefix`; мост уже сохранял это значение в `SharedPreferences`.
- `prefillMqtt()` восстанавливает сохранённые пользователем значения, включая префикс темы; встроенных адресов и учётных данных нет.
- Переключатель TLS связан с портом: 8883 при TLS, 1883 без TLS; порт остаётся редактируемым.
- Версия: `versionName` 0.9.1, `versionCode` 11.
- Проверено: `node --check` для `app.js` и `connections-extra.js` — OK; `./gradlew assembleDebug` — BUILD SUCCESSFUL. На телефоне, плате и брокере не проверено.
- Релиз на GitHub: тег `v0.9.1-android` (коммит `db821e6`) и файл `app-debug.apk` — https://github.com/Ponamarenko/deye-hub/releases/tag/v0.9.1-android

### 2026-12-11 — android-shell 0.9.0: облако EMQX, ручные настройки и QR

- В форму «Сервер MQTT» добавлены поля логина, пароля и переключатель TLS (`index.html`, `connections-extra.js`). Без них ручное подключение к EMQX Cloud было невозможно: мост читал `mqttUsername`/`mqttPassword` из формы, но полей не было.
- `app.js readForm()` передаёт `mqttUsername`, `mqttTls`, `mqttTopicPrefix` и `mqttPassword` только если поле пароля не пустое. Пустое поле сохраняет прежний пароль в `SharedPreferences`.
- `setTransport()` для MQTT ставит `inputMode=text`, `maxLength=128` и подпись «Device ID»: раньше поле SN требовало только цифры и обрезало Client ID до 10 символов.
- `prefillMqtt()` заполняет форму сохранёнными значениями через `Shell.call("getMqttConfig")`; мост теперь возвращает `user`, `topicPrefix`, `hasPassword`.
- QR-импорт (`scanCloudQr`) дополнительно отдаёт `user` и `topicPrefix`; пароль остаётся только в `SharedPreferences` и в поле формы не попадает.
- `MainActivity`: вместо `mqttConnectAndRead`/`mqttRefreshAsync` (новое подключение каждые 5 с) — постоянный сеанс `startMqttSession`/`mqttSession`/`stopMqttSession`: CONNECT, SUBSCRIBE `deye/<id>/telemetry`, PINGREQ каждые 30 с, переподключение с паузой 2..30 с. `handleMqttPayload` разбирает сообщение и отдаёт `onTelemetry`.
- Версия: `versionName` 0.9.0, `versionCode` 10.
- Проверено: `node --check` для `app.js` и `connections-extra.js` — OK; `./gradlew assembleDebug` — BUILD SUCCESSFUL. На телефоне, плате и в EMQX Cloud не проверено. Адрес развёртывания `j177d124` не вшит: его вводят вручную или берут из QR платы.

### 2026-12-10 — каталог сущностей ТЕХНІКА в `modbus-registers`

- Новый скрипт `modbus-registers/scripts/extract_entity_catalog.js`: вычисляет профили из `assets/entity-catalog.js`, пишет `data/entity_catalog.json` (все 5 вариантов, статистика, описание полей) и `data/entity_catalog.csv`.
- Первая версия скрипта сливала p3-0 и p3-1 по ключу `p3`, из-за чего терялся вариант и в `source_profiles` оставался только один профиль. Проверка показала: p1-0/1/2 идентичны, p3-0 и p3-1 различаются в двух записях (`today_losses_sensor` — добавлен регистр 536; `total_losses_sensor` — добавлены 537 и 538). Скрипт исправлен: хранит все варианты, пишет `identical_variants` и `families.*.differences_from`.
- CSV содержит только различающиеся варианты: p1-0, p3-0, p3-1 — 1447 строк.
- Документация: новый `modbus-registers/docs/ENTITY_CATALOG.md`, обновлён `modbus-registers/README.md`.
- Каталог только для чтения; запись в инвертор не включалась, значения на инверторе не сверялись.
- Проверено: `node --check` скрипта — OK; JSON читается через `require()`; CSV — 1447 строк.

### 2026-12-10 — android-shell 0.7.0: подключения, поиск, чтение с платы

- Типы подключения в диалоге «Нові підключення»: SolarMan V5, Modbus TCP, напрямую к инвертору, плата Deye Hub на ESP32 (HTTP `/api/live`+`/status`), сервер MQTT (`deye/<device_id>/telemetry`). Новый файл `assets/connections-extra.js`; `app.js readForm()` учитывает выбранный тип.
- Kotlin-мост `MainActivity`: `connect` сохраняет вид источника (`board`/`inverter-direct`/`mqtt`), IP платы или хост/порт/Device ID брокера. Опрос платы каждые 5 с как раньше; для MQTT — отдельный минимальный клиент MQTT 3.1.1 на сокете без новой зависимости.
- Поиск логгеров: мост отвечает на `discover(port, requestId)`: локальная подсеть телефона, UDP 48899, TCP-проверка порта по подсети, HTTP-пробы `/status`, `/api/live`, `/status.html`, парсинг SN (`cover_mid`/`webdata_sn`), результат через `onLanScan`. `scanWifi` пока возвращает пустой done-список.
- Чтение с платы: `/status.logger_sn` в прошивке — число, Kotlin читает `optLong` и строку; `fields.grid_connected` — boolean, Kotlin понимает Boolean и String.
- UI: убраны вкладка «Про програму» (`aboutTab`, `navAbout`) и кнопка «Звіт для підтримки» (`publicSupportButton`); обращения в JS защищены от null. Разделы «Експерт»/«Розробникам» открываются без пароля (`roleAccess`/`unlockExpert` всегда allowed/unlocked в мосте, `native-bridge.js` пробрасывает ответы в `onRoleAccess`/`onExpertAccess`).
- Версия: `versionName` 0.7.0, `versionCode` 8.
- Проверено: `node --check` изменённых JS — OK; `./gradlew assembleDebug` — BUILD SUCCESSFUL. На телефоне, плате, брокере MQTT и в реальной сети не проверено.

### 2026-12-10 — v1.4.10 + android-shell 0.4.0: меню Експерт/Розробникам

- Прошивка: зарегистрированы `GET /api/settings` и `POST /api/settings/refresh` в `WebServer::begin()`; версия 1.4.10. Чтение настроек по-прежнему отключено для семейного профиля (политика).
- Приложение: добавлены кнопки «Е» и «Р» в шапку. Пароли 5555 и 5552, 5 попыток, блок 30 000 мс, хранение разблокировки в `localStorage`.
- «Експерт» открывает экран чтения настроек через `/api/settings` (только чтение). «Розробникам» показывает отладочную информацию.
- В мост `Shell` добавлен `httpPost`. `versionName` = `0.4.0`, `versionCode` = `5`.
- Сборка: PlatformIO SUCCESS, host-тесты SUCCESS, `assembleDebug` SUCCESS. На телефоне и плате не проверено.

### 2026-12-10 — android-shell 0.3.1: проект приложения в `mobile/app`

- По просьбе владельца весь Android-проект перенесён из `android/` в [`mobile/app/`](../mobile/app). Старые записи ниже с путём `android/` — исторические.
- В папке теперь есть [`README.md`](../mobile/app/README.md) и [`CONSPECT.md`](../mobile/app/CONSPECT.md) — полный конспект приложения: структура, мост, поля, история, лицензии, ограничения.
- `versionName` = `0.3.1`, `versionCode` = `4`.
- Сборка из нового места проверена: `cd mobile/app && ./gradlew assembleDebug` — SUCCESS. На телефоне не проверено.
- Пустой каркас `mobile/pubspec.yaml` (Flutter) остаётся и не используется выбранным путём; не удалять без решения владельца.

### 2026-12-10 — v1.4.9 + android-shell 0.3.0: история за 24 часа

- Прошивка: `firmware/src/protocol/HistoryBuffer.cpp` — кольцо на 1440 точек, шаг 60 с. Запись из `main.cpp` после успешного цикла (`noteTelemetry`).
- В точку идут PV (сумма `pv1_w`…`pv3_w`), `load.power_w`, `grid.power_w`, `battery.power_w`, `battery.soc`. Непрочитанное — `INT16_MIN`/`-1`, в JSON это `null`.
- История в RAM, флеш не трогаем. Копия для сериализации — статический буфер (1440 точек ≈ 20 KB), не стек: стек веб-задачи меньше.
- Маршрут `GET /api/history?points=240` (по умолчанию 240 точек). Ответ: `{step_s, count, points:[[ts,pv,load,grid,battery,soc],…]}`. Ограничения доступа — как у `/api/live`.
- Оболочка: блок «История за 24 часа» с canvas. `app.js` грузит историю при раскрытии и при `resize`, рисует PV на левой шкале и SOC на правой 0–100 %.
- Проверено: сборка ESP32-S3 — SUCCESS; host-тесты — SUCCESS; `assembleDebug` — SUCCESS; в headless Chrome график рисуется на подставных точках. На плате не проверено.

### 2026-12-10 — android-shell 0.2.0: карта ТЕХНіКА в своей оболочке

- `card.js` Alpha 0.8.50 лежит в `android/app/src/main/assets/card.js` без изменений. Лицензия CC BY-NC-SA 4.0 (некоммерческое использование), текст рядом в `NOTICE-TEXHiKA.txt`.
- Слой совместимости `assets/app.js`: строит `hass = {states, user, language}` и `config` из `GET /api/live` → `fields`. Сущности — `sensor.deye_<поле>`, `binary_sensor.deye_grid_connected`. Каждый опрос — новый объект `states`, иначе карта не видит изменений.
- Ключи `config`: `inverter_count: "1"`, `inverter_model: "12"`, `inverter_phases: "1"`, `pv_inputs: "3"`, `inverter_status`, `pv_power`, `pv_1_power`…`pv_3_current`, `grid_*`, `battery_*`, `load_*`, `generator_*`, энергии. Для одного инвертора `inverterField(0, name)` возвращает имя как есть.
- Важно: модульные `<script type="module">` не грузятся с `file://` в WebView — карта использует `import.meta.url`. Поэтому страница отдаётся через `WebViewAssetLoader` (`androidx.webkit:webkit:1.12.1`), `android.useAndroidX=true`, адрес `https://appassets.androidplatform.net/assets/index.html`.
- Карта держит ширину LCD-макета 780 px; `fitCard()` масштабирует её под экран, `card-frame` держит высоту.
- Проверено: `assembleDebug` — SUCCESS (APK 2 015 071 байт); в headless Chrome с подставным ответом платы карта рисует PV 1.87 кВт и 86 %, пустые поля — «—», целиком видна при ширине 520 px. На телефоне и с платой не проверено.
- Тема «3D» требует файлов `3d-*.webp` из релиза карты; их нет, тема по умолчанию `classic`. История, меню «Експерт» и настройки инвертора в оболочку не входят.

### 2026-12-10 — android-shell 0.1.0: своя оболочка

- Шаг 3 плана: новый каталог `android/` — `WebView` + мост `Shell` (`getBaseUrl`, `setBaseUrl`, `httpGet`) + свой экран на `assets/index.html`.
- Данные: `GET /api/live` → `fields` (`docs/LIVE_FIELDS.md`), опрос 5 с, `null` показывается как «—».
- Мост нужен потому, что страница открыта из `file://`: прямой `fetch` к `http://192.168.25.136` запрещён.
- Вёрстка ТЕХНіКА не подключена. Её мост — другой: десятки методов `window.Native.<имя>`, свои колбэки (`onLoggerSetupState`, `onNotice`, `uiEvent`). Чтобы подключить `card.js`, нужен отдельный слой совместимости и фейковый `hass` (`states`), это следующая работа.
- Сборка: `cd android && ./gradlew assembleDebug`; JDK 21 + SDK 34 (build-tools 34.0.0) + Gradle 8.11.1. APK 820 385 байт. Запуск на телефоне и связь с платой не проверены.
- Кэшированный Gradle 8.13 на этой машине падает на старте (`HelpTasksPlugin`), 8.11.1 работает. Не переключайте wrapper на 8.13.

### 2026-12-10 — v1.4.7 implementation

- Owner reports v1.4.6 installed; PV1/PV2/PV3 remain visible, while logger search still returns unverified candidates at 192.168.25.14 and 192.168.25.1.
- UI selection is now gated on both `identity_verified=true` and a nonzero logger SN.
- LSW5 identity lookup tries `/status.html`, `/index_cn.html`, and `/`; Basic Auth remains challenge-gated for TCP candidates.
- Added slow FC03 read-only counters for battery temperature and battery/grid/load energy. These remain LP1 family reference values, not exact AM3-confirmed values. No write operations or disputed addresses were enabled.
- PR #9 CI and hardware validation are pending.

### 2026-12-10 — v1.4.8: плоские поля `/api/live` для карты ТЕХНіКА

- Цель шага 1 плана переделки под себя: `GET /api/live` должен отдавать значения под теми именами, которые ищет карта (`pv_power`, `grid_power`, `battery_power`, `load_power`, `battery_soc`, `pv_energy_today` и др.), чтобы карта работала без правок своих исходников.
- Имена взяты из самого файла карты `deye-lcd-tehnika.js` (репозиторий `hrudkaav/deye-lcd-tehnika`, ветка `main`, 754 729 Б) и совпадают со слагами имён профилей `ha-solarman`. Проверялись ключи `gaugeLayout`, `gridLayouts` и `energyKwh`/`gridValue`.
- Новый модуль [`firmware/src/web/LiveFields.cpp`](../firmware/src/web/LiveFields.cpp) только переименовывает уже прочитанный снимок: второго опроса регистров нет, `telemetry` в ответе не меняется, добавлен объект `fields`.
- Правило прежнее: непрочитанное значение — `null`, не ноль. Набор ключей постоянный.
- Таблица соответствия «поле карты → группа снимка → регистр → единица»: [`docs/LIVE_FIELDS.md`](LIVE_FIELDS.md).
- Снимок семейного профиля и старого профиля по-разному называет две группы ключей (`battery.temperature_c` против `battery.temp_c`, `grid.import_today_kwh` против `grid.today_import_kwh`). Слой читает оба варианта.
- На AM3 (профиль `deye_sg02lp1_family_candidate`, v1.4.7) заполнены PV-поля, `battery_soc`, `battery_voltage`, `battery_temperature`, `grid_voltage`, `pv_energy_today`, `pv_energy_total`, `grid_energy_today`, `load_energy_today`, `inverter_status`, `serial_number`. `grid_power`, `battery_power`, `load_power`, частоты, токи, генератор остаются `null`: эти регистры профиль не читает.
- Версия `1.4.8`. Сборка ESP32-S3 и host-тесты — см. `RELEASE_NOTES.md`; на плате и логгере не проверено.

### 2026-12-10 — TEXHiKA APK: exact expert password path

- The expert password is **`5555`**; the developer ("Розробникам") password is **`5552`**. Both are plain strings in `classes.dex`.
- **Confirmed by the owner on 2026-12-10:** both passwords open their sections in the installed app.
- Code path: JS `assets/expert.js` sends the typed value to `native('unlockExpert', password)`. `MainActivity$r.unlockExpert` posts `i4.run`, which calls `MainActivity$r.L(String)`.
- `MainActivity$r.L` calls `g6.a("expert", password, SystemClock.elapsedRealtime())`. In `g6.<init>` the expert gate `X$b` is built with `"5555"` and the developer gate with `"5552"`; `g6.a` picks the gate by role string.
- `X$b.d(password, now)` compares the string, counts errors, and after 5 wrong tries blocks for 30 000 ms. The error text is «Неправильний пароль. Після 5 спроб зачекай 30 секунд».
- On success the app writes `expert_unlocked = true` to `SharedPreferences`, so the unlock survives restarts; clearing app data or reinstalling resets the gate state.
- A separate `X$b("8888")` gate is stored in `MainActivity.C1` and is not the expert dialog.
- Re-checked by decompiling `classes.dex` from `mobile/test-apk/TEXHiKA-alfa` (build 58) with androguard 4.1.4.
### 2026-12-10 — v1.4.6: LSW5 identity verification and SG02LP1 read-only telemetry

- The owner's LSW5 page is HTTP Basic Auth protected. TCP 8899 finds the logger, but the previous TCP fallback requested `/status.html` without credentials and therefore left it as an unverified candidate.
- The status parser previously stopped at the first occurrence of a key. The page can contain an HTML element ID before the JavaScript assignment (for example `id="cover_mid"` before `var cover_mid = ...`), causing the parser to miss the actual serial. The parser now scans for a real assignment rather than failing on the first textual occurrence.
- TCP candidates are first checked without credentials. Factory Basic Auth is retried only if that candidate's `/status.html` explicitly responds with HTTP 401 and a Basic challenge. Configured-IP and UDP 6021 fingerprinted candidates retain their direct authenticated check. Successful identity still requires a valid numeric logger serial; MAC and inverter serial are extracted when present.
- SG02LP1 family read-only telemetry now reads the status register (59), PV daily energy and PV1–PV3 voltage/current (108–114), battery voltage/SOC and PV1–PV3 power (183–188), grid voltage (150), and total PV energy (96–97). Contiguous blocks reduce requests from 6/7 individual reads to 4/5 FC03 blocks per fast/slow cycle.
- Disputed register 189 (0x00BD), grid/CT/load power scale conflicts, battery-current scale conflicts, TOU, and all write paths remain untouched/disabled. PV4 is not exposed for the owner's 3-MPPT AM3.
- Version bumped to 1.4.6. PR #8 merged as `226b22b47c757592d4551818a2b85b9febb56305`; PR CI build + host tests passed (run 48472972412), merge-commit build + host tests passed (run 48473271397), OTA release passed (run 48473278876). Asset: 1,468,736 bytes, SHA-256 `41bfd12c3a25dd161d7c9986a9bdb9a762090e67003651c585e29eb06bf20c65`. Root binary synced in commit `5928bd5df8a4a35603c590944af3efdcefdf96bb`. Physical installation and device validation remain pending.


### 2026-12-10 — owner field result on 1.4.5: logger found

- Owner ran the search button on the board with firmware `1.4.5`. The Wi-Fi logger `192.168.25.14` was found and listed as `Deye Logger 1 · кандидат, нужна проверка`, method `tcp8899`.
- The owner then opened the physical logger page and supplied the exact identity: SN `3576343262`, MAC `74:E9:D8:40:47:12`, firmware `LSW5_32_5406_SS_04_00.00.00.0D`, inverter SN `2507245705`.
- Source diagnosis: TCP candidates were checked using `verifyStatusPage(r, false)`, which sent `GET /status.html` without Authorization. The page is Basic Auth protected, so the TCP search could find the device but could not confirm its identity.
- The page name can also differ: the LSW5 web UI opens on `/index_cn.html`.
- `docs/firmware-roadmap.md` now has a dated state section and a checked plan (1.1 done; next 1.2 identity by SN).
- No firmware change in this step; version stays `1.4.5`.

### 2026-12-10 — v1.4.5 firmware published

- PR [#7](https://github.com/Ponamarenko/deye-hub/pull/7) merged into \`main\` as \`6a18f7154456977c6748cc8ea3fc1cf7e0e7ecd4\`.
- ESP32-S3 build passed: [PR build run 48471287069](https://github.com/Ponamarenko/deye-hub/actions/runs/48471287069).
- OTA release [\`v1.4.5-firmware\`](https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.5-firmware) published successfully: [release workflow run 48471503699](https://github.com/Ponamarenko/deye-hub/actions/runs/48471503699).
- \`firmware.bin\`: 1,467,056 bytes; SHA-256 \`278ba71bb02f125225470798b75d9b7efb6786f6889aa0048cd290d20e9ef89f\`.
- \`SHA256SUMS.txt\` is attached to the GitHub Release.
- This release predates the owner's subsequent confirmation of the LSW5 identity. The v1.4.5 search found the logger IP but did not authenticate its status page; PR #8 addresses that gap.


### 2026-12-10 — расширение поиска Wi-Fi логгеров (v1.4.5, PR pending)

- Ветка \`feat/logger-discovery-udp6021\` добавляет третий способ обнаружения после UDP 48899: UDP 6021 с запросом \`AT+YZVER\`.
- Совместимый ответ \`+ok=<version>\` даёт IP и версию. Затем выполняется HTTP \`/status.html\` с Basic Auth \`admin/admin\`; при ответе 200 и валидном \`cover_mid\` фиксируются SN логгера, \`cover_sta_mac\`, \`webdata_sn\`, \`identityVerified=true\`.
- Если status page недоступна или пароль изменён, кандидат сохраняется как неподтверждённый: IP/версия доступны, MAC/SN остаются пустыми. Это намеренно исключает выдуманную идентификацию. TCP 8899-кандидаты также проверяются через эту страницу.
- Все UDP 6021-ответы сначала собираются в коротком окне, а HTTP-проверки выполняются после сбора, чтобы медленный первый логгер не скрыл остальные. UDP 6021 и TCP 8899 запускаются независимо от того, ответил ли UDP 48899: это собирает несколько логгеров и смешанные типы в одной сети. TCP-кандидат проверяется через `/status.html` без отправки пароля; если HTTP-идентификация не удалась, он остаётся явно неподтверждённым. Пароль admin/admin не отправляется произвольным адресам, найденным только по TCP 8899.
- API \`/api/discover/all\` отдаёт \`inverter_sn\`, \`version\`, \`source\`, \`identity_verified\`; веб-интерфейс показывает карточки нескольких найденных устройств и позволяет выбрать каждое отдельно.
- Протокольный источник: [mcirsta/deye-monitor — src/discovery.cpp](https://github.com/mcirsta/deye-monitor/blob/main/src/discovery.cpp). Там используется UDP 6021, \`AT+YZVER\`, ответ \`+ok=...\`, HTTP \`/status.html\`, поля \`cover_mid\`, \`cover_sta_mac\`, \`webdata_sn\`.
- Ограничение: данный метод документирован в независимом проекте для совместимых LSW-логгеров, но ещё не подтверждён на конкретном LSW5 firmware 5406 владельца. Factory Basic Auth может быть изменён; в этом случае устройство будет показано как кандидат без MAC/SN. Никакой аппаратной проверки не заявляется.
- Firmware version bumped to \`1.4.5\`. CI/build/release status: successful. PR #7 merged as `6a18f7154456977c6748cc8ea3fc1cf7e0e7ecd4`; firmware build passed in [Actions run 48471287069](https://github.com/Ponamarenko/deye-hub/actions/runs/48471287069). OTA release [`v1.4.5-firmware`](https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.5-firmware) published successfully by [release workflow 48471503699](https://github.com/Ponamarenko/deye-hub/actions/runs/48471503699). Asset `firmware.bin`, 1,467,056 bytes, SHA-256 `278ba71bb02f125225470798b75d9b7efb6786f6889aa0048cd290d20e9ef89f`; checksum asset `SHA256SUMS.txt` is attached to the release.


### 2026-12-10 — logger search, versions 1.4.2–1.4.4

- The owner's Wi-Fi logger (LSW5, firmware 5406, SN `3576343262`, `192.168.25.14`) does not answer UDP 48899, so the search now falls back to TCP 8899 across the local /24.
- `1.4.2`: TCP 8899 sweep added (`firmware/src/network/LoggerDiscovery.cpp`). Tag `v1.4.2-firmware`.
- `1.4.3`: per-address wait raised to 500 ms, 8 sockets at once, success checked with `getpeername`, configured `inverter_ip` probed first, error text reports address/socket counts. Tag `v1.4.3-firmware`.
- `1.4.4`: polling pauses during a search (`firmware/src/network/DiscoveryGate.*`, `main.cpp`), the configured logger is always listed when the board already talks to it, and `GET /api/probe?ip=…[&port=8899]` reports `ok`, `errno` and `ms` for one address. Tag `v1.4.4-firmware`.
- Field result on `1.4.3`: the router `192.168.25.1:8899` answered, the logger `192.168.25.14:8899` did not. Likely cause: the logger allows few TCP clients and polling held one. **Not confirmed on hardware yet**; the `/api/probe` reply is still pending.
- Decompiled `mobile/test-apk/TEXHiKA-alfa` (APK 0.9.27-alpha): expert password `5555`, developer password `5552`, 5 attempts then a 30 s pause (`g6`/`X$b` classes). Its logger search uses the same plan: UDP 48899 with `WIFIKIT…`/`HF-A11ASSISTHREAD`, then TCP 8899, identity confirmed by SN.
- No firmware build in this range was installed or validated on the board.

### 2026-12-10 — model selector, OTA workflow, release

- Merged selector/profile-routing changes (PR #3, `7ce01da`); owner confirmed the dropdown is visible in the UI.
- Merged OTA workflow repair (PR #5, `2ffd8e8`).
- Successfully published release `v1.4.3-firmware-r1` with `firmware.bin` and SHA-256 checksum.
- Hardware installation and physical validation remain pending.


### 2026-12-10 — v1.4.9: LSW5 HTTP identity parser compatibility

- Owner's LSW5 web interface opens without prompting for a password; Basic Auth is therefore not assumed to be the cause of failed identity verification.
- HTTP requests ask for uncompressed HTML, response limit is 24 KiB, and `cover_mid` accepts both JavaScript assignment and object/JSON property syntax.
- Candidate selection still requires an actually extracted numeric logger SN. MAC/SN are never synthesized; TCP candidates receive factory Basic Auth only after an explicit Basic 401 challenge.
- Modbus polling, register maps, and read-only safety boundaries are unchanged. ESP32-S3 build and host tests passed; physical installation and LSW5/AM3 validation are pending.

### 2026-12-10 — android-shell 0.5.0: диагностика связи

- Приложение показывает причину устаревания данных: при устаревших/отсутствующих данных запрашивается `/status` и в строку состояния добавляется `transport_error` и признак отсутствия связи с логгером.
- Статус кэшируется на 30 секунд.
- Экран графика показывает текстовую причину, если `/api/history` недоступен.
- Версия приложения в меню «Розробникам» обновлена до `0.5.0`; `versionName` = `0.5.0`, `versionCode` = `6`.
- Прошивка синхронизирована: `firmware.bin` обновлён до `1.4.10` (сборка ESP32-S3 — SUCCESS).
- Проверено: `./gradlew assembleDebug` — SUCCESS, `node --check app.js` — OK, сборка прошивки — SUCCESS. На телефоне и плате не проверено.
