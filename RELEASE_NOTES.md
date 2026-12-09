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
