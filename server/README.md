# Deye Hub Server

FastAPI сервер для приема и обработки телеметрии от инверторов Deye Hub.

## 🚀 Features

- **Ingest API**: Прием телеметрии от устройств (POST /api/v1/ingest)
- **Admin API**: Защищенные административные эндпоинты
- **TimescaleDB**: Хранение телеметрии с TimescaleDB
- **MQTT**: Интеграция с MQTT брокером
- **Nginx**: Обратный прокси с TLS, HSTS, rate limiting
- **Docker**: Полная контейнеризация

## 📋 Requirements

- Python 3.12+
- Docker & Docker Compose
- TimescaleDB (в продакшене)
- MQTT Broker (в продакшене)

## 🏗️ Architecture

```
┌─────────────────┐     ┌─────────────────┐     ┌─────────────────┐
│   Nginx (TLS)   │────▶│   FastAPI       │────▶│  TimescaleDB    │
│   (80, 443)     │     │   (8000)        │     │   (5432)        │
└─────────────────┘     └─────────────────┘     └─────────────────┘
          │                      │                      │
          │                      ▼                      │
          │              ┌─────────────────┐           │
          │              │   MQTT Broker  │───────────┘
          │              │   (1883)       │
          │              └─────────────────┘
          │
          │
┌─────────────────┐
│   Devices       │
│   (Deye Hub)    │
└─────────────────┘
```

## 🚀 Quick Start

### 1. Клонирование

```bash
git clone <repository-url>
cd deye-hub/server
```

### 2. Настройка окружения

```bash
# Создайте .env файл
cat > .env << EOF
ADMIN_API_KEY=your-secure-admin-key-here
CORS_ORIGINS=https://your-domain.com
DATABASE_URL=postgresql://deye_user:deye_password@timescaledb:5432/deye_hub
MQTT_BROKER=mosquitto
MQTT_PORT=1883
MQTT_USERNAME=deye_user
MQTT_PASSWORD=deye_password
EOF
```

### 3. Генерация SSL сертификатов

```bash
# Создаем директорию
mkdir -p docker/ssl

# Генерируем самоподписанный сертификат (для разработки)
openssl req -x509 -nodes -days 365 -newkey rsa:2048 \
  -keyout docker/ssl/key.pem \
  -out docker/ssl/cert.pem \
  -subj "/C=RU/ST=State/L=City/O=Deye Hub/CN=localhost"
```

### 4. Запуск

```bash
# Запуск всех сервисов
docker-compose up -d

# Проверка статуса
docker-compose ps

# Просмотр логов
docker-compose logs -f api
```

### 5. Тестирование

```bash
# Получение токена устройства
DEVICE_ID="test-device-123"
TOKEN=$(echo -n "deye-hub-$DEVICE_ID" | sha256sum | cut -d' ' -f1)

# Отправка телеметрии
curl -X POST "https://localhost/api/v1/ingest" \
  -H "Authorization: Bearer $TOKEN" \
  -H "X-Device-Id: $DEVICE_ID" \
  -H "Content-Type: application/json" \
  -d '{
    "device_id": "'$DEVICE_ID'",
    "boot_id": "boot-001",
    "seq": 1,
    "ts": 1700000000,
    "ts_quality": "ntp",
    "data": {
      "inverter_sn": 12345678,
      "state": "normal",
      "pv": {"pv1_w": 1500.5},
      "battery": {"soc": 85.5}
    }
  }'
```

## 📚 API Documentation

### Ingest Endpoint

**POST** `/api/v1/ingest`

Заголовки:
- `Authorization: Bearer <token>` - SHA256 токен устройства
- `X-Device-Id: <device_id>` - ID устройства

Тело:
```json
{
  "device_id": "device-123",
  "boot_id": "boot-001",
  "seq": 1,
  "ts": 1700000000,
  "ts_quality": "ntp",
  "data": {
    "inverter_sn": 12345678,
    "state": "normal",
    "pv": {"pv1_w": 1500.5},
    "battery": {"soc": 85.5}
  }
}
```

### Admin Endpoints

**GET** `/api/admin/devices` - Список устройств (требует X-Admin-Key)
**GET** `/api/admin/stats` - Статистика системы
**GET** `/api/admin/health` - Проверка здоровья
**POST** `/api/admin/devices/{device_id}/token` - Генерация токена устройства

### Device Management

**GET** `/api/v1/devices` - Список устройств
**POST** `/api/v1/devices` - Создание устройства
**GET** `/api/v1/devices/{device_id}` - Информация об устройстве
**PUT** `/api/v1/devices/{device_id}` - Обновление устройства
**DELETE** `/api/v1/devices/{device_id}` - Удаление устройства

