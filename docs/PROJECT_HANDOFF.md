# Deye Hub — shared agent handoff

Last updated: 2026-12-10 (logger discovery and LP1 telemetry work in progress)

This file is the shared operational handoff for parallel agents. Read it before changing firmware, register maps, the web UI, OTA, or release automation. Update it in the same PR as any material project change.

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

### OTA and latest firmware release

- OTA workflow supports tags matching `v*-firmware*` and manual dispatch with an explicit tag. It builds from the selected source and publishes `firmware.bin` plus `SHA256SUMS.txt`; the v1.4.6 workflow also syncs the built root `firmware.bin` back to `main`.
- Latest published release on `main`: [`v1.4.5-firmware`](https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.5-firmware), PR [#7](https://github.com/Ponamarenko/deye-hub/pull/7), merge commit `6a18f7154456977c6748cc8ea3fc1cf7e0e7ecd4`.
- Firmware asset: [`firmware.bin`](https://github.com/Ponamarenko/deye-hub/releases/download/v1.4.5-firmware/firmware.bin), 1,467,056 bytes; SHA-256 `278ba71bb02f125225470798b75d9b7efb6786f6889aa0048cd290d20e9ef89f`.
- Release workflow run: [Actions run 48471503699](https://github.com/Ponamarenko/deye-hub/actions/runs/48471503699) — SUCCESS.
- Owner's physical logger page confirms the hardware identity above. This does **not** mean the new v1.4.6 candidate firmware has been installed; physical verification of PR #8 changes remains pending.

## Safety and implementation constraints

1. Keep all unconfirmed profile tables read-only. Existing write paths must remain gated; no FC06/FC16, TOU, work-mode, charge-current, or other inverter writes as part of this task.
2. Never infer exact register maps or scaling solely from a model-family label. Preserve confidence classifications and source evidence.
3. Preserve the single existing Modbus polling owner/client. Do not add a competing poller.
4. Missing/unavailable values remain null/unavailable, never synthetic zero.
5. Use the actual three-MPPT capability of the owner's 12 kW AM3 model; do not surface unsupported PV4.
6. Avoid destructive configuration migrations and changes to inverter settings. Back up before any approved production configuration change.

## Next engineering priorities

1. Inspect the merged selector/profile routing and current release source at `main`; do not rely on stale branch snapshots.
2. Verify the exact AM3 profile's live read set, scaling, MPPT1-3 decoding, and stale-data behavior against evidence already available. Keep the 189 conflict isolated.
3. Build a profile-level test matrix: selected model → selected profile → enabled register groups → decoder/scaling → UI fields. Include negative tests for identity-only models and unsupported PV channels.
4. Only after evidence and tests, activate additional read-only registers. No write support without a separate explicit authorization.
5. Continue documenting all findings and source provenance in the register matrix and this handoff file.
6. Publish firmware only after successful build; verify the exact release asset and checksum before asking the owner to install it.

## Work log

### 2026-12-10 — v1.4.6: LSW5 identity verification and SG02LP1 read-only telemetry

- The owner's LSW5 page is HTTP Basic Auth protected. TCP 8899 finds the logger, but the previous TCP fallback requested `/status.html` without credentials and therefore left it as an unverified candidate.
- The status parser previously stopped at the first occurrence of a key. The page can contain an HTML element ID before the JavaScript assignment (for example `id="cover_mid"` before `var cover_mid = ...`), causing the parser to miss the actual serial. The parser now scans for a real assignment rather than failing on the first textual occurrence.
- TCP candidates are first checked without credentials. Factory Basic Auth is retried only if that candidate's `/status.html` explicitly responds with HTTP 401 and a Basic challenge. Configured-IP and UDP 6021 fingerprinted candidates retain their direct authenticated check. Successful identity still requires a valid numeric logger serial; MAC and inverter serial are extracted when present.
- SG02LP1 family read-only telemetry now reads the status register (59), PV daily energy and PV1–PV3 voltage/current (108–114), battery voltage/SOC and PV1–PV3 power (183–188), grid voltage (150), and total PV energy (96–97). Contiguous blocks reduce requests from 6/7 individual reads to 4/5 FC03 blocks per fast/slow cycle.
- Disputed register 189 (0x00BD), grid/CT/load power scale conflicts, battery-current scale conflicts, TOU, and all write paths remain untouched/disabled. PV4 is not exposed for the owner's 3-MPPT AM3.
- Version bumped to 1.4.6. Build/host-test/CI/release status must be filled in after checks; no physical validation of this firmware has occurred yet.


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
