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

## v1.0.36-firmware
- Device ID / Client ID: "deye-XXXXXX" — последние 6 hex-символов MAC (было 4; 65 536 вариантов → ~16,7 млн)
- MAC читается после WiFi.mode(WIFI_STA); если радио ещё не поднято — фолбэк на ESP.getEfuseMac()
- Битые Device ID (пустой, "deye-001", "deye-0000") исправляются автоматически при загрузке и сохраняются;
  ID, не начинающиеся с "deye-", считаются заданными вручную и не изменяются
- OTA-обновление из веб-интерфейса: страница /ota, загрузка .bin с индикатором прогресса,
  Basic Auth на загрузку, проверка OTA-раздела и размера файла
- Версия вынесена в firmware/include/version.h (DEYE_HUB_VERSION): баннер, /status и страницы берут её оттуда
- Удалён firmware/include/arduino.h: на Windows он перехватывал <Arduino.h> и ломал сборку
- Статус: НЕ проверено на плате и логгере этим релизом.

Файлы релиза v1.0.36-firmware:
- firmware.bin (1,063,312 байт)
- SHA256SUMS.txt

Обновление без стирания флеша: python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin
OTA из веб-интерфейса: http://<ip>/ota
