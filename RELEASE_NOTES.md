## Firmware v1.7.5-firmware

### Что внедрено
- **Полная база регистров из TEHNIKA Passport** (`SUN-12K-SG02LP1-EU-AM3`, profile `p1-1`, `register-map.csv`, 321 адрес): `RegisterMap` расширена с 67 до 322 read-only записей (все адреса паспорта, включая неизвестные как `unknown_*`).
- **Полный скан регистров под выбранный инвертор/профиль**: `RegisterScanner` расширен до 381 записи (curated + passport + LP3). Авто-скан в `/api/live` выбирает модель по активному профилю: `p1*/single_phase -> lp1`, `p3*/three_phase/sg04lp3/sg05lp3 -> lp3`, `auto/unknown -> all` (полная база). `0x0050` (write-only deep sleep) по-прежнему пропускается.
- **API для приложения/отладки**: `/api/live` отдаёт `telemetry`, `fields`, `registers` (результаты скана), `registers_total/scanned/age_ms`, `profile`, `age_ms/stale`. CORS `Access-Control-Allow-Origin: *` для локального WebView приложения.
- **Портал (v1.7.4)**: вкладка «Система · API отладка» — просмотр сырого JSON любого endpoint (`/api/live`, `/status` и т.д.).
- **Стабильность опроса (v1.7.3)**: RetryPolicy (1000 ms cooldown + 1 retry), drain после reconnect, ScanGate (опрос паузится на время register scan), диагностика транспорта в `/api/system`, poll default 15s, `cycle_limit_sec`.
- **Read-only**: никаких Modbus write в инвертор. Без изменений partition/flash mode.

### Как работает
- Основной цикл читает telemetry-блоки инвертора через Solarman V5 (TCP 8899) / Modbus, кэширует результат и отдаёт в `/api/live` (`telemetry` + нормализованные `fields`).
- Фоновый register scan запускается автоматически из `/api/live`, когда есть транспорт, scan не выполняется и кэш старше 30 минут; сканирует адреса из полной базы, уважая фильтр модели и пропуская write-only `0x0050`. Результаты публикуются в `registers`.
- Приложение ТЕХНІКА читает `GET /api/live` (нативный HTTP в Android WebView, fallback fetch), нормализует IP/порт, опрашивает периодически и показывает диагностику; все новые/найденные регистры доступны в `registers`.

### Сборка
- PlatformIO env: `esp32-s3-supermini` (ESP32-S3, 4MB flash, Arduino ESP32 2.0.17).
- Build: SUCCESS. Аппаратно не проверялось (прошивает владелец).

### Миграция/заметки
- Новые записи RegisterMap read-only; для части passport-полей scale/type эвристические — raw/scaled/calculated в scan видны для проверки на реальном железе.
- Перед полевым использованием проверить: корректность выбранного профиля, завершение scan, значения ключевых регистров.
