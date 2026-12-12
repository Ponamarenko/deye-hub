# Deye Hub firmware v1.4.35

- Исправлено ложное состояние транспорта: успешное TCP-соединение больше не считается подтверждением исправного обмена с логгером.
- После исчерпания read-only попыток Solarman V5 и предусмотренного raw Modbus fallback неответившая TCP-сессия закрывается; следующий цикл выполняет новое подключение вместо повторного использования зависшей сессии.
- В `/status` состояние `transport_connected` теперь отражает фактическое состояние транспорта после цикла опроса, а не безусловно выставляется в true.
- Формат кадров и карту регистров не меняли. Никаких новых команд записи не добавлено; read_only и WriteGuard сохранены.
- Это исправление диагностики и восстановления соединения, а не подтверждённое решение причины отсутствия ответа от LSW5. Требуется повторный диагностический пакет после установки.
- Целевая платформа сборки: ESP32-S3 SuperMini; релизная сборка и host-проверки выполняются GitHub Actions. Физическая проверка на ESP32-S3, LSW5 и инверторе не выполнялась.

---

# Unreleased — memory and footprint optimization

- Added a CI size report comparing main baseline, debug candidate and lean candidate, including PlatformIO RAM/Flash, ELF sections, top symbols and ESP32-S3 sdkconfig macros.
- Added /status memory metrics and Serial memory milestones. Debug-only PSRAM probe allocates and immediately frees test buffers; no production buffer is moved to PSRAM.
- Added lean release environment without NimBLE or unused NeoPixel dependency; BLE and RS-485 implementations are compile-time optional while existing debug defaults preserve both transports.
- Serialized HTTPS ingest/OTA with MQTT TLS, gated by a 48 KB largest-free-block admission policy. MQTT reconnect remains handled by NetworkManager.
- Streamed /api/live and /api/settings JSON in chunks to avoid a second combined response String; host regression tests assert byte-identical JSON bodies.
- InverterWriter is created only when writes are enabled; read-only settings queue requests are handled by the existing poller while the writer is absent. WriteGuard and read_only remain unchanged.
- Targeted getters replace full Config copies in selected hot paths. Remaining copies used for complete configuration updates are intentionally retained.
- No task stack sizes, partitions, flash mode/frequency, OTA layout or inverter write permissions changed. Release publication is not part of this PR. Physical hardware validation remains pending.

---

# Deye Hub firmware v1.4.31

- Исправлена совместимость TCP/8899 с LSW5 firmware 5406: транспорт принимает стандартный Solarman V5 и корректные CRC-кадры Modbus RTU без V5-оболочки.
- При неизвестном формате сначала выполняется короткая попытка V5, затем в пределах общего тайм-аута — read-only запрос raw Modbus; после первого корректного ответа формат запоминается.
- Парсер V5 допускает расхождение объявленной длины на ±1 байт, встречающееся в некоторых версиях LSW5, не поглощая начало следующего TCP-кадра.
- Автопоиск кандидатов по-прежнему требует отдельной V5/Modbus-проверки и совпадения SN; raw fallback применяется только к уже настроенному IP.
- Запись в инвертор не расширялась; read_only и WriteGuard сохранены. ESP32-H2/Zigbee, таблица разделов, OTA и параметры flash не менялись.
- Добавлены host-тесты CRC Modbus и проверки длины/контрольной суммы V5. Физическая проверка не выполнялась.

---

# Deye Hub firmware v1.4.30

- Автоматический поиск логгера запускается после трёх последовательных неудачных циклов чтения Solarman V5/Modbus, даже если TCP-соединение остаётся открытым.
- Успешный цикл телеметрии сбрасывает счётчик последовательных ошибок.
- Используется существующий ограниченный rescan TCP/8899: сохранённый IP и соседние адреса проверяются первыми, затем остальная локальная /24; размер пачки адаптируется в пределах 4–6 с уменьшением при нехватке сокетов.
- Кандидат не принимается только по открытому порту: требуется V5/Modbus-проверка и совпадение SN логгера. IP меняется только после подтверждения.
- Изменения касаются только основного ESP32-S3. ESP32-H2/Zigbee не затрагивается.
- Сохранены read_only, WriteGuard и запрет записи в инвертор. Разделы, OTA и параметры flash не менялись.
- Сборка и host-тесты должны пройти в GitHub Actions. Физическая проверка не выполнялась.

