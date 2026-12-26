# Подписанные команды и TLS (прошивка 1.3.0)

Документ описывает, как сервер подтверждает право отправить команду инвертору.
Прошивка 1.3.0 проверяет подпись **до** постановки команды в очередь записи.

## 1. Зачем

Команда в `deye/{device_id}/cmd` меняет настройки инвертора. Брокер и сеть
могут быть скомпрометированы; `read_only` спасает не всегда. Поэтому команда
несёт HMAC-SHA256, посчитанный секретом, который есть только у сервера и платы.

## 2. Конфиг платы

Поля на странице `/config`, раздел «MQTT Сервер»:

| поле | ключ в `/config.json` | смысл |
|---|---|---|
| Секрет подписи команд (HMAC) | `link_secret` | строка до 64 символов; пусто — режим без подписи |
| Требовать подписанные команды | `link_require_sig` | `true` и пустой секрет — все команды отклоняются |
| TLS без проверки сертификата | `mqtt_allow_insecure` | `true` — разрешает TLS без CA (только для тестов) |

Секрет хранится в `/config.json` в открытом виде. Это осознанное упрощение:
LittleFS на плате не шифруется. Не используйте один секрет на несколько
устройств.

## 3. Формат команды

```json
{
  "cmd_id": "c7a1b2c3",
  "ts": 1765180900,
  "command": "set_grid_charge",
  "params": {"enable": true},
  "sig": "9f86d081884c7d659a2feaa0c55ad015a3bf4f1b2b0b822cd15d6c15b0f00a08"
}
```

- `ts` — unix-время в секундах, когда сервер подписал команду.
- `sig` — HMAC-SHA256 в hex, 64 символа, строчные или заглавные.
- Поля `command` и `action` равнозначны, как и раньше.

## 4. Канонический текст

Подпись считается не по JSON, а по строке фиксированного вида:

```
v1|<device_id>|<cmd_id>|<ts>|<command>|<key>=<value>&<key>=<value>
```

- Параметры сортируются по имени ключа (порядок в JSON не важен).
- Числа — десятичные, без ведущих нулей; логические — `true` / `false`;
  строки — как есть.
- В параметрах допустимы только плоские значения (число, bool, строка).
  Вложенные объекты и массивы отклоняются: `bad signature`.
- Значения не могут содержать `&`, `=`, `|`.
- Максимум 8 параметров, ключ до 15 символов, значение до 23 символов.

Пример: команда выше даёт

```
v1|deye-1A2B3C|c7a1b2c3|1765180900|set_grid_charge|enable=true
```

## 5. Проверки на плате

Команда выполняется только если все условия верны:

1. Секрет задан. Иначе — `not required` (если подпись не обязательна) или
   `no link secret configured`.
2. Есть поле `sig`. Иначе — `missing signature`.
3. Время синхронизировано по NTP (`time(nullptr) >= 1600000000`). Иначе —
   `clock not set (NTP), signed commands refused`.
4. `|now - ts| <= 300` секунд. Иначе — `timestamp outside window`.
5. `cmd_id` не встречался за последние 10 минут. Иначе — `duplicate cmd_id`.
6. HMAC совпадает. Иначе — `bad signature`; в Serial печатается текст, который
   надо было подписать.

Ответ приходит в `deye/{device_id}/cmd_ack` со `status: "failed"` и причиной
в `error`. Неудачная проверка не ставит команду в очередь записи.

## 6. Подпись на сервере (Python)

```python
import hashlib, hmac, time, json

def build_canonical(device_id, cmd_id, ts, command, params):
    def fmt(v):
        if isinstance(v, bool):
            return "true" if v else "false"
        if isinstance(v, int):
            return str(v)
        if isinstance(v, str) and not any(c in v for c in "&=|"):
            return v
        raise ValueError("parameter is not flat or contains a separator")
    text = "&".join(f"{k}={fmt(params[k])}" for k in sorted(params))
    return f"v1|{device_id}|{cmd_id}|{ts}|{command}|{text}"

def sign(secret: str, device_id: str, cmd_id: str, command: str, params: dict) -> dict:
    ts = int(time.time())
    canonical = build_canonical(device_id, cmd_id, ts, command, params)
    sig = hmac.new(secret.encode(), canonical.encode(), hashlib.sha256).hexdigest()
    return {"cmd_id": cmd_id, "ts": ts, "command": command, "params": params, "sig": sig}
```

`tools/sign_command.py` делает то же из командной строки и печатает готовый JSON.

## 7. TLS

- `mqtt_use_tls = true` и файл `/certs/ca.crt` в LittleFS — проверка цепочки.
  Файл кладётся в `firmware/data/certs/ca.crt` и заливается `pio run -t uploadfs`.
- Нет файла или ошибка чтения — соединение **не** устанавливается, пока не
  включён `mqtt_allow_insecure`. Молчаливого перехода на `setInsecure()` больше нет.
- HTTP-ingest (`ingest_url`) по-прежнему работает без проверки сертификата:
  на плате нет CA-бандла. Это известное ограничение, см. `docs/mqtt-and-server-api.md`.

## 8. Тесты

Чистая логика (`src/link/*.h`) собирается и проверяется на ПК:

```bash
firmware/test/host/run.sh          # g++ по умолчанию, CXX=... чтобы выбрать другой
```

Покрыто: SHA-256 (3 вектора), HMAC-SHA256 (RFC 4231), hex-разбор, сортировка
параметров, отказ при переполнении, режимы без секрета, окно времени, повтор
`cmd_id`, подделанный текст.

**Не проверено на живой плате и на живом брокере.**
