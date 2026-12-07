- Режим только чтение включён по умолчанию, запись в инвертор заблокирована на уровне транспорта.
- Транспорт по умолчанию: WiFi Solarman V5. MQTT необязателен.
- Телеметрия печатается в Serial.
- Статус: НЕ проверено на плате и логгере этим релизом.
- Обновление без стирания флеша: python -m esptool --chip esp32s3 --port COMx write-flash 0x20000 firmware.bin

Релиз v1.0.27-firmware опубликован с файлами:
- bootloader.bin
- partitions.bin
- firmware.bin (1,023,088 байт)
- SHA256SUMS.txt