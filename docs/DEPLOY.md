# Развёртывание сервера Deye Hub на VPS

Сервер принимает данные от плат по HTTPS. Плата только звонит наружу,
входящих подключений к ней нет.

## 1. Что нужно

- VPS с Ubuntu 22.04/24.04, 2 ГБ RAM, 20 ГБ диска.
- Домен, A-запись которого указывает на IP сервера.
- Docker и Docker Compose.

```bash
sudo apt update
sudo apt install -y docker.io docker-compose-plugin
```

## 2. Код и настройки

```bash
git clone https://github.com/Ponamarenko/deye-hub.git
cd deye-hub/server
cp .env.example .env
```

Заполните `.env`:

- `ADMIN_API_KEY` — случайная строка не короче 16 символов
  (`openssl rand -hex 24`). Без неё сервер не стартует.
- `SECRET_KEY` — ещё одна случайная строка.
- `POSTGRES_PASSWORD` и такой же пароль внутри `DATABASE_URL`.
- `MQTT_USERNAME`, `MQTT_PASSWORD`.
- `CORS_ORIGINS` — источник веб-приложения, не `*`.
- `DOMAIN` — ваш домен.

`server/.env` не коммитится.

## 3. Пароль MQTT

Mosquitto не принимает анонимные подключения. Создайте файл паролей:

```bash
cd server
docker run --rm -it -v "$PWD/docker:/mosquitto/config" eclipse-mosquitto:2.0 \
  mosquitto_passwd -c -b /mosquitto/config/passwords "$MQTT_USERNAME" "$MQTT_PASSWORD"
```

## 4. Сертификат Let's Encrypt

Сначала поднимите nginx с временным самоподписанным сертификатом или
получите сертификат в режиме `--standalone`:

```bash
sudo apt install -y certbot
sudo certbot certonly --standalone -d "$DOMAIN" -m "$LETSENCRYPT_EMAIL" --agree-tos
```

Сертификаты появятся в `/etc/letsencrypt/live/$DOMAIN/`.
В `docker/nginx.conf` замените `deye.example.com` на ваш домен, затем
смонтируйте каталог:

```bash
sudo mkdir -p docker/letsencrypt
sudo mount --bind /etc/letsencrypt docker/letsencrypt
```

Обновление: `sudo certbot renew` и `docker compose restart nginx`.

## 5. Запуск

```bash
docker compose up -d --build
docker compose ps
docker compose logs -f api
```

Наружу открыты только порты 80 и 443 (nginx). База и брокер доступны
только внутри сети Docker.

## 6. Первое устройство

```bash
curl -sS -X POST "https://$DOMAIN/api/admin/devices" \
  -H "X-Admin-Key: $ADMIN_API_KEY" \
  -H "Content-Type: application/json" \
  -d '{"device_id":"deye-19B4E8","name":"Инвертор"}'
```

Ответ содержит `token`. Он показывается один раз. Запишите его в
`/config` платы в поле «Токен устройства».

Тот же результат из командной строки на сервере:

```bash
docker compose exec api python tools/create_device.py \
  --device-id deye-19B4E8 --name "Инвертор"
```

(Скрипт есть в образе только если смонтирован каталог `tools`; проще
использовать `curl` выше.)

## 7. Проверка приёма вручную

```bash
TOKEN="<токен устройства>"

curl -sS -X POST "https://$DOMAIN/api/v1/ingest" \
  -H "Authorization: Bearer $TOKEN" \
  -H "X-Device-Id: deye-19B4E8" \
  -H "Content-Type: application/json" \
  -d '{
    "device_id": "deye-19B4E8",
    "fw": "1.2.5",
    "boot_id": "9F3C21A7",
    "seq": 128,
    "ts": 1765180800,
    "ts_quality": "ntp",
    "kind": "telemetry",
    "uptime_ms": 734512,
    "telemetry": {
      "inverter_sn": 2507245705,
      "pv": {"pv1_w": 1200.0, "today_kwh": 3.2},
      "battery": {"soc": 81.0},
      "grid": {"power_w": -120.0},
      "load": {"power_w": 300.0}
    }
  }'
```

Ожидаемый ответ: `{"ok":true,"dup":false}`.
Повтор с тем же `boot_id` и `seq` даёт `{"ok":true,"dup":true}`.

Коды ошибок:

| Код | Причина |
|-----|---------|
| 401 | нет заголовка `Authorization` или токен неизвестен |
| 403 | `X-Device-Id` не равен `device_id` из тела, устройство отключено |
| 413 | тело больше 64 КБ |
| 422 | битый JSON или неверные поля |

## 8. Ротация токена и отключение

```bash
curl -sS -X POST "https://$DOMAIN/api/admin/devices/deye-19B4E8/rotate-token" \
  -H "X-Admin-Key: $ADMIN_API_KEY"

curl -sS -X POST "https://$DOMAIN/api/admin/devices/deye-19B4E8/disable" \
  -H "X-Admin-Key: $ADMIN_API_KEY"
```

## 9. Ограничения

- Прошивка пока не умеет TLS-канал с проверкой сертификата: сначала
  проверяйте приём через `curl`, потом обновляйте плату.
- Обновление сертификата и бэкап базы настраиваются отдельно.
