# Deye Hub — карта проекта и дорожная карта

Составлено: 2026-12-17 по репозиторию `Ponamarenko/deye-hub` (ветка `feature/mqtt-bridge`,
база — `fork/esp32-portal`, тег `v1.5.23-firmware`), серверу `devos` (192.168.25.225)
и `Ponamarenko/dev-server` (`DEYE-HUB/HUB`, `DEYE-HUB/APK`).

## 1. Цель конечного продукта

Плата ESP32-S3 подключается к инвертору (через Wi-Fi-логгер LSW5 по Solarman V5,
в перспективе RS-485/BLE), читает телеметрию и передаёт её в Android-приложение.
Два пути доставки:

1. **Локально (одна Wi-Fi сеть):** телефон ↔ плата напрямую по HTTP
   (`/api/live`, `/api/history`, `/status`, `/api/settings`), либо телефон сам
   читает логгер по Solarman V5 / Modbus TCP. Интернет и брокер не нужны.
2. **Удалённо (из любой точки мира):** плата → MQTT-брокер с TLS (сейчас EMQX Cloud)
   → телефон (тема `<prefix>/<deviceId>/telemetry`). Брокер доступен из интернета,
   плата сама устанавливает исходящее TLS-соединение — белый IP не нужен.
   Опционально: свой сервер (FastAPI + TimescaleDB + Mosquitto) для истории,
   аккаунтов и команд.

```
Инвертор SUN-12K ──(Solarman V5, TCP 8899)──► ESP32-S3 (Deye Hub v1.5.23+)
                                                │
                 ┌──────────────────────────────┼───────────────────────────────┐
                 ▼ локально                    ▼ удалённо                      ▼ расширение
        телефон (LAN, HTTP 80)         MQTT TLS 8883 → EMQX Cloud      FastAPI + TimescaleDB
        GET /api/live, /api/history    → телефон (MQTT-клиент)        /api/v1/ingest, история,
        DirectLink V5/Modbus TCP       (deye/... или deyehub/v1/...)   WebSocket, команды
```

## 2. Что уже есть

### 2.1 Прошивка ESP32-S3 — `firmware/`, v1.5.23 (стабильная) + `feature/mqtt-bridge`

