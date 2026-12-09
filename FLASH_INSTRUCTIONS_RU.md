# Deye Hub — прошивка ESP32-S3 SuperMini по USB

Файлы релиза: `bootloader.bin`, `partitions.bin`, `firmware.bin`, `SHA256SUMS.txt`.
Файла `spiffs.bin` в релизе нет: LittleFS создаётся прошивкой при первом запуске.

## Таблица разделов

| Раздел | Название | Адрес | Размер |
|--------|----------|-------|--------|
| `nvs` | — | `0x9000` | `0x5000` |
| `otadata` | — | `0xE000` | `0x2000` |
| `app0` (ota_0) | **Основной** | `0x20000` | `0x1D0000` |
| `app1` (ota_1) | **Аварийный** | `0x1F0000` | `0x1D0000` |
| `spiffs` (LittleFS) | Настройки | `0x3C0000` | `0x40000` |

Слот без прошивки на странице `/ota` показан как **Пусто**.
Имена видны в `/ota/status` (`running_name`, `next_name`) и в `/status`
(`partition_name`).

`firmware.bin` должен быть меньше `0x1D0000` (1 900 544 байт).

## Режим флеша

Плата работает при **DIO / 40 МГц**. Не прошивайте её на 80 МГц: это вызывало
цикл перезагрузок. В командах ниже всегда указывайте
`--flash-mode dio --flash-freq 40m --flash-size 4MB`.

## Полная установка (esptool v5)

```bash
python -m esptool --chip esp32s3 --port COMx erase-flash

python -m esptool --chip esp32s3 --port COMx write-flash \
  --flash-mode dio --flash-freq 40m --flash-size 4MB \
  0x0 bootloader.bin 0x8000 partitions.bin 0x20000 firmware.bin
```

В esptool v5 команды пишутся через дефис: `erase-flash`, `write-flash`,
`read-flash`, `erase-region`. Старые `erase_flash` / `write_flash` тоже
понимаются, но в новых версиях они считаются устаревшими.

### Если плата загружается из app1

Перед прошивкой по USB очистите `otadata`, иначе загрузчик продолжит выбирать
старый слот:

```bash
python -m esptool --chip esp32s3 --port COMx erase-region 0xE000 0x2000
```

Эта команда сбрасывает выбор слота. Настройки в LittleFS сохраняются.
Полное стирание (`erase-flash`) удаляет и их.

## Обновление только прошивки (OTA или USB)

```bash
python -m esptool --chip esp32s3 --port COMx write-flash \
  --flash-mode dio --flash-freq 40m --flash-size 4MB 0x20000 firmware.bin
```

Или через веб-интерфейс: `http://<ip>/ota`, файл `firmware.bin`.
Второй слот (**Аварийный**, `app1`) даёт откат: страница `/ota` показывает оба
раздела и позволяет загрузиться с другого.

## PlatformIO

```bash
cd deye-hub/firmware
pio run -e esp32-s3-supermini
pio run -e esp32-s3-supermini -t upload
pio device monitor -b 115200
```

## Вход в режим загрузки

1. Замкните **BOOT (GPIO0)** на **GND**.
2. Нажмите и отпустите **RST (EN)**.
3. Отпустите **BOOT**.

После прошивки плата появляется как виртуальный COM-порт (USB CDC).

## Проверка

```bash
sha256sum -c SHA256SUMS.txt
```

Страница `/status` показывает версию, активный раздел, состояние опроса и
состояние OTA.
