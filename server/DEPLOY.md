# Deye Hub Server Deployment Guide

## Overview

Deye Hub Server - FastAPI приложение для приема и обработки телеметрии от инверторов Deye Hub.

## Features

- **Ingest API**: POST /api/v1/ingest - прием телеметрии от устройств
- **Admin API**: Защищенные административные эндпоинты
- **TimescaleDB**: Хранение телеметрии с TimescaleDB
- **MQTT**: Интеграция с MQTT брокером
- **Nginx**: Обратный прокси с TLS, HSTS, rate limiting
- **Docker**: Полная контейнеризация

## Architecture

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

## Quick Start with Docker

### 1. Clone and Setup

```bash
git clone <repository-url>
cd deye-hub/server
```

### 2. Environment Configuration

Create `.env` file:
```bash
cat > .env << EOF
# Admin API Key (change in production!)
ADMIN_API_KEY=your-secure-admin-key-here

# CORS Origins (comma-separated)
CORS_ORIGINS=https://your-domain.com

# Database credentials (default)
DATABASE_URL=postgresql://deye_user:deye_password@timescaledb:5432/deye_hub

# MQTT settings
MQTT_BROKER=mosquitto
MQTT_PORT=1883
MQTT_USERNAME=deye_user
MQTT_PASSWORD=deye_password
EOF
```

### 3. Generate SSL Certificates

```bash
# Create SSL directory
mkdir -p docker/ssl

# Generate self-signed certificate (for development)
openssl req -x509 -nodes -days 365 -newkey rsa:2048 \
  -keyout docker/ssl/key.pem \
  -out docker/ssl/cert.pem \
  -subj "/C=RU/ST=State/L=City/O=Deye Hub/CN=localhost"

# Or use Let's Encrypt for production (requires domain)
# See Nginx configuration for Certbot integration
```

### 4. Start Services

```bash
# Start all services
docker-compose up -d

# Check status
docker-compose ps

# View logs
docker-compose logs -f api
```

### 5. Test Ingest Endpoint

```bash
# Get device token
DEVICE_ID="test-device-123"
TOKEN=$(echo -n "deye-hub-$DEVICE_ID" | sha256sum | cut -d' ' -f1)

# Send telemetry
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

## API Documentation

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

## Configuration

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

1. **Admin API Key**: Set strong `ADMIN_API_KEY` in production
2. **Device Tokens**: Tokens are SHA256 hashes of `deye-hub-{device_id}`
3. **CORS**: Configure specific origins in production
4. **Rate Limiting**: Configured in Nginx (10r/s for API, 5r/s for ingest, 2r/s for admin)
5. **TLS**: HTTPS with HSTS enabled
6. **Database**: TimescaleDB not exposed externally
7. **MQTT**: Mosquitto with authentication, no anonymous access

### MQTT Authentication

Create password file for MQTT:
```bash
# Generate password hash
mosquitto_passwd -c docker/passwords deye_user

# Create ACL file
cat > docker/acls << EOF
user deye_user
topic write deye/+/telemetry
topic read deye/+/cmd
topic write deye/+/status
EOF
```

## Monitoring

### Health Check

```bash
curl https://localhost/health
```

### System Stats

```bash
# With admin key
curl -H "X-Admin-Key: your-admin-key" https://localhost/api/admin/stats
```

### Logs

```bash
# API logs
docker-compose logs -f api

# Nginx logs
docker-compose logs -f nginx

# Database logs
docker-compose logs -f timescaledb
```

## Development

### Local Development

```bash
# Install dependencies
pip install -r requirements.txt

# Start database (external)
docker run -d --name timescaledb -p 5432:5432 timescale/timescaledb:latest-pg14

# Start MQTT (external)
docker run -d --name mosquitto -p 1883:1883 -p 9001:9001 eclipse-mosquitto:2.0

# Run server
uvicorn src.main:app --host 0.0.0.0 --port 8000 --reload
```

### Testing

```bash
# Install test dependencies
pip install pytest pytest-asyncio httpx

# Run tests
pytest tests/ -v

# Run specific test
pytest tests/test_ingest.py::TestIngestEndpoint::test_ingest_success -v
```

## Production Considerations

### 1. SSL/TLS
- Use Let's Encrypt for production certificates
- Configure proper domain names
- Set up certificate renewal

### 2. Database
- Configure proper backup strategy
- Monitor disk space and performance
- Set up monitoring for TimescaleDB

### 3. Security
- Use strong admin API key
- Configure proper CORS origins
- Set up firewall rules
- Use HTTPS in all environments

### 4. Monitoring
- Set up logging aggregation
- Configure alerts for errors
- Monitor system resources

### 5. Scaling
- Use multiple API workers
- Consider TimescaleDB clustering
- Set up load balancing for Nginx

## Troubleshooting

### Common Issues

1. **Database Connection Failed**
   - Check TimescaleDB logs: `docker-compose logs timescaledb`
   - Verify database URL in environment

2. **MQTT Connection Failed**
   - Check Mosquitto logs: `docker-compose logs mosquitto`
   - Verify credentials and ACLs

3. **Ingest Returns 401**
   - Check device token generation
   - Verify Authorization header format

4. **Nginx 502 Bad Gateway**
   - Check API container logs
   - Verify upstream configuration

### Debug Commands

```bash
# Check all containers
docker-compose ps

# View real-time logs
docker-compose logs -f

# Restart specific service
docker-compose restart api

# Enter container for debugging
docker-compose exec api bash
```

## Support

For issues and questions:
- Check logs first
- Review API documentation
- Create issue with detailed error information