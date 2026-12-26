# Контракт MQTT и API сервера

## 1. MQTT-топики (ESP32 ↔ Mosquitto)

Префикс устройства: `deye/{device_id}/...` (каждый ESP32 авторизуется своим логином/паролем и имеет ACL только на свой `device_id`).

### `deye/{device_id}/status` (Retained, LWT)
- Онлайн при подключении: `{"online": true, "fw": "0.1.0", "transport": "ble", "poll_sec": 30, "ip": "192.168.1.55", "rssi": -61}`
- Last Will при обрыве: `{"online": false}`

### `deye/{device_id}/telemetry` (QoS 0/1)
Публикуется раз в `poll_interval_sec`:
```json
{
  "ts": 1733310000,
  "inverter_sn": "2301234567",
  "state": "normal",
  "alarm": "OK",
  "fault": "OK",
  "pv": {
    "pv1_w": 1850, "pv1_v": 342.1, "pv1_a": 5.4,
    "pv2_w": 1420, "pv2_v": 338.5, "pv2_a": 4.2,
    "today_kwh": 14.8, "total_kwh": 4512.3
  },
  "battery": {
    "soc": 78, "voltage_v": 53.24, "current_a": -24.5, "power_w": -1304,
    "temp_c": 26.4, "today_charge_kwh": 6.2, "today_discharge_kwh": 3.1
  },
  "grid": {
    "voltage_v": 231.4, "freq_hz": 50.01, "power_w": 120, "ct_power_w": 115,
    "relay": true, "today_import_kwh": 2.4, "today_export_kwh": 0.1
  },
  "load": {
    "power_w": 1840, "inverter_w": 1720, "today_kwh": 11.2
  },
  "temp": { "dc_c": 38.2, "ac_c": 36.5 }
}
```

### `deye/{device_id}/settings` (Retained)
Текущие прочитанные настройки инвертора (обновляются раз в 60 с и после каждой команды):
```json
{
  "work_mode": "zero_export_to_ct",
  "energy_pattern": "load_first",
  "grid_charge": true,
  "generator_charge": false,
  "max_charge_a": 60,
  "max_discharge_a": 80,
  "grid_charge_a": 40,
  "shutdown_soc": 15,
  "restart_soc": 25,
  "time_of_use": true,
  "tou": [
    {"slot": 1, "time": "00:00", "soc": 90, "power_w": 3000, "grid_charge": true},
    {"slot": 2, "time": "07:00", "soc": 20, "power_w": 3000, "grid_charge": false}
  ]
}
```

### `deye/{device_id}/cmd` (Сервер → ESP32, QoS 1)
Команды управления инвертором или настройками самого ESP32:
```json
{
  "cmd_id": "c7a1b2c3",
  "action": "set_control",
  "params": {
    "grid_charge": true,
    "grid_charge_a": 50
  }
}
```
Поддерживаемые `action`:
- `set_control` — изменение настроек инвертора (токи, режимы, SOC, `tou` слоты)
- `set_device_config` — изменение настроек сборщика (`transport_mode`, `poll_interval_sec`, `ble_keep_connected`)
- `ota_update` — команда обновиться с URL сервера
- `reboot` — перезагрузка ESP32

### `deye/{device_id}/cmd_ack` (ESP32 → Сервер, QoS 1)
```json
{
  "cmd_id": "c7a1b2c3",
  "status": "applied",
  "error": null
}
```

---

## 2. REST + WebSocket API сервера (Сервер ↔ Приложение)

### Авторизация и доступ
- `POST /api/auth/login` / `POST /api/auth/refresh` — JWT-токены.
- `GET /api/stations` — список доступных пользователю инверторов («Мой дом», «Дача», «Родители») с ролью (`owner` | `viewer`) и последним состоянием.
- `POST /api/stations/claim` — привязка нового ESP32 по коду/токену.
- `POST /api/stations/{id}/members` — выдача доступа родственникам (`viewer` или `controller`).

