# Deye Hub v1.5.45-firmware — прошивка

## Очистить полностью память:
python -m esptool --chip esp32s3 --port COMx erase-flash

## Прошивка Загрузочного раздела:
python -m esptool --chip esp32s3 --port COMx write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x0 bootloader.bin

## Прошивка Разметки:
python -m esptool --chip esp32s3 --port COMx write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x8000 partitions.bin

## Прошивка Основного раздела (app0):
python -m esptool --chip esp32s3 --port COMx write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x20000 firmware.bin

## Прошивка Аварийного раздела (app1):
python -m esptool --chip esp32s3 --port COMx write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x1F0000 firmware.bin

## Прошивка всех разделов:
python -m esptool --chip esp32s3 --port COMx write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x20000 firmware.bin 0x1F0000 firmware.bin

Файлы: папка USB_RECOVERY/ или USB_RECOVERY.zip (bootloader.bin, partitions.bin, firmware.bin).
Linux/macOS: -p /dev/ttyUSB0, Windows: -p COM7. Режим флеша DIO/40 МГц.

## OTA
http://<ip-платы>/update -> загрузить firmware.bin из релиза.
