# Deye Hub Server

Бэкенд часть системы Deye Hub на базе FastAPI для мониторинга и управления инверторами Deye.

## Архитектура

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   ESP32-S3      │    │   Mosquitto     │    │ TimescaleDB     │
│   (Прошивка)    │───▶│   (MQTT)       │───▶│   (БД)         │
└─────────────────┘    └─────────────────┘    └─────────────────┘
         │                       │                       │
         │                       │                       │
         ▼                       ▼                       ▼
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   FastAPI       │    │   WebSocket     │    │   Grafana      │
│   (API)         │    │   (Real-time)   │    │   (Дашборды)   │
└─────────────────┘    └─────────────────┘    └─────────────────┘
         │                       │                       │
         ▼                       ▼                       ▼
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   Flutter App   │    │   Web Frontend  │    │   Mobile App   │
└─────────────────┘    └─────────────────┘    └─────────────────┘
```

## Функциональность

### API эндпоинты

#### Устройства (`/api/v1/devices`)
- `GET /devices` - Список устройств
- `GET /devices/{device_id}` - Информация об устройстве
- `POST /devices` - Создание устройства
- `PUT /devices/{device_id}` - Обновление устройства
- `DELETE /devices/{device_id}` - Удаление устройства
- `POST /devices/{device_id}/ping` - Проверка доступности
- `POST /devices/{device_id}/restart` - Перезагрузка устройства

#### Телеметрия (`/api/v1/telemetry`)
- `GET /telemetry/{device_id}` - Телеметрия за период
- `GET /telemetry/{device_id}/latest` - Последняя телеметрия
- `GET /telemetry/{device_id}/stats` - Статистика телеметрии
- `GET /telemetry/{device_id}/history` - История с агрегацией
- `GET /telemetry/{device_id}/alerts` - Предупреждения

#### Настройки (`/api/v1/settings`)
- `GET /devices/{device_id}/settings` - Настройки устройства
- `PUT /devices/{device_id}/settings` - Обновление настроек
- `POST /devices/{device_id}/settings/work-mode` - Режим работы
- `POST /devices/{device_id}/settings/grid-charge` - Зарядка от сети
- `POST /devices/{device_id}/settings/current-limits` - Ограничения токов
- `POST /devices/{device_id}/settings/time-of-use` - Time of Use

### MQTT интеграция

#### Топики
- `deye/{device_id}/telemetry` - Телеметрия
- `deye/{device_id}/status` - Статус устройства
- `deye/{device_id}/settings` - Настройки
- `deye/{device_id}/cmd` - Команды управления
- `deye/system/status` - Системный статус

#### Примеры сообщений

**Телеметрия:**
```json
{
  "ts": 1733310000,
  "inverter_sn": 2301234567,
  "pv": {
    "pv1_w": 1850,
    "pv1_v": 342.1,
    "pv1_a": 5.4
  },
  "battery": {
    "soc": 78,
    "voltage_v": 53.24,
    "current_a": -24.5
  }
}
```

**Команда:**
```json
{
  "command": "set_work_mode",
  "params": {
    "mode": "zero_export_to_ct"
  },
  "timestamp": "2024-12-04T16:00:00Z"
}
```

## Быстрый старт

### 1. Клонирование репозитория
```bash
git clone https://github.com/Ponamarenko/deye-hub.git
cd deye-hub/server
```

### 2. Настройка окружения
```bash
cp .env.example .env
# Редактируем .env файл под свои нужды
```

### 3. Запуск Docker контейнеров
```bash
docker-compose up -d
```

### 4. Проверка работы
```bash
curl http://localhost:8000/health
```

## Разработка

### Локальная разработка
```bash
# Установка зависимостей
pip install -r requirements.txt

# Зап базы данных локально (TimescaleDB)
docker run -d --name timescaledb -p 5432:5432 \
  -e POSTGRES_DB=deye_hub \
  -e POSTGRES_USER=deye_user \
  -e POSTGRES_PASSWORD=deye_password \
  timescale/timescaledb:latest-pg14

# Запуск FastAPI
uvicorn src.main:app --reload --host 0.0.0.0 --port 8000
```

### Тестирование
```bash
# Запуск тестов
pytest

# Тесты с покрытием
pytest --cov=src
```

### API документация
После запуска сервера доступна интерактивная документация:
- Swagger UI: http://localhost:8000/docs
- ReDoc: http://localhost:8000/redoc

## Конфигурация

### Переменные окружения
Все настройки через переменные окружения (см. `.env.example`).

### TimescaleDB
- Автоматическая настройка гипертаблицы `telemetry`
- Ретенция данных: 365 дней (настраиваемо)
- Сжатие данных: включено

### Mosquitto
- Порт 1883 (MQTT) и 9001 (WebSocket)
- Анонимный доступ (для продакшена настроить аутентификацию)

## Мониторинг

### Health check
```bash
curl http://localhost/health
```

### Логирование
- Структурированные логи в JSON формате
- Уровни: DEBUG, INFO, WARNING, ERROR
- Логи в консоль и файл

### Метрики
- Prometheus метрики через FastAPI middleware
- Доступны на `/metrics`

## Безопасность

### CORS
- Настроенные домены для доступа к API
- Рекомендация: ограничить домены в продакшене

### MQTT безопасность
- TLS/SSL шифрование (опционально)
- Аутентификация (опционально)

### API безопасность
- Input validation через Pydantic
- Rate limiting (опционально)

## Производительность

### Оптимизации
- Асинхронная обработка запросов
- Пул соединений с базой данных
- Кэширование MQTT сообщений
- WebSocket для real-time обновлений

### Масштабирование
- Горизонтальное масштабирование FastAPI
- Load balancing через Nginx
- TimescaleDB кластеризация

## Траблшутинг

### Common issues
1. **Database connection error** - Проверьте DATABASE_URL
2. **MQTT connection failed** - Проверьте доступность брокера
3. **CORS errors** - Настройте CORS_ORIGINS
4. **Memory issues** - Увеличьте swap или оптимизируйте запросы

### Logs
```bash
# Логи контейнеров
docker-compose logs -f api
docker-compose logs -f timescaledb
docker-compose logs -f mosquitto
```

## Лицензия
MIT License