| Возможность | Состояние | Проверено на железе |
|---|---|---|
| Solarman V5 (TCP 8899) чтение LSW5 | работает, таймаут 10 с, `DEYE_STRICT_SEQ=0` | да (v1.5.23) |
| Профили: legacy, SG02LP1 family (AM3), SG04LP3 read-only | есть, масштаб мощности ×1/×10 (авто + NVS + ручной `power_scale`) | да для PV/АКБ/SOC; сеть/дом/амперы АКБ — сверить с экраном |
| Поиск логгера | UDP/48899 → TCP-скан 8899/502/80 → V5-проверка + HTTP identity (`status.html`: SN логгера, серийник инвертора, MAC) | да |
| Портал на плате | обзор с анимацией, инвертор, мост, система, живой лог, сканер регистров, QR, OTA | да |
| Read-only | `read_only=true`, `localLock`, WriteGuard; FC06/FC16 не используются | да |
| MQTT | legacy `deye/{id}/telemetry|settings|status|cmd_ack` + LWT | да (EMQX Cloud) |
| MQTT Bridge (ветка `feature/mqtt-bridge`, PR #47) | дублирует публикацию в `deyehub/v1/{id}/...`, подписка на `deyehub/v1/{id}/cmd`, LWT на обоих статусах; настройки `mqtt_bridge_enabled`, `mqtt_bridge_device_id`; в QR `t` пока `"deye"` | **нет** (сборка + host-тесты PASS) |
| HTTP ingest | POST на сервер, дисковый спул 864 записи (72 ч) | нет |
| OTA | по URL с SHA-256, откат в bootloader; USB-файлы в HUB | частично |
| Стабильность | PSRAM для аллокаций ≥2 КБ, поллер 16 КБ, heartbeat с heap (~32 КБ) | да |

Ограничения прошивки: запись в инвертор не подтверждена картой для AM3 —
политика read-only; чтение настроек в семейном профиле отключено; история
`/api/history` — 1440 точек по минуте в RAM (после перезагрузки пусто);
MQTT-команды в bridge пока проходят старую валидацию (`write_register`,
`ota_update` ещё разрешены — по плану их убрать/ограничить).

### 2.2 Android-приложение — `mobile/app/`, `ua.deyehub.shell`, 0.11.2 (versionCode 15)

WebView-оболочка (Kotlin) с вёрсткой карты «ТЕХНіКА» (0.9.27-alpha, CC BY-NC-SA 4.0)
и надстройкой `deye-hub-extras.js`.

| Функция | Где | Состояние |
|---|---|---|
| Режим «Плата (LAN)» | `MainActivity.kt`: HTTP GET `/api/live`, `/status`, `/api/history`, `/api/settings` | есть; на телефоне не проверялось |
| Режим «MQTT» | свой MQTT 3.1.1 клиент (TLS системным SSLSocketFactory, keepalive 60 с, reconnect), тема `<prefix>/<deviceId>/telemetry`; prefix по умолчанию `deye` | есть; данные с EMQX приходят |
| Прямое подключение к логгеру | `DirectLink.kt`: V5 (8899) и Modbus TCP (502), только FC03, блоки 0x003B/0x0096/0x00A6/0x00B6 | есть |
| QR-привязка | `QrScanActivity.kt` (CameraX + ML Kit), разбор `{v,h,p,tls,u,pw,d,t}` | есть |
| Поиск платы в LAN | `startDiscovery` — TCP-проба подсети | есть |
| Эксперт/Разработчикам, чтение настроек | `app.js` / `extras.js` | есть |
| Сборка | Gradle 8.11.1, SDK 34, JDK 17+ | SDK/Gradle на `devos` есть; APK 0.11.2 ещё не собран/не установлен |

Шероховатости: в MQTT-режиме `gridConnected`/`stateCode` подставляются константами
(null/2) вместо `grid.relay`/`state_code` из телеметрии; подписка только на `telemetry`
(нет `status`/LWT); самописный MQTT-клиент требует проверки на телефоне.

### 2.3 Сервер — `server/` (FastAPI + TimescaleDB + Mosquitto, Docker)

Есть: `POST /api/v1/ingest` (Bearer-токен), REST устройств/телеметрии/настроек/админки,
MQTT-клиент (paho), docker-compose, nginx, init.sql.
Состояние: референсная заготовка; на `devos` не развёрнут; TLS в MQTT-клиенте — TODO;
CORS `*`; JWT-авторизация пользователей не реализована. Для варианта «напрямую через
брокер» сервер не обязателен.

### 2.4 Регистры — `modbus-registers/` + `docs/`

`registers.csv/json`, `lp1_registers.csv`, `lp3_registers.csv`, `entity_catalog.*`,
`register-profiles.json`, `profiles/p1-*.csv`, `p3-*.csv`, `MODBUS_MAP.md`, `PROTOCOLS.md`,
`SCALING.md`, `REGISTER_MAP_LP1/LP3.md`, `ENTITY_CATALOG.md`, PDF/DOCX протокола V119,
машиночитаемая `RegisterMap.cpp` в прошивке, сканер регистров в портале.

### 2.5 Инфраструктура

- GitHub `Ponamarenko/deye-hub`: ветка `feature/mqtt-bridge` (PR #47), `fork/esp32-portal`
  (v1.5.23), `main` (reference v1.5.19); релизы `v1.5.23-firmware` (`firmware.bin`
  1 454 240 Б, SHA-256 `24b5b150…`).
- `devos` (192.168.25.225, Debian 13, 2 CPU, 7.8 ГБ RAM): PlatformIO, Android SDK, Gradle,
  apktool/jadx, GitHub Actions runner, ser2net; `/srv/repo/dev-server` автосинкается с
  `Ponamarenko/dev-server` раз в минуту.
- `DEYE-HUB/HUB` — полная копия прошивки/доков/регистров/сервера (256 файлов, 8.8 МБ).
- `DEYE-HUB/APK` — исходный APK «ТЕХНіКА» 0.2.5 и распакованный (для справки).
- Реальный стенд: ESP32-S3 SuperMini + SUN-12K-SG02LP1-EU-AM3 + LSW5 192.168.25.14
  (SN 3576343262), EMQX Cloud (broker emqx.com, user xAnder79).

## 3. Потоки данных и совместимость

| Поток | Источник | Формат | Кто читает |
|---|---|---|---|
| LAN HTTP | плата :80 | `/api/live` → `fields` (pv_power, grid_power, load_power, battery_power, battery_soc, …), `/api/history?points=240`, `/status`, `/api/settings` | приложение (режим «Плата») |
| MQTT legacy | плата → брокер | `deye/{id}/telemetry` (JSON: `pv{pv1_w,…}`, `battery{soc,power_w,voltage_v,…}`, `grid{power_w,voltage_v,relay,…}`, `load{power_w,…}`, `state_code`, `state`, `alarm`, `fault`), `settings`, `status` (retained/LWT), `cmd_ack` | приложение (prefix `deye`), MQTT Viewer |
| MQTT bridge | плата → брокер | то же в `deyehub/v1/{bridge_id}/…` + подписка на `cmd` | будущее приложение/сервер (контракт `docs/mqtt-and-server-api.md`) |
| DirectLink | телефон → логгер :8899/:502 | V5/Modbus TCP, FC03 read-only | приложение (диалог подключения) |
| HTTP ingest | плата → сервер | `POST /api/v1/ingest` с `boot_id`, `seq`, `kind=telemetry|aggregate`, спул 72 ч | сервер (история) |
| Веб-портал | браузер → плата :80 | `/`, `/api/*`, `/update`, `/ota` | владелец |

Проверено совпадение форматов: `MainActivity.handleMqttPayload` читает `pv.pv1_w/2/3_w`,
`grid.power_w`, `load.power_w`, `battery.power_w`, `battery.soc`, `grid.voltage_v`,
`battery.voltage_v` — совпадает с `DeyeProtocol` v1.5.23. QR платы (`/api/cloud/qr-config`)
даёт `t="deye"` — приложение подписывается на legacy-тему и данные приходят; для
`deyehub/v1/...` достаточно в QR/настройках указать prefix `deyehub/v1` и bridge device id.

## 4. Разрывы (что мешает назвать проект готовым)

1. **Прошивка / масштаб мощности AM3:** сеть/дом/АКБ-амперы в v1.5.21+ читаются,
   но на железе не сверены с экраном инвертора; запись настроек для семейного профиля
   отключена (нет подтверждённой карты записи AM3).
2. **MQTT Bridge:** ветка не на железе; команды в `deyehub/v1/.../cmd` проходят старую
   валидацию (в разборе — оставить только чтение/пинг или явный `remote_write_enabled`,
   убрать `write_register`/`ota_update` из удалённого контура); QR отдаёт `t="deye"`,
   а не bridge; счётчиков в `/api/cloud/status` нет.
3. **Приложение:** версия 0.11.2 не собрана в APK на `devos` и не проверена на телефоне;
   MQTT-режим захардкодил `gridConnected`/`stateCode`; нет подписки на `status` (онлайн/
   LWT) и на `settings`; нет выбора «локально vs брокер» в одном экране (сейчас два
   отдельных режима в диалоге); нет push/фонового виджета; лицензия карты CC BY-NC-SA
   (некоммерческое использование).
4. **Сервер:** не развёрнут, нет JWT/ролей, TLS в MQTT-клиенте TODO, CORS `*`.
5. **История:** на плате 24 часа в RAM; для долгой истории нужен сервер или
   MQTT→сервер ingest; сейчас сервер не подключён.
6. **Безопасность:** пароль брокера лежит в QR/конфиге платы (plain в `/api/cloud/qr-config`
   и в `/config.json`); в приложении хранится в SharedPreferences; желательно
   ограничить права пользователя EMQX по топикам.

## 5. Дорожная карта до конечного проекта

### Этап 0. Приёмка базы (1 день)
- Прошить v1.5.23 (уже сделано) и зафиксировать на железе: сеть/дом/амперы АКБ vs экран
  инвертора и сканер регистров (0x00A9/0x00B2/0x00BE). Если масштаб ×10 не там — правка
  `computePowerScale`/`power_scale`.
- Собрать APK 0.11.2 на `devos` (`cd mobile/app && ./gradlew assembleDebug`), установить
  на телефон, проверить:
  - LAN-режим: `http://<ip_платы>/api/live` → карта показывает PV/АКБ/сеть/дом;
  - MQTT-режим: EMQX Cloud, prefix `deye`, device id → карта обновляется;
  - QR-сканирование из портала платы → автозаполнение.
  Критерий: живая карта с обоими режимами, без «—» там, где данные есть.

### Этап 1. Два канала в приложении (2–4 дня)
- Экран подключения: выбор «Плата в LAN» / «MQTT-брокер», автоопределение платы в LAN
  (`/api/live` probe), сохранение профилей.
- В MQTT-режиме брать `grid.relay` → `gridConnected`, `state_code` → `stateCode`;
  подписка на `<prefix>/<deviceId>/status` (online/LWT) и `/settings`; показ статуса связи.
- Критерий: можно переключать каналы без перезахода; статус online/offline виден.

### Этап 2. MQTT Bridge в основной контур (2–3 дня)
- Merge PR #47 в `fork/esp32-portal` после проверки на железе (топики `deyehub/v1/...`).
- QR-конфиг: отдавать bridge-префикс/device id (или параметр) для нового приложения.
- Команды: валидация и whitelist только read-only/пинг для удалённого контура,
  `remote_write_enabled=false` по умолчанию; убрать `write_register` и `ota_update`
  из MQTT-команд; счётчики (`published`, `last_pub_ms`, `cmd_acked`) в `/api/cloud/status`.
- Критерий: оба набора топиков видны в MQTTX; команда `ping` отвечает в обоих.

### Этап 3. История и свой сервер (1–2 недели, опционально для «из любой точки»)
- Решить, нужен ли свой бэкенд: если достаточно MQTT-брокера — этап пропускается.
- Если нужен: развернуть `server/` на `devos` (docker-compose: FastAPI + TimescaleDB +
  Mosquitto/EMQX), настроить TLS и JWT/роли, проверить `POST /api/v1/ingest` с платы
  (spool), REST истории, WebSocket в приложении.
- Критерий: приложение показывает историю за сутки/месяц с сервера; плата досылает
  спул после обрыва связи.

### Этап 4. Полировка прошивки (параллельно, 3–5 дней)
- Подтвердить/исправить масштабы и поля настроек AM3; при необходимости включить
  чтение настроек в family-профиле (только чтение).
- Убрать `write_register`/`ota_update` из удалённых команд, добавить `remote_write_enabled`.
- Проверить стабильность 24 ч: heap, heartbeat, отсутствие перезагрузок; собрать
  статистику потерь V5.
- Критерий: сутки без перезагрузок и без «stale replies»/таймаут-петель.

### Этап 5. Релиз (2–3 дня)
- Собрать APK release (`assembleRelease`, подпись), положить в `DEYE-HUB/APK`.
- Тег `v1.5.24-firmware` (или 1.6.0) с `firmware.bin` + SHA256SUMS, синк root `firmware.bin`.
- Обновить `DEYE-HUB/HUB` (исходники + releases + README), обновить `docs/PROJECT_HANDOFF.md`.
- Критерий: установка с нуля (плата + APK) по инструкции, оба канала работают.

### Приоритет «сейчас»
1) Этап 0 (проверка на железе + APK) → 2) Этап 2 (bridge) → 3) Этап 1 (каналы в приложении)
→ 4) Этап 3 (сервер, если нужен) → 5) Этап 5 (релиз).

