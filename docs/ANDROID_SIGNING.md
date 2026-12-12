# Подпись Android APK (Deye Hub)

Зачем: если ключ подписи меняется от сборки к сборке, Android не ставит
обновление поверх старого приложения. Приходится удалять приложение, и вместе
с ним пропадают настройки. Один постоянный ключ решает это.

Ключ лежит только в GitHub Secrets. В репозитории его нет.

## 1. Создать keystore (один раз, на своём компьютере)

```bash
keytool -genkeypair -v \
  -keystore deye-hub-release.jks \
  -alias deyehub \
  -keyalg RSA -keysize 4096 -validity 10000 \
  -storetype JKS
```

`keytool` входит в JDK. Пароли придумай свои и сохрани в надёжном месте: без
них не выпустить обновление.

Проверить, что ключ читается:

```bash
keytool -list -v -keystore deye-hub-release.jks -alias deyehub
```

## 2. Положить ключ в GitHub Secrets

Кодируем файл в base64:

```bash
base64 -w0 deye-hub-release.jks > keystore.b64     # Linux
# macOS: base64 -i deye-hub-release.jks -o keystore.b64
```

Открой `https://github.com/Ponamarenko/deye-hub/settings/secrets/actions` и
добавь четыре секрета:

| Секрет | Значение |
|---|---|
| `ANDROID_KEYSTORE_BASE64` | всё содержимое `keystore.b64` одной строкой |
| `ANDROID_KEYSTORE_PASSWORD` | пароль хранилища |
| `ANDROID_KEY_ALIAS` | `deyehub` |
| `ANDROID_KEY_PASSWORD` | пароль ключа (часто тот же, что у хранилища) |

После этого удали `keystore.b64` с диска. Сам `.jks` храни отдельно, не в
репозитории.

## 3. Что делает CI

`.github/workflows/android-build.yml`:

1. декодирует `ANDROID_KEYSTORE_BASE64` в `$RUNNER_TEMP/keys/release.jks`;
2. передаёт путь в `ANDROID_KEYSTORE_FILE`;
3. `mobile/app/app/build.gradle.kts` читает четыре переменные окружения и
   создаёт `signingConfigs.release`;
4. с секретами собирается `assembleRelease`, без секретов — `assembleDebug`;
5. APK уходит в артефакты запуска (имя `deye-hub-android-<sha>`), размер и
   сертификат печатаются в лог.

`.github/workflows/android-release.yml` при теге `android-v*` дополнительно
публикует APK в GitHub Releases.

`versionCode` = `1000 + номер запуска workflow`, поэтому каждая сборка ставится
поверх предыдущей. `versionName` задаётся в `build.gradle.kts`.

## 4. Проверка, что подпись постоянная

```bash
apksigner verify --print-certs app-release.apk | grep SHA-256
```

Отпечаток должен совпадать у всех сборок.

## Безопасность

- Ключ не коммитится. `.gitignore` не пропускает `*.jks` и `*.keystore`.
- Если ключ утёк, создай новый keystore и новые секреты. Старые установки
  придётся переустановить один раз.
