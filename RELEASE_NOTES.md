- ArduinoOTA добавлен для обновления прошивки по воздуху (OTA). Настройка hostname "deyehub", пароль "admin123", обработчики начала/конца/ошибки прогресса.
- Версия прошивки обновлена до 1.0.29. Banner и fw_version обновлены во всех местах.
- WiFiClient::setTimeout принимает секунды (подтверждено из кода ядра Arduino esp32 3.20017.0, строка 325). Используется 5000ms (5s) для TCP connect и чтения ответа.
- /status endpoint дополнен информацией: режим транспорта, IP и SN инвертора (из конфига), read_only, heap, uptime.
- Bugfix: inverter_sn (uint32_t) теперь корректно читается через .as<uint32_t>() вместо | 0, Werte > INT32_MAX сохраняются корректно.
- Web: добавлены проверки форматов файлов при загрузке прошивки (только .bin, размер < 0x1D0000, магический байт 0xE9, chip_id ESP32-S3).

## v1.0.29-firmware
- Режим только чтение включён по умолчанию, запись в інвертор заблокирована на уровне транспорта/протокола/команд MQTT
- Транспорт по умолчанию: WiFi Solarman V5. MQTT необязателен.
- Телеметрия печатается в Serial.
- Статус: НЕ проверено на плате и логгере этим релизом.
- Обновление без стирания флеша: python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin

Релиз v1.0.29-firmware опубликован с файлами:
- bootloader.bin
- partitions.bin
- firmware.bin (1,047,888 байт)
- SHA256SUMS.txt

## v1.0.30-firmware
- Версия прошивки обновлена до 1.0.30. Banner и fw_version обновлены во всех местах.
- Bugfix handleSave: inverter_sn теперь корректно парсится через strtoull для значений > INT32_MAX, Solarman IP/SN validation добавлен (только при transport_mode=1).
- WiFiClient::setTimeout принимает секунды (подтверждено из кода ядра Arduino esp32 3.20017.0, строка 325). Используется 5000ms (5s) для TCP connect и чтения ответа.
- /status endpoint дополнен информацией: режим транспорта, IP и SN инвертора (из конфига), read_only, heap, uptime.
- Web: добавлены проверки форматов файлов при загрузке прошивки (только .bin, размер < 0x1D0000, магический байт 0xE9, chip_id ESP32-S3).

Файлы релиза v1.0.30-firmware:
- bootloader.bin
- partitions.bin
- firmware.bin (1,048,560 байт)
- SHA256SUMS.txt

## v1.0.31-firmware
- Bugfix handleSave: inverter_sn теперь парсится через функцию parseU32 вместо разрушения указателя на временный String (was: const char* sn_str = server.arg("inverter_sn").c_str();).
  Серийный номер валидируется: только цифры, длина 1-10, значение > 0 и <= 4294967295.
  Ошибка: "Серийный номер: только цифры, от 1 до 4294967295".
  Проверка IP и SN выполняется по итоговым значениям после присваивания всем полям.
  WiFiClient::setTimeout принимает секунды (подтверждено из кода ядра Arduino esp32 3.20017.0, строка 325). Используется 5000ms (5s) для TCP connect и чтения ответа.
  /status endpoint дополнен информацией: режим транспорта, IP и SN инвертора (из конфига), read_only, heap, uptime.
  Web: добавлены проверки форматов файлов при загрузке прошивки (только .bin, размер < 0x1D0000, магический байт 0xE9, chip_id ESP32-S3).

Файлы релиза v1.0.31-firmware:
- firmware.bin
- SHA256SUMS.txt

Обновление без стирания флеша: python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin
## v1.0.31-recovery
- Набор для полной восстановительной прошивки. НЕ проверено на плате.
  Команда (в папке с файлами): python -m esptool --chip esp32s3 --port COMx write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x0 bootloader.bin 0x8000 partitions.bin 0x20000 firmware.bin
