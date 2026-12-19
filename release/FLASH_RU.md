# Deye Hub v1.5.49-firmware — прошивка

## Состав USB recovery пакета

- `bootloader.bin` — загрузчик (адрес `0x0`)
- `partitions.bin` — таблица разделов из `firmware/partitions.csv` (адрес `0x8000`)
- `firmware.bin` — приложение app0 (адрес `0x20000`)

Таблица разделов (фактическая, `firmware/partitions.csv`): `nvs 0x9000/0x5000`,
`otadata 0xE000/0x2000`, `phy_init 0x10000/0x1000`, `app0 0x20000/0x1D0000`,
`app1 0x1F0000/0x1D0000`, `spiffs 0x3C0000/0x40000`.
`0x10000` — это `phy_init`, а не приложение; приложение пишется с `0x20000`.

## USB (только если нужен recovery; обычный путь — OTA ниже)

Выполнять из папки с файлами пакета. Порт: Linux/macOS — `/dev/ttyUSB0`,
Windows — `COM7` (подставьте свой порт). Режим флеша: DIO, 40 МГц, 4MB.

```bash
python -m esptool --chip esp32s3 --port <PORT> write-flash -z \
  --flash-mode dio --flash-freq 40m --flash-size 4mb \
  0x0 bootloader.bin 0x8000 partitions.bin 0x20000 firmware.bin
```

Полное стирание флеша (`erase-flash`) штатным шагом не требуется: оно удалит
NVS (Wi-Fi/MQTT настройки). Используйте его только для полного сброса устройства.

## OTA (локальная страница платы)

1. Подключитесь к плате по локальной сети.
2. Откройте `http://<ip-платы>/update`.
3. Загрузите `firmware.bin` из этого релиза и дождитесь перезагрузки.

Примечание: удалённое OTA с подписанным манифестом в этой сборке настроено
fail-closed и без реального Ed25519-ключа/CA-пина на устройстве будет отклонять
манифесты. Локальная загрузка через страницу `/update` — путь прошивки для
этого релиза.
