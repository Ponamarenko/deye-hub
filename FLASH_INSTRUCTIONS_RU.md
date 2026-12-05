# Deye Hub Firmware v1.0.0 — Инструкция по прошивке ESP32-S3 SuperMini

## 📦 Файлы прошивки

| Файл | Адрес в флеш | Размер | Описание |
|------|-------------|--------|----------|
| `bootloader.bin` | `0x00000` | ~15 KB | Загрузчик ESP32-S3 |
| `partitions.bin` | `0x08000` | 3 KB | Таблица разделов (4MB flash, OTA + LittleFS) |
| `firmware.bin` | `0x30000` | ~1.15 MB | Основное приложение (раздел ota_0) |
| `spiffs.bin` | `0x3F0000` | ~65 KB | LittleFS: веб-конфиг, сертификаты, оффлайн-буфер |

---

## 🔧 Способы прошивки

### 1. esptool.py (рекомендуемый, работает везде)

```bash
# Установка (если нет)
pipx install esptool
# или
pip install --user esptool

# Прошивка всех разделов одной командой
esptool.py --chip esp32s3 --port /dev/ttyUSB0 --baud 921600 \
  write_flash \
  0x00000 bootloader.bin \
  0x08000 partitions.bin \
  0x30000 firmware.bin \
  0x3F0000 spiffs.bin
```

**Параметры:**
- `--port` — ваш последовательный порт:
  - Linux: `/dev/ttyUSB0` или `/dev/ttyACM0`
  - macOS: `/dev/cu.usbmodem*` или `/dev/cu.usbserial*`
  - Windows: `COM3`, `COM4` и т.д. (посмотрите в диспетчере устройств)
- `--baud 921600` — скорость (ESP32-S3 поддерживает до 3 Мбит/с, 921600 — надёжно)
- `--chip esp32s3` — обязательно указывать чип

**Полное стирание перед прошивкой (если нужно):**
```bash
esptool.py --chip esp32s3 --port /dev/ttyUSB0 erase_flash
```

---

### 2. PlatformIO (если настроена среда разработки)

```bash
cd deye-hub/firmware

# Прошить всё (bootloader + partitions + firmware)
pio run -e esp32-s3-supermini -t upload

# Прошить только файловую систему (LittleFS / spiffs)
pio run -e esp32-s3-supermini -t uploadfs

# Монитор логов
pio device monitor -b 115200
```

*При первом `upload` PlatformIO сам прошьёт bootloader, partitions и firmware.*

---

### 3. Web Flasher (из браузера, без установки ПО)

1. Откройте `deye-hub/flasher/index.html` в Chrome / Edge / Opera
2. Нажмите «Подключить» (WebSerial API)
3. Выберите порт ESP32-S3
4. Нажмите «Прошить» — загрузит все 4 файла автоматически

*Работает только в браузерах с поддержкой WebSerial (Chrome 89+, Edge 89+).*

---

## ⚡ Вход в режим загрузки (Boot Mode)

Если ESP32-S3 не откликается на прошивку:

1. Замкните **BOOT (GPIO0)** на **GND** (кнопка BOOT на плате или перемычкой)
2. Нажмите и отпустите **RST (EN)** — ресет
3. Отпустите **BOOT**
4. Устройство войдёт в режим загрузки (мигает встроенный LED, появляется в `lsusb` / диспетчере портов)

> **Важно:** Прошивка собрана с `ARDUINO_USB_CDC_ON_BOOT=1` — после прошивки ESP32-S3 появляется как **виртуальный COM-порт** (CDC). Отдельный USB-UART переходник (CH340/CP2102) **не нужен**.

---

## ✅ Проверка после прошивки

Откройте монитор порта (115200 baud):

```bash
# PlatformIO
pio device monitor -b 115200

# Linux/macOS
screen /dev/ttyUSB0 115200
# или
minicom -D /dev/ttyUSB0 -b 115200

# Windows (PuTTY / Tera Term / Arduino Serial Monitor)
# COM порт, скорость 115200
```

**Ожидаемый вывод при первом запуске:**
```
=== Deye Hub ESP32-S3 Firmware v1.0.0 ===
Chip ID: XXXXXXXX
Flash: 4 MB, PSRAM: 0 KB
Free heap: XXX KB
LittleFS mounted
No valid config found, starting provisioning mode...
Captive Portal started: DeyeHub-XXXXXX (password: admin123)
AP IP: 192.4.2.1
```

---

## 🌐 Первичная настройка (Captive Portal)

1. Подключитесь к Wi-Fi точке доступа: **`DeyeHub-XXXXXX`** (пароль: **`admin123`**)
2. Откройте браузер: **http://192.4.2.1** (или любую страницу — сработает captive portal)
3. Заполните форму:
   - **WiFi SSID / Password** — ваша домашняя сеть (ESP32 подключится к ней как клиент)
   - **Transport Mode** — выбор транспорта к инвертору:
     - `0` — BLE WiBLE (беспроводной логгер Deye)
     - `1` — Solarman V5 TCP (Wi-Fi логгер / модбас через TCP)
     - `2` — RS-485 Modbus RTU (проводное подключение к GPIO12/13)
   - **MQTT Server / Port** — адрес вашего MQTT-брокера (по умолчанию 1883 без TLS)
   - **MQTT Client ID** — уникальный ID устройства (например `deye-001`)
   - Остальные поля — по необходимости
