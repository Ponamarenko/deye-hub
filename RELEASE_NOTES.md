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
