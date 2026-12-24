# Мобильная оболочка «Т-Серис HTTP» (Android, ESP32 HTTP, тестовая подпись)

Каталог `mobile/app/` — оболочка `ua.deyehub.shell` с картой ТЕХНіКА внутри (база ассетов: Т-Сервіс 5.0, `Т-Сервіс.5.0.ver.5.0.build.98.apk`).
Источник данных один: **ESP32 deye-hub по HTTP** (`/api/live`, `/status`),
адрес, порт, логин и пароль вводит владелец. MQTT, HUB, Tailscale,
QR-спаривание, Modbus/V5-подключение и пункт «Зібрати паспорт» из сборки удалены.

## Устройство

- `MainActivity.kt` — один `WebView`, ассеты отдаются через
  `WebViewAssetLoader` по `https://appassets.androidplatform.net/assets/index.html`
  (нужно для ES-модулей `card.js`).
- Мост `DeyeHubNative` / `window.DeyeHub`: `window.Native.*` в
  `deye-hub-extras.js` вызывает `call(method, argsJson)`.
  Основные методы: `hubConfig`, `hubSave`, `hubConnect`, `refresh`,
  `resumeMonitoring`, `pauseMonitoring`, `disconnect`, `linkStatus`,
  `diagReport`, `exportSettings`, `importSettings`.
- `BoardHttp.kt` — HTTP GET с заголовком `Authorization: Basic <base64(user:pass)>`
  (собственный Base64, совместимый с minSdk 24 и JVM-тестами). Разрешает
  явный адрес IP:порт, введённый пользователем (включая внешний проброс),
  сообщает `HTTP 401` как ошибку аутентификации.
- `SettingsCodec.kt` — экспорт/импорт настроек текстом без пароля.
- `SecretStore.kt` — пароль в `EncryptedSharedPreferences` (не в бэкапе).
- `LinkState.kt` — состояние канала, возврат последних значений с `stale: true`
  при потере связи (не нули).

## Интеграция с интерфейсом ТЕХНіКА

Файлы ТЕХНіКА в `assets/` не меняются. Два наших файла внедряются через
`addDocumentStartJavaScript` (запасной путь — `evaluateJavascript`):

- `assets/deye-hub-extras.js` — полный мост `window.Native` для движка 5.0, кнопки «ESP32 HTTP»
  на главном экране и в диалоге подключения, диалог с полями
  **IP / Port / Login / Password**.
- `assets/deye-hub-link.js` — бейдж источника, экран «Зв'язок» со звітом,
  экспорт/импорт настроек и подсказка при первом запуске.

Телеметрия из `/api/live` (`fields` + `telemetry`) и `/status` преобразуется в формат
`onReady` + `onTelemetry` + `onConnectionStatus` движка 5.0: `connection`,
`attempt`, `at`, `profile`, `values` (`pv`, `grid`, `load`, `battery`, `soc`,
`gridConnected` 0/1, `stateCode`, `gridVoltage`, `batteryVoltage`, энергия и т.д.).
Опрос каждые 5 с.

## Хранение настроек

| Файл | Что внутри | Резервная копия |
|---|---|---|
| `shell` (SharedPreferences) | `board_host`, `board_port`, `board_user`, `board_device`, `source_kind` | да |
| `shell_secrets` (EncryptedSharedPreferences) | `board_pass` | нет |

## Проверки

- `ANDROID_HOME=/root/Android ./gradlew testDebugUnitTest assembleDebug`
- `node --check mobile/app/app/src/main/assets/deye-hub-*.js`
- Локальный HTTP-сервер с `/api/live` и `/status` для проверки Basic Auth
  и разбора JSON.

Ассеты и вёрстка ТЕХНіКА — CC BY-NC-SA 4.0, файл `assets/NOTICE.txt`
сохраняется. Запись в инвертор из приложения не выполняется.
