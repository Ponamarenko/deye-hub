# Мобильная оболочка (Android)

Каталог `mobile/app/` — своя оболочка под телефон. Внутри работает вёрстка карты
ТЕХНіКА, но данные даёт наша плата Deye Hub, а не Home Assistant.

## Что уже есть

- `MainActivity.kt` — один `WebView`. Страница открывается через
  `WebViewAssetLoader` по адресу
  `https://appassets.androidplatform.net/assets/index.html`.
  - Это нужно потому, что `card.js` — ES-модуль (читает `import.meta.url`), а
    WebView не грузит модули с `file://`.
- Мост `Shell` (`window.Shell`):
  - `getBaseUrl()` — адрес платы, по умолчанию `http://192.168.25.136`;
  - `setBaseUrl(value)` — сохраняет адрес в `SharedPreferences`;
  - `httpGet(path)` — один GET-запрос, возвращает тело или `{"error": "..."}`.
- `assets/index.html` + `app.js` + `style.css` — экран: карта ТЕХНіКА сверху,
  ниже раскрывающийся список «Все поля (как пришли с платы)».
- `assets/card.js` — карта ТЕХНіКА, Alpha 0.8.50, взята из репозитория
  `hrudkaav/deye-lcd-tehnika` без изменений. Лицензия CC BY-NC-SA 4.0,
  текст в `assets/NOTICE-TEXHiKA.txt`. Продавать нельзя.
- Опрос `GET /api/live` каждые 5 секунд.

## Как карта получает данные

Карта ждёт Home Assistant: `hass.states[entity_id]` и `config`, где каждое
поле связано с `entity_id`. `app.js` строит и то и другое из одного ответа
`/api/live` → `fields`:

| Поле карты | Поле платы | Единица |
|---|---|---|
| `pv_power` | `pv_power` | Вт |
| `pv_1_power` / `pv_1_voltage` / `pv_1_current` | `pv1_power` / `pv1_voltage` / `pv1_current` | Вт / В / А |
| `pv_2_*`, `pv_3_*` | `pv2_*`, `pv3_*` | |
| `pv_energy_today`, `pv_energy_total` | те же | кВт·ч |
| `grid_power`, `grid_voltage`, `grid_current` | те же | Вт / В / А |
| `grid_energy_today` | `grid_energy_today` | кВт·ч |
| `grid_connected` | `grid_connected` | да/нет |
| `battery_power`, `battery_soc`, `battery_voltage`, `battery_current`, `battery_temperature` | те же | Вт / % / В / А / °C |
| `load_power`, `load_voltage`, `load_current`, `load_energy_today` | те же | |
| `generator_*` | те же | |
| `inverter_status` | `inverter_status` | текст |

Сущности получают имена `sensor.deye_<поле>` и
`binary_sensor.deye_grid_connected`. Каждый опрос создаёт новый объект
состояний: карта замечает изменение по новой ссылке.

Карта рисуется в ширине 780 px и уменьшается под экран телефона
(`fitCard()` в `app.js`). Проверено в Chrome: при ширине 520 px карта видна
полностью; на телефоне масштаб будет меньше.

## История за 24 часа

- Блок «История за 24 часа» внизу экрана: `canvas`, жёлтая линия — солнце (Вт),
  голубая — заряд батареи (%).
- Данные — `GET /api/history?points=240` (прошивка 1.4.9).
- Формат: `{"step_s": 60, "count": 240, "points": [[ts, pv, load, grid, battery, soc], ...]}`.
  `ts` — секунды unix (0, если NTP ещё не синхронизировался). Нет данных — `null`.
- Плата держит 1440 точек по минуте в RAM. После перезагрузки история пустая.
- Запрос уходит только при раскрытии блока и при изменении размера окна.

## Сборка

```bash
cd mobile/app
./gradlew assembleDebug
```

APK: `mobile/app/app/build/outputs/apk/debug/app-debug.apk`. Полный конспект
приложения: `mobile/app/CONSPECT.md`.

- Проверено: `assembleDebug` проходит на JDK 21, Android SDK (platform 34,
  build-tools 34.0.0), Gradle 8.11.1. Размер debug APK — 2 015 071 байт.
- Проверено в headless Chrome (подставной ответ платы): карта загружается,
  показывает PV 1.87 кВт и заряд 86 %, поля без данных рисует как «—».
- Не проверено: запуск на телефоне, связь с платой 192.168.25.136.

## Чего ещё нет

- Меню «Експерт», настройки инвертора, поиск логгера.
- Тема «3D»: ей нужны файлы `3d-*.webp` из релиза карты, их в приложении нет.
  Тема по умолчанию — `classic`.
- `grid_power`, `battery_power`, `load_power` на AM3 пустые, пока масштабы
  этих регистров не подтверждены. Карта покажет «—».
