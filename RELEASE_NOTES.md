## Firmware — нова прошивка на GyverHUB (окремий entry point, 2026-12-14)

### Що зроблено
- Новий entry point `firmware/src/main_hub.cpp` і нове окруження `esp32-s3-gyverhub`. Стара прошивка `src/main.cpp` не змінена і далі збирається в `esp32-s3-supermini`.
- Один кооперативний `loop()` замість шести задач FreeRTOS. Використано готові блоки: `ConfigManager`, `TransportManager`, `DeyeProtocol`, `NetworkManager`, `link/LinkAuth`, `web/LiveFields`.
- Панель GyverHUB по MQTT: вкладки «Огляд», «Керування», «Пристрій». Додано ключі конфіга `hub_net` (`DeyeHub`), `hub_port` (`8883`) і `hub_tls` (`true`).
- TLS для GyverHUB: бібліотека GyverHUB не має TLS, а у брокера власника (EMQX Cloud Serverless) є лише порти 8883 і 8084. Тому бібліотека лежить локально в `firmware/lib/GyverHub` з однією правкою (`esp/sync/mqtt.h`: `WiFiClientSecure` і новий метод `mqtt.tls(on, ca)`). CA береться з `/certs/ca.crt`; без цього файлу сертифікат не перевіряється.
- Запит на запис у інвертор ставиться в чергу панеллю або MQTT-командою і виконується в `loop()`. Запис блокується при `read_only` / `local_lock`; команди MQTT проходять ту саму перевірку підпису.
- Сторінка налаштування на порту 80 (точка доступу `DeyeHub-setup` / `deye1234`, якщо WiFi немає).
- Опис: `firmware/GYVERHUB.md`. `partitions.csv`, режим флеша і `include/version.h` не змінені.

### Перевірка
- `pio run -e esp32-s3-gyverhub` — успіх, Flash 71.1 % (1 352 193 / 1 900 544 байт), RAM 0.8 %.
- **На железе не перевірено**: панель, сторінка налаштування, MQTT-команди, читання телеметрії, TLS-підключення GyverHUB до брокера і запис у інвертор треба перевірити на платі та брокері. Пам'ять під TLS-рукостискання на платі не міряна.

## Android app 0.13.0 — плата через інтернет (MQTT), без вгадування Device ID

### Що змінилось
- Тема підписки тепер збігається з прошивкою: `deye/{device_id}/telemetry`, де `device_id` — `deye-XXXXXX` з MAC плати (є в `GET /status` як `device_id`).
- Застосунок підписується і на точну тему, і на `deye/+/telemetry` та `deye/+/status`. Id плати береться з теми повідомлення і зберігається в налаштуваннях, тому хибний `mqtt_device` (напр. `DEYE`) більше не блокує зв'язок.
- Кожна підписка перевіряється за SUBACK: якщо брокер відхилив усі фільтри (ACL), показується «брокер відхилив підписку (ACL)».
- Retained `…/status` показує стан плати в хмарі: `{"online":false}` → «Плата офлайн: хмара не бачить Deye Hub».
- Виправлено порт у `onAppReady`: брався з полів телеметрії, тому завжди був 80.
- `resumeDirect()` викликається на старті: збережене пряме підключення до логера відновлюється після перезапуску застосунку.
- Новий `MqttLink.kt` (правила тем) і тест `MqttLinkTest` (4 тести).

### Перевірка
- Локально: `./gradlew :app:testDebugUnitTest` — усі тести пройшли. На телефоні, брокері та платі не перевірено.

## Android app 0.12.0 — надійне підключення (local → cloud), постійний підпис, налаштування між оновленнями

### Чому після кожної перезбірки не було підключення
- Гіпотеза власника підтверджена кодом: у 0.11.x після встановлення `source_kind` = `"none"`, `board_host` порожній, `onPageFinished` лише запускав опитування, яке нікуди не йшло. `allowBackup="false"` і різний debug-ключ робили цей стан після кожного перевстановлення.

### Підпис і версії
- `signingConfigs.release` з GitHub Secrets (`ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS`, `ANDROID_KEY_PASSWORD`). Без секретів — debug-ключ, як раніше. Інструкція: `docs/ANDROID_SIGNING.md`.
- `versionCode` = `1000 + номер запуску workflow`, `versionName` 0.12.0. APK — в артефактах, за тегом `android-v*` — у GitHub Releases.

### Налаштування
- `allowBackup="true"` + правила backup/data extraction: переносяться лише адреси й ID.
- Пароль брокера і токен — `EncryptedSharedPreferences`, з резервної копії виключені.
- «Зв'язок» → «Експорт налаштувань» / «Імпорт налаштувань» (текст, без пароля).

### Підключення
- Порядок: локальна плата за збереженою адресою (2 с) → mDNS `deye-…` (2,5 с) → MQTT.
- Значок джерела з віком даних; при втраті зв'язку — останні значення з пометкой «застаріло», не нулі.
- Перший запуск: «Сканувати QR плати» або «Ввести адресу вручну».

