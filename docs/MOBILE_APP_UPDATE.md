# Обновление приложения ТЕХНІКА (постоянный процесс)

Правило владельца (2026-12-17): приложение ТЕХНІКА обновляется человеком, владелец
по мере выхода новых версий заливает новые APK на сервер `devos`. Агент **сам, без
напоминаний**, выполняет полный цикл: декомпиляция нового APK → перенос наших правок
и рабочего поведения → адаптация под изменения → сборка → проверки → релиз на GitHub.

Новый APK ищи здесь (проверять оба места):
- `/srv/repo/dev-server/DEYE-HUB/APK/*.apk` (синкается с GitHub `Ponamarenko/dev-server`)
- `/srv/apk-work/` (рабочая папка декомпиляции на `devos`)
- `/srv/repo/dev-server/DEYE-HUB/APK/decompiled/<версия>/` — прошлые распаковки

## Что уже сделано и должно сохраниться

Два наших проекта поверх интерфейса ТЕХНІКА:

1. **`mobile/app/` (в `deye-hub`) — своя оболочка `ua.deyehub.shell`** (было 0.11.2):
   - WebView + `WebViewAssetLoader`; ассеты ТЕХНІКА лежат в `app/src/main/assets/`
     без правок; наш слой — `deye-hub-extras.js` (внедряется в WebView, добавляет
     диалог Deye Hub и `window.Native`), `MainActivity.kt` (режимы «Плата LAN» HTTP
     `/api/live|/status|/api/history|/api/settings`, MQTT-клиент `<prefix>/<deviceId>/telemetry`,
     поиск платы в LAN, QR), `DirectLink.kt` (V5 8899 / Modbus TCP 502, только FC03),
     `QrScanActivity.kt` (CameraX + ML Kit).
   - Сборка: `cd mobile/app && ./gradlew assembleDebug` (JDK 17+, SDK 34, Gradle 8.11.1).
   - Версия в `mobile/app/app/build.gradle.kts` (`versionCode` +1, `versionName`).
2. **`DEYE-HUB/APK/deye-hub-mqtt/` (на `devos` → `Ponamarenko/dev-server`)** — мод
   ТЕХНІКА `com.deyehub.monitor` (было 0.2.4-mqtt / 0.2.4 build 39):
   - `module/` — проект Gradle ТЕХНІКА; `overlay/` — только наши файлы:
     `native-shim.js` (мост `window.Native` → MQTT), `deye-hub-mqtt.js` (меню MQTT,
     CA, QR, команды), `MainActivity.kt` (свой MQTT-клиент, темы `deye/{id}/telemetry|status|cmd|cmd_ack`),
     `QrScanActivity.kt`, манифест/график.
   - Сборка: `cd module && ./gradlew assembleDebug` (JDK 17, SDK 34+).
   - Проверки: `node --check overlay/assets/*.js`; `aapt2 dump badging` (пакет, версия);
     симуляция парсинга телеметрии на Node.

## Цикл обновления (выполнять при каждом новом APK)

1. **Зафиксировать новый APK.** `aapt2 dump badging <apk>` → package, versionName,
   versionCode, min/target SDK; сохранить APK в `DEYE-HUB/APK/` (имя как у владельца).
2. **Декомпилировать на `devos`** (инструменты: `/usr/local/bin/apktool`, `jadx`,
   `aapt2`, `apksigner`, `uber-apk-signer`, `dexdump`):
   ```
   apktool d -f <apk> -o /srv/apk-work/apktool-out/<ver>
   jadx -d /srv/apk-work/jadx-out/<ver> <apk>
   ```
   (для больших APK jadx можно с `--no-res`, ресурсы берёт apktool).
3. **Сравнить с предыдущей базой:** diff `assets/` (JS/HTML/CSS — что поменял автор:
   новый `window.Native`, колбэки, разметка/ID, поля телеметрии, QR-формат, настройки),
   diff Kotlin/Java (`jadx`) и `AndroidManifest.xml` (разрешения, активити, SDK).
4. **Перенести новую базу в наши проекты:**
   - `mobile/app/`: заменить `app/src/main/assets/` файлами нового APK ТЕХНІКА
     (кроме нашего `deye-hub-extras.js`); проверить, что `MainActivity.kt`,
     `DirectLink.kt`, `QrScanActivity.kt`, `deye-hub-extras.js` работают с новым
     `window.Native`/DOM/JSON; поправить точки интеграции.
   - `deye-hub-mqtt/`: обновить `module/` (код и ассеты ТЕХНІКА), переприменить
     `overlay/`; сверить имена методов `window.Native`, формат телеметрии/QR,
     manifest/график.
   - Обновить `CONSPECT.md`, `docs/MOBILE_SHELL.md`, версии/`versionCode`.
5. **Проверить и собрать** (см. выше). Обязательные проверки: обе сборки SUCCESS,
   `node --check` JS, `aapt2 dump badging` совпадает с ожидаемым, smoke-тест парсинга
   телеметрии. Проверка на телефоне — владелец (мы не пишем, что установили).
6. **Опубликовать:**
   - APK положить в `DEYE-HUB/APK/` (и/или `deye-hub-mqtt/apk/`), обновить SHA256;
   - GitHub Release в `Ponamarenko/deye-hub`: тег `v<версия>-android` (для `ua.deyehub.shell`)
     или `tehnika-<версия>-mqtt` (для мода; существующие не перезаписывать);
     ассеты `app-debug.apk` (или release) + `SHA256SUMS*.txt`, в теле — что нового;
   - обновить `docs/PROJECT_HANDOFF.md` (дата, версия, коммит, SHA256, что проверено);
   - залить исходники/оверлей в `DEYE-HUB/APK` (автосинк в `Ponamarenko/dev-server`).

## Важные ограничения

- Ассеты и вёрстка ТЕХНІКА — лицензия CC BY-NC-SA 4.0 (© «ТЕХНІКА»), продавать нельзя.
  Наши изменения не должны удалять `NOTICE-TEXHiKA.txt` / `NOTICE.txt`.
- Запись в инвертор из приложения — только чтение/телеметрия и read-only команды,
  пока карта записи AM3 не подтверждена.
- MQTT: плата публикует в legacy `deye/{id}/...` и (ветка bridge) `deyehub/v1/{id}/...`;
  новое приложение должно продолжать работать с legacy-префиксом `deye`, а bridge —
  как совместимое расширение.
- Никаких выдуманных значений: пустые поля — `—`/null, как в текущем приложении.
- Пароли/CA-сертификаты не логировать и не коммитить.

## Ссылки

- Карта проекта и дорожная карта: `docs/PROJECT_STATUS_AND_ROADMAP.md`
- Текущее приложение-оболочка: `mobile/app/README.md`, `mobile/app/CONSPECT.md`
- Мод MQTT (на devos): `/srv/repo/dev-server/DEYE-HUB/APK/deye-hub-mqtt/README.md`
- Тестовые APK/распаковки: `mobile/test-apk/`, `/srv/apk-work/`
