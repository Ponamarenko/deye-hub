# Deye Hub

Автономная система мониторинга и управления гибридными инверторами **Deye** (1-фазные серии `SUN-*K-SG0*LP1`, с возможностью расширения на 3-фазные) для дома и семьи.

```text
[Deye 1-Phase] ──(BLE WiBLE / Wi-Fi Solarman V5 :8899 / RS-485)──▶ [ESP32-S3 Mini]
                                                                          │
                                                                 MQTT over TLS (JSON)
                                                                          │
                                                                          ▼
[Мобильное приложение (Flutter)] ◀──(REST API + WebSocket)──▶ [Сервер: Mosquitto + FastAPI + TimescaleDB]
```

## Ключевые особенности

- **Три транспорта к инвертору в одной прошивке** (выбор в настройках без перепрошивки):
  1. **BLE (WiBLE)** — беспроводное чтение и управление новыми логгерами Deye (`DYDA_WiBLE_*` / `AP_*`), у которых закрыты порты `8899`/`502`.
  2. **Wi-Fi (Solarman V5, TCP `8899`)** — беспроводная работа со старыми логгерами (LSW-3 и аналоги).
  3. **RS-485 (Modbus RTU)** — проводное подключение через UART-трансивер как надёжный резерв.
- **Унифицированные настройки опроса:** единый выбор транспорта (`ble` / `wifi_solarman` / `rs485`), единый интервал опроса (`poll_interval_sec`, от 5 до 300 с) и отдельная опция удержания BLE-сессии (`ble_keep_connected`).
- **Полный мониторинг и управление:** телеметрия PV/батареи/сети/нагрузки/BMS, графики за день/месяц/год, изменение токов заряда/разряда, режимов работы, `Grid Charge` и 6 слотов `Time of Use` с подтверждением применения (`cmd_ack`).
- **Простота для семьи:** настройка через Captive Portal / BLE, удалённое OTA-обновление по HTTPS, ролевой доступ (`owner` / `viewer`) в приложении и веб-флешер на `esptool-js`.

## Структура проекта (план)

```text
deye-hub/
├── docs/              # Конспект: архитектура, железо, протоколы, регистры, API
├── firmware/          # Прошивка ESP32-S3 Mini (PlatformIO + Arduino-ESP32 + NimBLE)
├── server/            # Сервер (Docker Compose: Mosquitto + FastAPI + TimescaleDB)
├── mobile/            # Мобильное приложение (Flutter)
└── flasher/           # Веб-флешер для браузера (esptool-js, совместим с GitHub Pages)
```

## Документация (конспект)

1. [Архитектура системы](docs/architecture.md)
2. [Железо и особенности ESP32-S3 Mini](docs/hardware-s3-mini.md)
3. [Протоколы (BLE WiBLE / Solarman V5 / Modbus RTU) и карта регистров Deye](docs/deye-protocol-and-registers.md)
4. [MQTT-протокол и API сервера](docs/mqtt-and-server-api.md)

## Дорожная карта

- [x] Проектирование архитектуры, транспортов и API-контрактов
- [ ] **Этап 1 — Прошивка (`firmware/`):** скелет PlatformIO под ESP32-S3 Mini, `BleWibleTransport`, `SolarmanV5Transport`, `Rs485Transport`, драйвер 1-ф Deye, Web-настройки, MQTT
- [ ] **Этап 2 — Сервер (`server/`):** `docker-compose.yml`, Mosquitto, FastAPI + TimescaleDB (приём телеметрии, команды, JWT, WebSocket)
- [ ] **Этап 3 — Мобильное приложение (`mobile/`):** живой экран перетоков энергии, графики, управление TOU и правами семьи
- [ ] **Этап 4 — Веб-флешер (`flasher/`):** страница прошивки ESP32-S3 Mini из браузера + OTA с сервера
