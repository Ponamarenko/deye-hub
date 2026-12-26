# Deye Hub 3.0 - ESP-IDF Firmware

## Описание проекта

Deye Hub 3.0 - это полная переработка прошивки для инверторов Deye на базе ESP-IDF 5.x. Проект обеспечивает чтение данных из гибридных инверторов через протоколы Solarman V5 и Modbus RTU, с последующей передачей данных через HTTP API и WebSocket.

## Архитектура проекта

### Основные компоненты

- **Протоколы**: Solarman V5 (LSW5, TCP 8899), Modbus RTU/RS485
- **Автомат связи**: Link FSM, Retry Policy, Budget Control
- **Хранилище данных**: Store как снимок регистров с качеством данных
- **Планировщик**: Priority-based request scheduler
- **Симулятор**: LSW5 протокола для тестирования
- **API**: HTTP REST API + WebSocket для реальных обновлений

### Структура проекта

```
ESP-IDF/
├── main/                    # Основной код приложения
├── components/              # Компоненты ESP-IDF
│   ├── deye_core/          # Ядро проекта (протоколы, автомат связи)
│   ├── deye_network/       # Сетевые компоненты (HTTP, WebSocket)
│   ├── deye_storage/       # Хранение данных
│   └── deye_config/        # Конфигурация системы
├── include/                # Общие заголовочные файлы
├── tools/                  # Инструменты разработки
├── docs/                   # Документация
├── tests/                  # Тесты
└── sim/                    # Симуляторы
```

## Быстрый старт

### Требования

- ESP-IDF 5.x
- ESP32-S3 SuperMini (4MB Flash)
- RS485 интерфейс для инвертора

### Сборка и прошивка

```bash
# Настройка ESP-IDF
. $HOME/esp/esp-idf/export.sh

# Настройка целевой платформы
idf.py set-target esp32s3

# Сборка
idf.py build

# Прошивка
idf.py -p /dev/ttyUSB0 flash monitor
```

### Конфигурация

Отредактируйте `sdkconfig` для настройки параметров:

```ini
# Сетевые настройки
CONFIG_ESP_WIFI_SSID="your_wifi_ssid"
CONFIG_ESP_WIFI_PASSWORD="your_wifi_password"

# Инвертор настройки
CONFIG_DEYE_INVERTER_ADDR="192.168.1.100"
CONFIG_DEYE_INVERTER_PORT=8899
CONFIG_DEYE_RS485_PORT="/dev/ttyS0"

# API настройки
CONFIG_DEYE_API_PORT=80
CONFIG_DEYE_WS_PORT=81
```

## API Документация

### HTTP API

#### GET /api/live
Текущие данные инвертора

```json
{
  "voltage": 230.5,
  "current": 16.2,
  "power": 3700,
  "frequency": 50.0,
  "temperature": 45.2,
  "status": "normal"
}
```

#### GET /api/system
Системная информация

```json
{
  "uptime": 86400,
  "memory_usage": 45,
  "cpu_usage": 12,
  "firmware_version": "3.0.0"
}
```

### WebSocket API

Соединение: `ws://device-ip:81/ws`

#### Сообщения:
- `register_update` - Обновление регистров
- `status_update` - Изменение статуса
- `error` - Ошибки системы

## Разработка

### Добавление новых протоколов

1. Создайте новый класс в `components/deye_core/`
2. Реализуйте интерфейс `ILink`
3. Добавьте поддержку в планировщике

### Тестирование

```bash
# Запуск хост-тестов
bash tests/host/run.sh

# Запуск симулятора
python3 sim/lsw5_sim.py

# Проверка совместимости
python3 tools/check_compatibility.py baseline/ --test-responses test_3.0.0.json
```

## Совместимость

Проект полностью совместим с:
- Deye Portal 1.7.x
- Solarman V5 протокол
- Modbus RTU устройства
- ESP32-S3 платформы

## Лицензия

MIT License

## Авторы

Ponamarenko - Основной разработчик

## Контакты

- GitHub: https://github.com/Ponamarenko/deye-hub
- Issues: https://github.com/Ponamarenko/deye-hub/issues