---

Deye Hub firmware v1.4.29 (security/partition maintenance)

- Fixed the /api/system partition iterator lifetime: preserve the original esp_partition_find() handle and release it with esp_partition_iterator_release() after enumeration.
- Clarified Security wording: the combined button is now “Снять read_only / local_lock”; it does not promise inverter write access.
- Added a visible notice that ordinary Portal saves carrying full_config intentionally set read_only=true again. The user can remove read_only again from Security after saving, if desired.
- Preserved the full_config re-lock policy, local_lock semantics, AM3 candidate profile gate, WriteGuard, whitelist, ranges, and readback. No Modbus write path or inverter register map changed.
- Added source-level regression checks for iterator release, full_config behavior, and Security wording. These checks cannot replace repeated GET /api/system heap measurements on the physical ESP32-S3.
- Physical ESP32-S3, LSW5, and SUN-12K-SG02LP1-EU-AM3 validation remains pending. No release is published by this change.

---

Deye Hub firmware v1.4.28

- Опубликованный релиз: https://github.com/Ponamarenko/deye-hub/releases/tag/v1.4.28-firmware (assets: `firmware.bin`, `SHA256SUMS.txt`).

Полностью удалены iframe OTA и Cloud: формы и действия выполняются в едином тёмном Portal. OTA использует прежний POST /ota multipart field firmware, штатную проверку размера, запись в неактивный слот и /ota/status + /ota/switch; прямой GET /ota перенаправляет на #firmware. Cloud использует нативную форму Portal, безопасный /api/cloud/config без пароля, существующий POST /cloud/save и QR по явному нажатию после MQTT Connected. GET /cloud перенаправляет на #cloud.

В «Безопасности» отображаются отдельно read_only, local_lock и блокировка профиля. Добавлен авторизованный POST /api/security/unlock с целевым снятием read_only/local_lock; после сохранения выполняется перезагрузка, чтобы обновить runtime-флаг транспорта. Это не включает запись на неподтверждённом профиле sg02lp1_am3: профиль, WriteGuard, whitelist, диапазоны и readback остаются независимыми блокировками. Modbus write-пути не менялись.

Добавлен раздел «Плата»: модель/ревизия ESP32, CPU, flash, heap/PSRAM, LittleFS, OTA-разделы и полный список flash partitions. SD и SPIFFS явно отмечены как неиспользуемые/не смонтированные. Локальные часы показываются на основе времени браузера; RTC на плате не добавлялся.

Ответы captive setup, /finish, /reboot, /save, OTA result и 404 приведены к тёмному стилю Portal. Сохранены Basic Auth, Cache-Control no-store для системных конфигураций, OTA rollback и read-only защита. Физическая проверка на ESP32-S3, LSW5 и SUN-12K-SG02LP1-EU-AM3 не выполнялась.

---

Deye Hub firmware v1.4.27

Разделы «Прошивка» и «Облако» открываются внутри современного Portal без перенаправления браузера на отдельные страницы. В разделе прошивки встроена штатная OTA-форма с сохранением проверки размера образа, записи в неактивный слот и ручного переключения OTA-разделов. Настройки EMQX Cloud отображаются внутри пункта «Облако» боковой навигации. Прямые URL /ota и /cloud сохранены для совместимости.

Изменения Portal проверяются CI (синтаксис JavaScript и сборка ESP32-S3). Физическая проверка на ESP32-S3, LSW5 и инверторе не выполнялась. Автопоиск LSW5 и расхождение SN 3576343262/3576343263 не исправлены в этой версии и остаются отдельной задачей.

---

Deye Hub firmware v1.4.26

Обновлена навигация Portal: на мобильных устройствах добавлено выдвижное боковое меню («сэндвич») с затемнением фона, закрытием по нажатию вне меню, выбору раздела и Escape. На широких экранах сохраняется постоянная боковая навигация. Нижняя мобильная панель убрана.

Настройки разделены на самостоятельные пункты бокового меню: Wi‑Fi, инвертор, транспорт, серверы и параметры опроса. Cloud/EMQX остаётся отдельным пунктом внутри навигации Portal. Старый адрес /config перенаправляется на современный Portal; отдельный дублирующий интерфейс настроек не используется.

Сборка ESP32-S3 и автоматические проверки выполняются GitHub Actions. Физическая проверка на ESP32-S3 и инверторе не выполнялась.

