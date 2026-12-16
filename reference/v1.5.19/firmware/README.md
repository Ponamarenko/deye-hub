# Deye Hub Firmware

----------------------------------------------------------------------
КОМАНДЫ ДЛЯ ПРОШИВКИ:
----------------------------------------------------------------------
Прошивка Основной раздел (app0), 0x20000:
python -m esptool --chip esp32s3 --port COM7 write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x20000 firmware.bin

Прошивка Аварийный раздел (app1), 0x1F0000:
python -m esptool --chip esp32s3 --port COM7 write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x1F0000 firmware.bin

После записи в Основной очистите otadata:
python -m esptool --chip esp32s3 --port COM7 erase-region 0xE000 0x2000

http://192.168.25.136/status
http://192.168.25.136/config
----------------------------------------------------------------------

Прошивка для ESP32-S3 SuperMini для мониторинга и управления гибридными инверторами Deye (серии SUN-*K-SG0*LP1).

## Поддерживаемые транспорты

| Транспорт | Логгеры | Особенности |
|-----------|---------|-------------|
| **BLE (WiBLE)** | DYDA_WiBLE_*, AP_* | Без проводов, новые логгеры, порт 8899 закрыт |
| **WiFi Solarman V5** | LSW-3, старые | TCP порт 8899, локальная сеть |
| **RS-485 (Modbus RTU)** | Любые | Проводное, максимальная надежность |

## Возможности

- **Единая прошивка** — выбор транспорта в веб-интерфейсе без перепрошивки
- **Веб-конфигурация** — Captive Portal при первом запуске, настройка через браузер
- **MQTT over TLS** — безопасная доставка телеметрии на сервер
- **Офлайн-буфер** — накопление данных при потере интернета (до 2 часов)
- **Управление инвертором** — смена режимов, токов заряда/разряда, Grid Charge, Time of Use
- **Read-back верификация** — подтверждение применения настроек (критично для BLE кэша)
- **OTA обновления** — удаленное обновление прошивки по HTTPS
- **Watchdog** — аппаратный и задачный WDT для надежности

## Архитектура (FreeRTOS)

```
Core 0 (Protocol CPU)          Core 1 (Network CPU)
├── InverterPoller (pri=5)     ├── NetworkManager (pri=6)
│   ├── Telemetry polling      │   ├── WiFi + MQTT TLS
│   ├── Settings polling       │   ├── Offline buffer drain
│   ├── Command execution      │   └── OTA checks
│   └── Transport reconnect    ├── WebServer (pri=4)
│                               │   ├── Captive Portal
│   └── Watchdog (pri=3)       │   ├── Config API
                                 └── mDNS
```

## Быстрый старт

### 1. Подготовка окружения

```bash
# Установка PlatformIO
pip install platformio

# Или через VS Code: Extensions → PlatformIO IDE
```

### 2. Настройка сертификата (для TLS)

Положите CA сертификат вашего MQTT брокера в `data/certs/ca.crt`:

```bash
# Пример для самоподписанного CA
cp /path/to/your/ca.crt data/certs/ca.crt
```

### 3. Сборка и прошивка

```bash
cd firmware

# Сборка прошивки
pio run -e esp32-s3-supermini

# Сборка файловой системы (HTML, сертификаты)
pio run -e esp32-s3-supermini -t buildfs

# Прошивка по USB
pio run -e esp32-s3-supermini -t upload
pio run -e esp32-s3-supermini -t uploadfs

# Или сразу всё
pio run -e esp32-s3-supermini -t upload -t uploadfs
```

### 4. Первая настройка

1. Подайте питание на ESP32-S3
2. Подключитесь к WiFi точке доступа `DeyeHub-XXXXXX` (пароль: `deye1234`)
3. Браузер автоматически откроет `http://192.168.4.1` (Captive Portal)
4. Заполните форму:
   - **WiFi** — ваша домашняя сеть
   - **Транспорт** — BLE / WiFi Solarman / RS-485
   - **MQTT сервер** — адрес, порт, Device ID, логин/пароль
