# Deye Hub v1.5.50-firmware — прошивка

## Состав USB recovery пакета

- `bootloader.bin` — загрузчик (адрес `0x0`)
- `partitions.bin` — таблица разделов из `firmware/partitions.csv` (адрес `0x8000`)
- `firmware.bin` — приложение app0 (адрес `0x20000`)

Таблица разделов: `nvs 0x9000/0x5000`, `otadata 0xE000/0x2000`, `phy_init 0x10000/0x1000`,
`app0 0x20000/0x1D0000`, `app1 0x1F0000/0x1D0000`, `spiffs 0x3C0000/0x40000`.
`0x10000` — это `phy_init`, а не приложение; приложение пишется с `0x20000`.

## USB (только если нужен recovery; обычный путь — OTA ниже)

```bash
python -m esptool --chip esp32s3 --port <PORT> write-flash -z \
  --flash-mode dio --flash-freq 40m --flash-size 4mb \
  0x0 bootloader.bin 0x8000 partitions.bin 0x20000 firmware.bin
```

Полное стирание флеша (`erase-flash`) штатным шагом не требуется: оно удалит NVS
(Wi-Fi/MQTT настройки).

## OTA (локальная страница платы)

Откройте `http://<ip-платы>/update` и загрузите `firmware.bin` из этого релиза.
Удалённое OTA работает только при настроенных ключе Ed25519 и закреплённом CA
(иначе манифест отклоняется, это штатное поведение fail-closed).

SHA-256 образа смотрите в `SHA256SUMS.txt` этого релиза и сверяйте перед прошивкой.
