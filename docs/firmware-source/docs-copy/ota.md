# OTA: доверие, подпись манифеста, fail-closed

## Модель доверия

- Прошивка принимает OTA-манифест только по HTTPS и только с закреплённым
  SHA-256 CA (пин в сборке `DEYE_OTA_CA_SHA256` или `/certs/ota_ca.sha256`,
  сам CA в `/certs/ota_ca.crt`). Цепочку, hostname и срок сертификата
  проверяет mbedtls при рукопожатии.
- Подпись манифеста проверяется публичным ключом Ed25519 из конфигурации
  (`DEYE_OTA_MANIFEST_PUBKEY_B64` или `/certs/ota_pubkey.txt`) **до** разбора
  JSON. Нет ключа, пина или CA — манифест отклоняется (fail-closed).
- `setInsecure()` в прошивке запрещён (проверяется в CI).
- Редиректы HTTP для OTA/ingest отключены.
- MQTT-команда `ota_update` отключена; web `/api/ota/apply` идёт через
  проверку манифеста, произвольный URL из запроса не принимается.

## Подпись манифеста (detached)

Подписываются точные байты файла `manifest.json`. Подпись публикуется рядом
с манифестом как `manifest.json.sig` (base64, 64 байта) — либо в заголовке
`X-Manifest-Signature`, либо detached-файлом по адресу `<manifest-url>.sig`;
прошивка пробует оба варианта.

Создание подписи (приватный ключ — только вне репозитория, напр. секрет
GitHub Actions `DEYE_OTA_SIGNING_KEY_B64`):

```bash
DEYE_OTA_SIGNING_KEY_B64=... python3 firmware/tools/sign_manifest.py \
  release/manifest.json > release/manifest.json.sig
gh release upload <tag> release/manifest.json.sig --clobber
```

Публичный ключ из пары встраивается в прошивку на этапе сборки
(`-DDEYE_OTA_MANIFEST_PUBKEY_B64=...`). Приватный ключ не коммитится и не
вшивается в прошивку.

## Локальная загрузка /update

Страница `/update` — локальный путь владельца (USB-recovery или локальный
OTA). Она не ходит через подписанный манифест; это осознанный локальный
путь прошивки, а не удалённое OTA.

## Статус

В текущих сборках production-ключ и CA-пин не настроены: удалённое OTA и
HTTPS-ingest будут отклоняться, пока не задан реальный ключ и закреплённый
CA. Тестовые ключи в production не используются.
