# Deye Hub ESP-IDF 3.0 - Тестовый релиз v3.0.0-M2-TEST

## 📦 Скачивание тестовой прошивки

### 1. Скачайте файлы вручную

```bash
# Создайте директорию для релиза
mkdir -p deye-hub-test-release
cd deye-hub-test-release

# Скачайте тестовую прошивку
wget https://github.com/Ponamarenko/deye-hub/raw/esp-idf-3.0/ESP-IDF/build/firmware.bin

# Скачайте контрольные суммы
wget https://github.com/Ponamarenko/deye-hub/raw/esp-idf-3.0/ESP-IDF/SHA256SUMS.txt

# Скачайте манифест
wget https://github.com/Ponamarenko/deye-hub/raw/esp-idf-3.0/ESP-IDF/manifest.json

# Скачайте инструкции
wget https://github.com/Ponamarenko/deye-hub/raw/esp-idf-3.0/ESP-IDF/FLASH_INSTRUCTIONS.md
```

### 2. Проверьте контрольные суммы

```bash
# Проверьте целостность файла
sha256sum -c SHA256SUMS.txt
```

### 3. Прошейте устройство

```bash
# Установите esptool, если еще не установлен
pip install esptool

# Стирание старой прошивки
esptool.py --chip esp32s3 -p /dev/ttyUSB0 erase_flash

# Запись новой прошивки
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash -z 0x0 firmware.bin

# Проверка размера
ls -lh firmware.bin  # Должно быть ~1MB
```

### 4. Первоначальная настройка

```bash
# Подключитесь к Wi-Fi сети DeyeHub-Setup
# Пароль: deye12345

# Откройте браузер
http://192.168.4.1

# Настройте:
# - Вашу Wi-Fi сеть
# - IP адрес инвертора
# - Интервал опроса
```

## 🔄 Обновление по OTA

После первоначальной настройки устройство доступно для OTA обновлений:
```bash
# Через веб-интерфейс
http://<device-ip>/ota

# Или через командную строку
curl -X POST http://<device-ip>/ota
```

## 📋 Информация о релизе

### v3.0.0-M2-TEST
- **Версия:** 3.0.0-M2-TEST
- **Статус:** TEST - для разработки
- **Целевая платформа:** ESP32-S3 SuperMini (4MB Flash)
- **Размер:** ~1MB
- **Особенности:**
  - Clean C++17 core
  - Solarman V5 протокол (14-byte fixed header)
  - Register discovery система
  - LSW5 simulator
  - Host tests и grabble rules validation

### Структура файлов:
```
deye-hub-test-release/
├── firmware.bin          # Основной бинарный файл
├── SHA256SUMS.txt        # Контрольные суммы
├── manifest.json         # Информация о релизе
└── FLASH_INSTRUCTIONS.md # Инструкция по прошивке
```

## 🔧 Требования

### Оборудование:
- ESP32-S3 SuperMini (4MB Flash)
- USB-UART конвертер (CH340/FT232)
- Инвертор Deye для тестирования
- RS485 модуль (для проводного подключения)

### Программное обеспечение:
- Python 3.8+
- esptool
- curl (для скачивания файлов)

## 🐛 Возможные проблемы

### 1. Порт не определяется
```bash
# Проверьте права доступа
sudo usermod -a -G dialout $USER
# Перезагрузите систему
```

### 2. Ошибка записи
```bash
# Попробуйте другой порт
esptool.py --chip esp32s3 -p /dev/ttyUSB1 write_flash -z 0x0 firmware.bin
```

### 3. Устройство не отвечает
```bash
# Проверьте подключение
ping <device-ip>

# Проверьте порт
telnet <device-ip> 80

# Мониторинг порта
minicom -b 115200 -D /dev/ttyUSB0
```

## 📞 Поддержка

- **Issues:** https://github.com/Ponamarenko/deye-hub/issues
- **Discussions:** https://github.com/Ponamarenko/deye-hub/discussions
- **Wiki:** https://github.com/Ponamarenko/deye-hub/wiki

## ⚠️ Важно

1. **Тестовый релиз** - не используйте в продакшене
2. **Всегда проверяйте контрольные суммы** перед прошивкой
3. **Используйте правильную версию** для вашей модели ESP32-S3
4. **Не отключайте питание** во время прошивки
5. **Резервное копирование** важных данных перед обновлением

---

**🔄 Для автоматического создания релизов используйте:**
```bash
cd /root/.config/openchamber/chats/2026-12-25/session-1798170627001-4k8w00wsso/ESP-IDF
./build_and_release.sh 3.0.0-M2-TEST false
```