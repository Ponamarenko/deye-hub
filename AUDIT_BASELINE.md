# Аудит исходного состояния Deye Hub v1.5.46-firmware

## Исходные данные
- **Дата**: 2026-12-18
- **HEAD SHA**: 532b065
- **Текущая ветка**: main
- **Последний релиз**: v1.5.46-firmware (tag 29a1b01)
- **Workflow location**: `.github/workflows/` (корректный)

## Состояние CI
- **Workflow**: firmware-build.yml, firmware-release.yml
- **Пути**: firmware/**, workflows/**
- **Конфигурация**: PlatformIO, ESP32-S3, rollback bootloader
- **Тесты**: host tests, portal security, autoconfig

## Найденные дефекты

### 1. Критические проблемы безопасности

#### 1.1 setInsecure() в production
**Файлы**: 
- firmware/src/ota/OtaClient.cpp:48
- firmware/src/network/NetworkManager.cpp:205,221,234
- firmware/src/net/IngestClient.cpp:89

**Риск**: Отключение TLS-проверки позволяет MITM-атаки
**Статус**: Требует исправления

#### 1.2 WriteGuard не обеспечивает абсолютный read-only
**Файлы**: firmware/src/main.cpp:1310-1311
**Проблема**: `write_register disabled` - только лог, но функция существует
**Риск**: Обход через другие пути
**Статус**: Требует архитектурного запрета

### 2. Transport и sequence validation

#### 2.1 Sequence logic
**Файлы**: firmware/src/transport/SolarmanV5Transport.cpp
**Проблема**: Принимает ответы из окна последних 8 запросов
**Риск**: Устаревшие данные обновляют телеметрию
**Статус**: Требует исправления

#### 2.3 Rescan policy отсутствует
**Файлы**: firmware/src/main.cpp:633-638
**Проблема**: Автоматический rescan без ограничений
**Риск**: Длительная блокировка poller при слабом сигнале
**Статус**: Требует добавления gate

### 3. Версия и метаданные
**Файлы**: firmware/include/version.h, firmware/platformio.ini
**Состояние**: v1.5.46 совпадает с тегом
**Статус**: OK

### 4. PlatformIO конфигурация
**Файлы**: firmware/platformio.ini
**Проблема**: Дублирующиеся флаги, отключенный brownout
**Риск**: Нестабильная работа
**Статус**: Требует очистки

### 5. Тесты покрытия
**Проблема**: Нет тестов для transport, sequence, read-only policy
**Риск**: Не обнаруживаются регрессии
**Статус**: Требует добавления

## План исправлений

1. **security**: Удалить setInsecure(), добавить TLS validation
2. **security**: Абсолютный запрет Modbus write в production
3. **transport**: Strict sequence validation
4. **transport**: Rescan policy gate
5. **build**: Очистить PlatformIO flags
6. **test**: Добавить unit/integration тесты
7. **ci**: Улучшить coverage security checks

## Коммиты для создания ветки
- База: 532b065
- Ветка: `audit-security-fixes`
- Не затронуты: v1.5.39-firmware (отсутствует), v1.5.46-firmware