## 6. Где что лежит

| Что | Репозиторий / путь |
|---|---|
| Прошивка (исходники v1.5.23) | `deye-hub/firmware/`, `dev-server:DEYE-HUB/HUB/firmware/` |
| Прошивка (ветка bridge) | `deye-hub:feature/mqtt-bridge`, `HUB/experimental/mqtt-bridge/firmware/` |
| Готовый образ v1.5.23 | GitHub Release `v1.5.23-firmware`, `HUB/releases/v1.5.23/` |
| Документация | `deye-hub/docs/`, `HUB/docs/` (`PROJECT_HANDOFF.md`, `mqtt-and-server-api.md`, `architecture.md`, …) |
| Регистры | `deye-hub/modbus-registers/`, `HUB/modbus-registers/` |
| Приложение | `deye-hub/mobile/app/` (`README.md`, `CONSPECT.md`) |
| Сервер | `deye-hub/server/` |
| Сборка на сервере | `devos`: PlatformIO, Android SDK, Gradle; `/srv/repo/dev-server` |
| Файлохранилище | `Ponamarenko/dev-server`: `DEYE-HUB/HUB` (прошивка), `DEYE-HUB/APK` (APK) |

## 7. Стратегия выбора канала в приложении

```
пользователь открывает приложение
  ├─ есть Wi-Fi и в сети найдена плата (/api/live отвечает) → LAN-режим (HTTP, быстро)
  └─ платы в сети нет → MQTT-режим (брокер из QR профиля), данные < 1 с от платы
```

