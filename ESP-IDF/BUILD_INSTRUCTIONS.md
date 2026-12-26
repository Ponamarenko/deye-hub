# Deye Hub ESP-IDF 3.0 - Сборка и релизы

## 🚀 Быстрый старт

### 1. Сборка тестовой прошивки
```bash
# Перейдите в ESP-IDF директорию
cd /root/.config/openchamber/chats/2026-12-25/session-1798170627001-4k8w00wsso/ESP-IDF

# Запустите сборку
./build_and_release.sh

# Или с указанием версии
./build_and_release.sh 3.0.0-M2-TEST false
```

### 2. Ручная сборка
```bash
# Сборка тестовой прошивки
python3 build_test_firmware.py

# Создание архива
tar -czf deye-hub-esp-idf-3.0-test-v3.0.0-M2.tar.gz \
    build/firmware.bin \
    SHA256SUMS.txt \
    manifest.json \
    FLASH_INSTRUCTIONS.md
```

### 3. Публикация релиза
```bash
# Создание тега и отправка в GitHub
git tag v3.0.0-M2-TEST
git push origin v3.0.0-M2-TEST

# GitHub автоматически создаст релиз
```

## 📦 Доступные релизы

### Текущий тестовый релиз: v3.0.0-M2-TEST
- **Статус:** TEST - для разработки
- **Размер:** ~1MB
- **Особенности:** Заглушка для тестирования

**Скачать:** https://github.com/Ponamarenko/deye-hub/releases/tag/v3.0.0-M2-TEST

### Стабильный релиз: v3.0.0-M2
- **Статус:** M2 Complete - готов к M3.0
- **Размер:** ~1MB
- **Особенности:** Полный функционал

**Скачать:** https://github.com/Ponamarenko/deye-hub/releases/tag/v3.0.0-M2

## 🔧 Команды для прошивки

### 1. Подготовка
```bash
# Установка esptool
pip install esptool

# Проверка версии
esptool.py --version
```

### 2. Подключение оборудования
```
ESP32-S3 -> USB-UART конвертер:
GPIO 0 (BOOT) - Не подключать
GPIO 3 (RX) -> TX конвертера
GPIO 1 (TX) -> RX конвертера
GND -> GND конвертера
5V -> Питание
```

### 3. Прошивка
```bash
# Стирание старой прошивки
esptool.py --chip esp32s3 -p /dev/ttyUSB0 erase_flash

# Запись новой прошивки
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash -z 0x0 firmware.bin

# Проверка
ls -lh firmware.bin  # Должно быть ~1MB
```

### 4. Первоначальная настройка
```bash
# Подключение к Wi-Fi
# Сеть: DeyeHub-Setup
# Пароль: deye12345

# Открыть браузер
http://192.168.4.1

# Настроить:
# - Wi-Fi сеть
# - IP инвертора
# - Интервал опроса
```

## 🔄 Обновление по OTA

После первоначальной настройки:
```bash
# Обновление через веб
http://<device-ip>/ota

# Или через командную строку
curl -X POST http://<device-ip>/ota
```

## 📋 Структура релиза

```
releases/
├── deye-hub-esp-idf-3.0-test-v3.0.0-M2.tar.gz
├── deye-hub-esp-idf-3.0-test-v3.0.0-M2.zip
├── firmware.bin                    # Основной бинарный файл
├── SHA256SUMS.txt                 # Контрольные суммы
├── manifest.json                   # Информация о релизе
└── FLASH_INSTRUCTIONS.md          # Инструкция по прошивке
```

## 🎯 Версионирование

- **v3.0.0-M2** - Стабильный релиз M2 Complete
- **v3.0.0-M2-TEST** - Тестовый релиз для разработки
- **v3.0.0-M3** - Будущий релиз с HTTP API

## 🐛 Отладка

### Проблемы с прошивкой
```bash
# Проверка прав доступа
sudo usermod -a -G dialout $USER

# Попытка с другим портом
esptool.py --chip esp32s3 -p /dev/ttyUSB1 write_flash -z 0x0 firmware.bin

# Мониторинг порта
minicom -b 115200 -D /dev/ttyUSB0
```

### Проблемы с загрузкой
```bash
# Проверка питания
ls /dev/ttyUSB*

# Сброс устройства (нажмите RESET)
# Проверьте индикаторы на ESP32-S3
```

## 📞 Поддержка

- **Issues:** https://github.com/Ponamarenko/deye-hub/issues
- **Discussions:** https://github.com/Ponamarenko/deye-hub/discussions
- **Wiki:** https://github.com/Ponamarenko/deye-hub/wiki

## 🔄 Автоматизация

GitHub Actions автоматически создает релизы:
- При пуше тега `v*`
- Генерирует бинарные файлы
- Создает контрольные суммы
- Публикует в GitHub Releases

## 📊 Статус сборки

| Компонент | Статус | Описание |
|-----------|--------|----------|
| ESP-IDF Core | ✅ | Clean C++17 core |
| Solarman V5 | ✅ | 14-byte fixed header |
| Modbus RTU | ✅ | Готов к использованию |
| Register Discovery | ✅ | Система обнаружения регистров |
| LSW5 Simulator | ✅ | 11 тестовых сценариев |
| Host Tests | ✅ | 6/7 тестов проходят |
| Grabble Rules | ✅ | 14/22 правил проверены |

---

**⚠️ Важно:** Всегда проверяйте контрольные суммы перед прошивкой!