## v1.0.32-firmware
- Исправлен баг ConfigManager: инверторный серийный номер (inverter_sn) теперь корректно сохраняется и читается после перезагрузки
- Исправлен баг handleSave: ustrftime dangling pointer устранен через функцию parseU32
- Валидация SN: только цифры, длина 1-10, значение > 0 и <= 4294967295
- Версия прошивки обновлена до 1.0.32. Banner и fw_version обновлены во всех местах.
- Статус: НЕ проверено на плате и логгере этим релизом.

Файлы релиза v1.0.32-firmware:
- firmware.bin (1,049,264 байт)

Обновление без стирания флеша: python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin
## v1.0.33-firmware
- Исправлен баг SN после перезагрузки: inverter_sn теперь хранится как строка в JSON, парсится через strtoul
- handleSave: функция parseU32 для валидации SN (только цифры, длина 1-10, 1 <= SN <= 4294967295)
- ConfigManager::load(): миграция inverter_sn из старого числового формата в строку
- ConfigManager::get(): чтение SN как строки, парсинг через strtoul с валидацией
- Версия прошивки 1.0.33 во всех 3 местах
- Статус: НЕ проверено на плате и логгере этим релизом.

Файлы релиза v1.0.33-firmware:
- firmware.bin (1,048,832 байт)

Обновление без стирания флеша: python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin
## v1.0.34-firmware
- Автоматическая генерация Device ID / Client ID из MAC-адреса WiFi: "deye-xxxx" (xxxx = последние 4 символа MAC)
- При первом включении или при отсутствии Device ID в конфиге — генерируется автоматически
- Пользователь может переопределить Device ID вручную на странице настроек
- Исправлен баг SN после перезагрузки (хранение как строка, парсинг через strtoul)
- Версия прошивки 1.0.34 во всех 3 местах
- Статус: НЕ проверено на плате и логгере этим релизом.

Файлы релиза v1.0.34-firmware:
- firmware.bin (1,048,784 байт)

Обновление без стирания флеша: python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin
## v1.0.35-firmware
- Исправлена генерация Device ID: теперь использует ESP.getEfuseMac() вместо WiFi.macAddress()
  (доступен сразу, без инициализации WiFi)
- Device ID формируется как "deye-xxxx" (последние 4 hex-символа factory MAC-адреса ESP32-S3)
- Автоматически генерируется при первом включении или если Device ID не задан в конфиге
- Пользователь может переопределить Device ID вручную на странице настроек
- Версия прошивки 1.0.35 во всех 3 местах
- Статус: НЕ проверено на плате и логгере этим релизом.

Файлы релиза v1.0.35-firmware:
- firmware.bin (1,048,640 байт)

Обновление без стирания флеша: python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin
## v1.2.4-firmware
- Исправлена рассинхронизация ответов Solarman V5: drain сокета перед запросом, 700мс пауза + 200мс drain после аномалий, до 3 попыток, переподключение после 3 неудач подряд, холостой запрос после reconnect, мин. 250мс между запросами, таймаут 3000мс по умолчанию
- Достоверность данных: блоки, которые не прочились, не превращаются в нули. Хранение последнего успешного значения + age_s; в JSON поля не읽енных блоков = null (если старше 3 мин), объект "blocks" со статусом каждого блока
- Автоопределение coarse_scale (power_scale) только когда в цикле успешно прочитаны все блоки; добавлен конфиг power_scale (0=auto, 1, 10) — пока только в /status
- Печать JSON в Serial через serializeJson напрямую, без промежуточного String буфера
- /status: добавлен poll.blocks[] с addr, ok, fail, last_error, last_ms, age_s
- Device ID: генерация из 6 hex-символов WiFi MAC (deye-xxxxxx), авторемонт битых ID (пусто, deye-001, deye-0000)
- Версия 1.2.4 в firmware/include/version.h (единый источник)
- Убран include/arduino.h (конфликт на case-insensitive FS)
- Статус: НЕ проверено на плате и логгере этим релизом.

Файлы релиза v1.2.4-firmware:
- firmware.bin (1,063,456 байт)
- SHA256SUMS.txt

Обновление без стирания флеша: python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin
