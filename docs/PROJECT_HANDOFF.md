# Deye Hub — shared agent handoff

Last updated: 2026-12-15 (v2 branch, v2.0.7: single AP owner FallbackAp; release via tag workflow)

## v2.0 architecture (approved 2026-12-14)

- Branch `v2` from main. Clean break: PortalPage.h, /api/*, hand-written JSON status, old `deye/<id>/*` topics and HA Discovery are removed in later stages.
- Layers: engine (Solarman V5 / DeyeProtocol / scanner / discovery / supervisor, unchanged) -> adapter (cached telemetry, sendUpdate/sendGet, PairsFile) -> GyverHub (UI builder, MQTT/HTTP+WS) -> client (phone/PWA primary).
- Settings: full migration to PairsFile (LittleFS), bound to widgets; ConfigManager removed later.
- Cloud: vendored `HubMQTT` patched with `configSecure(host,port,login,pass,mode,clientId)`: mode 0 WiFiClient/TCP, mode 1 WiFiClientSecure setInsecure, mode 2 loadCACert("/ca.pem") from LittleFS; `state()` + `lastError()` decode PubSubClient codes; fixed ClientID from settings. Public-broker preset generates a random prefix; local portal protected by setPIN.
- QR = devLink() (`id/prefix/ip/http_port`, no password); settings import/export = GyverHub-config-export.json.
- Partitioning: `min_spiffs.csv` (2 OTA slots 0x1E0000 each, LittleFS 0x20000), littlefs filesystem, PSRAM enabled. NOTE: LittleFS 128 KB is tight for PairsFile + /ca.pem + logs — revisit if needed.

## Stage 1 completed — 2026-12-14

- Vendored GyverHub snapshot (archived repo, commit as of 2026-12-14) into `firmware/lib/GyverHub/src` with library.properties; restructured into `src/`.
- Patched `lib/GyverHub/src/esp/sync/mqtt.h`: configSecure(), TLS modes 0/1/2, loadCA() using WiFiClientSecure::loadCACert(Stream&,size_t), fixed clientId, state()/lastError() decoding.
- Added `firmware/src/v2_skeleton.cpp`: GyverHub instance, PairsFile, six-tab build() shell, v2Request() read_only gate and v2Setup/v2Loop (not wired into main.cpp yet — v1 firmware still active).
- platformio.ini: partitions = min_spiffs.csv, littlefs FS, GyverHub deps (StringUtils, Pairs, GSON, WebSockets).
- Build `pio run -e esp32-s3-supermini`: SUCCESS, Flash 84.4% (1,660,157 / 1,966,080), RAM 1.6% (132,160 B). Host tests: all passed.
- Not validated on hardware; v2 runtime not active until later stages wire v2Setup/v2Loop and remove old web/API.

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

### 2026-12-15 — v2.0.7: single AP owner (FallbackAp)

- Local `v2` had been accidentally reset to v1.4.49 (`ae0399e`) with one stray edit in an earlier session; restored to `origin/v2` (`a1f52a4`) before editing and discarded the stray edit. Prior release `v2.0.6-firmware` (target `a1f52a4`) was already published with `firmware.bin` (1,204,496 B), `SHA256SUMS.txt`, `USB_RECOVERY.zip`; Actions run 49324755324 (PR #42 build, head `7059bb6`) is green but published nothing (PR event). Root `firmware.bin` was stale (v2.0.2 asset, SHA256 `cf24ec9b...`); re-synced to the v2.0.7 release asset after publishing.
- Bug fixed: `connectWiFi()` started its own AP (settings `apSSID` default `"DeyeHub-"` / `apPass`) when the STA SSID was empty, and `setup()` then called `fallbackAp.start()`, reconfiguring the AP as `DeyeHub-XXXXXX`/`admin123` — two AP owners and a transient wrong SSID. `connectWiFi()` no longer calls `softAP`; FallbackAp is the single AP owner and `setup()` still calls `fallbackAp.start()` right after `connectWiFi()`, so with an empty SSID the AP (`DeyeHub-XXXXXX`/`admin123`, `192.168.4.1`) starts immediately. Configured-SSID behavior and the unconditional `WiFi.mode(WIFI_AP_STA)` before `hub.begin()` are unchanged.
- Removed stray `firmware/src/wifi/fix_fix.py` (one-off patch script with absolute path, accidentally committed).
- Verified from artifacts, not filenames: generated `partitions.bin` has app0 @ `0x10000` size `0x1E0000`, app1 @ `0x1F0000`, spiffs @ `0x3D0000`, coredump @ `0x3F0000` — the `min_spiffs.csv` layout the build embeds (`board_build.partitions = min_spiffs.csv`). The tracked `firmware/partitions.csv` (app0 @ `0x20000`) is NOT what the current build embeds; do not use its offsets for flashing v2 builds. USB recovery offsets: bootloader `0x0`, partitions `0x8000`, firmware `0x10000`.
- Version bumped 2.0.5 -> 2.0.7 in `firmware/include/version.h` (the `v2.0.6-firmware` tag carried version 2.0.5 inside). Existing tags/releases untouched.
- Release workflow run, asset sizes and SHA256 are recorded in the follow-up sync commit on this branch. Physical ESP32-S3 validation (AP association, HTTP at `192.168.4.1`, six tabs) remains owner-only and pending.

### 2026-12-14 — v2.274 release_mismatch investigation (packaging is correct)

- Owner flashed v2.0.0-v2.274 merged (SHA256 69fe701c... matches published), device still bannered 1.4.49 without setup[1] markers.
- Evidence: release firmware.bin (sha 2fdd5b10...) contains 2.0.0 and setup[1].."setup[7] strings; merged image app segment at 0x10000 byte-identical to firmware.bin, partitions at 0x8000 match, app0 offset 0x10000 in partition table; CI artifact firmware.bin of run 49246481015 (commit 265be73) sha == release firmware.bin sha. Packaging/build chain from commit 265be73 is correct.
- Device-side ELF prefix 4d6039b81724fedc != local post-fix ELF a373cae699cd2547 (builds are not bit-identical across environments, so this alone is not proof, but banner+missing markers prove the booted app was pre-fix code).
- Conclusion: device booted the old app slot (app1) or the erase/write did not take effect as described — otadata pointing at the old slot with the new image only written to app0 is the consistent explanation; cannot be proven from agent side.
- Workflow hardened: CI artifact now also uploads firmware.elf; publish step asserts merged app segment == firmware.bin and setup[1]/version strings present before creating the release.
- Owner decisive retest: erase_flash, write merged at 0x0, erase-region 0xE000 0x2000 (otadata), reset; banner must read 2.0.0 with setup[1]..setup[7]. Not validated on hardware by agent.

### 2026-12-14 — v2 boot crash fix (Invalid mbox)

- Owner boot log on v2.0/1.4.49 build: assert tcpip_send_msg_wait_sem (Invalid mbox) right after FallbackAP armed, reboot loop.
- Backtrace decoded with xtensa addr2line against local ELF: GyverHub::begin (hub.h:64) -> HubHTTP::begin (http.h:322) -> WebServer::begin -> WiFiServer::begin -> lwip_socket -> tcpip_send_msg_wait_sem assert. Exact call site is hub.begin() in setup().
- Root cause: v1 called WiFi.mode(WIFI_STA) unconditionally before WebServer.begin; v2 connectWiFi() returned early on empty SSID (fresh PairsFile), so esp_netif/lwIP tcpip thread was never started when GyverHub opened HTTP sockets. FallbackAp.begin() only arms policy (no softAP until loop decides).
- Fix: setup() now calls WiFi.persistent(false) + WiFi.mode(WIFI_AP_STA) unconditionally right after Serial.begin, before settings/FallbackAp/hub; connectWiFi no longer re-modes to STA (keeps AP for fallback). Step prints setup[1]..[7] added. Version bumped to 2.0.0 (version.h only).
- Globals audit: GyverHub/PairsFile/TransportManager/FallbackAp/RegisterScanner constructors do not open sockets or call begin() before setup.
- Build SUCCESS Flash 1,145,509 B (58.3%), RAM 87,132 B; host tests exit 0. Not validated on hardware — owner to confirm no reboot loop and first boot prints setup[1]..[7].

### 2026-12-14 — v2 Stage 2: write block, telemetry validity, discovery via shared transport

- Writes: DeyeProtocol::writeRegisterWithVerify hard-blocks via stage2::inverterWritesBlocked (all profiles incl. legacy candidate, regardless of readOnly/localLock); all three transports block writeMultipleRegisters unconditionally. UI current widgets are display-only (.disabled) with read-only note; onRequest gate kept. No FC06/FC16 in this stage.
- Telemetry: adapter sets per-field validity flags (pv/batt/soc/grid/gridL1-L3/load/serial), absent fields are never zero-filled; failed cycles clear transportConnected and dirty the UI; status widget uses deriveLinkState(connected, hasValid, cache age, poll) -> Нет данных/Live/Stale/Lost. SG02LP1 fields used for the deployed AM3, SG04LP3 map not applied to it.
- Discovery: no second SolarmanV5Transport. TCP scan runs socket-only; verification reuses the shared transport under transportMutex (setInverterIP + setSerial), restores saved IP on rejection, persists IP/logger SN/inverter serial only after full verification (HTTP identity + V5 serial block + validLoggerCandidate when SN known). Poller pauses via DiscoveryGate.
- Cloud: preset hints added; mode-2 _connect() refuses to handshake when /ca.pem failed to load; configSecure disconnects before client switch; apply log no longer claims success (state shown in widget). No passwords logged.
- Tests: added host test_stage2_policy (write block all flag combos, link states, presence defaults, candidate rejection, serial extraction). Firmware build SUCCESS Flash 1,145,017 B (58.2%), RAM 87,132 B. Not flashed / not validated on hardware. No manual release/tag (workflow auto-prerelease may fire on push).

### 2026-12-14 — v2 adapter alive + CI fixed

- CI: firmware-build.yml no longer references deleted PortalPage/WebServer/portal_security_regression; replaced with v2 structure validation (6-tab menu, single hub_prefix/read_only, QR widget, configSecure in main, TLS tokens in vendored mqtt.h, legacy files absent). Push trigger now includes v2 branch. tools/test_autoconfig expectation updated to verifying state. Local simulation: host tests, autoconfig test, scan8899 compile, YAML parse — all pass.
- Telemetry adapter: poller parses telemetry JSON into SettingsV2 cache (pv/battery/soc/grid L1-L3/load/serial), sets telemetryDirty; main loop calls hub.sendUpdate() on loop task. Periodic readSettings (60 s) fills inverter current settings.
- Cloud tab: preset attach auto-fills host/port/tls_mode; public preset generates random prefix if default; Применить button calls hub.mqtt.configSecure with /ca.pem in mode 2. HubMQTT.configSecure now disconnects before client switch to avoid heap leaks.
- Diagnostics: scan_prev/next paging via sendUpdate(scan_table), log export dumps gh::Log into a display widget.
- Inverter tab: find_logger button runs discovery glue task (TCP scan + HTTP identity + V5 serial verify, saves IP/SN/serial to PairsFile+cache); max charge/discharge/grid-charge widgets apply through WriteGuard/DeyeProtocol under transportMutex, blocked by onRequest when read_only.
- Build: SUCCESS Flash 1,151,717 B (58.6% of 1,966,080 B OTA slot), RAM 90,444 B. Host tests passed. Not validated on hardware; v2 poller publish path is GyverHub-only (no legacy MQTT topics).

### 2026-12-14 — v2 clean build + legacy removal

- Removed src/v2_skeleton.cpp (.bak) that conflicted with the new main/ui_builder.
- Fixed clean-compile errors: TransportMode moved to transport/IModbusTransport.h (ConfigManager.h shim removed with config/ deletion), DeyeProtocol::setPowerScaleSetting, task forward declarations, Gauge range/unit API, Log_ widget name, non-static supervisor globals, single registerScanner definition (in diag/RegisterScanner.cpp).
- Deleted legacy code: src/web/, src/config/, src/link/, src/ota/, src/net/, src/network/NetworkManager.{h,cpp}; host tests for removed link/ota-policy modules deleted with them (test_link, test_ota). Remaining host tests (ota_boot, scale, solarman_frames, wifi) pass.
- Build after deletion: SUCCESS. Flash 1,092,909 B of 1,966,080 B OTA slot (55.6%, 873,171 B free); RAM 86,940 B (static, incl PSRAM board total). Not flashed / not validated on hardware; v2 main wiring is minimal (poller/scanner/watchdog tasks added, telemetry publish via GyverHub sendUpdate is a later stage).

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