- LAN-режим не требует интернета и брокера, но только в своей Wi-Fi сети.
- MQTT-режим работает из любой точки мира; брокер (EMQX Cloud) уже поднят и проверен.
- Свой сервер — опция для истории, аккаунтов и команд; приложение может работать без него.
<<<<<<< HEAD
=======

## 8. Задачи по улучшению (2026-12-17)

- [x] П1. Публикация MQTT из очереди на сетевой задаче (single-threaded PubSubClient)
- [x] П2. Retain для telemetry + буфер последних 8 снимков на время обрыва MQTT
- [x] П3. Расширенный status: poll_ok, last_ok_age_s, logger_sn, inverter_sn
- [x] П4. Счётчики MQTT/очереди/offline в `/api/cloud/status`
- [x] П5. Команды MQTT: удалены `write_register`/`ota_update`; запись — только при `remote_write_enabled=true`
- [x] П6. Релизный конвейер: `FLASH_RU.md` + `USB_RECOVERY/` (bootloader/partitions/firmware) в каждом релизе
- [ ] П7. Кэш последнего снимка на LittleFS (после ребута сразу отдавать снимок с возрастом)
- [ ] П8. `/api/telemetry` (тот же JSON, что в MQTT) для LAN-режима
- [ ] П9. QR-конфиг с bridge-префиксом (`deyehub/v1`) и LAN-адресом платы
- [ ] П10. Watchdog на Network/Web + авто-ребут при низком heap
- [ ] П11. Статистика V5 (ok/fail/stale/latency) в `/status`; адаптивный poll interval
- [ ] П12. История: 5-минутные агрегаты/кольцо на LittleFS, отправка на сервер
- [ ] П13. Приложение: LAN→MQTT автопереключение, `grid.relay`/`state_code` из телеметрии
>>>>>>> feature/mqtt-bridge
