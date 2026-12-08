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