### Telemetry

**GET** `/api/v1/telemetry/{device_id}` - Телеметрия за период
**GET** `/api/v1/telemetry/{device_id}/latest` - Последняя телеметрия
**GET** `/api/v1/telemetry/{device_id}/stats` - Статистика телеметрии
**GET** `/api/v1/telemetry/{device_id}/alerts` - Активные предупреждения

## 🔧 Configuration

### Environment Variables

| Variable | Description | Default |
|----------|-------------|---------|
| `DATABASE_URL` | TimescaleDB connection string | `postgresql://deye_user:deye_password@timescaledb:5432/deye_hub` |
| `ADMIN_API_KEY` | Admin API secret key | Required |
| `CORS_ORIGINS` | Allowed origins for CORS | `*` |
| `MQTT_BROKER` | MQTT broker hostname | `mosquitto` |
| `MQTT_PORT` | MQTT broker port | `1883` |
| `MQTT_USERNAME` | MQTT username | `deye_user` |
| `MQTT_PASSWORD` | MQTT password | `deye_password` |

### Security

1. **Admin API Key**: Установите сильный `ADMIN_API_KEY` в продакшене
2. **Device Tokens**: Токены - SHA256 хеши `deye-hub-{device_id}`
3. **CORS**: Настройте конкретные источники в продакшене
4. **Rate Limiting**: Настроен в Nginx (10r/s для API, 5r/s для ingest, 2r/s для admin)
5. **TLS**: HTTPS с HSTS
6. **Database**: TimescaleDB не доступен извне
7. **MQTT**: Mosquitto с аутентификацией, без анонимного доступа

## 🧪 Development

### Локальная разработка

```bash
# Установка зависимостей
pip install -r requirements.txt

# Запуск базы данных (внешняя)
docker run -d --name timescaledb -p 5432:5432 timescale/timescaledb:latest-pg14

# Запуск MQTT (внешняя)
docker run -d --name mosquitto -p 1883:1883 -p 9001:9001 eclipse-mosquitto:2.0

# Запуск сервера
uvicorn src.main:app --host 0.0.0.0 --port 8000 --reload
```

### Тестирование

```bash
# Установка тестовых зависимостей
pip install pytest pytest-asyncio httpx

# Запуск тестов
pytest tests/ -v
```

## 📊 Monitoring

### Health Check

```bash
curl https://localhost/health
```

### System Stats

```bash
# С admin ключом
curl -H "X-Admin-Key: your-admin-key" https://localhost/api/admin/stats
```

### Логи

```bash
# Логи API
docker-compose logs -f api

# Логи Nginx
docker-compose logs -f nginx

# Логи базы данных
docker-compose logs -f timescaledb
```

## 🚀 Production

### 1. SSL/TLS
- Используйте Let's Encrypt для продакшена
- Настройте правильные доменные имена
- Настройте автоматическое обновление сертификатов

### 2. Database
- Настройте стратегию резервного копирования
- Мониторьте место на диске и производительность
- Настройте мониторинг TimescaleDB

### 3. Security
- Используйте сильный admin API key
- Настройте правильные CORS источники
- Настройте firewall правила
- Используйте HTTPS во всех средах

### 4. Monitoring
- Настройте агрегацию логов
- Настройте алерты для ошибок
- Мониторьте системные ресурсы

### 5. Scaling
- Используйте несколько API workers
- Рассмотрите TimescaleDB кластеризацию
- Настройте балансировку нагрузки для Nginx

## 🔍 Troubleshooting

### Common Issues

1. **Database Connection Failed**
   - Проверьте TimescaleDB логи: `docker-compose logs timescaledb`
   - Проверьте URL базы данных в окружении

2. **MQTT Connection Failed**
   - Проверьте Mosquitto логи: `docker-compose logs mosquitto`
   - Проверьте учетные данные и ACLs

3. **Ingest Returns 401**
   - Проверьте генерацию токена устройства
   - Проверьте формат Authorization заголовка

4. **Nginx 502 Bad Gateway**
   - Проверьте логи API контейнера
   - Проверьте upstream конфигурацию

### Debug Commands

```bash
# Проверка всех контейнеров
docker-compose ps

# Просмотр реальных логов
docker-compose logs -f

# Перезапуск конкретного сервиса
docker-compose restart api

# Вход в контейнер для отладки
docker-compose exec api bash
```

## 📄 License

MIT License

## 🤝 Support

Для вопросов и проблем:
- Проверьте логи сначала
- Изучите документацию API
- Создайте issue с подробной информацией об ошибке

---

**Примечание**: Этот проект находится в разработке. Не используйте в продакшене без дополнительной настройки и тестирования.