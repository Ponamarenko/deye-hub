# Deye Hub ESP-IDF 3.0 - Сборка и тестирование

## 🚀 Быстрый старт с тестовой прошивкой

### 1. Скачайте тестовый релиз
```bash
# Скачайте архив с тестовой прошивкой
wget https://github.com/Ponamarenko/deye-hub/raw/esp-idf-3.0/ESP-IDF/releases/deye-hub-esp-idf-3.0-test-v3.0.0-M2.tar.gz

# Или скачайте ZIP
wget https://github.com/Ponamarenko/deye-hub/raw/esp-idf-3.0/ESP-IDF/releases/deye-hub-esp-idf-3.0-test-v3.0.0-M2.zip
```

### 2. Распакуйте архив
```bash
# Для tar.gz
tar -xzf deye-hub-esp-idf-3.0-test-v3.0.0-M2.tar.gz

# Для zip
unzip deye-hub-esp-idf-3.0-test-v3.0.0-M2.zip
```

### 3. Проверьте контрольные суммы
```bash
# Проверьте целостность файла
sha256sum -c SHA256SUMS.txt
```

### 4. Прошейте устройство
```bash
# Установите esptool, если еще не установлен
pip install esptool

# Стирание старой прошивки
esptool.py --chip esp32s3 -p /dev/ttyUSB0 erase_flash

# Запись новой прошивки
esptool.py --chip esp32s3 -p /dev/ttyUSB0 write_flash -z 0x0 firmware.bin

# Проверка
ls -lh firmware.bin  # Должно быть ~1MB
```

### 5. Настройте устройство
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

## 🔄 Сборка новой прошивки

### 1. Запустите сборку
```bash
cd /root/.config/openchamber/chats/2026-12-25/session-1798170627001-4k8w00wsso/ESP-IDF
./build_and_release.sh 3.0.0-M2-TEST false
```

### 2. Создайте GitHub релиз
```bash
# Если установлен GitHub CLI
./create_github_release.sh 3.0.0-M2-TEST "Test Release" "Test release for development"

# Или создайте релиз вручную через GitHub веб-интерфейс
```

### 3. Проверьте релиз
```bash
# Проверьте созданный релиз
./verify_release.sh 3.0.0-M2-TEST
```

## 📦 Доступные файлы

### Текущий тестовый релиз: v3.0.0-M2-TEST
- **Размер:** ~1MB
- **Статус:** TEST - для разработки
- **Функционал:** Clean C++17 core, Solarman V5, Register discovery

### Стабильный релиз: v3.0.0-M2
- **Размер:** ~1MB
- **Статус:** M2 Complete - готов к M3.0
- **Функционал:** Полный функционал M2.0

## 🔧 Команды для разработки

### Сборка проекта
```bash
# Полная сборка
./build_and_release.sh

# Сборка с указанием версии
./build_and_release.sh 3.0.0-M3 false

# Сборка пререлиза
./build_and_release.sh 3.0.0-M3-ALPHA true
```

### Тестирование
```bash
# Запуск тестов
python3 -m pytest tests/

# Запуск симулятора
python3 sim/lsw5_sim.py

# Проверка совместимости
python3 tools/check_compatibility.py baseline/
```

### Отладка
```bash
# Мониторинг порта
minicom -b 115200 -D /dev/ttyUSB0

# Проверка логов
tail -f logs/deye.log
```

## 🎯 Цели разработки

### ✅ M2.0 Complete
- Clean C++17 core
- Solarman V5 протокол
- Register discovery система
- LSW5 simulator
- Host tests и validation

### 🚧 M3.0 В разработке
- HTTP API сервер
- WebSocket сервер
- Конфигурационная система
- Безопасность и аутентификация

### 📋 M4.0 Планируется
- Web-интерфейс
- Мобильное приложение
- Расширенная аналитика
- Интеграции с умным домом

## 🐛 Устранение неполадок

### Проблемы с прошивкой
```bash
# Проверьте подключение
ls /dev/ttyUSB*

# Проверьте права доступа
sudo usermod -a -G dialout $USER

# Попробуйте другой порт
esptool.py --chip esp32s3 -p /dev/ttyUSB1 write_flash -z 0x0 firmware.bin
```

### Проблемы с загрузкой
```bash
# Проверьте питание
5v_power_check

# Сброс устройства
# Нажмите кнопку RESET
```

### Проблемы с сетью
```bash
# Проверьте Wi-Fi подключение
ping 192.168.4.1

# Проверьте порт
telnet 192.168.4.1 80
```

## 📞 Поддержка

- **Issues:** https://github.com/Ponamarenko/deye-hub/issues
- **Discussions:** https://github.com/Ponamarenko/deye-hub/discussions
- **Wiki:** https://github.com/Ponamarenko/deye-hub/wiki
- **Email:** ponamarenko@example.com

## 📄 Лицензия

MIT License - см. файл LICENSE в корне репозитория.

---

**🔄 Для автоматического обновления используйте:**
```bash
# OTA обновление
curl -X POST http://<device-ip>/ota
```

**📱 Для мобильного приложения используйте:**
```bash
# Будет добавлено в M3.0
flutter run
```

**🌐 Для веб-интерфейса используйте:**
```bash
# Будет добавлено в M4.0
http://<server-ip>:8080
```