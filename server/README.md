# Deye Hub Server

Приём данных от плат Deye Hub по HTTPS, реестр устройств и чтение телеметрии.
Стек: FastAPI, asyncpg, TimescaleDB, Mosquitto, nginx.

Развёртывание на VPS: [docs/DEPLOY.md](../docs/DEPLOY.md).

## Структура

```
server/
├── src/
│   ├── main.py            # приложение, lifespan, CORS, защита /api и /ws
│   ├── config.py          # настройки из окружения
│   ├── database.py        # пул asyncpg, репозиторий, дедупликация
│   ├── security.py        # sha256 токенов, X-Admin-Key
│   ├── schemas.py         # конверт ingest, модели админки
│   └── api/
│       ├── ingest.py      # POST /api/v1/ingest
│       ├── admin.py       # /api/admin/devices
│       └── telemetry.py   # чтение телеметрии
├── database/migrations/   # SQL-миграции, применяются при старте
├── docker/                # init.sql, nginx.conf, mosquitto.conf
├── tools/create_device.py # создание устройства из командной строки
└── tests/test_ingest.py   # pytest с заглушкой БД
```

## Эндпоинты

| Метод | Путь | Доступ |
|-------|------|--------|
| POST | `/api/v1/ingest` | Bearer-токен устройства |
| POST | `/api/admin/devices` | `X-Admin-Key` |
| POST | `/api/admin/devices/{id}/rotate-token` | `X-Admin-Key` |
| POST | `/api/admin/devices/{id}/disable` | `X-Admin-Key` |
| GET | `/api/v1/telemetry/{id}/latest` | `X-Admin-Key` или Bearer |
| GET | `/health` | без авторизации |

Формат конверта: [docs/mqtt-and-server-api.md](../docs/mqtt-and-server-api.md), раздел 3.

## Переменные окружения

| Переменная | Обязательна | Назначение |
|------------|-------------|------------|
| `ADMIN_API_KEY` | да | ключ админ-эндпоинтов, минимум 16 символов |
| `SECRET_KEY` | да | общий секрет сервера |
| `DATABASE_URL` | да в Docker | строка подключения к TimescaleDB |
| `POSTGRES_DB`, `POSTGRES_USER`, `POSTGRES_PASSWORD` | да | база |
| `CORS_ORIGINS` | нет | источники через запятую |
| `MQTT_BROKER`, `MQTT_PORT`, `MQTT_USERNAME`, `MQTT_PASSWORD` | нет | брокер |
| `DOMAIN` | да для nginx | домен для TLS |

Без `ADMIN_API_KEY` сервер не стартует.

## Локальный запуск

```bash
cd server
py -3 -m venv .venv && . .venv/bin/activate   # Windows: .venv\Scripts\activate
pip install -r requirements.txt
export ADMIN_API_KEY=dev-admin-key-0123456789
export SECRET_KEY=dev-secret-key-0123456789
export DATABASE_URL=postgresql://deye_user:deye_password@localhost:5432/deye_hub
uvicorn src.main:app --host 127.0.0.1 --port 8000
```

## Тесты

```bash
cd server
py -3 -m pytest tests -q
```

Тесты не обращаются к сети и к базе: репозиторий заменён заглушкой.

## Ограничения

- Команды устройству, подпись HMAC и MQTT-канал пока не реализованы.
- Проверка TLS со стороны платы — отдельный этап прошивки.
