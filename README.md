# Deye Hub - Система управления инверторами Deye

![Deye Hub Architecture](docs/architecture-diagram.png)

## 📦 Прошивка и релизы

- **🆕 Актуальный бинарник:** [GitHub Releases → последний релиз](https://github.com/Ponamarenko/deye-hub/releases/latest) — `firmware.bin` + `SHA256SUMS.txt`
- **📖 Инструкция по прошивке:** [FLASH_INSTRUCTIONS_RU.md](FLASH_INSTRUCTIONS_RU.md)
- **🔍 Проверка целостности:** Всегда проверяйте SHA256sum перед прошивкой!

### 🚀 Быстрый старт

```bash
# 1. Скачайте прошивку
wget https://github.com/Ponamarenko/deye-hub/releases/latest/download/firmware.bin

# 2. Проверьте контрольную сумму
sha256sum firmware.bin

# 3. Прошейте устройство
esptool.py --chip esp32s3 -p /dev/ttyUSB0 erase_flash
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash -z 0x0 firmware.bin
```

## 🏗️ Структура проекта

```
deye-hub/
├── ESP-IDF/              # 🆕 ESP-IDF 3.0 Clean Core (M2 Complete)
│   ├── components/       # ESP-IDF компоненты
│   ├── docs/            # Документация ESP-IDF
│   ├── tests/           # Тесты ESP-IDF
│   ├── sim/             # Симуляторы ESP-IDF
│   ├── README.md        # 📖 ESP-IDF документация
│   └── RELEASE_NOTES.md # 📝 История релизов
├── old/                # 🗑️ Старые версии и проекты
│   ├── firmware-idf/    # Ранняя версия ESP-IDF
│   └── README.md        # Указатель на старые проекты
├── .github/             # GitHub Actions и workflows
│   └── workflows/       # Автоматизация релизов
├── docs/                # 📚 Общая документация
├── FLASH_INSTRUCTIONS_RU.md # 📋 Инструкция по прошивке
└── README.md            # Этот файл
```

## 🆕 ESP-IDF 3.0 - Основной проект

### 🎯 Статус: **M2 Complete - Готов к M3.0**

**Ссылки:**
- **[Ветка esp-idf-3.0](https://github.com/Ponamarenko/deye-hub/tree/esp-idf-3.0)** - Основная разработка
- **[Папка ESP-IDF](https://github.com/Ponamarenko/deye-hub/tree/esp-idf-3.0/ESP-IDF)** - Полный проект
- **[Онлайн просмотр](https://github.com/Ponamarenko/deye-hub/tree/esp-idf-3.0/ESP-IDF)** - Код без клонирования

### 📋 Характеристики:
- **Clean C++17 core** без Arduino.h
- **ESP-IDF 5.x** поддержка
- **Solarman V5** протокол (14-byte fixed header)
- **Modbus RTU/RS485** готовность
- **Register discovery** система
- **LSW5 simulator** с 11 сценариями
- **Host tests** (6/7 passing)
- **Grabble rules** validation (14/22 passing)

### 🚀 Быстрый доступ к ESP-IDF:
```bash
# Клонирование с ESP-IDF веткой
git clone -b esp-idf-3.0 https://github.com/Ponamarenko/deye-hub.git
cd deye-hub/ESP-IDF

# Или переключение на ветку
git checkout esp-idf-3.0
cd ESP-IDF
```

## 📁 Старые проекты (в папке `old/`)

### `old/firmware-idf/`
- Ранняя версия ESP-IDF проекта
- Заменена на `ESP-IDF/` в ветке `esp-idf-3.0`

### Другие проекты:
- `old/reference/` - Ссылочные реализации
- `old/mobile/` - Мобильное приложение (будущее)
- `old/server/` - Серверная часть (будущее)
- `old/flasher/` - Веб-флешер (будущее)
- `old/modbus-registers/` - Регистры Modbus (будущее)

## 🔄 Автоматизация релизов

### GitHub Actions Workflow:
- **Автоматическое создание релизов** при тегах `v*`
- **Генерация бинарных файлов** через esptool
- **Контрольные суммы SHA256** для безопасности
- **Manifest файл** с информацией о релизе

### Как создать релиз:
```bash
# 1. Создайте тег
git tag v3.0.0-M2

# 2. Отправьте тег
git push origin v3.0.0-M2

# 3. GitHub автоматически создаст релиз
```

## 📖 Документация

### ESP-IDF 3.0:
- [📖 ESP-IDF README](ESP-IDF/README.md) - Полная документация
- [📝 RELEASE_NOTES.md](ESP-IDF/RELEASE_NOTES.md) - История релизов
- [🔧 Инструкция по прошивке](FLASH_INSTRUCTIONS_RU.md) - Как прошить

### Общая документация:
- [🏗️ Архитектура системы](docs/architecture.md)
- [⚙️ Железо и ESP32-S3](docs/hardware-s3-mini.md)
- [📡 Протоколы Deye](docs/deye-protocol-and-registers.md)
- [🌐 MQTT и API](docs/mqtt-and-server-api.md)

## 🎯 Дорожная карта

### ✅ Завершено (M2.0):
- [x] Clean C++17 core с ESP-IDF 5.x
- [x] Solarman V5 протокол
- [x] Register discovery система
- [x] LSW5 simulator
- [x] Host tests и validation
- [x] Store как snapshot регистров

### 🚧 В разработке (M3.0):
- [ ] HTTP API сервер
- [ ] WebSocket сервер
- [ ] Конфигурационная система
- [ ] Безопасность и аутентификация

### 📋 Будущие этапы:
- [ ] **Этап 1** - Завершение прошивки:
  - Web-настройки и Captive Portal
  - MQTT-интеграция
- [ ] **Этап 2** - Серверная часть
- [ ] **Этап 3** - Мобильное приложение
- [ ] **Этап 4** - Веб-интерфейс

## 🤝 Вклад в проект

Мы приветствуем вклад в развитие Deye Hub! Пожалуйста, ознакомьтесь с [CONTRIBUTING.md](old/CONTRIBUTING.md) для получения информации о том, как внести свой вклад.

### Как помочь:
- 💻 Разработка новых функций
- 🐛 Исправление ошибок
- 📚 Улучшение документации
- 🧪 Тестирование
- 🎨 UX/UI дизайн

## 📄 Лицензия

Этот проект распространяется под лицензией MIT. Подробности см. в файле [LICENSE](old/LICENSE).

## 🙏 Благодарности

- [maxbanton/hass-deye-local](https://github.com/maxbanton/hass-deye-local) - за анализ протокола BLE
- [espressif/esp-idf](https://github.com/espressif/esp-idf) - за платформу ESP32
- [flutter/flutter](https://github.com/flutter/flutter) - за отличный фреймворк
- [fastapi/fastapi](https://github.com/fastapi/fastapi) - за современный Python фреймворк

---

**Deye Hub** - делайте умный дом еще умнее! 🏠⚡

---
*Последнее обновление: 2026-12-26*