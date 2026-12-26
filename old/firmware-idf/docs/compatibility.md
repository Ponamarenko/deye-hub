# Deye Hub 3.0 Compatibility Guide

Этот документ описывает процесс обеспечения совместимости между Deye Hub 3.0 и существующей версией 1.7.x.

## Overview

Deye Hub 3.0 разрабатывается как полная переработка прошивки с улучшенной архитектурой, но должна оставаться полностью совместимой с существующим порталом и API.

## API Compatibility Matrix

### Endpoints

| Endpoint | 1.7.x | 3.0.0 | Status | Notes |
|----------|-------|-------|--------|-------|
| `/api/live` | ✅ | ✅ | Compatible | Текущие данные инвертора |
| `/api/settings` | ✅ | ✅ | Compatible | Настройки системы |
| `/api/system` | ✅ | ✅ | Compatible | Системная информация |
| `/api/registers` | ✅ | ✅ | Compatible | Регистры инвертора |
| `/api/log` | ✅ | ✅ | Compatible | Системный лог |
| `/api/ws` | ✅ | ✅ | Compatible | WebSocket для обновлений |
| `/api/config` | ❌ | ✅ | New | Новая конфигурационная система |
| `/api/auth` | ❌ | ✅ | New | Система аутентификации |

### Data Structures

#### /api/live Response

**1.7.x Format:**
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

**3.0.0 Format:**
```json
{
  "voltage": 230.5,
  "current": 16.2,
  "power": 3700,
  "frequency": 50.0,
  "temperature": 45.2,
  "status": "normal",
  "timestamp": 1234567890,
  "version": "3.0.0"
}
```

**Compatibility Notes:**
- ✅ Все существующие поля сохранены
- ➕ Добавлены новые поля (timestamp, version)
- ✅ Типы данных и значения идентичны

#### /api/system Response

**1.7.x Format:**
```json
{
  "uptime": 86400,
  "memory_usage": 45,
  "cpu_usage": 12,
  "firmware_version": "1.7.0"
}
```

**3.0.0 Format:**
```json
{
  "uptime": 86400,
  "memory_usage": 45,
  "cpu_usage": 12,
  "firmware_version": "3.0.0",
  "hardware_version": "ESP32-S3",
  "free_heap": 123456,
  "network_status": "connected"
}
```

**Compatibility Notes:**
- ✅ Все существующие поля сохранены
- ➕ Добавлены новые поля для расширенной диагностики
- ✅ Основные метрики идентичны

## Compatibility Testing Process

### 1. Baseline Collection

Владелец должен собрать эталонные данные с 1.7.x платы:

```bash
# Запустить на 1.7.x плате
python3 tools/capture_api_baseline.py --url http://192.168.1.100 --output baseline_1.7.x
```

### 2. 3.0.0 Implementation

Реализовать 3.0.0 API с сохранением совместимости:

```cpp
// Пример совместимого эндпоинта
void handle_live_api() {
  // Сохраняем старую структуру для совместимости
  JsonDocument response;
  response["voltage"] = get_voltage();
  response["current"] = get_current();
  response["power"] = get_power();
  response["frequency"] = get_frequency();
  response["temperature"] = get_temperature();
  response["status"] = get_status();
  
  // Добавляем новые поля
  response["timestamp"] = get_current_time_ms();
  response["version"] = "3.0.0";
  
  send_json_response(response);
}
```

### 3. Compatibility Check

После реализации 3.0.0 проверить совместимость:

```bash
# Проверить совместимость с эталоном
python3 tools/check_compatibility.py baseline_1.7.x --test-responses test_3.0.0.json --output compatibility_report.md
```

### 4. Validation

Проверить что:
- ✅ Все существующие эндпоинты работают
- ✅ Данные в том же формате
- ✅ Новые поля не ломают существующий код
- ✅ WebSocket соединения работают корректно

## Breaking Changes

### 1. Data Types

- **Избегайте изменения типов** существующих полей
- **Добавляйте новые поля** вместо изменения существующих
- **Используйте совместимые форматы** JSON

### 2. HTTP Status Codes

- **200 OK** для успешных запросов
- **400 Bad Request** для неверных параметров
- **404 Not Found** для несуществующих эндпоинтов
- **500 Internal Server Error** для серверных ошибок

### 3. WebSocket Messages

- **Сохраняйте формат сообщений** для существующих подписок
- **Добавляйте новые типы сообщений** с новыми идентификаторами
- **Используйте versioning** для новых протоколов

## Migration Guide

### For Portal Developers

1. **Test against baseline**: Используйте собранные эталонные данные для тестирования
2. **Implement fallback**: Добавьте обработку новых полей с сохранением обратной совместимости
3. **Test WebSocket**: Убедитесь что подписки работают с новыми сообщениями
4. **Performance testing**: Проверьте что новые поля не влияют на производительность

### For Hardware Integration

1. **Register mapping**: Убедитесь что все регистры 1.7.x доступны в 3.0.0
2. **Protocol compatibility**: V5 и Modbus RTU должны работать идентично
3. **Timing**: Время ответов должно быть сопоставимым
4. **Error handling**: Обработка ошибок должна быть совместимой

## Testing Checklist

- [ ] Все эндпоинты 1.7.x доступны в 3.0.0
- [ ] Данные в том же формате и типах
- [ ] WebSocket соединения работают
- [ ] Обработка ошибок идентична
- [ ] Производительность не ухудшилась
- [ ] Нагрузочное тестирование проходит
- [ ] Тесты безопасности проходят

## Troubleshooting

### Common Issues

1. **Missing fields**: Добавьте новые поля, но не удаляйте существующие
2. **Type mismatches**: Приведите типы к совместимым форматам
3. **Timing issues**: Оптимизируйте обработку без изменения логики
4. **WebSocket errors**: Проверьте формат сообщений и обработку ошибок

### Debug Tools

```bash
# Логирование API запросов
curl -v http://192.168.1.100/api/live

# Тестирование WebSocket
wscat -c ws://192.168.1.100/api/ws

# Нагрузочное тестирование
ab -n 1000 -c 10 http://192.168.1.100/api/live
```

## Versioning Strategy

### Semantic Versioning

- **3.0.0**: Полная переработка с обратной совместимостью
- **3.1.0**: Новые функции без изменения API
- **3.2.0**: Исправления ошибок
- **4.0.0**: Изменения API (только при необходимости)

### API Versioning

```json
{
  "api_version": "3.0.0",
  "compatible_since": "1.7.0",
  "deprecated": [],
  "new_features": ["config_api", "auth_system"]
}
```

## Conclusion

Deye Hub 3.0 должен быть полностью совместим с 1.7.x, при этом предлагая улучшенную архитектуру и новые возможности. Следование этому руководству обеспечит плавный переход для пользователей и разработчиков.