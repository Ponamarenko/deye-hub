# Deye Hub - Система управления инверторами Deye

![Deye Hub Architecture](docs/architecture-diagram.png)

## 📦 Прошивка и релизы

- **Актуальный бинарник:** [Releases → последний релиз](https://github.com/Ponamarenko/deye-hub/releases/latest) — `firmware.bin` + `SHA256SUMS.txt`. Копия всегда лежит и в корне репозитория.
- **Где что искать:** версия — `firmware/include/version.h`, история изменений — `RELEASE_NOTES.md`, план работ — `docs/firmware-roadmap.md`, контракт с сервером — `docs/mqtt-and-server-api.md`.
- **Сборка:** `pio run -e esp32-s3-supermini` → `firmware/.pio/build/esp32-s3-supermini/firmware.bin`; обновление по воздуху — `http://<ip>/ota`.
- **Первая заливка / восстановление:** `FLASH_INSTRUCTIONS_RU.md`.

### Текущий статус универсальной прошивки

- **Журнал работ ESP32-S3:** [docs/stages/firmware-universal-core-progress.md](docs/stages/firmware-universal-core-progress.md) — изменения, проверки, ограничения и следующий пакет.
- **Совместимость регистров Deye:** [docs/DEYE_REGISTER_COMPATIBILITY.md](docs/DEYE_REGISTER_COMPATIBILITY.md).
- **Каталог профилей:** [modbus-registers/data/register-profiles.json](modbus-registers/data/register-profiles.json).
- **Аудит тестового приложения:** [docs/research/test-apk-0.1.19-build20-audit.md](docs/research/test-apk-0.1.19-build20-audit.md).
- В рабочей ветке BLE/RS-485 исправления внесены; PlatformIO build и аппаратная проверка ещё не подтверждены.
- **Запись FC10 принудительно заблокирована** во всех транспортах до подтверждения точной модели и её write map.

## 🌟 Ключевые особенности

- **Три транспорта к инвертору в одной прошивке** (выбор в настройках без перепрошивки):
  1. **BLE (WiBLE)** — беспроводное чтение и управление новыми логгерами Deye (`DYDA_WiBLE_*` / `AP_*`)
  2. **Wi-Fi (Solarman V5, TCP `8899`)** — беспроводная работа со старыми логгерами (LSW-3 и аналоги);
     автопоиск логгера идёт отдельным широковещательным запросом на **UDP `48899`**
  3. **RS-485** — проводное подключение через UART-трансивер как надёжный резерв

- **Унифицированные настройки опроса:** единый выбор транспорта, единый интервал опроса и отдельная опция удержания BLE-сессии

- **Полный мониторинг и управление:** телеметрия PV/батареи/сети/нагрузки/BMS, графики за день/месяц/год, изменение токов заряда/разряда, режимов работы, `Grid Charge` и 6 слотов `Time of Use` с подтверждением применения

- **Простота для семьи:** настройка через Captive Portal / BLE, удалённое OTA-обновление по HTTPS, ролевой доступ (`owner` / `viewer`) в приложении и веб-флешер на `esptool-js`

## 🏗️ Архитектура проекта

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   ESP32-S3      │    │   Mosquitto     │    │ TimescaleDB     │
│   (Прошивка)    │───▶│   (MQTT)       │───▶│   (БД)         │
└─────────────────┘    └─────────────────┘    └─────────────────┘
         │                       │                       │
         ▼                       ▼                       ▼
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   FastAPI       │    │   WebSocket     │    │   Grafana      │
│   (API)         │    │   (Real-time)   │    │   (Дашборды)   │
└─────────────────┘    └─────────────────┘    └─────────────────┘
         │                       │                       │
         ▼                       ▼                       ▼
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   Flutter App   │    │   Web Frontend  │    │   Web Flasher   │
└─────────────────┘    └─────────────────┘    └─────────────────┘
```

## 📁 Структура проекта

```
deye-hub/
├── ESP-IDF/              # 🆕 ESP-IDF 3.0 Clean Core (M2 Complete)
│   ├── components/       # ESP-IDF компоненты
│   ├── docs/            # Документация ESP-IDF
│   ├── tests/           # Тесты ESP-IDF
│   ├── sim/             # Симуляторы ESP-IDF
│   └── README.md        # 📖 ESP-IDF документация
├── firmware/            # Прошивка ESP32-S3 (PlatformIO + Arduino)
├── server/              # Сервер (FastAPI + TimescaleDB + Mosquitto)
├── mobile/              # Мобильное приложение (Flutter)
├── flasher/             # Веб-флешер (esptool-js)
├── docs/                # Общая документация
└── README.md            # Этот файл
```

## 🚀 Быстрый старт

### 1. Клонирование репозитория
```bash
git clone https://github.com/Ponamarenko/deye-hub.git
cd deye-hub
```

### 2. Доступ к ESP-IDF проекту
```bash
# Перейти в ESP-IDF ветку
git checkout esp-idf-3.0

# Или скачать только ESP-IDF папку
wget https://github.com/Ponamarenko/deye-hub/archive/refs/heads/esp-idf-3.0.zip
unzip esp-idf-3.0.zip
cd deye-hub-esp-idf-3.0/ESP-IDF
```

### 3. Запуск сервера
```bash
cd server
docker-compose up -d
```

### 4. Запуск прошивки на ESP32-S3
```bash
cd firmware
pio run
pio run --target upload
```

### 5. Запуск мобильного приложения
```bash
cd mobile
flutter pub get
flutter run
```

## 📋 Дорожная карта

### ✅ Завершено
- [x] Проектирование архитектуры и API-контрактов
- [x] Поддержка BLE, Wi-Fi, RS-485 транспорта
- [x] Веб-флешер для прошивки ESP32
- [x] Базовая структура сервера и мобильного приложения
- [x] **ESP-IDF 3.0 Clean Core (M2 Complete)**

### 🚧 В разработке
- [ ] **Этап 1** - Завершение прошивки:
  - Реализация протоколов Deye
  - Web-настройки и Captive Portal
  - MQTT-интеграция
- [ ] **Этап 2** - Завершение сервера:
  - Оптимизация TimescaleDB
  - Аутентификация и авторизация
  - WebSocket real-time
- [ ] **Этап 3** - Мобильное приложение:
  - Завершение UI/UX
  - Push-уведомления
  - Оффлайн-режим
- [ ] **Этап 4** - Веб-интерфейс:
  - Дашборды с Grafana
  - Управление устройствами
  - Аналитика

## 🔧 Технические детали

### Поддерживаемые устройства
- **ESP32-S3 SuperMini** - основное устройство для мониторинга
- **ESP32-H2 SuperMini** - для Zigbee автоматизации (будущая фича)

### Протоколы связи
- **BLE (WiBLE)** - новые логгеры Deye
- **Solarman V5** - старые логгеры через TCP:8899
- **Modbus RTU** - проводное подключение через RS-485

### База данных
- **TimescaleDB** - гипертаблицы для телеметрии
- **PostgreSQL** - реляционные данные
- **Continuous Aggregates** - агрегация данных для производительности

### API
- **REST API** - для мобильного приложения
- **WebSocket** - real-time обновления
- **MQTT** - для устройств IoT

## 📱 Мобильное приложение

### Функциональность
- Мониторинг телеметрии в реальном времени
- Управление настройками инвертора
- Графики и аналитика
- Push-уведомления
- Оффлайн-режим

### Технологии
- **Flutter** - кроссплатформенный фреймворк
- **Riverpod** - state management
- **Dio** - HTTP-клиент
- **WebSocket** - real-time соединения
- **Hive** - локальное хранилище

## 🔌 Прошивка ESP32-S3

### Возможности
- Поддержка 3 транспортов в одной прошивке
- Автоматическое определение типа логгера
- Web-настройки через Captive Portal
- MQTT-клиент с TLS
- Оффлайн-буферизация данных

### PlatformIO
- **Arduino Core** - основа прошивки
- **NimBLE** - BLE-стек
- **PubSubClient** - MQTT
- **LittleFS** - файловая система

## 🌐 Веб-флешер

### Функциональность
- Прошивка ESP32 через браузер
- Поддержка ESP32-S3 и ESP32-H2
- Выбор версии прошивки
- Прогресс-бар и логирование
- Проверка целостности

### Технологии
- **esptool-js** - прошивка через WebUSB
- **HTML5/CSS3** - современный интерфейс
- **JavaScript** - логика приложения
- **Responsive design** - адаптивный интерфейс

## 🛠️ Разработка

### Требования
- Python 3.12+ (сервер)
- Node.js 18+ (мобильное приложение)
- PlatformIO (прошивка)
- Docker (деплой)

### Запуск компонентов
```bash
# Сервер
cd server && docker-compose up -d

# Прошивка
cd firmware && pio run --target upload

# Мобильное приложение
cd mobile && flutter run

# Веб-флешер
cd flasher && python -m http.server 8000
```

### Тестирование
```bash
# Сервер
cd server && pytest

# Прошивка
cd firmware && pio test

# Мобильное приложение
cd mobile && flutter test
```

## 📚 Документация

- [Архитектура системы](docs/architecture.md)
- [Железо и ESP32-S3](docs/hardware-s3-mini.md)
- [Протоколы Deye](docs/deye-protocol-and-registers.md)
- [MQTT и API](docs/mqtt-and-server-api.md)
- **🆕 ESP-IDF 3.0 документация** - [ESP-IDF/README.md](ESP-IDF/README.md)

## 🤝 Вклад в проект

Мы приветствуем вклад в развитие Deye Hub! Пожалуйста, ознакомьтесь с [CONTRIBUTING.md](CONTRIBUTING.md) для получения информации о том, как внести свой вклад.

### Как помочь
- 💻 Разработка новых функций
- 🐛 Исправление ошибок
- 📚 Улучшение документации
- 🧪 Тестирование
- 🎨 UX/UI дизайн

## 📄 Лицензия

Этот проект распространяется под лицензией MIT. Подробности см. в файле [LICENSE](LICENSE).

## 🙏 Благодарности

- [maxbanton/hass-deye-local](https://github.com/maxbanton/hass-deye-local) - за анализ протокола BLE
- [espressif/esp-idf](https://github.com/espressif/esp-idf) - за платформу ESP32
- [flutter/flutter](https://github.com/flutter/flutter) - за отличный фреймворк
- [fastapi/fastapi](https://github.com/fastapi/fastapi) - за современный Python фреймворк

---

**Deye Hub** - делайте умный дом еще умнее! 🏠⚡