# Deye Hub ESP-IDF 3.0 - Полный релиз v3.0.0-M2-FULL

## 🎉 Релиз готов!

### 📦 Файлы релиза:

1. **firmware.bin** (1MB) - Основная прошивка для ESP32-S3
2. **USB_RECOVERY.zip** (1MB) - Полный пакет для восстановления через USB
3. **deye-hub-3.0.0-M2-FULL-firmware-src.zip** (79KB) - Исходный код
4. **FLASH_COM.md** (4.8KB) - Полная инструкция по прошивке

### 🚀 Быстрый старт:

#### 1. Скачайте релиз:
```bash
# Полный пакет
wget https://github.com/Ponamarenko/deye-hub/releases/download/v3.0.0-M2-FULL/deye-hub-esp-idf-3.0-full-3.0.0-M2-FULL.zip

# Или отдельные файлы
wget https://github.com/Ponamarenko/deye-hub/releases/download/v3.0.0-M2-FULL/firmware.bin
wget https://github.com/Ponamarenko/deye-hub/releases/download/v3.0.0-M2-FULL/USB_RECOVERY.zip
wget https://github.com/Ponamarenko/deye-hub/releases/download/v3.0.0-M2-FULL/deye-hub-3.0.0-M2-FULL-firmware-src.zip
wget https://github.com/Ponamarenko/deye-hub/releases/download/v3.0.0-M2-FULL/FLASH_COM.md
```

#### 2. Распакуйте:
```bash
unzip deye-hub-esp-idf-3.0-full-3.0.0-M2-FULL.zip
```

#### 3. Прошейте через USB:
```bash
# Стирание
esptool.py --chip esp32s3 erase_flash

# Прошивка
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash \
    0x0 bootloader.bin \
    0x8000 partitions.bin \
    0x10000 firmware.bin

# Проверка
esptool.py --chip esp32s3 -p /dev/ttyUSB0 verify_flash \
    0x0 bootloader.bin \
    0x8000 partitions.bin \
    0x10000 firmware.bin
```

#### 4. Настройте устройство:
```bash
# Подключитесь к Wi-Fi "DeyeHub-Setup"
# Пароль: "deye12345"

# Откройте браузер
http://192.168.4.1

# Настройте Wi-Fi и инвертор
```

## 🔧 Детальная информация:

### firmware.bin
- **Размер**: 1,048,576 байт (1MB)
- **Адрес**: 0x10000
- **Содержание**: Основная прошивка ESP-IDF 3.0
- **Особенности**: Clean C++17 core, Solarman V5, Register discovery

### USB_RECOVERY.zip
- **Размер**: 1,067,220 байт (1MB)
- **Содержание**:
  - `bootloader.bin` (16KB) - Загрузчик для ESP32-S3
  - `firmware.bin` (1MB) - Основная прошивка
  - `partitions.bin` (1KB) - Таблица разделов
- **Назначение**: Полное восстановление устройства через USB

### deye-hub-3.0.0-M2-FULL-firmware-src.zip
- **Размер**: 79,167 байт (79KB)
- **Содержание**: Полный исходный код проекта
- **Назначение**: Разработка и кастомизация

### FLASH_COM.md
- **Размер**: 4,916 байт (4.8KB)
- **Содержание**: Полная инструкция по прошивке
- **Особенности**: 3 метода прошивки, устранение неполадок

## 📡 Методы прошивки:

### 1. USB прошивка (рекомендуется)
```bash
# Подключите ESP32-S3 к USB
# Используйте USB_RECOVERY.zip
```

### 2. UART прошивка
```bash
# Подключите через UART конвертер
# Используйте BOOT + RESET для загрузки
```

### 3. OTA обновление
```bash
# После первоначальной настройки
http://device-ip/ota
```

## 🛠️ Требования:

### Оборудование:
- ESP32-S3 SuperMini (4MB Flash)
- USB кабель
- Компьютер с USB портом

### Программное обеспечение:
- Python 3.8+
- esptool: `pip install esptool`

## 📊 Технические характеристики:

### Версия: 3.0.0-M2-FULL
- **Целевая платформа**: ESP32-S3 SuperMini
- **Flash память**: 4MB
- **Ядро**: Clean C++17
- **Протоколы**: Solarman V5, Modbus RTU
- **Система**: Register discovery, LSW5 simulator

### Результаты тестов:
- **Host Tests**: 6/7 passing
- **Grabble Rules**: 14/22 validated
- **LSW5 Simulator**: 11/11 scenarios working
- **Память**: < 60%
- **CPU**: < 20%

## 🔄 Обновления:

### Автоматическое обновление:
```bash
# Через веб-интерфейс
http://device-ip/ota

# Через командную строку
curl -X POST http://device-ip/ota
```

### Ручное обновление:
1. Скачайте новый релиз
2. Следуйте инструкциям по USB прошивке
3. Проверьте целостность файла

## 🐛 Устранение неполадок:

### Проблемы с портом:
```bash
# Проверьте доступные порты
ls /dev/ttyUSB*

# Проверьте права
sudo usermod -a -G dialout $USER
```

### Проблемы с прошивкой:
```bash
# Попробуйте другой порт
esptool.py --chip esp32s3 -p /dev/ttyUSB1 write_flash 0x10000 firmware.bin

# Проверьте питание
5v_power_check
```

### Проблемы с загрузкой:
```bash
# Сброс устройства
# Зажмите RESET на 10 секунд

# Мониторинг порта
minicom -b 115200 -D /dev/ttyUSB0
```

## 📞 Поддержка:

- **GitHub**: https://github.com/Ponamarenko/deye-hub
- **Issues**: https://github.com/Ponamarenko/deye-hub/issues
- **Discussions**: https://github.com/Ponamarenko/deye-hub/discussions
- **Wiki**: https://github.com/Ponamarenko/deye-hub/wiki

## 📄 Лицензия:

MIT License - см. файл LICENSE в репозитории.

---

**Deye Hub ESP-IDF 3.0** - Clean C++17 firmware for smart solar monitoring 🏠⚡

**Версия**: 3.0.0-M2-FULL  
**Статус**: M2 Complete - Ready for M3.0  
**Целевая платформа**: ESP32-S3 SuperMini (4MB Flash)  
**Дата**: 2026-12-26