### Безпека
- TLS: перевірка імені хоста включена, при помилці показується причина (сертифікат, ім'я, термін).
- QR v2 без пароля: код міняється на логін/пароль тільки для читання (`POST /api/v1/pair`, опис — `docs/pairing.md`). v1 приймається з попередженням.
- `network_security_config.xml`: cleartext лише для приватних адрес, `usesCleartextTraffic` прибраний.

### Діагностика і тести
- Екран «Зв'язок»: джерело, адреса, час відповіді, вік даних, остання помилка з причиною, версія, «Скопіювати звіт».
- Unit-тести: QR v1/v2, порядок джерел, експорт/імпорт налаштувань, сетева політика. Крок `testDebugUnitTest` у CI.

### Перевірка
- Сборку і тести виконує CI; локальної збірки немає. На телефоні, логері, брокері та mDNS не перевірено.

---
## Firmware v1.4.49 — HTTP identity for logger discovery (2026-12-13)

- Root cause from owner data: candidate 192.168.25.14 found by TCP, but V5 probe with SN=0 gets 0 bytes back — this LSW5 only answers frames whose header SN matches. SN-learning from reply alone cannot work here.
- Restored HTTP identity probe (lost from current mainline; documented in PROJECT_HANDOFF 2026-12-10): GET /status.html, /index_cn.html, / on port 80; factory Basic Auth sent only after a 401 Basic challenge (prior security decision); parses `cover_mid` (logger SN) and `webdata_sn` (inverter serial).
- Verification uses the HTTP-learned SN for the V5 probe; inverter serial falls back to HTTP value if register read is empty.
- UI: Поиск логгера now has an optional SN field (from sticker) that is sent to /api/discover.
- SHA256 in SHA256SUMS.txt. Host tests passed. Not validated on hardware — owner to retest discovery.

## Firmware v1.4.48 — discovery batching + serial-first verification (2026-12-13)

- TCP scan batch now waits for every pending socket in the batch until the 1000 ms deadline instead of dropping unresolved sockets when the first RST arrives (previously the logger could be skipped in pass 1 and only found by the slow retry pass; owner status showed 91 s scans).
- Verification probes the inverter serial block 0x0003 (the block LSW5 answers reliably while its SN is still unknown) instead of 0x0000, copies it into the identity regs, state shows `verifying` instead of misleading `need_sn`.
- SHA256 in SHA256SUMS.txt; host tests passed. Not validated on hardware.

## Firmware v1.4.47 — discovery cannot hang forever (2026-12-13)

- A search running >3 min is recognised as stale: next press cancels it and reports that, the following press starts fresh.
- Verification bounded: 90 s total for all candidates, 3 s per candidate probe, 2 rounds.
- TCP retry pass capped at 60 s.
- UI: if a search is already running, pressing Начать attaches live status polling instead of dead-ending on the rejection message.
- `firmware.bin` SHA256 `f7bc84bd979202f04de42afef257efdacd4e63f052b0dfc88ce15e3e5edfdedc`. Host tests passed. Not validated on hardware.

## Firmware v1.4.46 — discovery/settings buttons actually work (2026-12-13)

- Manual logger search no longer blocked by the 10-minute auto-scan interval (`AutoConfigPolicy::canStart`); rejection now returns the concrete reason (already running / OTA / no Wi-Fi) from `last_error` instead of a generic message.
- Discovery retry pass collects up to 5 open ports instead of stopping at the first (router 192.168.25.1 may answer before the logger).
- Settings refresh (`/api/settings/refresh`) returns 503 with an explanation when transport is not connected, instead of silently queueing.
- UI: Поиск логгера polls status every 2 s until scanning/verifying finishes; Запросить settings shows the fetched `/api/settings` after a short wait.
- `firmware.bin` SHA256 `ba7c8446cde77e0da0c016a32b897807044a0c4fa0396b589cc702596a2feaf3`. Host tests passed. Not validated on hardware.

## Firmware v1.4.45 — network scanner finds logger + remaining stability (2026-12-13)

- Logger discovery rewritten: TCP scan timeout 400->1000 ms with second 1800 ms retry pass; verification no longer requires a manually entered SN — candidate is probed with SN=0, logger SN learned from V5 reply (3 rounds), inverter serial extracted from regs 0x0003-0x0007 and shown in discovery candidates (`sn`, `inverter_serial`) and saved to config on success. `LoggerDiscovery::discoverAll` now returns only identity-verified candidates with both serials.
- Register scanner: per-register error classification (illegal_address/illegal_value/device_busy/timeout/crc_error/link_error), verify second pass with stable/unstable counts, model report endpoint `/api/diagnostic/report` (LP1/LP3 anchor scoring, candidate only, read-only).
- Observability: `/api/log` returns ring buffer (last 64 notable events); poller failures and supervisor actions are logged there.
- Docs: `docs/LOGGER_SINGLE_CLIENT.md` (one client rule + scan procedure), `docs/home-assistant-mqtt.yaml.example`.
- `firmware.bin` 1,595,936 bytes, SHA256 `7ed53ce28a4d13defcfc6ea994ae5e0640f2dbfa061a0ddd53ee9b6d93db29f7`. Host tests passed. Not validated on hardware — discovery must be retested on owner's LAN (logger reachable, no competing client).

## Firmware v1.4.44 — stability + scanner decoders (2026-12-13)

- Scanner decoders (verified vs owner's scans): energy totals 0x0060/0x0048/0x004A/0x0051 low-word-first; 0x004E is UINT16 (0x004F is grid freq, not hi word); battery current 0x00BF scale 0.1 A; inverter serial 0x0003 exposed as ASCII string in scan API/UI/export.
- Scanner: register count now sizeof(table) (was hardcoded 200 vs 127 entries), results buffer in PSRAM, 150 ms pacing, stop after 5 consecutive timeouts (`link_unhealthy`), start refused at RSSI < -85 or heap < 30 KB, export includes failed rows with status/error.
- Scanner runs in its own FreeRTOS task, not the web task.
- Transport counters in `/status` -> `solarman{}`: timeouts, late_dropped, bad_replies, reconnects, rtt_avg_ms, rtt_max_ms, contention_suspected; slow replies >2 s logged.
- Supervisor in watchdog: after 10 min without a successful poll escalates transport reconnect -> Wi-Fi reconnect -> network loop -> reboot (max 3, persisted in NVS Preferences, then degraded); `supervisor_reason`/`reboot_count_30min` in `/status`.
- Poller reuses one telemetry JSON document; full telemetry Serial print behind `DEYE_DEBUG_TELEMETRY`; `Serial.setTxTimeoutMs(0)`.
- UI: removed История мощности / Последние данные телеметрии cards and Управление tab (its cards moved into Диагностика); tabs now Обзор, Диагностика, Прошивка, Wi-Fi, Инвертор/Транспорт/Опрос, Серверы/Облако, Безопасность.
- Build: firmware.bin 1,588,416 bytes, SHA256 `370cf1e27ab34782b0a0560dcc47b62045c5c02227c3f40c92dfb7a80400550c`. Host tests all passed. Not validated on hardware.

## Firmware v1.4.43 — fixed portal layout (2026-12-13)

- Fixed broken HTML nesting in PortalPage.h (extra `</div>` in inverter card closed `.shell` early, all pages rendered stacked below). Verified: div balance 0, no duplicate ids, 8 sections.
- Tabs: Обзор, Управление, Диагностика, Прошивка, Wi-Fi, Инвертор/Транспорт/Опрос, Серверы/Облако, Безопасность.
- Removed: Плата, Журнал операций записи, standalone Опрос/Облако pages (poll interval moved into inverter tab, MQTT cloud form moved into Серверы/Облако tab).
- `firmware.bin` 1,585,248 bytes, SHA256 `e32182dbf4d275c86cb04e3d4c410097c93b43a09e824c3a2da924f406498833`.
- Host tests: all passed. Not validated on hardware.

## Firmware v1.4.40 — UI consolidation + Wi-Fi/Watchdog stability (2026-12-13)

### UI Consolidation (per user request)
- **Removed empty tabs**: Плата (nothing displayed), Журнал операций записи (empty)
- **Merged tabs**:
  - Инвертор + Транспорт + Опрос → **Инвертор / Транспорт / Опрос** (single logical group)
  - Серверы + Облако → **Серверы / Облако** (single logical group)
- **Navigation**: Clean 8-tab sidebar

### Stability (A2, A3, A4, A5, D)
- **Wi-Fi resilience (A3)**: WiFi.setSleep(false), event handlers tracking reconnects with reasons (sta_disconnected, authmode_change, lost_ip)
- **Watchdog + Supervisor (A2)**: 60s timeout, supervisor with escalation (transport→wifi→mqtt→reboot), reboot count tracking (30min window), degraded mode after 3 reboots
- **Memory metrics (A5)**: heap_internal, heap_psram, heap_min_internal, heap_largest_internal in /status
- **Telemetry validation (A4)**: blocks_rejected_implausible counter, partial data handling (only valid blocks published)
- **Observability (D)**: Wi-Fi quality classification, reconnect counter, last disconnect reason, supervisor_reason, reboot_count_30min

### Files
- \`firmware.bin\` (1,588,841 bytes)
- SHA256: \`e6720511c8e46ca5ab6fca500bea40732fa3d887cd9192a8609f240a8dae98ef\`

### Tests
All host tests pass (6/6): test_link, test_ota_boot, test_ota, test_scale, test_solarman_frames, test_wifi

### ⚠️ Not validated on hardware
This build has not been tested on physical hardware with a real logger/inverter.

---

## Firmware v1.4.41 — UI tab consolidation (2026-12-13)

### Убраны пустые/неиспользуемые табы
- ❌ Плата (ничего не отображала)
- ❌ Журнал операций записи (пустой)

### Объединённые табы
- ✅ Инвертор + Транспорт + Опрос → **Инвертор / Транспорт / Опрос**
- ✅ Серверы + Облако → **Серверы / Облако**

### Навигация
- Обзор, Управление, Диагностика, Прошивка, Wi‑Fi и сеть, Инвертор/Транспорт/Опрос, Серверы/Облако, Безопасность

### SHA256
\`b04f014dec545fb952d881c9c57949c04614cde51e552f5b4879b346a30c45be\`

### ⚠️ Not validated on hardware
This build has not been tested on physical hardware with a real logger/inverter.

---

## Firmware v1.4.39 — Transport stability fixes (2026-12-13)

### Solarman V5 Transport
- **Increased retry attempts**: 3 → 5 attempts with progressive delay (100ms, 200ms, 300ms, 400ms, 500ms)
- **Increased V5 response budget**: 1500ms → 2500ms for slow LSW5 logger responses
- **Better stale frame handling**: Improved late reply filtering

### Config
- **Default transport timeout**: 1500ms → 5000ms

### Files
- \`firmware.bin\` (1,589,097 bytes)
- SHA256: \`c6f9f3ef66da43f61d5a49a9ac0e91d56b9af29878ca36e78c075093142c461a\`

### Host tests
All passed:
- test_link
- test_ota_boot
- test_ota
- test_scale
- test_solarman_frames
- test_wifi

### ⚠️ Not validated on hardware
This build has not been tested on physical hardware with a real logger/inverter.

---

## Firmware v1.4.38 — M1 stability fixes (2026-12-13)

### Solarman V5 Transport
- **Late reply filter**: Tracks last 8 sequence numbers sent; drops responses with seq not in recent window (prevents stale frames from previous connection attempts)
- **SN adoption protection**: Requires 3 consecutive frames with the same SN before adopting it (prevents single bad frame from changing the logger SN in V5 header)
- **RTT logging**: Logs response times for debugging

### NetworkManager
- **WiFi event handlers**: Tracks reconnects, disconnections with reasons (sta_disconnected, authmode_change, lost_ip)
- **WiFi.setSleep(false)**: Disables power save for Solarman V5 stability

### RuntimeStats
- **Wi-Fi metrics**: reconnects counter, quality classification (excellent/good/fair/weak/critical), last disconnect reason
- **Heap metrics**: internal free, PSRAM free, internal minimum, internal largest block

### WebServer /status
- Added: heap_internal, heap_psram, heap_min_internal, heap_largest_internal
- Added: wifi_quality, wifi_reconnects, wifi_last_disconnect_reason
- Added: supervisor_reason, reboot_count_30min

### Watchdog
- Timeout increased to 60s to accommodate slow operations (TLS, Solarman V5 retries)

### Files
- \`firmware.bin\` (1,589,053 bytes)
- SHA256: \`716a4664ad9f87694249ba4cf7564ae4bbf849170b38328ad2efd6fcfcdac383\`

### ⚠️ Not validated on hardware
This build has not been tested on physical hardware with a real logger/inverter.

---

## Firmware v1.4.29 — security and partition maintenance

- Preserves the documented full_config behavior: regular Portal configuration saves re-enable read_only; Security now explains this explicitly.
- Releases the original ESP partition iterator after /api/system enumeration to prevent repeated system-info requests from leaking iterator allocations.
- Renames the combined Security action to "Снять read_only / local_lock"; actual AM3 inverter writes remain blocked by the unverified profile and independent WriteGuard checks.
- No inverter register writes, profile changes, partition layout changes, flash-mode/frequency changes, or OTA rollback changes.
- Release pending CI and explicit publication decision.

## Android app 0.11.2 — міст window.Native відновлено, камера та кнопка конфігурації

### Виправлено
- Головна причина, через яку не відкривалася камера і не працювало пряме підключення: Android-міст вводився під іменем `DeyeHub`, а `deye-hub-extras.js` шукав `window.DeyeHubNative`. Через це `bridge` був `null`, і кожен виклик `window.Native.*` (зокрема `scanQr` і `connect`) нічого не робив. Тепер міст вводиться під `DeyeHubNative` (і додатково під `DeyeHub`), а `extras.js` шукає міст ліниво при кожному виклику — навіть якщо інтерфейс з’являється пізніше за document-start-скрипт.
- Сканер QR: запит дозволу на камеру відкладено до прив’язки `PreviewView` до вікна (`post`), щоб діалог дозволу з’являвся стабільно.
- Кнопка «Конфігурація» на головному екрані знову з’являється після підключення: пряме підключення до логера тепер виконується (міст працює), і `onActiveDevice` доходить до сторінки.

### Перевірка
- `node --check deye-hub-extras.js` — OK.
- `./gradlew assembleDebug` — BUILD SUCCESSFUL (APK 0.11.2 / code 15).
- На телефоні, камері та логері не перевірено: відкриття камери, дозвіл, розпізнавання QR, вибір фото з галереї, пряме підключення V5/Modbus TCP і появу кнопки конфігурації треба перевірити на пристрої.
- Реліз: https://github.com/Ponamarenko/deye-hub/releases/tag/v0.11.2-android, файл `app-debug.apk`.

---

## Android app 0.11.1 — сканер: камера, дозвіл, галерея, розпізнавання QR

### Сканер QR
- Виправлено запит дозволу на камеру: тепер використовується сучасний контракт `ActivityResultContracts.RequestPermission()`, тому діалог дозволу з’являється стабільно, а після відмови показується причина.
- Якщо дозвіл вже надано, камера відкривається одразу; при помилці відкриття камери показується текст помилки.
- Додано вибір уже збереженого фото з галереї: кнопка «Вибрати фото з галереї» на екрані сканера (`ActivityResultContracts.GetContent`). Фото розпізнається тією ж моделлю ML Kit.
- Виправлено розпізнавання QR: зображення з камери і з галереї обробляються коректно (media image з урахуванням повороту, фото — через `InputImage.fromFilePath` з EXIF). Помилки розпізнавання показуються замість мовчання.

### Перевірка
- `node --check deye-hub-extras.js` — OK.
- `./gradlew assembleDebug` — BUILD SUCCESSFUL.
- На телефоні, камері та галереї не перевірено; розпізнавання QR і відкриття камери треба перевірити на пристрої.
- Реліз: https://github.com/Ponamarenko/deye-hub/releases/tag/v0.11.1-android, файл `app-debug.apk`.

## Firmware v1.4.28 — native dark Portal

- Release: https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.28-firmware (`firmware.bin`, `SHA256SUMS.txt`).
- OTA and Cloud are native Portal sections; iframe-based nested pages are removed.
- OTA retains the authenticated multipart upload endpoint, inactive-slot verification, rollback status and manual slot switch. GET /ota redirects to #firmware; POST /ota remains the upload handler.
- Cloud form uses a non-secret config endpoint, preserves empty-password semantics, TLS/CA options, explicit insecure-TLS toggle, and only generates QR after MQTT is connected and the user requests it.
- Security page separately reports and clears read_only/local_lock. Clearing those flags does not bypass the AM3 profile gate, WriteGuard whitelist/ranges/readback or enable unverified inverter writes.
- Added board/system diagnostics for ESP32, flash partitions, heap, LittleFS and browser-local time. SD/SPIFFS are reported as not configured/not mounted.
- Unified captive setup, save/reboot, OTA result and 404 responses with dark styling.
- Physical hardware validation is pending.

## Android app 0.11.0 — рідне підключення повернуто, свій сканер QR

### Рідне підключення (SolarMan V5 / Modbus TCP) знову працює
- У 0.10.0 `window.Native.connect` відкривав діалог Deye Hub. Через це кнопка «Підключитися» у штатному діалозі ТЕХНІКА нічого не робила з логером. Тепер `connect` передає форму в Android, і застосунок підключається до логера напряму.
- Новий файл `DirectLink.kt`: read-only читання регістрів по FC 0x03 (0x003B статус, 0x0096 напруга мережі, 0x00A6 потужності, 0x00B6 батарея та PV) без запису в інвертор. Розбір кадрів і карта регістрів узяті з `firmware/src/protocol/DeyeProtocol.cpp` і `firmware/src/transport/SolarmanV5Transport.cpp`.
- SolarMan V5: кадр 0xA5 … 0x15, Modbus RTU з CRC16, повтор 3 рази на тому ж сокеті (логер віддає застарілий кадр на перший запит). Modbus TCP: MBAP-заголовок, Unit ID з форми.
- Дані йдуть у штатні події застосунку: `onActiveDevice` (один раз) і `onTelemetry` кожні 5 с; помилки — `onConnectionStatus`. Після перезапуску застосунок повторює останнє пряме підключення.

### Deye Hub — окремий пункт
- Діалог Deye Hub більше не замінює підключення. У діалозі «Підключення» під трьома штатними варіантами є окрема кнопка «Deye Hub · плата або сервер MQTT».
- Мост отримав окремі методи `hubConfig`/`hubSave`/`hubConnect`; `connect` тепер означає тільки пряме підключення до логера.

### Сканер QR відкриває камеру
- Замість `play-services-code-scanner` (модуль Google Play, на частині телефонів камера не відкривалась) — власний екран `QrScanActivity`: CameraX, попередній перегляд, вбудована модель ML Kit `barcode-scanning`.
- Додано дозвіл `CAMERA` у манифест і запит дозволу при першому запуску. Немає дозволу — діалог показує причину, а не мовчить.

### Перевірка
- `node --check deye-hub-extras.js` — OK.
- `./gradlew assembleDebug` — BUILD SUCCESSFUL.
- Сторінка в headless Chrome із заглушкою моста: пункт «Deye Hub · плата або сервер MQTT» є окремою кнопкою, штатні `transportV5`/`transportTcp` на місці; `Native.connect` передає форму в мост (`connect [{...}]`); кнопка Deye Hub викликає лише `hubConfig`, помилок JS немає.
- На телефоні, логері та брокері не перевірено: камеру, зчитування QR, пряме підключення і значення регістрів треба перевірити на пристрої. Масштаб потужності (×1/×10) у застосунку не визначається — показники можуть відрізнятися від плати.
- Реліз: https://github.com/Ponamarenko/deye-hub/releases/tag/v0.11.0-android (файл `app-debug.apk`).

## Android app 0.10.0 — база ТЕХНІКА 0.9.27 без змін

### Нова база
- Застосунок зібрано з APK `mobile/test-apk/TEXHiKA-alfa` (ТЕХНІКА 0.9.27-alpha build 58). Файли в `assets/` ідентичні оригіналу: `diff -rq` без різниці.
- Попередні правки в `index.html` і `app.js` (MQTT-поля, `connections-extra.js`, `native-bridge.js`) прибрано: через них сторінка не ініціалізувалася і кнопки не реагували.
- Власні додатки винесено в один файл `assets/deye-hub-extras.js`. `MainActivity` вставляє його до скриптів сторінки через `WebViewCompat.addDocumentStartJavaScript`, тому файли ТЕХНІКА не редагуються.

### Що додано
- Кнопка «Deye Hub · MQTT» на головному екрані та в режимах «Нові підключення».
- Діалог у стилі застосунку (кольори з `app.css`): два джерела — плата Deye Hub (HTTP `/api/live`, `/status`) і сервер MQTT.
- MQTT 3.1.1: адреса, порт, TLS (8883/1883), логін, пароль, префікс теми (типово `deye`), Device ID. Поля порожні; значення вводить користувач.
- QR-код зі сторінки плати `/cloud` заповнює поля діалогу.
- `window.Native` для застосунку: `refresh`, `resumeMonitoring`, `pauseMonitoring`, `roleAccess`, `unlockExpert`, `openExternal`, `discover`, `stopDiscovery`, `scanWifi`, налаштування Android. Методи, яких немає (V5, Modbus TCP, запис у інвертор), не підмінено заглушками.

### Перевірка
- `node --check deye-hub-extras.js` — OK.
- `./gradlew assembleDebug` — BUILD SUCCESSFUL.
- Сторінку перевірено в headless Chrome із заглушкою мосту: `window.Native` створено, діалог Deye Hub відкривається, рідний діалог «Нові підключення» відкривається, помилок JS немає.
- На телефоні, платі та брокері не перевірено.

## Android app 0.9.1 — MQTT без прив’язки до провайдера

### Порожня заготовка підключення
- У режимі «Сервер MQTT» немає вбудованої адреси, логіна чи пароля. Поля порожні: їх заповнюють вручну або з QR-коду плати.
- З інтерфейсу прибрано згадки EMQX Cloud. Підказки описують MQTT 3.1.1 загалом: адреса, порт, TLS, логін, пароль.
- Додано поле «Префікс теми» (типово `deye`). Тема підписки: `<префікс>/<Device ID>/telemetry`. Раніше префікс був жорстко вшитий у код.
- Перемикач TLS пов’язаний з портом: увімкнено — 8883, вимкнено — 1883. Порт можна змінити вручну.
- Порожні логін і пароль означають підключення без авторизації.

### Перевірка
- `node --check` для `app.js` і `connections-extra.js` — OK.
- `./gradlew assembleDebug` — BUILD SUCCESSFUL.
- На телефоні, платі та брокері не перевірено.
- Опубліковано реліз `v0.9.1-android` (тег на коміті `db821e6`) з файлом `app-debug.apk`: https://github.com/Ponamarenko/deye-hub/releases/tag/v0.9.1-android

## Deye Hub firmware v1.4.19

### OTA upload hardening (QR pairing retained)
- Web OTA now validates the final received byte count against the multipart parser's total and the inactive OTA slot before activating the image. ESP32 WebServer reports `upload.totalSize == 0` at `UPLOAD_FILE_START`, so the upload must reserve the inactive slot first and validate the exact length at `UPLOAD_FILE_END`.
- OTA finalization now checks that every byte counted by the upload callback matches the multipart parser's final byte count before `Update.end(true)` is allowed; the selected next-boot partition is then checked against the slot that was written.
- On upload abort or validation failure, the running slot is left selected; the page reports transfer completion separately from image verification and activation.
- Added serial diagnostics for target partition, image/slot sizes, incomplete transfer, strict finalization and selected boot partition.
- Existing EMQX Cloud QR generation and Android QR import from v1.4.18 are retained unchanged.

### Investigation notes
- The v1.4.18 release image was 1,535,104 bytes; the configured OTA application slot is 1,900,544 bytes, so the published image fits the slot.
- The v1.4.18 change set added QR pairing and did not change the web OTA upload handler. CI success only proved compilation/tests, not OTA transfer on a physical ESP32.
- The exact cause of the reported disconnect at about 90% cannot be established without the board's serial log or captured HTTP response. This change removes permissive/oversized OTA finalization and adds diagnostics; it is a defensive correction, not a claim that the physical failure has been reproduced.

### Safety
- Modbus remains read-only. No inverter writes, partition-table changes, flash-mode changes, or flash-frequency changes are included.
- No physical board/logger/EMQX/Android validation is claimed.

## Android app 0.9.0 — облако EMQX: ручні налаштування та QR

### Підключення до хмарного брокера
- Режим «Сервер MQTT» тепер має поля логіна, пароля та перемикач TLS. Раніше ці дані можна було отримати лише з QR-коду, тому ручне підключення до EMQX Cloud було неможливе.
- Порожнє поле пароля зберігає раніше збережений пароль. Щоб стерти пароль, введіть новий або підключіться заново через QR.
- При відкритті режиму MQTT форма заповнюється збереженими значеннями: хост, порт, Device ID, логін, TLS. Пароль не показується.
- QR-код із плати (`/cloud` → «Сформувати QR-код») заповнює хост, порт, Device ID, логін і TLS. Пароль зберігається локально і в поле не потрапляє.
- Хост можна вводити зі схемою (`mqtts://host`) або без неї; схема відкидається.

### Постійний сеанс MQTT
- Замість нового підключення кожні 5 с застосунок тримає один сеанс: CONNECT, SUBSCRIBE `deye/<id>/telemetry`, PINGREQ кожні 30 с.
- При обриві — повторне підключення з паузою від 2 до 30 с. Стан показується в рядку підключення.
- Це зменшує кількість підключень до брокера і прибирає затримку рукостискання на кожне оновлення.

### Перевірка
- `node --check` для `app.js` і `connections-extra.js` — OK.
- `./gradlew assembleDebug` — BUILD SUCCESSFUL.
- На телефоні, платі та в EMQX Cloud не перевірено. Адреса розгортання `j177d124` у застосунок не вбудована: її треба ввести вручну або отримати з QR-коду плати.

## Deye Hub firmware v1.4.18 + Android app 0.8.0

### EMQX Cloud QR pairing
- The `/cloud` page can generate an offline QR code only while the ESP32 reports an active MQTT connection.
- The QR carries a versioned payload with broker host, port, TLS flag, username, password, and Deye Hub topic/client identifier. Credentials are fetched only on explicit user action through an authenticated, no-store endpoint; they are not embedded in the initial page response.
- The QR encoder runs in the browser; the ESP32 does not allocate a QR bitmap or add a QR-generation C++ dependency.
- Android app 0.8.0 scans the QR using Google Code Scanner, stores the imported MQTT credentials locally, and connects using TLS with Android's trusted certificate store and hostname verification.
- The scanner button is available in the app's MQTT connection mode. Import fills the broker details and starts the MQTT connection.
- The QR contains the broker password. Anyone who can photograph or scan it can use those credentials; show it only to a trusted phone and hide it afterwards.

### Verification limits
- Firmware and Android builds are configured for GitHub Actions. Build/test results are pending the PR workflows.
- No physical ESP32 board, EMQX account, or Android device was available for hardware/cloud validation. The QR handoff and TLS connection must be verified on the user's devices.
- Modbus remains read-only; no inverter write functionality is introduced.

## Каталог сущностей из приложения ТЕХНіКА (modbus-registers)

### Новый каталог
- Добавлен скрипт `modbus-registers/scripts/extract_entity_catalog.js`: читает `assets/entity-catalog.js` приложения ТЕХНІКА Deye 0.9.27-alpha build 58 и пишет JSON и CSV.
- Добавлен `modbus-registers/data/entity_catalog.json`: все пять вариантов профилей, статистика по семействам и описание полей.
- Добавлен `modbus-registers/data/entity_catalog.csv`: плоская таблица, 1447 строк (по одной на сущность в каждом различающемся варианте).
- Варианты p1-0, p1-1, p1-2 совпадают: 199 сущностей, регистры 0..326. Варианты p3-0 и p3-1 содержат по 624 сущности, регистры 0..10785.
- p3-0 и p3-1 различаются в двух записях: `today_losses_sensor` (в p3-1 добавлен регистр 536) и `total_losses_sensor` (в p3-1 добавлены 537 и 538). Скрипт не сливает эти варианты и пишет различия в `meta.families`.
- Обновлён `modbus-registers/README.md`; добавлен `modbus-registers/docs/ENTITY_CATALOG.md` с описанием полей, статистикой и ограничениями.

### Проверено
- `node --check modbus-registers/scripts/extract_entity_catalog.js` — OK.
- JSON читается через `require()`; CSV — 1447 строк данных.
- Каталог только для чтения: запись в инвертор не включалась. Значения из каталога на реальном инверторе не сверялись.

## Deye Hub firmware v1.4.17

### Исправление обмена с Solarman V5
- Таймаут ответа Modbus/Solarman V5 по умолчанию увеличен с 1500 до 5000 мс. По отчёту платы соединение TCP устанавливалось, но первый запрос чтения серийного номера завершался `Response timeout`.
- При загрузке конфигурации прежнее значение 1500 мс, являвшееся заводским значением прошивки, автоматически переводится на 5000 мс и сохраняется. Другие вручную заданные значения не изменяются.
- Режим только чтения сохранён; Modbus-записи не добавлялись и не включались.

### Проверка
- Сборка CI и тесты — после запуска workflow.
- Проверка на физической плате и инверторе не выполнялась; требуется OTA-проверка пользователем.

## android-shell 0.7.0

### Подключения, поиск и чтение с платы
- В настройках добавлены типы подключения: напрямую к инвертору (Modbus TCP / прямой IP), к плате-бриджу Deye Hub на ESP32 (HTTP `/api/live` + `/status`, порт 80), к серверу MQTT (тема `deye/<device_id>/telemetry`). Старые SolarMan V5 и Modbus TCP сохранены.
- Кнопка «Нові підключення» открывает диалог со всеми типами; выбор платы сохраняет IP платы, выбор MQTT сохраняет хост брокера, порт и Device ID.
- Поиск логгеров в сети: Kotlin-мост теперь отвечает на `discover` — определяет локальную подсеть телефона, шлёт UDP-запрос на порт 48899 и проверяет TCP-порт узлов подсети (по умолчанию 8899, для платы 80), затем пробует `/status`, `/api/live` и страницы логгера и отдаёт `onLanScan` с IP и найденным SN.
- Чтение с платы исправлено: `/status.logger_sn` на прошивке отдаётся числом, а не строкой, и `fields.grid_connected` — булевым значением; Kotlin теперь читает оба варианта и не теряет серийный номер и признак сети.
- MQTT-чтение реализовано минимальным клиентом MQTT 3.1.1 на сокете (без новой зависимости): CONNECT, SUBSCRIBE, первое сообщение телеметрии разбирается в поля карты.
- Убран пункт меню «Про програму» и вкладка о программе; убрана кнопка «Звіт для підтримки». Разделы «Експерт» и «Розробникам» открываются без пароля.
- `versionName` = `0.7.0`, `versionCode` = `8`.

### Проверено
- `./gradlew assembleDebug` — BUILD SUCCESSFUL.
- Изменённые JS проходят `node --check`.
- На телефоне, с платой, с брокером MQTT и при поиске в реальной сети не проверено.

## android-shell 0.6.0

### Перенос оригинальной оболочки ТЕХНіКА
- В assets подключены все оригинальные файлы ТЕХНіКА-alfa 0.9.27 (index.html, app.js, card.js, стили, скрипты).
- Добавлен слой совместимости `native-bridge.js`: оригинальный JS вызывает `window.Native`, который проксируется на Kotlin-мост `Shell`.
- В `MainActivity` реализованы `call()`, периодический опрос платы (5 с), передача данных через `onAppReady`/`onTelemetry`/`onConnectionStatus`.
- Данные берутся с платы Deye Hub (`/api/live`, `/status`), а не напрямую с логгера.
- Сохранена идентичность оригинального UI: карта, меню, экраны.
- `versionName` = `0.6.0`, `versionCode` = `7`.

### Проверено
- `./gradlew assembleDebug` — SUCCESS.
- JS проходит `node --check`.
- Headless Chrome с подставными ответами платы: карта загружается, показывает PV 1.87 кВт и заряд 86 %.
- На телефоне и с платой не проверено.

## android-shell 0.5.0

### Диагностика связи с инвертором
- В приложении показывается причина устаревания данных: если данные устарели или отсутствуют, запрашивается `/status` и в строку состояния добавляется `transport_error` и признак отсутствия связи с логгером.
- Статус кэшируется на 30 секунд, чтобы не перегружать плату.
- Экран графика теперь показывает текстовую причину, если `/api/history` недоступен (например, старая прошивка).
- Обновлена версия в меню «Розробникам» на `0.5.0`.
- `versionName` = `0.5.0`, `versionCode` = `6`.

### Проверено
- `./gradlew assembleDebug` — SUCCESS.
- JS проходит `node --check`.
- На телефоне и с платой не проверено.

## v1.4.10-firmware

### Маршруты настроек доступны для приложения
- Зарегистрированы `GET /api/settings` и `POST /api/settings/refresh` в `WebServer::begin()` (раньше обработчики были, но маршруты не подключались).
- Это позволяет приложению Deye Hub читать настройки инвертора с платы.
- Чтение настроек по-прежнему отключено для семейного профиля `deye_sg02lp1_family_candidate` (адреса настроек не подтверждены для AM3).
- Версия `1.4.10`.

### Проверено
- PlatformIO `esp32-s3-supermini` — SUCCESS, host-тесты — SUCCESS.
- На плате не проверено.

## android-shell 0.4.0

### Меню «Експерт» и «Розробникам»
- В шапке приложения две новые кнопки: «Е» (Експерт) и «Р» (Розробникам).
- Пароль Експерт — 5555, Розробникам — 5552. После 5 неверных попыток блок на 30 000 мс.
- Разблокировка хранится в `localStorage` и переживает перезапуск приложения.
- «Експерт» открывает экран чтения настроек инвертора (только чтение) через `/api/settings`.
- «Розробникам» показывает отладочную информацию о подключении.
- В мост `Shell` добавлен метод `httpPost(path)`.
- `versionName` = `0.4.0`, `versionCode` = `5`.

### Проверено
- `./gradlew assembleDebug` — SUCCESS.
- JS проходит `node --check`.
- На телефоне и с платой не проверено.

## android-shell 0.3.1

### Проект приложения переехал в `mobile/`
- Весь проект перенесён из `android/` в [`mobile/app/`](mobile/app).
- В папке два новых документа: [`README.md`](mobile/app/README.md) (сборка и запуск) и [`CONSPECT.md`](mobile/app/CONSPECT.md) (полный конспект: устройство, данные, лицензии, ограничения, журнал версий).
- `versionName` = `0.3.1`, `versionCode` = `4`.

### Проверено
- Сборка из нового места: `cd mobile/app && ./gradlew assembleDebug` — SUCCESS.
- На телефоне не проверено.

## android-shell 0.3.0

### График за 24 часа
- В оболочке новый раскрывающийся блок «История за 24 часа»: жёлтая линия — солнце (Вт), голубая — заряд батареи (%).
- Данные берутся из нового `GET /api/history?points=240` (в прошивке 1.4.9).
- Пустые точки рисуются разрывом линии, не нулём.

### Проверено
- `gradle assembleDebug` — SUCCESS, APK 2 015 071 байт, график есть внутри APK.
- Headless Chrome с подставными ответами платы: график рисуется (кривая солнца, линия заряда, подписи «2100 Вт», «4 ч», «100 %»).
- На телефоне и с платой не проверено.

## v1.4.9-firmware
## LSW5 HTTP identity compatibility (included in firmware 1.4.9)

- Requests explicitly ask for uncompressed HTML; the response cap is 24 KiB instead of 8 KiB.
- The identity parser accepts both JavaScript assignments (`cover_mid = ...`) and object/JSON properties (`cover_mid: ...`).
- Logger identity is still accepted only when a real numeric logger serial is extracted. No MAC or serial is fabricated.
- TCP candidates receive factory Basic Auth only after an explicit HTTP Basic 401 challenge.
- Modbus polling and register maps are unchanged; all inverter access remains read-only.
- ESP32-S3 build and host logic tests passed on the PR source. Physical LSW5/AM3 validation remains pending.


### История за 24 часа в памяти
- Новый модуль `firmware/src/protocol/HistoryBuffer.cpp`: одна точка в минуту, 1440 точек (24 ч).
- В точку идут: мощность PV (сумма каналов), нагрузка, сеть, батарея и заряд в %.
- Непрочитанное значение хранится как «нет данных» и отдаётся как `null`.
- История живёт в RAM: после перезагрузки платы она начинается заново, во флеш ничего не пишется.
- Новый маршрут `GET /api/history[?points=240]` отдаёт `{"step_s", "count", "points": [[ts, pv, load, grid, battery, soc], ...]}`; длинный диапазон прореживается до `points`.
- Версия `1.4.9`.

### Проверено
- PlatformIO `esp32-s3-supermini` — SUCCESS, host-тесты — SUCCESS.
- На плате не проверено: реальные точки, NTP-время и размер ответа.

## android-shell 0.2.0

### Вёрстка карты ТЕХНіКА внутри своей оболочки
- `card.js` (Alpha 0.8.50) взят без изменений, лицензия CC BY-NC-SA 4.0, текст в `assets/NOTICE-TEXHiKA.txt`.
- `app.js` строит для карты поддельный `hass.states` и `config` из `GET /api/live` → `fields`. Home Assistant не нужен.
- Страница открывается через `WebViewAssetLoader` (`https://appassets.androidplatform.net`), а не с `file://`: карта — ES-модуль, и WebView не грузит модули с `file://`.
- Карта рисуется в ширине 780 px и уменьшается под экран телефона.
- Ниже карты остался раскрывающийся список всех полей, как они пришли с платы.

### Проверено
- `gradle assembleDebug` — SUCCESS, APK 2 015 071 байт.
- Headless Chrome с подставным ответом платы: карта загружается, показывает PV 1.87 кВт и заряд 86 %, пустые поля — «—», при ширине 520 px видна целиком.
- На телефоне и с платой не проверено. Тема «3D» не работает: нет файлов `3d-*.webp`.

## android-shell 0.1.0

### Своя оболочка на Android
- Новый каталог `android/`: один `WebView`, мост `Shell` (`getBaseUrl`, `setBaseUrl`, `httpGet`) и свой экран Солнце / Батарея / Сеть / Нагрузка / PV1–PV3.
- Данные берутся из `GET /api/live`, поле `fields`; опрос каждые 5 с; `null` показан как «—».
- Адрес платы по умолчанию `http://192.168.25.136`, меняется в настройках экрана и хранится в `SharedPreferences`.
- Вёрстка ТЕХНіКА (`card.js`, 3D), меню «Експерт», графики, настройки инвертора пока не подключены.
- Описание: [`docs/MOBILE_SHELL.md`](docs/MOBILE_SHELL.md).

### Проверено
- `gradle assembleDebug` — SUCCESS (JDK 21, SDK 34, Gradle 8.11.1), APK 820 385 байт.
- На телефоне и с платой не проверено.

## v1.4.8-firmware

### `/api/live`: плоские имена полей для карты
- В ответ добавлен объект `fields`: те же значения, что в `telemetry`, но под именами, которые ищет карта ТЕХНіКА и профили `ha-solarman` (`pv_power`, `pv_energy_today`, `grid_power`, `battery_soc`, `load_power`, `inverter_status` и др.).
- Слой ничего не опрашивает повторно: он переименовывает уже прочитанный снимок, расход шины не меняется. Поведение `telemetry` не изменено.
- Непрочитанное значение остаётся `null`; ноль не подставляется. Набор ключей постоянный.
- Семейный и старый профили называют две группы ключей по-разному; слой принимает оба варианта.
- Соответствие «поле → регистр» и список заполненных на AM3 полей: [`docs/LIVE_FIELDS.md`](docs/LIVE_FIELDS.md).
- Версия `1.4.8`.

### Проверено
- Сборка PlatformIO `esp32-s3-supermini` — SUCCESS, host-тесты — SUCCESS.
- На физической плате и логгере LSW5 не проверено.

## v1.4.7-firmware

### LSW5: исправление идентификации
- Проверка логгера пробует `/status.html`, `/index_cn.html` и корень веб-интерфейса.
- Заводская Basic Auth отправляется только после явного HTTP 401 с `WWW-Authenticate: Basic`.
- Неподтверждённые кандидаты остаются в диагностическом списке, но выбрать их в настройках нельзя. Выбор доступен только после подтверждения числового SN логгера.

### SG02LP1: дополнительные read-only данные
- В медленный цикл добавлены температура батареи (182), энергия заряда/разряда батареи за день и суммарно (70–75), импорт/экспорт сети за день (76–77), энергия нагрузки за день и суммарно (84–86).
- Счётчики читаются одним FC03 блоком 70–86 и кэшируются между быстрыми циклами. PV total (96–97) также остаётся в снимке между медленными чтениями.
- Масштабы и преобразование температуры взяты из LP1 family reference map; точная карта AM3 всё ещё не подтверждена. Все новые поля остаются read-only.
- Не активируются 0x00BD, спорные масштабы мощности/тока, TOU, PV4 и любые записи.

### Проверка
- PlatformIO ESP32-S3 build и host tests запускаются GitHub Actions для PR.
- Физическая проверка на LSW5/AM3 выполняется владельцем после OTA; до неё аппаратная проверка не заявляется.

## v1.4.6-firmware

### Исправление поиска и идентификации LSW5
- TCP 8899 по-прежнему обнаруживает совместимый логгер, но теперь HTTP-проверка `/status.html` сначала выполняется без авторизации.
- Если устройство отвечает HTTP 401 с `WWW-Authenticate: Basic`, выполняется повторный запрос с заводскими учётными данными. Для других TCP-кандидатов пароль не отправляется.
- Парсер больше не останавливается на первом совпадении `cover_mid`/`cover_sta_mac`/`webdata_sn`: он пропускает HTML ID и находит фактическое присваивание JavaScript-переменной.
- Подтверждение личности по-прежнему требует корректного серийного номера самого логгера; отсутствующие MAC/SN инвертора остаются пустыми.

### SG02LP1: расширение безопасного чтения регистров
- Добавлены чтение состояния инвертора (59), суточной выработки PV (108), напряжения/тока PV1–PV3 (109–114), а также объединённое чтение уже используемых данных батареи и мощности PV1–PV3 (183–188).
- Чтение сгруппировано в непрерывные FC03-блоки: меньше запросов к логгеру при том же наборе параметров.
- Для AM3 остаётся семейный read-only профиль, не подтверждённый точной официальной картой. Регистр 189 (0x00BD), спорные масштабы мощности/тока, TOU и все записи не активируются. PV4 не добавляется.

### Проверено
- PR [#8](https://github.com/Ponamarenko/deye-hub/pull/8) merged: `226b22b47c757592d4551818a2b85b9febb56305`.
- PlatformIO ESP32-S3 build и host logic tests: SUCCESS ([PR CI run 48472972412](https://github.com/Ponamarenko/deye-hub/actions/runs/48472972412)).
- Build + host tests на merge commit: SUCCESS ([main CI run 48473271397](https://github.com/Ponamarenko/deye-hub/actions/runs/48473271397)).
- OTA release workflow: SUCCESS ([run 48473278876](https://github.com/Ponamarenko/deye-hub/actions/runs/48473278876)).
- Release asset [`firmware.bin`](https://github.com/Ponamarenko/deye-hub/releases/download/v1.4.6-firmware/firmware.bin): 1,468,736 bytes; SHA-256 `41bfd12c3a25dd161d7c9986a9bdb9a762090e67003651c585e29eb06bf20c65`.
- [`SHA256SUMS.txt`](https://github.com/Ponamarenko/deye-hub/releases/download/v1.4.6-firmware/SHA256SUMS.txt) опубликован.
- Корневой `firmware.bin` синхронизирован с релизом в main commit `5928bd5df8a4a35603c590944af3efdcefdf96bb`.
- Физическая установка v1.4.6 и проверка поиска/телеметрии на ESP32-S3 + LSW5 ещё не подтверждены; OTA устанавливает владелец.

## v1.4.5-firmware

### Поиск Wi-Fi логгеров: добавлен UDP 6021
- После классического UDP 48899 выполняется поиск по UDP 6021 запросом \`AT+YZVER\` (протокол обнаружения из проекта mcirsta/deye-monitor).
- Ответ \`+ok=<version>\` добавляет кандидата с IP и версией прошивки.
- Для кандидата выполняется HTTP GET \`/status.html\` с factory Basic Auth \`admin/admin\`; при успешной проверке \`cover_mid\` извлекаются SN логгера, MAC (\`cover_sta_mac\`) и SN инвертора (\`webdata_sn\`).
- Если HTTP-идентификация недоступна, кандидат остаётся видимым, но явно помечается как неподтверждённый; MAC/SN не выдумываются.
- TCP 8899 теперь сканируется как дополнительный путь даже если UDP уже нашёл устройства — это позволяет собрать смешанный список из нескольких типов логгеров. TCP-ответы проверяются через `/status.html`; если проверка не прошла, устройство остаётся неподтверждённым кандидатом.
- В веб-интерфейсе показывается список всех результатов с IP, MAC, SN, версией, методом обнаружения и статусом проверки. Можно выбрать нужное устройство отдельно.
- Версия \`1.4.5\`.

### Источник протокола
- \`https://github.com/mcirsta/deye-monitor\` — \`src/discovery.cpp\`: UDP 6021, запрос \`AT+YZVER\`, ответ \`+ok=...\`, последующая проверка HTTP \`/status.html\` и поля \`cover_mid\`, \`cover_sta_mac\`, \`webdata_sn\`.
- Это независимый способ для совместимых LSW-логгеров; поддержка UDP 6021 на конкретном LSW5/firmware 5406 владельца ещё должна быть проверена на устройстве.

### Проверено
- ESP32-S3 firmware build: SUCCESS ([PR build run 48471287069](https://github.com/Ponamarenko/deye-hub/actions/runs/48471287069)).
- OTA release опубликован: [v1.4.5-firmware](https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.5-firmware). `firmware.bin` — 1,467,056 bytes; SHA-256 `278ba71bb02f125225470798b75d9b7efb6786f6889aa0048cd290d20e9ef89f`. [Release workflow 48471503699](https://github.com/Ponamarenko/deye-hub/actions/runs/48471503699) — SUCCESS.
- На физическом ESP32-S3 и LSW5 пока не проверено.

## v1.4.4-firmware

### Поиск логгера: опрос останавливается на время поиска
- Роутер на 8899 находился, а логгер нет: скорее всего логгер пускает мало TCP-клиентов, и плата занимала одно место опросом.
- На время поиска `Poller` отключается от логгера, после поиска подключается снова.
- Настроенный логгер (`inverter_ip`) показывается в списке всегда, если плата уже держит с ним связь.
- Новый адрес `/api/probe?ip=192.168.25.14` — одна проверка TCP: `ok`, `errno`, время в мс.
- Версия `1.4.4`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.
- Тесты на ПК прошли.

**НЕ проверено на плате. Для обновления используйте /ota.**

## v1.4.3-firmware

### Поиск логгера: порт 8899 проверяется внимательнее
- Ожидание соединения на каждом адресе увеличено с 200 мс до 500 мс: на слабом Wi-Fi ARP и рукопожатие не успевали.
- Одновременно проверяются 8 адресов.
- Успех проверяется по адресу собеседника (`getpeername`), а не только по `SO_ERROR`.
- Настроенный логгер (`inverter_ip`) проверяется первым — один вход без перебора подсети.
- Если перебор ничего не нашёл, а плата уже держит связь с настроенным логгером, кнопка показывает этот логгер в списке.
- В тексте ошибки видно, сколько адресов и соединений проверено.
- Версия `1.4.3`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.
- Тесты на ПК прошли.

**НЕ проверено на плате. Для обновления используйте /ota.**

## v1.4.2-firmware

### Поиск Wi-Fi логгеров по TCP 8899
- У LSW5 с прошивкой 5406 порт UDP 48899 закрыт, поэтому поиск ничего не находил.
- Если UDP не ответил, плата проверяет порт 8899 (порт данных Solarman V5) на всех адресах подсети /24.
- Шесть адресов проверяются одновременно, полный проход занимает около 8 секунд.
- Последовательность и SN логгера плата узнаёт из первого ответа на чтение.
- Обновлён текст кнопки и подсказки на странице настроек.
- Версия `1.4.2`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.
- Тесты на ПК прошли.

**НЕ проверено на плате. Для обновления используйте /ota.**

## v1.4.1-firmware

### Поиск Wi-Fi логгеров (unicast fallback)
- Добавлено unicast-сканирование подсети /24, если broadcast не проходит.
- UDP привязан к порту 48899.
- Повторные запросы каждую секунду.
- Текст ошибки в `/api/discover/all`.
- Версия `1.4.1`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.
- Тесты на ПК прошли.

**НЕ проверено на плате. Для обновления используйте /ota.**

## v1.3.14-firmware

### Список Wi-Fi логгеров
- Добавлен эндпоинт `/api/discover/all`, который возвращает все найденные логгеры (IP, SN, MAC).
- Кнопка «Найти логгер в сети» теперь показывает список и позволяет выбрать нужный логгер, если рядом несколько.
- Версия `1.3.14`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.
- Тесты на ПК прошли.

**НЕ проверено на плате. Для обновления используйте /ota.**

## v1.3.13-firmware

### Список BLE устройств
- Добавлен эндпоинт `/api/ble/scan`, который возвращает список найденных BLE устройств (MAC, имя, RSSI).
- Кнопка «Найти BLE логгер» теперь показывает список и позволяет выбрать нужный логгер, если рядом несколько.
- Версия `1.3.13`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.
- Тесты на ПК прошли.

**НЕ проверено на плате. Для обновления используйте /ota.**

## v1.3.12-firmware

### BLE поиск в веб-интерфейсе
- Добавлена кнопка «Найти BLE логгер» на странице конфигурации.
- Добавлен эндпоинт `/api/ble/discover`, который сканирует BLE и возвращает MAC/имя.
- Версия `1.3.12`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.

**НЕ проверено на плате. Для обновления используйте /ota.**

## v1.3.11-firmware

### BLE и RS-485 транспорты
- BLE: исправлен приём уведомлений (статический экземпляр для NimBLE callback), теперь чтение регистров работает.
- BLE: добавлен автопоиск логгера (сканирование по имени `AP_...`/`Deye`/`WiBLE`), если MAC не задан, с сохранением в конфиг.
- RS-485: убран повторный `serial.begin()` в `connect()`, который сбрасывал пины, настроенные `TransportManager`.
- Версия `1.3.11`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.
- Тесты на ПК: `test_link`, `test_ota`, `test_wifi`, `test_scale` — прошли.

**НЕ проверено на плате. Для обновления используйте /ota.**

## server-bridge (без изменения прошивки)

### Мост сервер ↔ инвертор
- Добавлен HTTP-приём данных `POST /api/v1/ingest` (конверты телеметрии/агрегатов от платы, дедупликация по `(device_id, boot_id, seq)`).
- Добавлены таблицы `ingest_log` и `commands` в базе.
- MQTT-клиент теперь подписывается на `deye/+/cmd_ack` и обновляет статус команд в базе.
- `publish_device_command` добавляет `cmd_id` и `ts`, возвращает `cmd_id`.
- Эндпоинты настроек создают запись команды и возвращают `cmd_id`.
- Добавлен `GET /devices/{device_id}/commands/{cmd_id}` для проверки статуса команды.
- Исправлена синтаксическая ошибка в `server/src/mqtt/mqtt_client.py`.

### Проверено
- `python -m py_compile` для изменённых файлов сервера — OK.

**НЕ проверено на живом сервере и базе.**

## v1.3.10-firmware

### Структурированная карта регистров в прошивке
- Добавлен модуль `RegisterMap` (`firmware/src/protocol/RegisterMap.h/.cpp`): единый описатель 55 регистров (адрес, имя, поле приложения, тип, масштаб, единица, доступ R/W, диапазон, категория).
- `WriteGuard` теперь берёт белый список и диапазоны из `RegisterMap` (без дублирования таблицы).
- Добавлен эндпоинт `/api/registers` (JSON) — плата отдаёт полную карту регистров.
- Версия `1.3.10`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.
- Тесты на ПК: `test_link`, `test_ota`, `test_wifi`, `test_scale` — прошли.

**НЕ проверено на плате. Для обновления используйте /ota.**

## v1.3.9-firmware

### Плата как шлюз (без локального управления)
- Убрана страница `/control` («Управление инвертором») и её маршруты: `/control`, `/api/settings`, `/api/settings/refresh`, `/api/writes`, `/api/write`.
- Кнопки на эти страницы удалены из вкладки «Служебное» на `/config`.
- Плата остаётся шлюзом: читает инвертор и отправляет телеметрию на сервер; управление инвертором выполняется на сервере через MQTT-команды.
- Безопасность записи (белый список, лимиты, журнал) остаётся для команд с сервера.
- Настройки инвертора по-прежнему читаются раз в 60 с и публикуются на сервер при подключённом MQTT.
- Автодетект масштаба мощностей и тока оставлен.

### Версия
- `firmware/include/version.h`: `1.3.9`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS: RAM 65 564, Flash 1 431 625 байт (75,3 %).
- Тесты на ПК: `test_link`, `test_ota`, `test_wifi`, `test_scale` — прошли.

**НЕ проверено на плате. Для обновления используйте /ota.**

## v1.3.8-firmware

### Исправление масштаба мощностей и тока батареи
- Причина ошибки: автоопределение включалось только при `|inverter_w| >= 500 Вт`, а на plate пользователя `inverter_w = 410 Вт`, поэтому масштаб остался 1. Также порог тока `|batteryW| > 100 Вт` не давал определить ток (39 Вт).
- Новый детектор: решение по энергобалансу `Grid + Inverter ≈ Load`, только если в одном цикле прочитаны все нужные блоки и `|inverter_w| > 100 Вт`. Решение принимается после 3 подряд совпадающих циклов (гистерезис). Сохраняется в NVS и пересматривается раз в час.
- До появления уверенности используется сохранённое значение, поле `scale_confidence` в `/status` (low/high/manual).
- Конфиг `power_scale` (0 = авто, 1, 10) теперь реально применяется; ручное значение главнее авто. Поле добавлено в `/config` (вкладка «Инвертор»).
- Ток батареи: добавлены `battery.current_a_calc = power_w / voltage_v` и флаг `battery.current_suspect`, если ток и расчётный расходятся более чем в 2 раза при `power_w > 20 Вт`. Масштаб тока определяется по отношению измеренного тока к расчётному (0.07–0.14 → ×0.1, 0.7–1.4 → ×0.01).
- Каждое изменение масштаба логируется одной строкой.
- Также в этом релизе: главная страница очищена (только кнопка «Открыть настройки»), служебные кнопки перенесены во вкладку «Служебное» на `/config`.

### Версия
- `firmware/include/version.h`: `1.3.8`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS: RAM 65 564, Flash 1 447 857 байт (76,2 %).
- Тесты на ПК: `test_link`, `test_ota`, `test_wifi`, `test_scale` — прошли.

**НЕ проверено на плате. Значения регистров взяты из docs/deye-protocol-and-registers.md и данных пользователя. Подтвердить сверкой с приложением Solarman: нагрузка ___ Вт, сеть ___ Вт, ток батареи ___ А. Для обновления используйте /ota.**

## v1.3.7-firmware

### Кнопки на служебные страницы
- На главной странице (по IP адресу) появился блок **«Служебные страницы»**. В нём кнопки на страницы, у которых раньше не было входа из меню:
  - `/status` — состояние устройства;
  - `/api/live` — последние данные инвертора;
  - `/api/writes` — журнал записей;
  - `/api/settings` — настройки инвертора в JSON;
  - `/scan` — скан Wi-Fi сетей;
  - `/ota/status` — какой раздел прошивки работает;
  - `/reboot` — перезагрузка (с подтверждением).
- На странице `/config` добавлены кнопки **«Управление инвертором»** и **«Состояние устройства»**.
- На странице `/control` добавлена кнопка **«Состояние»**.
- Новых маршрутов нет: все страницы уже были в прошивке, изменились только кнопки.

### Версия
- `firmware/include/version.h`: `1.3.7`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS.

**Не проверено на плате: страницы в браузере на устройстве не открывались.**

## v1.3.6-firmware

### Управление инвертором с телефона
- Новая страница **`/control`** — «Управление инвертором». Кнопка входа есть на главной странице.
- Страница показывает текущие настройки инвертора: рабочий режим, приоритет энергии, заряд от сети и от генератора, ток заряда и разряда, ток заряда от сети, SOC начала заряда, отключения и перезапуска, нулевой экспорт, максимальная продажа.
- У каждого поля своя кнопка **«Записать»**. Перед записью браузер спрашивает подтверждение.
- Новых регистров нет: страница пишет только те адреса, что уже есть в белом списке `WriteGuard`. Запись идёт тем же путём, что и команда MQTT: проверка диапазона, пауза 400 мс, не больше 20 записей в минуту, чтение регистра обратно и сверка значения.
- После записи страница берёт новое значение из журнала `/api/writes` и показывает итог: «Записано и проверено» или текст ошибки.
- Внизу список последних 8 записей (адрес, значение, результат).
- Если включён `read_only` или `local_lock`, кнопки записи выключены, а сверху висит предупреждение с причиной.

### Настройки теперь читаются без MQTT
- Раньше настройки инвертора читались раз в 60 с только при подключённом MQTT. Теперь они читаются всегда, когда есть связь с инвертором.
- Новый кэш `protocol/SettingsCache` (768 байт, без выделения памяти в критической секции) хранит последний снимок настроек.
- `GET /api/settings` — настройки, возраст снимка, флаги `read_only`, `local_lock`, `writes_enabled`.
- `POST /api/settings/refresh` — прочитать настройки сейчас (запрос уходит в задачу `InverterWriter`, веб-поток не ждёт инвертор).
- Обе точки требуют пароль веб-доступа, как `/config`.

### Версия
- `firmware/include/version.h`: `1.3.6`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS: RAM 65 564, Flash 1 444 437 байт (76,0 %).

**Не проверено на плате: инвертор не подключён, записи не отправлялись. Значения регистров взяты из `docs/deye-protocol-and-registers.md`, как у команд MQTT 1.3.0.**

## v1.3.5-firmware

### Вкладки на странице настроек
- Длинная страница `/config` разбита на четыре вкладки сверху: **Wi-Fi**, **Инвертор**, **Сервер**, **Сеть**. Так делают в роутерах.
- **Wi-Fi** — SSID и пароль.
- **Инвертор** — протокол опроса, IP и SN логгера, кнопка поиска логгера, `read_only`, `local_lock`, блок «Настройки опроса» (интервал, таймаут).
- **Сервер** — MQTT, секрет подписи команд, HTTP-приём, адрес манифеста OTA, токен.
- **Сеть** — имя устройства, точка доступа, статический IP, локальный веб-доступ.
- Все поля остались в одной форме: кнопка «Сохранить и перезагрузить» видна на любой вкладке и сохраняет все поля, включая скрытые.
- Открытая вкладка пишется в адрес (`/config#server`): после перезагрузки страницы открывается она же.
- На узком экране (360 px) вкладки переносятся на вторую строку, горизонтальной прокрутки нет.

### Версия
- `firmware/include/version.h`: `1.3.5`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS: RAM 64 772, Flash 1 431 085 байт (75,3 %).
- Тесты на ПК `firmware/test/host/run.sh`: `test_link`, `test_ota`, `test_wifi` — прошли.
- Страница проверена в браузере на копии HTML: переключение вкладок, ширины 430 и 360 px, все поля попадают в форму.

**Не проверено на плате: страницу отдаёт сама плата, в браузере я смотрел копию HTML.**

## v1.3.4-firmware

### Ложные ошибки в `/status`
- Поле `poll.last_error` показывало `Response timeout` при `last_ok: true` и `blocks_ok` 4 из 4. Текст ошибки от прошлой попытки не стирался после удачного цикла.
- Теперь `poll.last_error` пусто, когда прочитаны все блоки. Когда часть блоков не прочитана, там причина первого сбойного блока.
- Транспорты `SolarmanV5Transport`, `Rs485Transport`, `BleWibleTransport` стирают свой текст ошибки после удачного чтения. Поле `transport_error` больше не держит старую ошибку.

### Скорость опроса
- Логгер отвечает на запрос одного регистра блоком шире запроса: 4 байта вместо 2. Транспорт повторял такой запрос дважды и брал первые значения только на третьей попытке.
- Теперь широкий блок принимается сразу: он начинается с запрошенного адреса, первые значения верные.
- Минус два обмена на каждый такой запрос. Это была причина `max_cycle_ms` 3218 при `last_cycle_ms` 709.
- Блок шире 16 регистров (32 байта) не принимается: это не ответ на запрос.

### Версия
- `firmware/include/version.h`: `1.3.4`.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS: RAM 64 772, Flash 1 429 293 байта (75,2 %).
- Тесты на ПК `firmware/test/host/run.sh`: `test_link`, `test_ota`, `test_wifi` — все проверки прошли.

**Не проверено на плате. Время цикла до и после правки не сравнивалось.**

## Документация (после v1.3.3)

### Прошивка по разделам через USB
- `FLASH_INSTRUCTIONS_RU.md`: новый раздел «Прошивка в выбранный раздел (USB)». У esptool нет отдельной команды для слота, раздел задаёт адрес: **Основной** `0x20000`, **Аварийный** `0x1F0000`.
- Описано, как выбрать слот после записи: очистка `otadata` (`erase-region 0xE000 0x2000`) даёт загрузку с **Основного**. Без очистки плата грузится из **Аварийного** и показывает прежнюю версию.
- Объяснена причина отката образа, залитого через `/ota`: состояние `PENDING_VERIFY` без удачного опроса инвертора.
- Прошивка не менялась, файлы и тег `v1.3.3-firmware` те же.

## v1.3.3-firmware

### Имена разделов
- Слоты названы одинаково везде: `app0` — **Основной**, `app1` — **Аварийный**, слот без прошивки — **Пусто**.
- Имена считают две функции в `firmware/src/web/WebServer.cpp`: `slotName()` — короткое имя, `slotText()` — имя с меткой, например `Основной (app0)`.
- Страница `/ota`: «Активный раздел: **Основной (app0)** → запись в **Аварийный (app1)**». Блок про откат переписан и объясняет три имени.
- `GET /ota/status`: новые поля `running_name`, `next_name`; старые `running_label`, `next_label` остались.
- `GET /status`: новое поле `partition_name`.
- `POST /ota/switch`: ответ дополнен полем `switched_to_name`. Лог в порт: `switched to Аварийный (app1)`.

### Кнопка «Переключить раздел»
- Кнопка переехала на главную страницу (`/`), в блок «Раздел прошивки»: видно активный слот, рядом кнопка **«Переключить раздел»**. Раньше переключение было только на `/ota`.
- Нажатие спрашивает подтверждение, делает `POST /ota/switch` и показывает, куда переключилось. Дальше плата перезагружается.
- Кнопка неактивна, если в другом слоте нет прошивки, и пишет причину: «В другом разделе нет прошивки, переключать некуда».
- На `/ota` кнопка называлась «Загрузиться с другого раздела». Теперь имя одно: «Переключить раздел».

### Документы
- `FLASH_INSTRUCTIONS_RU.md`: в таблице разделов колонка «Название».
- `docs/ota.md`: имена слотов, поля JSON, где кнопка переключения.

### Проверено
- Сборка `pio run -e esp32-s3-supermini` — SUCCESS: RAM 64 772, Flash 1 428 609 байт (75,2 %).
- Тесты на ПК `firmware/test/host/run.sh`: `test_link`, `test_ota`, `test_wifi` — все проверки прошли.

**Не проверено на плате. Страницы в браузере не открывались.**

## v1.3.2-firmware

### Запасная точка доступа
- Новый модуль `firmware/src/wifi/`: `FallbackApPolicy.h` (чистая логика) и `FallbackAp.h/.cpp` (WiFi).
- Точка доступа `DeyeHub-XXXXXX` (пароль `admin123`) включается после 5 неудачных подключений подряд или 5 минут без домашней сети; выключается через 10 минут после возврата связи.
- Ручной вход: `GET /api/ap` (состояние), `POST /api/ap/recover` (держать точку доступа 10 минут).
- Поле `fallback_ap` в `/config` (по умолчанию включено). При `ap_always_on = true` запасной режим не работает: точкой доступа управляет веб-сервер.
- Документ: `docs/fallback-ap.md`.

### Тесты
- `firmware/test/host/test_wifi.cpp`: пороги, удержание, закрытие, окно восстановления, выключенный режим.

**Не проверено на плате.**

## v1.3.1-firmware

### Автообновление с сервера
- Новый модуль `firmware/src/ota/`: `OtaPolicy.h` (чистая логика: разбор и сравнение версий, проверка манифеста, политика повторов) и `OtaClient.h/.cpp` (HTTP(S), запись в неактивный слот, SHA-256 по ходу записи).
- Манифест: `version`, `url` (только https), `sha256` (64 hex), `size`. Несовпадение SHA-256 — `Update.abort()`, текущая прошивка остаётся.
- Адрес манифеста — поле `ota_manifest_url` в `/config`. Проверка раз в 6 часов при подключённом Wi-Fi; пусто — выключено.
- Не больше 3 попыток на версию, пауза 30 с / 2 мин / 5 мин, новая версия сбрасывает счётчик.
- Локальный API: `GET /api/ota/check`, `POST /api/ota/apply` (Basic Auth).
- Команда MQTT `ota_update` с `url`, `sha256`, `version`; работает без инвертора, отвечает в `cmd_ack`.
- Ручная загрузка через `/ota` не менялась.
- Документ: `docs/ota.md`.

### Тесты
- `firmware/test/host/test_ota.cpp`: версии, манифест, повторы.

**Не проверено на плате и на сервере.**

## v1.3.0-firmware

### Подписанные команды
- Команда в `deye/{device_id}/cmd` принимается только с HMAC-SHA256 в поле `sig` и меткой времени `ts`. Подпись считается по строке `v1|<device_id>|<cmd_id>|<ts>|<command>|<sorted params>`; JSON-порядок и форматирование чисел на подпись не влияют.
- Новый чистый код без Arduino: `firmware/src/link/LinkCrypto.h` (SHA-256, HMAC-SHA256, hex), `CanonicalParams.h` (сортировка и отказ при переполнении), `CommandGate.h` (режимы, окно времени ±300 с, защита от повтора `cmd_id` 10 минут). Arduino-слой: `LinkAuth.h/.cpp`.
- Нет секрета и подпись не обязательна — поведение 1.2.5 (совместимость). Секрет есть — подпись обязательна. `link_require_sig` без секрета отклоняет все команды.
- Без NTP подписанные команды отклоняются: `clock not set (NTP), signed commands refused`.
- Отклонённая команда не ставится в очередь записи; причина уходит в `cmd_ack.error`. При `bad signature` в Serial печатается текст, который надо было подписать.
- Конфиг: `link_secret` (до 64 символов), `link_require_sig`. Поля есть на `/config`.
- Утилита `tools/sign_command.py` — подпись команды из командной строки.

### TLS
- Нет сертификата и `mqtt_allow_insecure = false` — MQTT не подключается. Молчаливого `setInsecure()` больше нет.
- Новое поле конфига `mqtt_allow_insecure` (по умолчанию выключено).

### Тесты
- `firmware/test/host/run.sh` — тесты чистой логики на ПК (g++): SHA-256, HMAC-SHA256 по RFC 4231, hex, сортировка параметров, режимы, окно времени, повтор, подделка.
- Документ: `docs/device-link.md`.

**Не проверено на плате и на брокере.**

## v1.2.5-firmware

### Откат нежелательных изменений v1.2.4
- Таблица разделов снова с двумя OTA-слотами: `app0` 0x20000 (0x1D0000), `app1` 0x1F0000 (0x1D0000), `spiffs` 0x3C0000 (0x40000). Возвращён `firmware/partitions.csv` из v1.2.3.
- Возвращены модули, удалённые в v1.2.4: `WriteGuard`, `IngestClient` (с буфером `/ingest.spool`), `LoggerDiscovery` (UDP 48899), `RuntimeStats`, `TelemetryCache`, NTP, блочный опрос.
- Возвращена запись в инвертор: `/api/write`, `/api/writes`, `/api/rotate_token`, `read_only`, `local_lock`, очередь `InverterWriter`. По умолчанию запись выключена.
- Возвращён разбор SN логгера из строки конфига (правка v1.2.3).
- Веб-обновление: снова доступны `/ota` и `POST /update`, добавлены `/ota/status` и `POST /ota/switch` — загрузка с другого OTA-раздела (откат).
- Режим флеша: DIO, 40 МГц (`platformio.ini` и `firmware/boards/esp32-s3-supermini-4mb.json`). 80 МГц вызывал цикл перезагрузок.
- Сохранено из v1.2.4: стек задачи `InverterPoller` 24 КБ, `device_id` из MAC, версия из `version.h`.

### Файлы релиза
- `bootloader.bin`, `partitions.bin`, `firmware.bin`, `SHA256SUMS.txt`

### Прошивка
```
python -m esptool --chip esp32s3 --port COMx erase-flash
python -m esptool --chip esp32s3 --port COMx write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x0 bootloader.bin 0x8000 partitions.bin 0x20000 firmware.bin
```
Если плата загружается из `app1`, перед USB-прошивкой выполните `python -m esptool --chip esp32s3 --port COMx erase-region 0xE000 0x2000` (сбрасывает выбор слота, настройки в LittleFS сохраняются) либо `erase-flash` (стирает всё).

**НЕ проверено на плате этим релизом.**

## v1.2.4-firmware

### Изменения
- Исправлена рассинхронизация ответов Solarman V5: drain сокета перед запросом, 700мс пауза + 200мс drain после аномалий, до 3 попыток, переподключение после 3 неудач подряд, холостой запрос после reconnect, мин. 250мс между запросами, таймаут 3000мс по умолчанию
- Достоверность данных: блоки, которые не прочились, не превращаются в нули. Хранение последнего успешного значения + age_s; в JSON поля нечтенных блоков = null (если старше 3 мин), объект "blocks" со статусом каждого блока
- Автоопределение coarse_scale (power_scale) только когда в цикле успешно прочитаны все блоки; добавлен конфиг power_scale (0=auto, 1, 10) — пока только в /status
- Печать JSON в Serial через serializeJson напрямую, без промежуточного String буфера
- /status: добавлен poll.blocks[] с addr, ok, fail, last_error, last_ms, age_s
- Device ID: генерация из 6 hex-символов WiFi MAC (deye-xxxxxx), авторемонт битых ID (пусто, deye-001, deye-0000)
- Версия 1.2.4 в firmware/include/version.h (единый источник)
- Убран include/arduino.h (конфликт на case-insensitive FS)
- Исправлен stack overflow в задаче InverterPoller (стек 8 КБ → 24 КБ)
- Исправлен баг веб-интерфейса: главная страница показывала «FW 1.0.35» вместо актуальной версии (хардкод заменён на DEYE_HUB_VERSION из version.h)
- Веб-интерфейс: главная страница упрощена — только версия прошивки и кнопка входа в настройки; OTA-переключатель раздела убран (оставлен один раздел app0, расширен до ~3.7 МБ под код)
- Таблица разделов: один OTA-раздел app0 (0x20000, размер 0x3A0000), spiffs в конце (0x3C0000)

### Статус
НЕ проверено на плате и логгере этим релизом.

### Файлы релиза v1.2.4-firmware
- bootloader.bin
- firmware.bin (1,067,936 байт)
- partitions.bin
- SHA256SUMS.txt

### Полная прошивка (очистка + запись всех разделов)
```bash
python -m esptool --chip esp32s3 --port COMx erase_flash
python -m esptool --chip esp32s3 --port COMx write-flash --flash-mode dio --flash-freq 80m --flash-size 4MB \
  0x0 bootloader.bin \
  0x8000 partitions.bin \
  0x20000 firmware.bin
```

Если устройство загружается со старого раздела OTA (app1), обязательно выполните `erase_flash` перед записью — это сбросит otadata и заставит загружаться с нового образа.

### Обновление только прошивки (без стирания флеша)
```bash
python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin
```

## Docs: modbus-registers — исправление карты регистров
- Исправлен порядок слов для U32/U64: low-word first (как в прошивке, `u32lo`).
- Исправлены коды состояния: `status` (0x003B) и `battery_status` (0x00BD).
- Исправлены типы: `battery_power_w`, `battery_current_a`, `pv1_w`, `pv2_w` — знаковые (int16); ток батареи — масштаб авто 0.01/0.1.
- Удалён дубликат записи 0x0118; исправлено число регистров (55) и статистика.
- Исправлены decode-функции и примеры (parse_telemetry.py, README).

## Docs: modbus-registers — дополнительные исправления
- Удалён дубликат строки 0x0118 в `README.md` (теперь один раз, как в JSON/CSV/MODBUS_MAP).
- Исправлен CSV: поле `address_dec` "78,80" для `total_import_kwh` заключено в кавычки; все поля с запятыми корректно квотированы (CSV теперь парсится).
- Уточнён `total_import_kwh` (0x004E + 0x0050, несмежные регистры, пропускает 0x004F) в SCALING.md.
- `parse_telemetry.py`: знаковые int16 для power-регистров и battery_current; battery_current — знаковое значение.

## Docs: modbus-registers — финальная выверка
- `app_field_mapping.json`: типы `pv1_power`, `pv2_power`, `battery_power` исправлены U16 → int16; `battery_current` U16 → int16, масштаб 0.01/0.1 (auto), описание уточнено.
- `registers.json`/`registers.csv`: масштаб `battery_current_a` приведён к виду 0.01/0.1 (auto); описание уточнено (знаковый, масштаб авто).
- Таблицы в `README.md` и `docs/MODBUS_MAP.md` отсортированы по адресу; добавлен раздел «Firmware Read Blocks».
- Заметки в `README.md` структурированы (порядок слов, знаковые int16, авто-масштабы, несмежный U32, температуры, ограничения).
- Все файлы приведены к единому виду масштаба батарейного тока.