4. Нажмите «Сохранить и перезагрузить»
5. Устройство подключится к вашей WiFi и начнет слать данные

### 5. Последующий доступ

После настройки устройство доступно по:
- `http://deyehub.local` (mDNS)
- `http://<IP_адрес_ESP32>` (в вашей сети)

## Структура проекта

```
firmware/
├── src/
│   ├── main.cpp                    # Точка входа, задачи FreeRTOS
│   ├── config/ConfigManager.*      # Конфигурация в LittleFS (/config.json)
│   ├── network/NetworkManager.*    # WiFi, MQTT TLS, offline buffer
│   ├── transport/
│   │   ├── IModbusTransport.h      # Абстрактный интерфейс
│   │   ├── BleWibleTransport.*     # BLE WiBLE (NimBLE + AT команды)
│   │   ├── SolarmanV5Transport.*   # TCP:8899 + Solarman V5 фреймы
│   │   ├── Rs485Transport.*        # UART Modbus RTU
│   │   └── TransportManager.*      # Фабрика + переключение транспортов
│   ├── protocol/DeyeProtocol.*     # Карта регистров Deye, read-back
│   └── web/WebServer.*             # Captive Portal + REST API
├── data/
│   ├── web/config.html             # Веб-форма настройки
│   └── certs/ca.crt                # CA сертификат для TLS
├── platformio.ini                  # Настройки сборки
├── partitions.csv                  # Таблица разделов (OTA + LittleFS)
└── README.md
```

## Конфигурация (поля config.json)

```json
{
  "wifi_ssid": "YourWiFi",
  "wifi_password": "password",
  "transport_mode": 0,              // 0=BLE, 1=WiFi Solarman, 2=RS485
  "protocol_version": 1,            // 0=old, 1=new (WiBLE)
  "inverter_ip": "192.168.1.100",   // для Solarman V5
  "inverter_sn": 12345678,          // SN логгера
  "modbus_slave_id": 1,
  "rs485_baud": 9600,
  "ble_keep_connected": false,
  "mqtt_server": "mqtt.example.com",
  "mqtt_port": 8883,
  "mqtt_use_tls": true,
  "mqtt_client_id": "deye-001",
  "mqtt_username": "device_user",
  "mqtt_password": "secret",
  "poll_interval_sec": 30,
  "web_username": "admin",
  "web_password": "admin"
}
```

## MQTT топики

| Топик | Направление | Описание |
|-------|-------------|----------|
| `deye/{id}/telemetry` | → | Телеметрия каждые N секунд |
| `deye/{id}/settings` | → | Настройки инвертора (retained) |
| `deye/{id}/status` | → | Онлайн/офлайн (LWT, retained) |
| `deye/{id}/cmd` | ← | Команды управления |
| `deye/{id}/cmd/response` | → | Ответы на команды |

### Пример команды

```json
// В топик deye/deye-001/cmd
{
  "command": "set_work_mode",
  "params": { "mode": 5 },        // zero_export_to_ct
  "cmd_id": "abc123"
}

// Ответ в deye/deye-001/cmd/response
{
  "cmd_id": "abc123",
  "command": "set_work_mode",
  "status": "ok",
  "timestamp": 1733310000
}
```

### Доступные команды

| Команда | Параметры | Описание |
|---------|-----------|----------|
| `set_work_mode` | `mode: 0-5` | Режим работы инвертора |
| `set_grid_charge` | `enable: true/false` | Зарядка от сети |
| `set_max_charge_current` | `amps: 0-100` | Макс. ток заряда |
| `set_max_discharge_current` | `amps: 0-100` | Макс. ток разряда |
| `set_grid_charge_current` | `amps: 0-100` | Ток зарядки от сети |
| `write_register` | `addr, value` | Прямая запись регистра |
| `read_settings` | — | Принудительное чтение настроек |
| `ping` | — | Проверка связи |

## Режимы работы (work_mode)

