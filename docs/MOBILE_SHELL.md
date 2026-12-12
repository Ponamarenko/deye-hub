# Мобильная оболочка (Android)

Каталог `mobile/app/` — своя оболочка под телефон. Внутри работает вёрстка карты
ТЕХНіКА, но данные даёт наша плата Deye Hub, а не Home Assistant.

## Что уже есть

- `MainActivity.kt` — один `WebView`. Страница открывается через
  `WebViewAssetLoader` по адресу
  `https://appassets.androidplatform.net/assets/index.html`.
  - Это нужно потому, что `card.js` — ES-модуль (читает `import.meta.url`), а
    WebView не грузит модули с `file://`.
- Мост `DeyeHubNative` (он же `window.DeyeHub`): `window.Native.*` из
  `deye-hub-extras.js` вызывает `call(method, argsJson)`.
  - `connect` — прямое подключение к логеру (SolarMan V5 / Modbus TCP);
  - `hubConfig` / `hubSave` / `hubConnect` — диалог «Deye Hub · плата або
    сервер MQTT»;
  - `linkStatus` / `diagReport` — экран «Зв'язок»;
  - `exportSettings` / `importSettings` — перенос настроек текстом;
  - `setBoardHost` / `setPairBase` — ручной адрес платы и адрес сервера
    для QR v2;
  - `scanQr`, `discover`, `stopDiscovery`, `scanWifi`.
- `assets/index.html` + `app.js` + `style.css` — экран: карта ТЕХНіКА сверху,
  ниже раскрывающийся список «Все поля (как пришли с платы)».
- `assets/card.js` — карта ТЕХНіКА, Alpha 0.8.50, взята из репозитория
  `hrudkaav/deye-lcd-tehnika` без изменений. Лицензия CC BY-NC-SA 4.0,
  текст в `assets/NOTICE-TEXHiKA.txt`. Продавать нельзя.

## Свои добавки (файлы ТЕХНіКА не меняются)

- `assets/deye-hub-extras.js` — отдельный пункт «Deye Hub · плата або сервер
  MQTT» в диалоге подключения, QR-импорт настроек брокера.
- `assets/deye-hub-link.js` — значок источника (локально / хмара) с возрастом
  данных, экран «Зв'язок», экспорт и импорт настроек, запрос адреса при первом
  запуске.

Оба файла вставляет оболочка (`addDocumentStartJavaScript`, запасной путь —
`evaluateJavascript` в `onPageStarted` / `onPageFinished`).

## Выбор источника

Порядок (`beginLink()` в `MainActivity.kt`, правила в `SourceSelector.kt`):

1. Локальная плата по сохранённому адресу, проверка TCP с тайм-аутом 2 с.
2. mDNS: `NsdManager`, служба `_http._tcp.`, имя начинается с `deye-`,
   ожидание 2,5 с (`LocalProbe.kt`).
3. Хмара: MQTT-брокер из настроек.

Явный выбор пользователя (`source_forced` = `local` или `cloud`) идёт выше
автоматического порядка. Последний удачный источник сохраняется в
`source_kind`. Если связи нет, на экран уходят последние значения с пометкой
`stale: true` и `ageSeconds`, а не нули.

Первый запуск: пустые настройки, экран предлагает «Сканувати QR плати» и
«Ввести адресу вручну».

## Хранение настроек

| Файл | Что внутри | Резервная копия |
|---|---|---|
| `shell` (SharedPreferences) | адреса, порты, Device ID, логин, тема, префикс, `pair_base` | да (`backup_rules.xml`, `data_extraction_rules.xml`) |
| `shell_secrets` (EncryptedSharedPreferences) | пароль брокера, токен спаривания | нет: ключ Keystore не переносится |

`allowBackup="true"`: настройки переживают обновление и восстановление. Пароль
после восстановления на другом телефоне надо ввести или спарить заново.

Экспорт: кнопка «Експорт налаштувань» в экране «Зв'язок» даёт JSON-текст без
пароля и токена. Импорт: вставить текст в то же поле и нажать «Імпорт».

## Сеть и TLS

- `res/xml/network_security_config.xml`: cleartext запрещён, исключение —
  `local` и `localhost`.
- HTTP к плате разрешён только для частных адресов (10/8, 172.16/12,
  192.168/16, 169.254/16, 127/8, `.local`) — проверка в `NetworkPolicy.kt`.
  Такой запрос идёт своим сокетом (`BoardHttp.kt`), потому что
  network_security_config не умеет описывать диапазоны адресов.
- HTTPS — через `HttpURLConnection`: проверка имени хоста и цепочки
  сертификатов включена платформой.
- MQTT TLS: `SSLParameters.endpointIdentificationAlgorithm = "HTTPS"`.
  Ошибка показывается причиной: сертификат прострочен, не тот срок, имя не
  совпадает, нет доверенного корня (`NetError.tlsReason`).
- Отключения проверки сертификата нет ни в одном месте.

### Свой MQTT-клиент или библиотека

Сейчас MQTT 3.1.1 реализован в `MainActivity.kt` вручную (CONNECT, SUBSCRIBE,
PINGREQ, разбор PUBLISH).

| | Свой клиент | HiveMQ Client / Eclipse Paho |
|---|---|---|
| Размер APK | уже входит | библиотека + зависимости; точный прирост не измерен, локальной сборки нет |
| Плюсы | нет зависимостей, полный контроль, только нужные пакеты | QoS, повторы, keepalive, реконнект, тесты библиотеки |
| Минусы | нет QoS 1/2 и повторной доставки, всё своё | лишние классы, версия Java/Tink, риск конфликта с minSdk |
| Проверка | unit-тесты разбора кадров не написаны | своя |

Решение: пока оставить свой клиент. Замена — отдельная задача. Условие:
CI собирается, прирост APK меньше 3 МБ; размер печатается шагом «Collect APK»
в `.github/workflows/android-build.yml` (шаг `du -h out/*.apk`).

## QR-код платы

- v2 (без пароля): `{"v":2,"d":"…","h":"…","p":8883,"tls":true,"t":"deye","c":"<код>"}`.
  Приложение меняет код на логин и пароль только на чтение:
  `POST /api/v1/pair`. Описание эндпоинта — `docs/pairing.md`.
- v1 (старый, с паролем) принимается с предупреждением «QR містить пароль
  плати».
- Разбор и проверки — `QrConfig.kt`, тесты — `QrConfigTest.kt`.

## Сборка и релиз

```bash
cd mobile/app
./gradlew assembleDebug
./gradlew testDebugUnitTest
```

- Сборку и тесты делает CI: `.github/workflows/android-build.yml`
  (push в `main`, `feat/**`, `feature/**`, pull request; шаг
  `testDebugUnitTest`).
- Релиз по тегу `android-v*`: `.github/workflows/android-release.yml`.
- Подпись и секреты: `docs/ANDROID_SIGNING.md`. `versionCode` =
  `1000 + номер запуска workflow`; локально без `GITHUB_RUN_NUMBER` — `16`.
- `versionName` 0.12.0.

## Чего ещё нет

- `scanWifi` — заглушка.
- Меню «Експерт», настройки инвертора, поиск логера.
- Тема «3D»: ей нужны файлы `3d-*.webp` из релиза карты, их в приложении нет.
  Тема по умолчанию — `classic`.
- `grid_power`, `battery_power`, `load_power` на AM3 пустые, пока масштабы
  этих регистров не подтверждены. Карта покажет «—».
- Сервер `/api/v1/pair` не реализован, есть только описание.
- Экспорт настроек — текстом. Картинку QR для экспорта приложение не рисует.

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