### Данные и графики
- `WS /api/ws/stations/{id}` — поток живой телеметрии (обновление сразу при приходе MQTT-пакета).
- `GET /api/stations/{id}/history?from=...&to=...&bucket=5m|1h|1d` — агрегированные ряды из TimescaleDB для графиков.

### Управление
- `POST /api/stations/{id}/commands` — отправка команды (проверка прав `owner`/`controller`, создание записи в БД со статусом `pending`, публикация в MQTT, возврат `cmd_id`).
- `GET /api/stations/{id}/commands/{cmd_id}` — статус выполнения (`pending` | `applied` | `failed`) + пуш статуса через WebSocket.

---

## 3. HTTP-приём данных (ESP32 → Сервер), прошивка 1.1.0+

Альтернатива MQTT для сетей, где MQTT-брокер недоступен, но есть HTTP.
URL задаётся на странице `/config` (`ingest_url`), токен — `ingest_token`.

### Запрос

```
POST {ingest_url}
Content-Type: application/json
Authorization: Bearer {ingest_token}      (если токен задан)
X-Device-Id: {device_id}
```

### Конверт (общий для realtime и агрегатов)

```json
{
  "device_id": "deye-1A2B3C",
  "fw": "1.1.0",
  "boot_id": "9F3C21A7",
  "seq": 128,
  "ts": 1765180800,
  "ts_quality": "ntp",
  "kind": "telemetry",
  "uptime_ms": 734512,
  "telemetry": { "...": "снимок из MQTT-топика telemetry" }
}
```

- `boot_id` — случайный идентификатор загрузки, меняется после ребута.
- `seq` — монотонно растёт в пределах загрузки; `(boot_id, seq)` — ключ дедупликации.
- `ts_quality`: `ntp` — время синхронизировано; `uptime` — NTP ещё нет, `ts` = секунды с запуска.
- `kind`: `telemetry` (снимок, раз в цикл опроса) или `aggregate` (5-минутный агрегат).

### Агрегаты

```json
{
  "device_id": "deye-1A2B3C",
  "fw": "1.1.0",
  "boot_id": "9F3C21A7",
  "seq": 129,
  "ts": 1765180812,
  "ts_quality": "ntp",
  "kind": "aggregate",
  "uptime_ms": 746700,
  "aggregate": {
    "bucket": 1765180800,
    "bucket_sec": 300,
    "samples": 58,
    "pv_w": 2410,
    "load_w": 860,
    "grid_w": -320,
    "battery_w": 1220,
    "soc": 87
  }
}
```

- Агрегаты копятся в файле `/ingest.spool` (864 записи = 72 часа при шаге 5 минут).
- Пока спул не пуст, он выгружается в первую очередь; снимки realtime при этом
  могут пропускаться — история важнее.
- Ответ сервера: любой `2xx`. Иначе запись остаётся в спуле до следующей попытки.
- HTTPS работает без проверки сертификата (на плате нет CA-бандла) — это известное
  ограничение; для публичного сервера лучше HTTP внутри VPN/локальной сети.

---

## 4. Управление: команды, безопасность, подтверждения (прошивка 1.2.0+)

### Топик команды

`deye/{device_id}/cmd` (QoS 1). Принимаются оба имени поля: `command` и `action`.

```json
{"cmd_id":"c7a1b2c3","command":"set_max_charge_current","params":{"amps":60}}
```

Реализованные команды:

| command | params | регистр |
|---|---|---|
| `set_work_mode` | `mode` 0..2 | `0x00F4` |
| `set_grid_charge` | `enable` bool | `0x00E8` |
| `set_max_charge_current` | `amps` 0..240 | `0x00D2` |
| `set_max_discharge_current` | `amps` 0..240 | `0x00D3` |
| `set_grid_charge_current` | `amps` 0..240 | `0x00E6` |
| `write_register` | `addr`, `value` | только из белого списка |
| `read_settings` | — | чтение настроек (без записи) |
| `ping` | — | ответ `pong` в `status` |