| Значение | Режим | Описание |
|----------|-------|----------|
| 0 | `using_pv` | Приоритет солнечной энергии |
| 1 | `using_battery` | Приоритет батареи |
| 2 | `using_grid` | Приоритет сети |
| 3 | `save_battery` | Экономия батареи |
| 4 | `load_first` | Нагрузка в первую очередь |
| 5 | `zero_export_to_ct` | Нулевой экспорт по CT |

## Карта регистров Deye (основные)

| Адрес | Описание | Тип | Масштаб |
|-------|----------|-----|---------|
| 0x0000 | Device Type | U16 | — |
| 0x0003-4 | Serial Number | U32 | — |
| 0x0000-7 | PV1 Power/V/I/Energy | U16/U32 | W, 0.1V, 0.1A, 0.01kWh |
| 0x0008-A | PV2 Power/V/I | U16 | W, 0.1V, 0.1A |
| 0x0100 | Battery SOC | U16 | % |
| 0x0101 | Battery Voltage | U16 | 0.1V |
| 0x0102 | Battery Current | I16 | 0.1A (signed!) |
| 0x0103 | Battery Power | I16 | W (signed) |
| 0x0200 | Grid Voltage | U16 | 0.1V |
| 0x0201 | Grid Frequency | U16 | 0.01Hz |
| 0x0202 | Grid Power | I16 | W (signed) |
| 0x0500 | Work Mode | U16 | 0-5 |
| 0x0501 | Grid Charge Enable | U16 | 0/1 |
| 0x0502 | Max Charge Current | U16 | A |
| 0x0503 | Max Discharge Current | U16 | A |
| 0x0504 | Grid Charge Current | U16 | A |

> **Важно:** U32 регистры — little-endian (low word first). Запись только через FC 0x10 (Write Multiple Registers).

## Аппаратное подключение

### BLE (WiBLE)
- ESP32-S3 вблизи логгера (2-5 м, прямая видимость)
- Не прячьте в металлический щиток

### WiFi Solarman V5
- ESP32 в зоне покрытия домашнего WiFi
- Логгер и ESP32 в одной L2 сети

### RS-485
```
ESP32-S3          RS-485 Transceiver (SP3485/ISO3085)    Deye Inverter (RJ45 Modbus)
────────────────────────────────────────────────────────────────────────────────────
GPIO 12 (TX) ───→ DI / TXD
GPIO 13 (RX) ───← RO / RXD
GPIO 11 (опц.) ─→ DE + RE (если нет авто-направления)
3V3 ───────────→ VCC
GND ───────────→ GND
```
Пины RJ45 инвертора: 1,8 = B- ; 2,7 = A+ ; 3 = GND
Скорость: 9600 8N1, Slave ID = 1

## Отладка

```bash
# Монитор последовательного порта
pio device monitor -b 115200

# Фильтры для чистого вывода
pio device monitor -b 115200 --filter direct --filter time
```

Логи уровней:
- `ARDUINO_LOG_LEVEL_DEBUG` — максимальная детализация
- `ARDUINO_LOG_LEVEL_INFO` — рабочая информация
- `ARDUINO_LOG_LEVEL_WARN` — предупреждения (по умолчанию)
- `ARDUINO_LOG_LEVEL_ERROR` — только ошибки

## OTA обновление

1. Через веб-интерфейс: `http://deyehub.local` → кнопка «Проверить обновления»
2. Через MQTT: команда `ota_check` в топик `deye/{id}/cmd`
3. Через PlatformIO: `pio run -e esp32-s3-supermini -t upload --upload-port <IP> --upload-flags="--auth=password"`

## Известные ограничения

1. **BLE WiBLE**: после записи регистра логгер кэширует старое значение 2-5 сек → реализован read-back с ретраями
2. **BLE + WiFi coexistence**: на ESP32-S3 работает стабильно, но при интенсивном BLE может падать WiFi throughput
3. **Solarman V5**: требует открытый порт 8899 на логгере (новые прошивки его закрывают)
4. **RS-485**: используйте 3.3V трансиверы (SP3485, ISO3085), не 5V (MAX485) без делителя

## Лицензия

MIT License