4. Нажмите «Сохранить» — ESP32 перезагрузится и подключится к WiFi + MQTT

---

## 📡 Подключение к инвертору

### BLE WiBLE (Transport Mode = 0)
- В поле **BLE MAC** укажите MAC-адрес логгера (опционально, если пусто — автопоиск по имени `AP_*`)
- **BLE Keep Connected** — оставить соединение открытым (потребляет больше энергии, но быстрее опрос)

### Solarman V5 TCP (Transport Mode = 1)
- **Inverter IP** — IP Wi-Fi логгера в вашей сети
- **Inverter SN** — серийный номер логгера (из приложения Solarman / наклейки)
- **Modbus Slave ID** — обычно `1`

### RS-485 Modbus RTU (Transport Mode = 2)
- Подключите A→GPIO13 (RX), B→GPIO12 (TX) через MAX485/XY-017
- **Modbus Slave ID** — адрес инвертора (обычно `1`)
- **RS-485 Baud** — скорость (обычно `9600`)

---

## 📊 MQTT Топики

После подключения устройство публикует:

| Топик | Тип | Retain | Описание |
|-------|-----|--------|----------|
| `deye/{client_id}/telemetry` | JSON | ❌ | Телеметрия каждые 30 сек (настраивается) |
| `deye/{client_id}/settings` | JSON | ✅ | Настройки инвертора (раз в 60 сек) |
| `deye/{client_id}/status` | JSON | ✅ | Статус онлайн/офлайн, IP, RSSI, heap, uptime |
| `deye/{client_id}/cmd` | JSON | ❌ | **Входящие** команды управления |

**Пример команды (publish в `deye/deye-001/cmd`):**
```json
{
  "cmd_id": "123",
  "command": "set_work_mode",
  "params": { "mode": 2 }
}
```
Команды: `set_work_mode`, `set_grid_charge`, `set_max_charge_current`, `set_max_discharge_current`, `set_grid_charge_current`, `write_register`, `read_settings`, `ping`.

---

## 🔐 MQTT TLS (опционально)

По умолчанию — **без TLS** (порт 1883).

Для TLS (порт 8883):
1. В веб-конфиге поставьте галочку **Use TLS** + укажите порт `8883`
2. Положите файл `ca.crt` (CA сертификат вашего брокера) в LittleFS:
   ```bash
   # Через веб-интерфейс (после настройки WiFi) — вкладка "Certificates"
   # Или через esptool при прошивке spiffs.bin (уже есть пустой каталог /certs)
   ```
3. Перезагрузите устройство

---

## 📁 Структура LittleFS (spiffs.bin)

```
/config.json          # Конфигурация (создаётся веб-интерфейсом)
/offline              # Буфер оффлайн-сообщений (до 240 записей ~2 часа при 30с)
/certs/ca.crt         # CA сертификат для MQTT TLS (положите сами при необходимости)
/web/config.html      # Веб-интерфейс настройки (встроен в прошивку)
```

---

## 🛠 Сборка из исходников (для разработчиков)

```bash
# Требования: PlatformIO Core (pio)
pipx install platformio

cd deye-hub/firmware

# Сборка прошивки
pio run -e esp32-s3-supermini

# Сборка LittleFS
pio run -e esp32-s3-supermini -t buildfs

# Прошивка
pio run -e esp32-s3-supermini -t upload
pio run -e esp32-s3-supermini -t uploadfs

# Очистка
pio run -e esp32-s3-supermini -t clean
```

**Окружение сборки:**
- PlatformIO: `espressif32@5.4.0`
- Arduino core: `3.20017.0` (ESP-IDF 4.4.x структура, FreeRTOS headers доступны)
- Toolchain: `xtensa-esp32s3-elf-gcc 8.4.0`
- Libraries: NimBLE-Arduino 1.4.3, PubSubClient 2.8, ArduinoJson 6.21.6, LittleFS 2.0

---

## 🐛 Известные ограничения

| Ограничение | Обход |
|-------------|-------|
| BLE + WiFi одновременно — нестабильно на некоторых ESP32-S3 | Используйте `ble_keep_connected = false` (по умолчанию) — соединяется только при опросе |
| RS-485 требует внешний трансивер (MAX485/XY-017) | GPIO12=TX, GPIO13=RX, DE/RE — авто по RTS (GPIO14) или внешний контроль |
| OTA обновление — только через веб-интерфейс или MQTT команда | В прошивке задел для OTA (разделы ota_0/ota_1), клиентская часть в web UI |
| LittleFS 65 KB — мало для больших сертификатов | Используйте короткие CA (Let's Encrypt ISRG Root X1 ~1 KB) или самоподписанные |

---

## 📞 Поддержка

- **Issues:** https://github.com/Ponamarenko/deye-hub/issues
- **Logs:** Всегда прикладывайте вывод монитора порта (115200 baud) при проблемах
- **Версия прошивки:** отображается в логах при старте и в MQTT status (`fw` поле)

---

## 📄 Лицензия

MIT License — свободное использование, модификация, распространение.

---

*Собрано: PlatformIO + espressif32@5.4.0 + Arduino ESP32 3.20017.0*  
*Дата: 2026-12-05*  
*Железо: ESP32-S3 SuperMini (4MB Flash, 320KB RAM, USB CDC)*