### Белый список записи

Записывать можно только эти регистры (значение проверяется по диапазону):
`0x00CE` 0..1000 · `0x00D2/0x00D3/0x00E6` 0..240 · `0x00D9/0x00DA/0x00DB/0x00E5` 0..100 ·
`0x00E7/0x00E8/0x00F3` 0..1 · `0x00F4` 0..2 · `0x00F5` 0..30000 · `0x00F8` 0..1 ·
`0x0118` 0..1 · `0x0125` 0..30000.
Всё остальное отклоняется до отправки в инвертор.

### Ограничения и защита

- `read_only` в конфиге и «локальная блокировка» (`local_lock`) запрещают запись целиком;
  проверка идёт и в MQTT-командах, и в транспорте, и в веб-API.
- Пауза между записями ≥ 400 мс, не более 20 записей в минуту (защита flash инвертора).
- Дедупликация по `cmd_id`: повторный `cmd_id` в течение 60 с отклоняется.
- Запись выполняется отдельной задачей (`InverterWriter`), а не в цикле опроса; сеть
  не ждёт Modbus, а получает ack, когда запись реально завершилась.
- Каждая запись подтверждается чтением регистра (read-back), результат — в журнале.

### Подтверждение

`deye/{device_id}/cmd_ack`:

```json
{"cmd_id":"c7a1b2c3","status":"applied","addr":210,"value":60,"ts":1765180900}
```

`status`: `applied` | `failed`; при ошибке есть `error` (`read_only enabled`,
`local lock enabled`, `duplicate cmd_id`, `value 300 out of range 0..240 for 0x00D2`,
`write rate limit`, `Transport busy`, …).

### Локальные HTTP-эндпоинты (Basic Auth)

- `POST /api/write?addr=0x00D2&value=60` — ставит запись в очередь, отвечает `202`;
  результат смотрите в журнале. Значения всё равно проходят белый список.
- `GET /api/writes` — последние 16 записей (ts, addr, value, ok, error).
- `POST /api/rotate_token` — генерирует новый `ingest_token` и сохраняет в конфиг;
  не забудьте обновить токен на сервере.

---

## 5. Прямой режим без сервера (MQTTS 8883)

Прошивка уже умеет работать напрямую с облачным брокером (EMQX Cloud, HiveMQ,
Mosquitto с TLS) без FastAPI/TimescaleDB:

- В `POST /api/config` (или в Portal → «Серверы / Облако») задайте `mqtt_server`,
  `mqtt_port=8883`, `mqtt_use_tls=true`, `mqtt_client_id`, логин и пароль.
- Положите CA брокера в `/certs/ca.crt` через форму Cloud (файл читается
  `NetworkManager::loadCACert()`). Без CA и без `mqtt_allow_insecure=true`
  прошивка сознательно не подключается.
- Топики и JSON остаются теми же: `deye/{device_id}/status` (LWT),
  `deye/{device_id}/telemetry`, `deye/{device_id}/settings`,
  `deye/{device_id}/cmd`, `deye/{device_id}/cmd_ack`.
- Сервер не обязателен: приложение может подписаться на `deye/{id}/telemetry`
  и публиковать команды в `deye/{id}/cmd`. `cmd` проходит через
  `read_only`/`local_lock`/`WriteGuard`, поэтому без снятия блокировок и
  подтверждённой карты записи команды отклоняются.

Со стороны Flutter сейчас используется REST/WebSocket; прямого MQTT-клиента
нет. Для прямого режима нужно добавить `mqtt_client` в `mobile/pubspec.yaml`,
хранить адрес/логин брокера в Hive и подписываться на `deye/{id}/telemetry`
вместо `WS /api/ws/stations/{id}`. Это изменение мобильного приложения,
прошивку оно не затрагивает.
