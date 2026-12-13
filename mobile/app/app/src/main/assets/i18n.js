/* Shared uk/en UI catalogue. User-entered names, identifiers and report bodies stay intact. */
(()=>{'use strict';
const key='deye-lcd-tehnika:language',event='deye-lcd-tehnika-language';let language='uk';try{language=localStorage.getItem(key)==='en'?'en':'uk';}catch{}
const pairs=`Мережевий маршрут|Network route
Пошук у підмережі VPN|Search a VPN subnet
Підмережа|Subnet
Шукати у цій підмережі|Search this subnet
Вкажіть підмережу /22–/30, доступну через ваш налаштований VPN.|Enter a /22–/30 subnet reachable through your configured VPN.
Пошук перервано · натисніть «Повторити пошук»|Search interrupted · tap “Search again”
1. Знайдіть AP логера → 2. Оберіть його Wi-Fi в Android → 3. Поверніться для перевірки підключення. Пошук сам не перемикає мережу.|1. Find the logger AP → 2. Select its Wi-Fi in Android → 3. Return to check the connection. Searching does not switch networks.
Переназначення сутностей|Assign sources
Очікую визначення профілю. Відомі сутності з’являться без сканування всіх регістрів.|Waiting for the profile. Known entities will appear without a full register scan.
Зв’язок втрачено · каталог і вибір збережені|Connection lost · catalogue and selection retained
Очікую свіжі значення · відомі сутності можна обирати|Waiting for fresh values · known entities remain selectable
Без прямого регістру|No direct register
Несумісне призначення або формат|Incompatible purpose or format
Поточна прив’язка|Current binding
Ще не призначено|Not assigned yet
Доступні сутності|Available entities
Очікую каталог профілю…|Waiting for the profile catalogue…
На головний екран|Home screen
Налаштувати Wi-Fi логера|Set up logger Wi-Fi
Підказки|Hints
Після завершення Wizard поверніть телефон у домашню Wi-Fi. Потім виконайте пошук логера.|After completing Wizard, reconnect the phone to home Wi-Fi and search for the logger.
Підключіть телефон до AP вашого логера. Залишайтеся в цій мережі, навіть якщо Android показує «Без інтернету». Вебадреса: 10.10.100.254.|Connect the phone to your logger AP. Stay connected when Android reports no internet. Web address: 10.10.100.254.
Обрати домашню Wi-Fi|Choose home Wi-Fi
Підключитися до AP логера|Connect to logger AP
Знайти інвертор у домашній мережі|Find inverter on home network
Відкрити вебпанель логера|Open logger web panel
Перевіряю підключення до AP логера…|Checking the logger AP connection…
Wi-Fi вимкнено. Увімкніть його та підключіться до AP логера.|Wi-Fi is off. Enable it and connect to the logger AP.
Підключіть телефон саме до AP логера та спробуйте ще раз. Домашня Wi-Fi або мобільний інтернет не підходять для цього кроку.|Connect the phone to the logger AP and try again. Home Wi-Fi or mobile data cannot be used for this step.
Wi-Fi вимкнено|Wi-Fi is off
Оновлювати кожні 6 с|Refresh every 6 s
Запис не надсилався: дозвіл або стан змінився|No write was sent: permission or state changed
Оновлено|Updated
Застаріло|Stale
Некоректні дані|Invalid data
Заряд від мережі|Grid charge
Струм заряду|Charge limit
Струм розряду|Discharge limit
Темп. АКБ|Battery temp.
Темп. DC|DC temp.
Напруга L1|Voltage L1
Напруга L2|Voltage L2
Напруга L3|Voltage L3
Температура АКБ|Battery temperature
Параметр недоступний у поточному режимі інвертора|Parameter is unavailable in the current inverter mode
Докладні показники · джерела|Detailed readings · sources
Прив’язка не підтверджена. Відкрийте «Призначити сутності» у конфігурації|Binding unconfirmed. Open Assign sources in configuration
Кожна зміна потребує підтвердження|Each change requires confirmation
Для змін увімкніть «Дозволити зміни» у конфігурації|Enable Allow changes in configuration to edit
Виберіть значення|Choose value
Нове значення|New value
Крок: |Step: 
Дозволити зміни|Allow changes
Заборонити зміни|Revoke changes
Заборонити зміни для цього інвертора?|Revoke changes for this inverter?
Число · дія визначена автоматично|Number · action determined automatically
Перемикач · дія визначена автоматично|Switch · action determined automatically
Вибір · дія визначена автоматично|Select · action determined automatically
Показник · дія визначена автоматично|Reading · action determined automatically
Очистити плитку|Clear tile
Плитка |Tile 
Докладні показники|Detailed readings
Оберіть фізичний інвертор у групі|Choose a physical inverter in the group
Призначте джерело для кожного показника|Assign a source for each reading
Автопідбір — жовтий · не призначено — червоний · підтверджено — зелений|Suggested — yellow · unassigned — red · confirmed — green
Оновити показники|Refresh readings
Назва сутності|Entity name
Очікую зв’язок|Waiting for connection
Керовані сутності|Controls
Показники|Readings
Лише читання: формат профілю поки не підтримано|Read only: profile write format not supported yet
Перевірте сутність та підтвердьте прив’язку: |Verify the entity and confirm the binding: 
Увімкніть «Дозволити зміни» у конфігурації|Enable Allow changes in configuration
Сутності інвертора · перегляд і керування|Inverter entities · view and control
Дозвіл зберігається для цього інвертора · бета|Permission saved for this inverter · beta
Значення вже встановлено. Запис не надсилався|Value already set. No write was sent
Увімкніть «Дозволити зміни» у конфігурації|Enable Allow changes in configuration
Прив’язка не підтверджена. Відкрийте «Призначити сутності» у конфігурації|Binding unconfirmed. Open Assign sources in configuration
Очікую підтвердження профілю · вибір збережено|Waiting for profile verification · selection retained
Спочатку збережіть або скасуйте призначення|Save or cancel source assignments first
Завершіть налаштування обраного інвертора|Finish configuring the selected inverter
Профіль змінився. Перевір сутність будинку через «Конфігурація»|The profile changed. Check the house source through Configuration
Закрити|Close
Вибір сутності|Choose entity
Назва або регістр|Name or register
Підтвердити прив’язку?|Confirm binding?
Скасувати|Cancel
Підтвердити|Confirm
Зберегти|Save
Не вдалося зберегти|Could not save
Дочекайтеся визначення профілю|Wait for the profile
Чернетку скасовано|Draft discarded
Оберіть інвертор|Choose inverter
Спочатку додайте інвертор|Add an inverter first
Призначення сутностей|Assign sources
Автопідбір · перевірте прив’язку|Suggested · verify binding
Зв’язок втрачено · список і чернетка збережені|Connection lost · list and draft retained
Автопідбір · перевірте|Suggested · verify
Підтвердити прив’язку: |Confirm binding: 
Увімкнено|On
Вимкнено|Off
Увімкніть «Зміна налаштувань»|Enable Change settings
Параметр доступний лише для перегляду|This parameter is read only
Завершіть налаштування обраного інвертора|Finish configuring the selected inverter
Розділ доступний лише для перегляду|Section is read only
Прив’язку підтверджено|Binding confirmed
Натисніть, щоб перевірити прив’язку|Tap to verify binding
Зміни — лише після підтвердження та перевірки читанням|Changes require confirmation and read-back verification
Для змін увімкніть «Зміна налаштувань» у конфігурації|Enable Change settings in configuration to edit
Зміна значення|Change value
Дочекайтеся читання параметра|Wait for the parameter reading
Цей формат запису поки не підтримується|This write format is not supported yet
Було: |Previous: 
Межі: |Limits: 
Запис не повторюється. Очікуємо перевірку|The write will not be repeated. Waiting for verification
Зміна налаштувань|Change settings
Бета-версія: зміни можуть вплинути на роботу інвертора. Ви дієте під свою відповідальність. Перевірте прив’язки сутностей. Не змінюйте параметр, доки не впевнені, що сутність і її значення відповідають інвертору. Автопідбір не є підтвердженням.|Beta: changes may affect inverter operation. You act at your own risk. Verify entity bindings and values against the inverter before changing a parameter. Automatic selection is not confirmation.
Увімкнути|Enable
Пароль|Password
Завершити|Finish
Зміна налаштувань · бета|Change settings · beta
Неправильний пароль або час очікування|Incorrect password or wait time
Спочатку збережіть або скасуйте призначення|Save or cancel source assignments first
Не призначено|Not assigned
Панель кнопок|Button panel
Зберегти панель|Save panel
Назад|Back
Назва кнопки|Button title
Число|Number
Стан|State
Показник|Reading
Оберіть сутність|Choose entity
Панель збережено|Panel saved
Безкоштовно для всіх|Free for everyone
Застосунок розвивається завдяки вашій підтримці. Дякую за тестування та побажання.|The app develops thanks to your support. Thank you for testing and feedback.
П’ять швидких дій|Five quick actions
Пароль · перевірені прив’язки · бета|Password · verified bindings · beta
Назад до конфігурації|Back to configuration
Зв’язок втрачено · вибір збережено|Connection lost · selection retained
Група|Group
Конфігурація|Configuration
Призначити сутності|Assign sources
Для вибору сутностей підключіть інвертор|Connect the inverter to select sources
Обери інвертор|Choose inverter
Інформація та діагностика|Information and diagnostics
IP логера: |Logger IP: 
SN інвертора: |Inverter SN: 
Конфігурація · утримуйте 2 секунди|Configuration · hold for 2 seconds
Профіль або інвертор змінилися|The profile or inverter changed
Інвертор не вибраний|No inverter selected
Немає зв’язку|No connection
Немає зв’язку або профіль змінився|No connection or the profile changed
Доступ до запису закрито|Write access is locked
Запис перевірено повторним читанням|Write verified by read-back
Значення не збігається. Перевірте параметр|Value does not match. Check the parameter
Результат запису невідомий. Очікуємо зв’язок для читання; запис не повторюється|Write result unknown. Waiting for a connection to read it back; the write will not be repeated
Увімкніть режим зміни налаштувань|Enable Change settings mode
Спочатку перевірте попередній непідтверджений запис|Verify the previous unconfirmed write first
Спочатку вручну підтвердьте прив’язку сутності|Manually confirm the entity binding first
Запис скасовано|Write cancelled
Стан змінився. Підтвердьте запис знову|The state changed. Confirm the write again
Поточне значення змінилося. Перевірте та підтвердьте знову|The current value changed. Check and confirm again
Не вдалося зберегти стан запису|Could not save write state
Записуємо та перевіряємо…|Writing and verifying…
Попереднє підтвердження ще не завершено|The previous confirmation is still pending
Невідома прив’язка|Unknown binding
Максимум п’ять кнопок|Maximum five buttons
Занадто довга назва|The title is too long
Очікую дані…|Waiting for data…
Зв’язок втрачено|Connection lost
Понад добу тому|Over a day ago
Моніторинг — лише читання FC03. Зміна підтримуваних параметрів потребує окремого дозволу й підтверджених прив’язок.|Monitoring uses FC03 reads. Changing supported parameters requires separate access and confirmed bindings.
Увімкнути Wi-Fi|Turn on Wi-Fi
Для вибору сутностей підключіть інвертор|Connect the inverter to select sources
Відкрити порт|Open port
Якщо ви не відкрили порт самостійно раніше|If you have not opened the port yourself yet
Підключитися до логера|Connect to logger
Якщо порт уже відкритий|If the port is already open
Конфігурація|Configuration
Призначити сутності|Assign sources
Інформація та діагностика|Information and diagnostics
Експерт / Розробникам|Expert / Developer
ДЕМО · умовні дані, не підключений інвертор|DEMO · simulated data, no inverter connected
Точки доступу логерів|Logger access points
Wi-Fi вимкнено. Увімкни Wi-Fi для пошуку логера|Wi-Fi is off. Turn on Wi-Fi to find the logger
Введіть локальну IP-адресу логера, щоб відкрити вебпанель.|Enter the logger’s local IP address to open its web panel.
Вибір зберігається лише для цього інвертора. Для SUN-10K/12K-SG02LP1-EU-AM3 з показниками мережі та будинку у 10 разів меншими оберіть однофазний профіль mod 1. Автовибір використовує дані ідентифікації, а не лише потужність моделі.|The choice is saved only for this inverter. For SUN-10K/12K-SG02LP1-EU-AM3 with grid and house readings ten times too low, choose the single-phase mod 1 profile. Automatic selection uses identification data, not model power alone.
Введіть IP логера та натисніть «Налаштувати логер» у цій формі.|Enter the logger IP and tap “Configure logger” in this form.
Напряму до логера|Direct to logger
Резерв|Backup
Отримати SN за IP|Get SN by IP
SN із веб-панелі|SN from web panel
Логін|Username
Пароль|Password
Заповнити admin / admin|Fill admin / admin
Прочитати SN|Read SN
Для отримання SN введіть локальну IP-адресу логера.|Enter the logger’s local IP address to retrieve its SN.
Отримую SN за IP…|Retrieving SN by IP…
Читаю статус веб-панелі…|Reading web panel status…
SN отримано. Його буде перевірено під час підключення.|SN received. It will be verified when connecting.
Логер не надав SN. Спробуйте веб-панель або введіть SN з наклейки.|The logger did not provide an SN. Try the web panel or enter the SN from its label.
Веб-панель потребує правильного логіна та пароля.|The web panel requires the correct username and password.
Веб-панель перенаправляє запит. Введіть SN вручну.|The web panel redirects the request. Enter the SN manually.
Формат веб-панелі не підтримується. Введіть SN з наклейки.|This web panel format is not supported. Enter the SN from its label.
Лише читання сторінки статусу логера. Налаштування не змінюються. HTTP передає пароль без шифрування — використовуйте довірену локальну мережу.|Only the logger status page will be read. Settings are unchanged. HTTP sends the password without encryption — use a trusted local network.
Вибір зберігається лише для цього інвертора. Для SUN-10K/12K-SG02LP1-EU-AM3 з показниками мережі та будинку у 10 разів меншими оберіть однофазний профіль mod 1. Автовибір використовує дані ідентифікації, а не лише потужність моделі.|This selection is saved only for this inverter. For SUN-10K/12K-SG02LP1-EU-AM3 showing grid and load power ten times too low, select single-phase mod 1. Automatic selection uses identification data, not just model power.
Вибір зберігається лише для цього інвертора.|The selection is saved only for this inverter.
Пряме підключення|Direct connection
Резервний спосіб · через Wi-Fi логера|Backup method · via logger Wi-Fi
Резервний спосіб: підключіть телефон до Wi-Fi логера. Для щоденного використання оберіть домашню мережу.|Backup method: connect your phone to logger Wi-Fi. For everyday use, choose your home network.
Підключіть телефон до Wi-Fi роутера. Пошук перевіряє лише поточну локальну мережу.|Connect your phone to router Wi-Fi. Search checks only the current local network.
Для виходу утримуйте кнопку «Відновити зв’язок» 10 секунд, введіть 5555 і підтвердьте. Видаляти застосунок не потрібно.|To exit, hold “Restore connection” for 10 seconds, enter 5555 and confirm. You do not need to uninstall the app.
Для входу введіть пароль 5555|Enter password 5555 to enable
Вихід: утримуйте «Відновити зв’язок» 10 с, потім введіть 5555.|To exit: hold “Restore connection” for 10 s, then enter 5555.
Неправильний пароль або забагато спроб. Введіть 5555; після п’яти помилок зачекайте 30 с.|Incorrect password or too many attempts. Enter 5555; after five mistakes, wait 30 s.
Для SUN-10K/12K-SG02LP1-EU-AM3 з показниками мережі та будинку у 10 разів меншими оберіть однофазний профіль mod 1. Автовибір використовує дані ідентифікації, а не лише потужність моделі.|For SUN-10K/12K-SG02LP1-EU-AM3 showing grid and load power ten times too low, select single-phase mod 1. Automatic selection uses identification data, not just model power.
Окремо|Separate
Сума|Sum
Затримка|Delay
Очікую інвертори|Waiting for inverters
Остання повна сума|Last complete sum
Неповні дані|Incomplete data
Оновлення із затримкою|Delayed update
Додай інвертор через «Нові підключення»|Add an inverter via “New connections”
Нові підключення|New connections
Демо-версія · Deye 8 кВт|Demo · Deye 8 kW
Окремі інвертори|Separate inverters
Дії з інвертором|Inverter actions
Немає вільних інверторів для об’єднання.|No available inverters to group.
Докладний журнал (30 хв)|Detailed log (30 min)
Максимум 2 год 00 хв|Maximum 2 h 00 min
Видалити інвертор|Delete inverter
← Видалити інвертор|← Delete inverter
Обери інвертори або групи для простого режиму|Choose inverters or groups for simple mode
Немає зв’язку. Натисніть «Відновити зв’язок».|No connection. Tap “Restore connection”.
Основна|Home
Інструменти|Tools
Про програму|About
Підключення|Connection
ЛОКАЛЬНИЙ МОНІТОРИНГ|LOCAL MONITORING
Локальний моніторинг|Local monitoring
Додаткова інформація|Additional information
Підключитися|Connect
Знайти інвертор|Find inverter
Збережені інвертори|Saved inverters
Мої інвертори|My inverters
Додати інвертор|Add inverter
Збережені підключення|Saved connections
Об’єднати|Combine
Скасувати|Cancel
Як відображати|Display mode
Окремо|Separate
Сума|Sum
Роз’єднати|Ungroup
Назад|Back
Закрити|Close
Обери інвертор|Choose inverter
Обери пристрій|Choose device
Дії з інвертором|Inverter actions
Утримуй, щоб відкрити меню|Hold to open menu
Уже додано|Already added
активний|active
не перевірено|unverified
Новий|New
Пошук триває…|Searching…
Пошук завершено|Search completed
Повторити пошук|Search again
Зупинити пошук|Stop search
Зупинити|Stop
Параметри підключення|Connection parameters
Тип підключення|Connection type
IP-адреса логера|Logger IP address
IP-адреса|IP address
Серійний номер логера · SN|Logger serial number · SN
SN логера · необов’язково|Logger SN · optional
Адреса Modbus|Modbus address
Порт|Port
Додатково|Advanced
Назва інвертора|Inverter name
Необов’язково, наприклад: Дім|Optional, for example: Home
Профіль інвертора|Inverter profile
Автоматично|Automatic
Автоматично · за типом інвертора|Automatic · by inverter type
вручну|manual
автоматично|automatic
Ввести IP та SN вручну|Enter IP and SN manually
Ввести IP та параметри Modbus TCP|Enter Modbus TCP parameters
Введи IP або знайди інвертор|Enter IP or find inverter
Введи SN або натисни лупу|Enter SN or tap search
Необов’язково, наприклад D123456789AB|Optional, e.g. D123456789AB
З наклейки або назви AP_…|From the label or AP_… network name
Для назви збереженого пристрою. Для обміну Modbus TCP не потрібний.|Used as the saved device label. Not required for Modbus TCP.
Для логерів SolarMan V5 потрібен числовий серійний номер.|SolarMan V5 loggers require a numeric serial number.
IP, порт і Unit ID — як у робочому підключенні HA. Типовий порт 502; у вашому логері може бути 8899.|Use the IP, port and Unit ID of your working HA connection. Default port: 502; some loggers use 8899.
Підключіть телефон до Wi-Fi роутера або безпосередньо до Wi-Fi логера.|Connect the phone to your router Wi-Fi or directly to the logger Wi-Fi.
Пошук у поточній Wi-Fi-мережі.|Search the current Wi-Fi network.
Рекомендація з’явиться після з’єднання. Можна обрати профіль вручну.|A recommendation will appear after connection. You can select a profile manually.
Від’єднатися|Disconnect
Від’єднати|Disconnect
Журнал підключень|Connection log
Журнал|Log
Надіслати журнал файлом|Share log file
Скопіювати журнал|Copy log
Видалити|Delete
Видалити інвертор?|Delete inverter?
Збережених інверторів немає. Відкрий «Підключення», щоб додати.|No saved inverters. Open Connection to add one.
Видали непотрібне підключення. Потім інвертор можна знову знайти й додати.|Delete an unused connection. You can find and add it again later.
Буде видалено лише збережене підключення в цьому застосунку. Журнал залишиться.|Only this saved connection will be deleted. The log will remain.
Інвертор видалено зі збережених|Inverter removed from saved connections
Не знайшли інвертор?|Cannot find the inverter?
Підключитися до Wi-Fi логера|Connect to logger Wi-Fi
Налаштування VPN|VPN settings
Геолокація для пошуку SN|Location for SN search
Налаштування геолокації|Location settings
Дозволи Android|Android permissions
Дозвольте доступ до локальної мережі у вікні Android.|Allow local network access in the Android dialog.
В Android обери AP_… свого логера та введи PWD із наклейки. Повернись і натисни «Знайти інвертор».|In Android, select your logger AP_… network and enter the PWD from its label. Return and tap Find inverter.
Пошук показує пристрої, які відповіли. VPN або ізоляція клієнтів у роутері можуть заважати пошуку. IP та SN завжди можна ввести вручну.|Search lists responding devices. A VPN or router client isolation may interfere. You can enter IP and SN manually.
Введи коректну IPv4-адресу логера|Enter a valid logger IPv4 address
Введи адресу конкретного логера|Enter an individual logger address
Введи числовий SN логера з наклейки|Enter the numeric logger SN from its label
Перевір позначку SN логера|Check the logger SN label
Порт має бути від 1 до 65535|Port must be between 1 and 65535
Виправ Unit ID: введи число від 1 до 247|Correct the Unit ID: enter a number from 1 to 247
Адреса Modbus має бути від 1 до 247|Modbus address must be between 1 and 247
Налаштування АКБ|Battery Settings
Режим роботи|Work Mode
Лише перегляд|Read only
Лише читання · локально|Read only · local
Паралель · майстер|Parallel · master
Незалежні інвертори / роль не задано|Independent inverters / role not assigned
Лише перегляд · майстра вказав налаштувальник|Read only · master assigned by installer
Лише перегляд. Вкажіть майстра лише для фізично паралельної системи.|Read only. Assign a master only for a physical parallel system.
Для зміни налаштувань паралелі відкрийте налаштування мастера|To change parallel settings, open the master settings.
Читаю…|Reading…
Немає відповіді. Очікую підключення…|No response. Waiting for connection…
Немає зв’язку з інвертором|No connection to the inverter
Очікую підключення інвертора|Waiting for inverter connection
Учасника не знайдено|Member not found
Для цього профілю немає підтримуваних полів|No supported fields for this profile
Актуально|Current
Дані застаріли|Stale data
Помилка читання|Read error
Ще не прочитано|Not received
Недоступно в цьому режимі|Unavailable in this mode
Некоректна відповідь|Invalid response
Не підтримується|Unsupported
Недоступно|Unavailable
Увімкнено|On
Вимкнено|Off
Джерела показників|Measurement sources
Сонце|Solar
Мережа|Grid
АКБ|Battery
Навантаження|Load
Потужність АКБ ×2|Battery power ×2
Пошук сутності|Search entity
Усі сутності профілів|All profile entities
Автоматичне джерело|Automatic source
Отримано з інвертора|Received from inverter
Буде прочитано після вибору|Will be read after selection
Недоступна сутність|Entity unavailable
Немає збігів або очікую ідентифікацію інвертора|No matches or waiting for inverter identification
Збережено. Очікую нове читання обраного показника.|Saved. Waiting for the selected measurement.
Вибери джерело окремо для кожного учасника. Непрочитані значення з’являться після вибору та нового опитування.|Choose a source for each member. Unread values appear after selection and a new poll.
Не вдалося зберегти|Could not save
Відновити автоматичний вибір|Restore automatic selection
Інші сутності|Other entities
Назва або група сутності|Entity name or group
Обрати|Select
Зрозуміло|Understood
В розробці|In development
Цей розділ з’явиться в наступних версіях.|This section will be available in a future version.
Ця дія доступна у встановленому застосунку|This action is available in the installed app
Спрощений режим|Simple mode
Простий режим|Simple mode
Відновити зв’язок|Restore connection
Відновлюю зв’язок…|Restoring connection…
Дані оновлюються|Data is updating
Щойно оновлено|Just updated
Очікую дані|Waiting for data
Дочекайся свіжих даних|Wait for fresh data
Спочатку додай інвертори|Add inverters first
Підключаюсь до вашого інвертора…|Connecting to your inverter…
Дані застаріли. Натисніть «Відновити зв’язок».|Data is stale. Tap Restore connection.
Немає свіжих даних. Натисніть «Відновити зв’язок».|No fresh data. Tap Restore connection.
Оновлення групи із затримкою|Group update delayed
Вихід із простого режиму|Exit simple mode
Вийти з простого режиму|Exit simple mode
Вийти зі спрощеного режиму|Exit simple mode
Перейти до налаштувань|Open settings
Пароль|Password
Введіть пароль|Enter password
Підтвердити|Confirm
Натисніть червону кнопку для переходу.|Press the red button to continue.
Неправильний пароль або час очікування. Спробуйте ще раз.|Incorrect password or timed out. Try again.
Час підтвердження вичерпано. Введіть пароль ще раз.|Confirmation expired. Enter the password again.
Доступні інвертори|Available inverters
Основна навігація|Main navigation
Експерт|Expert
Розробник|Developer
Експертний режим|Expert mode
Екран|Screen
Не гасити екран|Keep screen on
Яскравість|Brightness
Системна|System
Відкрити|Open
Підтримка|Support
Канал YouTube|YouTube channel
Група Telegram|Telegram group
Підтримати через monobank|Support via monobank
Ліцензії|Licences
Ліцензії та джерела|Licences and sources
Звіт|Report
Звіт про проблему|Problem report
Сформувати звіт|Create report
Надіслати звіт|Share report
Опис проблеми|Problem description
Скопіювати|Copy
Надіслати|Share
Зберегти|Save
Оновити|Refresh
Оновити дані|Refresh data
Сканувати|Scan
Почати|Start
Зупинити запис|Stop recording
Запис показників|Measurement recording
Сирі регістри|Raw registers
Відомі регістри|Known registers
Профіль|Profile
Пристрій|Device
Мережеві інструменти|Network tools
Паспорт пристрою|Device details
Знімки|Snapshots
Порівняння|Compare
Тест стабільності|Stability test
Фоновий моніторинг|Background monitoring
Налаштування екрана|Screen settings
Усі показники профілю SolarMan. Лише перегляд.|All measurements in the SolarMan profile. Read only.
Пошук|Search
Локальний звіт|Local report
Немає даних|No data
Помилка|Error
Підключено|Connected
З’єднання з логером…|Connecting to logger…
Не вдалося завантажити 3D. Показую ТЕХНіКА.|3D images unavailable. Showing ТЕХНіКА.
Додай інвертор через «Підключення».|Add an inverter through Connection.
Немає вільних інверторів для об’єднання.|No ungrouped inverters available.
Назад до інструментів|Back to tools
Статус|Status
Час|Time
Потужність|Power
Напруга|Voltage
Струм|Current
Температура|Temperature
Частота|Frequency
Адреса|Address
Кількість|Count
Значення|Value
Назва|Name
Одиниця|Unit
Група|Group
Джерело|Source
Вибрано|Selected
Результат|Result
Всього|Total
Усе|All
Сьогодні|Today
Вчора|Yesterday
Дні|Days
Години|Hours
Хвилини|Minutes
Запис|Recording
Не активний|Inactive
Очікування|Waiting
Перемістити|Move
На початок|Move to beginning
Ліворуч|Move left
Праворуч|Move right
Великі картки · мінімум кнопок|Large cards · minimal controls
Спочатку знайдіть або введіть IP логера|Find or enter the logger IP first
Оновлення…|Refreshing…
Відпустіть для оновлення|Release to refresh
Потягніть вниз|Pull down
Щоб оновити, потягніть сторінку вниз|Pull down to refresh
Оновлення не завершилось. Перевірте зв’язок.|Refresh timed out. Check the connection.
Не вдалося зберегти порядок|Could not save order
Скинути|Reset
Дані ще не отримано|No data received yet
Підключаюсь…|Connecting…
Налаштуй підключення до логера|Set up logger connection
SN логера —|Logger SN —
Діагностика|Diagnostics
Керувати|Manage
Додай перший інвертор|Add your first inverter
ДІАГНОСТИКА ТА ДОСЛІДЖЕННЯ|DIAGNOSTICS AND RESEARCH
Будинок · Автоматичний вибір|Load · Automatic selection
Автоматичний вибір|Automatic selection
Моніторинг · мережа · довідник|Monitoring · network · reference
Розробникам|For developers
Регістри · профілі · конвертери|Registers · profiles · converters
Яскравість · не гасити · робота у фоні|Brightness · keep awake · background
Звіт для підтримки|Support report
Опис проблеми · зберегти або надіслати|Describe the problem · save or share
‹ Закрити розділ|‹ Close section
ЛИШЕ ЧИТАННЯ|READ ONLY
Підключи інвертор, щоб визначити профіль.|Connect an inverter to identify its profile.
Пошук показника|Search measurement
Усі групи|All groups
Пауза|Pause
Очікування профілю…|Waiting for profile…
Сутності|Entities
Регістри профілю|Profile registers
Показано весь профіль, включно з налаштуваннями та службовими даними. Початкове читання — поступове. Частота оновлення вказана біля показника; час — коли отримано його дані.|The full profile includes settings and service data. Initial reading is gradual. Each measurement shows its update interval and last received time.
Системна яскравість|System brightness
Яскравість діє лише в цьому застосунку. Запис і тест стабільності тимчасово утримують екран, зберігаючи твій постійний вибір. Для моніторингу із заблокованим екраном запусти фоновий сеанс нижче.|Brightness applies only to this app. Recording and stability tests temporarily keep the screen on without changing your preference. Start a background session below to monitor with the screen locked.
Робота у фоні|Background operation
Обери тривалість і натисни «Запустити». Моніторинг продовжиться після блокування екрана. Android показуватиме службове сповіщення. Енергозбереження телефона може обмежувати роботу.|Choose a duration and tap Start. Monitoring continues with the screen locked and an Android notification. Phone battery saving may limit background operation.
Запустити|Start
Локальний моніторинг і діагностика інверторів Deye. Home Assistant та хмарний обліковий запис для підключення не потрібні.|Local monitoring and diagnostics for Deye inverters. No Home Assistant or cloud account required.
Безкоштовно для всіх|Free for everyone
Програма розробляється виключно завдяки вашим донатам і розповсюджується безкоштовно. Дякую кожному, хто підтримує розробку, тестує та надсилає зауваження.|This app is developed thanks to your donations and distributed free of charge. Thank you for supporting development, testing and sharing feedback.
Telegram-група ↗|Telegram group ↗
Підтримати · monobank ↗|Support · monobank ↗
Лише читання FC03 · профілі інвертора.|Read-only FC03 · inverter profiles.
Джерела та ліцензії|Sources and licences
Розшифровка|Decoded value
СПОСІБ З’ЄДНАННЯ|CONNECTION METHOD
Домашня мережа|Home network
Wi-Fi логера · резерв|Logger Wi-Fi · fallback
SolarMan V5 · числовий SN|SolarMan V5 · numeric SN
Modbus TCP · без обов’язкового SN|Modbus TCP · SN optional
Налаштувати логер|Configure logger
Відкрити налаштування Wi-Fi|Open Wi-Fi settings
Обери AP_… свого логера та введи пароль з наклейки у налаштуваннях телефона.|Select your logger AP_… network and enter the password from its label in phone settings.
Пошук IP та назв у домашній мережі.|Search IP addresses and names in the home network.
Зберігається після закриття застосунку. Обсяг — близько 1 МБ; найстаріші записи автоматично замінюються. Паролі сюди не записуються.|Saved after closing the app. Around 1 MB; the oldest entries are automatically replaced. Passwords are not logged.
SN логера не збігається|Logger SN mismatch
Після підтвердження програма повторить підключення з отриманим SN. Збережені записи інших інверторів залишаться окремими.|After confirmation, the app reconnects using the received SN. Other saved inverters remain separate.
Підставити й підключитися|Use and connect
Лише екран інвертора та одна кнопка відновлення зв’язку.|Inverter display and one connection recovery button.
Вихід: утримуйте кнопку «Відновити зв’язок» 5 секунд до червоного кольору та ще 2 секунди. Введіть пароль 5555 і підтвердьте перехід.|To exit: hold Restore connection for 5 seconds until it turns red, then 2 more seconds. Enter 5555 and confirm.
Увімкнути простий режим|Enable simple mode
Перейти в повний режим|Switch to full mode
Доступ до розділу|Section access
Показник будинку|Load measurement
Вибір зберігається лише для цього інвертора. Для перевіреної однофазної десятки з масштабом мережі/навантаження ×10 — mod 1.|This selection is saved for this inverter only. For the verified single-phase 10 kW model with grid/load scaling ×10, choose mod 1.
IP пристрою|Device IP
Інформація|Information
Експорт|Export
Експортувати|Export
Почати запис|Start recording
Читати|Read
Читати профіль|Read profile
Локальна мережа|Local network
Роутер · ICMP|Router · ICMP
Пінг / TCP|Ping / TCP
Сканер мережі та імен|Network and name scanner
Сканер TCP-портів|TCP port scanner
Сканер наклейки|Label scanner
Перевірити підключення|Check connection
Паспорт і мережа|Device details and network
Моніторинг і пристрій|Monitoring and device
Результати мережевих перевірок|Network test results
Конвертери|Converters
Калькулятор підмережі|Subnet calculator
Знімки регістрів|Register snapshots
Знімки «До / Після»|Before / After snapshots
Довідник помилок|Error reference
Довідник і допомога|Reference and help
Профілі|Profiles
Покриття профілю|Profile coverage
Мережа та діагностика|Network and diagnostics
Зберегти результат|Save result
Порівняти|Compare
Перетворити|Convert
Обчислити|Calculate
Останнє читання|Last reading
Системний маршрут|System route
Невідомо|Unknown
Метод недоступний|Method unavailable
Завершено|Completed
Запис триває|Recording in progress
Новий запис|New recording
Новий тест|New test
Записів ще немає|No recordings yet
Експортувати звіт|Export report
Експортувати паспорт|Export device details
Сформувати та переглянути|Create and preview
Переглянути текст звіту|Preview report text
Повний текст звіту|Full report text
Копіювати все|Copy all
Виділити все|Select all
Копіювати виділене|Copy selection
Опиши проблему · необов’язково|Describe the problem · optional
Сформувати пакет і вибрати одержувача|Create package and choose recipient
Відкритий|Open
Відповів|Responded
Відхилено|Rejected
Немає відповіді за відведений час|No response within the time limit
Заблоковано ОС|Blocked by OS
Початкова адреса · DEC або 0xHEX|Start address · DEC or 0xHEX
Діапазон має бути в межах 0–65535|Range must be within 0–65535
Обери хоча б один показник|Select at least one measurement
Обери показники та почни запис|Select measurements and start recording
Сигнал|Signal
Wi-Fi поруч|Nearby Wi-Fi
Дозволи застосунку|App permissions
Фоновий моніторинг вимкнений|Background monitoring disabled
Обери сімейство|Choose family
Тест завершено|Test completed
Тест триває|Test in progress
Тривалість, хв|Duration, min
не вказаний|not specified
немає відповіді|no response
‹ Попередня|‹ Previous
Наступна ›|Next ›
Параметри прямого підключення|Direct connection options
Протокол|Protocol
Ввести IP та параметри вручну|Enter IP and parameters manually
Попередні результати, оновлюю…|Previous results, refreshing…
Не видно в останньому пошуку|Not seen in the latest scan
Пошук призупинено. Натисніть «Повторити пошук».|Search paused. Tap “Search again”.
Оберіть AP логера, підключіться в Android і поверніться сюди.|Select the logger AP, connect in Android and return here.`;
const dictionary=Object.fromEntries(pairs.split('\n').map(line=>line.split('|'))),reverse=Object.fromEntries(Object.entries(dictionary).map(([uk,en])=>[en,uk]));
const fragments=[['Обрати ','Select '],['Група · ','Group · '],['Версія ','Version '],['Група · дані ','Group · data '],['Сума · ','Sum · '],['Обрано: ','Selected: '],['Профіль · ','Profile · '],['Майстер: ','Master: '],['Меню · ','Menu · '],['Логер SN ','Logger SN '],['Інвертор SN ','Inverter SN '],['Інверторів: ','Inverters: '],['Отримано ','Received '],[' інвертори · ',' inverters · '],[' інверторів',' inverters'],['Потужності — сума · SOC — середнє','Power — sum · SOC — average'],['Сумарний номінал ','Total rated power '],['Показники учасників','Member measurements'],['Підключено · ','Connected · '],[' с тому',' s ago'],[' кВт',' kW']];
const translations=new Map();
const cyrillic=/[\u0400-\u04ff]/;
const segments=new Map(Object.entries(dictionary));
const prefixes=Object.entries(dictionary).map(([uk,en])=>[uk+' ',en+' ']).sort((a,b)=>b[0].length-a[0].length);
function segment(part){
 if(segments.has(part))return segments.get(part);
 if(part.startsWith('← '))return '← '+segment(part.slice(2));
 if(part.startsWith('не відповідає: '))return 'no response: '+part.slice('не відповідає: '.length);
 let out=part;
 for(const [uk,en]of prefixes)if(out.startsWith(uk)){out=en+out.slice(uk.length);break;}
 out=out.replace(/(\d+) інвертор(?:ів|и)?(?=$|\s)/g,(_,n)=>n+(n==='1'?' inverter':' inverters'));
 for(const [uk,en] of fragments)if(out.includes(uk))out=out.split(uk).join(en);
 return out;
}
function translate(value,lang=language){
 if(!value||lang==='uk'||!cyrillic.test(value))return value;
 if(translations.has(value))return translations.get(value);
 const core=value.trim();let translated=dictionary[core];
 if(!translated){let text=core;for(const [uk,en] of fragments)if(text.startsWith(uk))text=en+text.slice(uk.length);
 translated=text.split(' · ').map(segment).join(' · ');}
 const out=value.replace(core,()=>translated);if(translations.size>=2048)translations.delete(translations.keys().next().value);
 translations.set(value,out);return out;
}
window.uiText=translate;
const original=new WeakMap(),attrs=new WeakMap();
const protectedSelector='script,style,pre,textarea,#deviceHeading,#deviceSelect,#deviceLabel,.inverter-row-text strong,.inverter-menu-title,.folder-tile-name,.simple-target,.simple-target-choices span,#deleteDeviceText,#simpleTarget,.saved-device-row strong,.settings-read-row strong,[data-user-content]';
function localizeNode(node,deep=true){if(node.nodeType===3){const parent=node.parentElement;if(!parent||parent.closest(protectedSelector))return;let item=original.get(node);if(!item||node.data!==item.shown)item={source:reverse[node.data.trim()]||node.data,shown:node.data};const shown=translate(item.source);if(node.data!==shown)node.data=shown;item.shown=shown;original.set(node,item);return;}if(node.nodeType!==1||node.matches('script,style,pre,textarea'))return;
 for(const attr of ['placeholder','aria-label','title'])if(node.hasAttribute(attr)&&!node.matches(protectedSelector)){const all=attrs.get(node)||{};let item=all[attr],value=node.getAttribute(attr);if(!item||value!==item.shown)item={source:reverse[value.trim()]||value,shown:value};item.shown=translate(item.source);if(value!==item.shown)node.setAttribute(attr,item.shown);all[attr]=item;attrs.set(node,all);}
 if(deep)for(const child of node.childNodes)localizeNode(child);
}
function apply(){if(!window.document?.body)return;document.documentElement.lang=language;window.Native?.uiLanguage?.(language);localizeNode(document.body);}
window.addEventListener(event,e=>{language=e.detail==='en'?'en':'uk';try{localStorage.setItem(key,language);}catch{}apply();window.directCard?.updateClock();});
let queued=false;const dirty=new Set();new MutationObserver(records=>{for(const record of records){if(record.type==='childList')for(const node of record.addedNodes)dirty.add(node);else if(record.type==='attributes'){localizeNode(record.target,false);}else dirty.add(record.target);}if(queued)return;queued=true;queueMicrotask(()=>{queued=false;if(!window.document?.body){dirty.clear();return;}for(const node of dirty)if(node.isConnected)localizeNode(node);dirty.clear();});}).observe(document.body,{subtree:true,childList:true,characterData:true,attributes:true,attributeFilter:['placeholder','aria-label','title']});apply();
// Profile names/units and IDs are not translated. Read-only labels and lookup values have a separate catalogue.
const settings={Battery:'АКБ',BMS:'BMS','Battery Control Mode':'Режим керування АКБ','Battery Operation Mode':'Режим роботи АКБ','Battery Capacity':'Ємність АКБ','Battery Empty':'Розряджена АКБ','Battery Equalization':'Вирівнювання АКБ','Battery Absorption':'Абсорбція АКБ','Battery Float':'Підтримувальний заряд АКБ','Battery Max Charging Current':'Максимальний струм заряду АКБ','Battery Max Discharging Current':'Максимальний струм розряду АКБ','Battery Shutdown SOC':'Поріг відключення АКБ','Battery Restart SOC':'Поріг відновлення АКБ','Battery Low SOC':'Низький заряд АКБ','Battery Shutdown Voltage':'Напруга відключення АКБ','Battery Restart Voltage':'Напруга відновлення АКБ','Battery Low Voltage':'Низька напруга АКБ','Battery Wake Up':'Пробудження АКБ','Battery Resistance':'Опір АКБ','Battery Charging efficiency':'Ефективність заряду АКБ','Battery Temperature Compensation':'Температурна компенсація АКБ','Battery Equalization Cycle':'Період вирівнювання АКБ','Battery Equalization Time':'Час вирівнювання АКБ','Battery Generator Charging':'Заряд АКБ від генератора','Battery Grid Charging':'Заряд АКБ від мережі','Battery Generator Charging Current':'Струм заряду від генератора','Battery Grid Charging Current':'Струм заряду від мережі','Battery Generator Charging Start':'Початок заряду від генератора','Battery Grid Charging Start':'Початок заряду від мережі','Battery Generator Charging Start Voltage':'Напруга початку заряду від генератора','Battery Grid Charging Start Voltage':'Напруга початку заряду від мережі','Energy Pattern':'Пріоритет енергії','Work Mode':'Режим роботи','Export Surplus Power':'Максимальна віддача в мережу','Export Surplus':'Віддача надлишку','PV Power':'Ліміт сонячної потужності','Time of Use':'Розклад TOU','Grid Peak Shaving':'Обмеження споживання мережі','Grid Peak Shaving Power':'Ліміт споживання мережі','Solar Sell':'Продаж сонячної енергії'};
window.translateSettingsName=name=>{if(language==='en')return name;return settings[name]||name.replace(/^Program (\d+) /,'Період $1 · ').replace(/\bTime$/,'Час').replace(/\bPower$/,'Потужність').replace(/\bVoltage$/,'Напруга').replace(/\bSOC$/,'SOC').replace(/\bCharging$/,'Заряд');};
const values={'Battery First':'Спочатку АКБ','Load First':'Спочатку навантаження','Export First':'Пріоритет експорту','Zero Export To Load':'Нульовий експорт до навантаження','Zero Export To CT':'Нульовий експорт до CT',Disabled:'Вимкнено',Enabled:'Увімкнено',Monday:'Понеділок',Tuesday:'Вівторок',Wednesday:'Середа',Thursday:'Четвер',Friday:'П’ятниця',Saturday:'Субота',Sunday:'Неділя',Weekdays:'Будні',Weekend:'Вихідні',Week:'Увесь тиждень',Lithium:'Літієва',Voltage:'Напруга',Capacity:'Ємність','No Battery':'Без АКБ',On:'Увімкнено',Off:'Вимкнено'};
window.translateSettingsValue=value=>language==='en'?value:values[value]||value;
})();