---

Deye Hub firmware v1.4.25

Конфигурация устройства полностью перенесена в раздел «Настройки» современного Portal: Wi‑Fi, модель инвертора, транспорт, IP/SN логгера, параметры RS485/BLE, опрос, HTTP ingest и сетевые параметры. Ссылка /config перенаправляет в Portal, старые дублирующие LAN-шаблоны и обработчики удалены. Минимальная captive Wi‑Fi страница сохранена только для первичного подключения после сброса.

Добавлен авторизованный /api/config без выдачи паролей и секретов. Сохранение из Portal принудительно сохраняет read-only и не сбрасывает локальную блокировку, настройки резервной AP и параметры безопасности Cloud. Cloud/EMQX остаётся внутри настроек.

Удаление старых HTML-страниц уменьшило собранный образ примерно на 24 КБ по сравнению с v1.4.24. Проверки PlatformIO ESP32-S3, rollback SDK config, host logic, JavaScript Portal, единого маршрута настроек, autoconfig и TCP scanner прошли в GitHub Actions.

Физическая проверка на ESP32-S3 и инверторе не выполнялась.

---

Deye Hub firmware v1.4.24

Добавлен современный адаптивный локальный Portal с разделами «Обзор», «Управление», «Диагностика», «Прошивка» и «Настройки». Интерфейс использует существующие API телеметрии, статуса устройства, поиска логгера и OTA; отсутствующие значения отображаются как недоступные, а не как нули.

Главная страница LAN защищена существующей Basic Auth. Первичная captive Wi-Fi настройка сохранена. Настройки Cloud/EMQX доступны внутри раздела «Настройки». Страница прошивки сохраняет штатный OTA-механизм и ручное переключение между разделами. Сервисные действия не добавляют новых команд записи в инвертор; read-only и WriteGuard остаются без изменений.

Журнал событий записи хранится в LittleFS, восстанавливается после перезагрузки и ограничен последними 64 событиями / примерно 16 КБ.

Сборка и host-тесты проверяются GitHub Actions. Физическая проверка на ESP32-S3 и инверторе не выполнялась.

---

Deye Hub firmware v1.4.21

Исправлена проверка первого запуска после OTA. Новая прошивка подтверждается после успешной инициализации LittleFS, создания всех обязательных очередей/мьютексов и запуска пяти основных FreeRTOS-задач, а затем 30 секунд стабильной работы. Наличие Wi-Fi, MQTT, логгера или доступность инвертора больше не блокируют подтверждение исправной прошивки. Критические ошибки инициализации отклоняют неподтверждённый образ через штатный ESP-IDF rollback.

Добавлена проверка конфигурации SDK в GitHub Actions: сборка должна использовать bootloader config с CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y. Таблица разделов, flash mode/frequency, OTA-транспорт, Cloud/QR и read-only защита Modbus не меняются.

Сборка и host-тесты проверяются GitHub Actions. Физическая проверка аварийного отката на плате не выполнялась.

---

Deye Hub firmware v1.4.20

Исправлен ранний перезапуск ESP32-S3 при миграции настроек после обновления: временный JSON-документ размером 3 КБ для сохранения конфигурации теперь размещается в динамической памяти, а не в стеке Arduino loopTask. Добавлена проверка успешного выделения памяти. Формат конфигурации и таблица разделов не меняются.

Сборка и host-тесты должны пройти в GitHub Actions. Физическая проверка на плате не выполнялась.

---

Deye Hub firmware v1.4.16

Добавлена отдельная страница облачного MQTT-подключения EMQX Cloud: адрес брокера и порт, TLS, Client ID, логин/пароль и загрузка CA-сертификата. Статус Wi-Fi/MQTT и наличие CA доступны на странице облачных сервисов.

Переход на страницу EMQX Cloud перенесён внутрь Настройки → Сервер. На главной странице отдельной кнопки облачных сервисов больше нет.

Сборка проверена GitHub Actions. На физической плате и с реальным аккаунтом EMQX Cloud не проверено. Для подключения требуется указать параметры своего deployment и CA-сертификат. Небезопасный TLS-режим оставлен только как явно включаемая диагностическая опция.

Протокол опроса инвертора и разрешённые операции записи в этой версии не расширялись. Физическая проверка на устройстве пользователя не заявляется.
