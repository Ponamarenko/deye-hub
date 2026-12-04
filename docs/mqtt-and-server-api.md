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
