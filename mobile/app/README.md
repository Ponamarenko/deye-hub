# Deye Hub — приложение (Android)

Своя оболочка под телефон. Внутри работает карта ТЕХНіКА, данные даёт наша
плата Deye Hub по Wi-Fi. Home Assistant не нужен.

## Сборка

```bash
cd mobile/app
./gradlew assembleDebug
```

APK: `mobile/app/app/build/outputs/apk/debug/app-debug.apk`.

Нужны JDK 17+ (проверено на 21) и Android SDK с platform 34 и build-tools 34.0.0.
Gradle 8.11.1 ставится wrapper-ом сам.

## Запуск

1. Установите APK на телефон.
2. Телефон и плата должны быть в одной сети Wi-Fi.
3. Откройте приложение, нажмите ⚙ и впишите адрес платы (по умолчанию
   `http://192.168.25.136`).

## Документы

- `CONSPECT.md` — полный конспект: устройство, данные, ограничения, история.
- `../../docs/MOBILE_SHELL.md` — короткое описание для проекта.
- `app/src/main/assets/NOTICE-TEXHiKA.txt` — лицензия карты ТЕХНіКА.
