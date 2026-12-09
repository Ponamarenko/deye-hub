/* Local-only UK/EN strings. No network or external translation service. */
(() => {
    'use strict';
    const pairs = [
        ['Логер не відповів через Wi-Fi та системний маршрут. Перевір збережений IP і доступ до локальної мережі у VPN.', 'Logger unreachable over Wi-Fi and the default route. Check its saved IP and local network access in your VPN.'],
        ['VPN увімкнено. Збережений IP недоступний. Android не показав застосунку окрему мережу Wi-Fi.', 'VPN is on. The saved IP is unreachable. Android did not expose a separate Wi-Fi network to the app.'],
        ['Збережений IP недоступний. Не вдалося відкрити окреме з’єднання Wi-Fi.', 'The saved IP is unreachable. A separate Wi-Fi connection could not be opened.'],
        ["Закрити", "Close"], ["Перейменувати", "Rename"], ["Назва інвертора", "Inverter name"], ["Зберегти назву", "Save name"], ["Не вдалося зберегти назву.", "Could not save the name."], ["Очисть поле, щоб повернути автоматичну назву.", "Clear the field to restore the automatic name."],
        ["Deye {power} кВт", "Deye {power} kW"], ["Оновити показники", "Refresh readings"],
        ["Останнє підтверджене з’єднання через VPN", "Last confirmed connection used VPN"],
        ["Wi-Fi підключено. Не вдалося визначити локальну підмережу. Введи IP вручну", "Wi-Fi is connected, but the local subnet could not be identified. Enter the IP address manually."],
        ["Перевір IP, порт і Unit ID", "Check the IP, port and Unit ID"],
        ["Перевір IP, порт, Unit ID і Wi-Fi", "Check the IP, port, Unit ID and Wi-Fi"],
        ["Зв’язок є. Уточни профіль інвертора. Тип пристрою вказує на одну фазу.", "Connected. Select an inverter profile. The device type indicates a single-phase inverter."],
        ["Зв’язок є. Уточни профіль інвертора. Тип пристрою вказує на три фази.", "Connected. Select an inverter profile. The device type indicates a three-phase inverter."],
        ["Зв’язок є. Тип пристрою не розпізнано. Обери сумісний профіль вручну.", "Connected. Device type unknown. Select a compatible inverter profile."],
        ["Кількість MPPT невідома. Генерація за входами PV1–PV4.", "MPPT count unknown. Solar power uses inputs PV1–PV4."],
        ["Можливий логер · Modbus TCP ще не підтверджено", "Possible logger · Modbus TCP unconfirmed"],
        ["VPN не підтвердив маршрут до локальної Wi-Fi мережі. Перевір доступ до локальної мережі у VPN", "Could not verify a route to the local Wi-Fi network with the VPN active. Check local network access in your VPN settings."],
        ["Повторно перевіряю порти…", "Checking ports again…"],
        ["Пошук завершено частково. Можна обрати знайдений пристрій.", "Scan incomplete. You can select a device from the results."],
        ["Адресу логера знайдено. Перевір порт Link2 та Unit ID.", "Logger address found. Check the Link2 port and Unit ID."],
        ["Об’єднати", "Group with another inverter"], ["З ким об’єднати?", "Choose another inverter"],
        ["Сума", "Sum"], ["Показати окремо", "Show separately"], ["Дві картки", "Two cards"], ["Група · сума", "Group total"],
        ["Створити групу", "Create group"], ["Група {numbers}", "Group {numbers}"], ["Дії з групою", "Group actions"],
        ["Роз’єднати групу", "Ungroup"], ["Як показувати групу?", "How should the group appear?"],
        ["Змінити режим", "Change display mode"], ["Плитки · {name}", "Tiles · {name}"], ["Очікуємо: {names}", "Waiting for {names}"],
        ["Розмір шрифту", "Text size"],
        ["Попередній перегляд", "Preview"],
        ["230 В", "230 V"],
        ["Напруга мережі", "Grid voltage"],
        ["Повернути системний розмір", "Use system text size"],
        ["Повторюю з’єднання автоматично…", "Reconnecting automatically…"],
        ["Немає свіжих даних. Продовжую спроби підключення…", "No recent data. Still trying to reconnect…"],
        ["Крига", "Ice"],
        ["Зв’язок перервано. Перевір IP, порт і Unit ID", "Connection lost. Check the IP, port and Unit ID"],
        ["Порт не відповідає. Перевір, чи ввімкнено Modbus TCP", "Port did not respond. Check that Modbus TCP is enabled"],
        ["Логер не відповідає. Перевір IP, порт і Unit ID", "Logger did not respond. Check the IP, port and Unit ID"],
        ["Не визначено фазність. Обери сумісний профіль вручну", "Could not identify the phases. Select a compatible profile manually"],
        ["IP, порт і Unit ID заповнено. Перевір і підключись.", "IP, port and Unit ID filled in. Verify and connect."],
        ["На портах 8899 і 502 пристроїв не знайдено. Можна ввести IP і порт із налаштувань Link2 вручну.", "No devices found on ports 8899 and 502. You can enter the IP and port from Link2 manually."],
        ["Порт {port} доступний · перевірка після підключення", "Port {port} is reachable · verified after connecting"],
        ["1 фаза · Mod 1", "Single phase · Mod 1"],
        ["MPPT не визначено. Показники PV недоступні.", "MPPT count unknown. Solar power uses inputs PV1–PV4. PV readings are unavailable."],
        ["Профіль збережеться після успішної перевірки показників.", "The profile is saved after readings are successfully verified."],
        ["Застосувати профіль", "Apply profile"],
        ["Обрати профіль", "Choose profile"],
        ["Дії з інвертором", "Inverter actions"],
        ["Не відкривай порт на роутері. Якщо немає Link2, перевір модель і прошивку логера.", "Do not forward the port on your router. If Link2 is unavailable, check the logger model and firmware."],
        ["Введи в застосунку порт із налаштувань Link2. Якщо там залишився стандартний 502, введи 502. Якщо змінив на 8899, залиш 8899.", "Enter the port shown in Link2. If it is still set to the standard port 502, enter 502. If you changed it to 8899, keep 8899."],
        ["Якщо є Link2, увімкни його, обери Modbus TCP і збережи.", "If Link2 is available, enable it, choose Modbus TCP and save."],
        ["Відкрий локальну вебсторінку логера у своєму браузері.", "Open the logger’s local web page in your browser."],
        ["Як увімкнути Modbus TCP?", "How do I enable Modbus TCP?"],
        ["Для логера з увімкненим Modbus TCP.", "For a logger with Modbus TCP enabled."],
        ["Підключитися до логера", "Connect to logger"],
        ["Автопошук", "Auto discovery"],
        ["Спосіб підключення", "Connection mode"],
        ['Додаткові показники', 'Extra readings'], ['Вибір сутності', 'Choose reading'], ['Пошук за назвою або регістром', 'Search by name or register'], ['Усі сутності профілю', 'All profile readings'], ['Лише читання', 'Read only'],
        ['Плитка {number}', 'Tile {number}'], ['Обрати сутність для плитки {number}', 'Choose a reading for tile {number}'], ['Очистити плитку', 'Clear tile'], ['Обрана сутність', 'Selected reading'],
        ['Підключи інвертор, щоб обирати сутності.', 'Connect an inverter to choose readings.'], ['Чекаю на каталог поточного інвертора.', 'Waiting for readings from this inverter.'], ['Натисни на сутність, щоб додати її до плитки.', 'Tap a reading to add it to the tile.'], ['За цим пошуком нічого не знайдено.', 'No matching readings.'],
        ['Очікуємо дані', 'Waiting for data'], ['Недоступно для цього профілю', 'Unavailable for this profile'], ['Рег. {registers}', 'Reg. {registers}'], ['Інші сутності', 'Other readings'],
        ['Зчитую значення…', 'Reading values…'], ['Не вдалося отримати значення', 'No reading available'], ['Разове зчитування. Сутність можна обрати вже зараз.', 'Reading once. You can select an entity now.'],
        ['Температури', 'Temperatures'], ['Сонячні панелі', 'Solar panels'], ['Мережа', 'Grid'], ['Акумулятор', 'Battery'], ['Акумулятор {number}', 'Battery {number}'], ['Навантаження', 'Load'], ['Енергія', 'Energy'], ['Стан і параметри', 'State and parameters'], ['Параметри', 'Parameters'], ['Вихід', 'Output'], ['ДБЖ', 'UPS'], ['Параметри мережі', 'Grid parameters'], ['Генератор / Smart Load / мікроінвертор', 'Generator / Smart Load / microinverter'],
        ['Так', 'Yes'], ['Ні', 'No'], ['Вибір показників для плиток зберігається лише на цьому телефоні.', 'Your choice of tile readings is stored on this phone only.'],
        ["Знайти інвертор", "Find inverter"],
        ["Пошук перевіряє лише поточну локальну Wi-Fi мережу.", "Discovery checks only your current local Wi-Fi network."],
        ["Збережені інвертори", "Saved inverters"],
        ["Вибрано", "Selected"],
        ["Інвертор {number}", "Inverter {number}"],
        ["Додати інвертор", "Add inverter"],
        ["Закрити список", "Close list"],
        ["Натисни на рядок, щоб підключитися до інвертора.", "Tap a row to connect to that inverter."],
        ["Збережених інверторів ще немає.", "No saved inverters yet."],
        ["Обери збережений інвертор", "Select a saved inverter"],
        ["Підключення…", "Connecting…"],
        ["Скасувати перемикання", "Cancel switch"],
        ["Видалити", "Remove"],
        ["Видалити інвертор {number}", "Remove inverter {number}"],
        ["Видалити інвертор?", "Remove inverter?"],
        ["Застосунок забуде це підключення лише на цьому телефоні.", "The app will forget this connection on this phone only."],
        ["Показники цього інвертора перестануть оновлюватися. Інші збережені підключення залишаться в списку.", "Readings from this inverter will stop. Your other saved connections will stay in the list."],
        ["Цей інвертор уже не збережено", "This inverter is no longer saved"],
        ["Не вдалося видалити інвертор. Спробуй ще раз", "Could not remove the inverter. Try again"],
        ["Інвертори в мережі", "Inverters on the network"],
        ["Перебіг пошуку", "Discovery progress"],
        ["Зупинити пошук", "Stop discovery"],
        ["Повторити пошук", "Search again"],
        ["Відкрити налаштування Wi-Fi", "Open Wi-Fi settings"],
        ["До результатів пошуку", "Back to results"],
        ["Ввести IP та SN вручну", "Enter IP and SN manually"],
        ["Автоматичний пошук", "Automatic discovery"],
        ["Пошук запускається твоєю кнопкою й перевіряє лише поточну локальну мережу: IP-адреси, відповіді логерів і назви від локального DNS. Результати тимчасові й не надсилаються розробнику. Сусідні Wi-Fi мережі та місцезнаходження не скануються.", "Discovery starts when you request it and checks only the current local network: IP addresses, logger responses and names from local DNS. Results are temporary and are not sent to the developer. Nearby Wi-Fi networks and location are not scanned."],
        ["Визначаю підмережу…", "Identifying the subnet…"],
        ["Перевіряю IP-адреси…", "Checking IP addresses…"],
        ["Отримую SN із пакета логера…", "Reading the serial number from the logger…"],
        ["Уточнюю назви пристроїв…", "Checking device names…"],
        ["Пошук завершено", "Discovery complete"],
        ["Пошук обмежено часом. Результати неповні.", "Discovery timed out. Results are incomplete."],
        ["Мережа змінилася. Повтори пошук", "The network changed. Search again"],
        ["Не вдалося завершити пошук. Повтори або введи IP вручну", "Could not complete discovery. Try again or enter the IP manually"],
        ["Не вдалося почати пошук. Перевір дозвіл локальної мережі", "Could not start discovery. Check local network permission"],
        ["Не вдалося визначити Wi-Fi підмережу. Введи IP вручну", "Could not identify the Wi-Fi subnet. Enter the IP manually"],
        ["Пошук призупинено. Натисни «Повторити пошук»", "Discovery paused. Tap Search again"],
        ["Пошук зупинено", "Discovery stopped"],
        ["Доступ не надано. Повтори пошук", "Access denied. Try discovery again"],
        ["Пошук зупинено. Результати неповні", "Discovery stopped. Results are incomplete"],
        ["Пошук доступний у встановленому застосунку", "Discovery is available in the installed app"],
        ["Логер", "Logger"],
        ["Можливий логер", "Possible logger"],
        ["Інший пристрій", "Other device"],
        ["SN із назви · ще не перевірено", "SN from device name · not verified"],
        ["SN із пакета логера", "SN from logger frame"],
        ["SN із відповіді логера", "SN from logger response"],
        ["SN не визначено", "SN not identified"],
        ["Уже додано · SN ще не перевірено", "Already saved · SN not verified"],
        ["Збережена адреса", "Saved address"],
        ["Підключений зараз", "Currently connected"],
        ["Уже додано", "Already saved"],
        ["Новий", "New"],
        ["Логер не знайдено. Повтори пошук або введи IP та SN вручну.", "No logger found. Search again or enter the IP and SN manually."],
        ["SN визначено з назви пристрою; його ще потрібно перевірити підключенням.", "SN comes from the device name; it must still be verified by connecting."],
        ["IP та SN заповнено. Перевір параметри й натисни «Підключитися».", "IP and SN filled in. Check the settings and tap Connect."],
        ["SN не визначено. Введи серійний номер із наклейки логера.", "SN was not identified. Enter the serial number from the logger label."],
        ['Про застосунок', 'About'], ['Головна', 'Home'], ['Інструменти', 'Tools'], ['Локальний моніторинг', 'Local monitoring'],
        ['Додай пристрій для підключення', 'Add a device to connect'], ['Дані ще не отримано', 'No readings yet'], ['Повторити підключення', 'Retry connection'],
        ['Додати пристрій', 'Add device'], ['Підключись до тієї самої локальної Wi-Fi мережі, що й логер.', 'Connect to the same local Wi-Fi network as the logger.'],
        ['Спробувати деморежим', 'View demo'], ['Деморежим без обладнання', 'Demo without hardware'], ['ДЕМО · змодельовані дані', 'DEMO · simulated readings'],
        ['Ці показники не надходять з інвертора.', 'These readings do not come from an inverter.'], ['Вийти з деморежиму', 'Exit demo'],
        ['Закрити підключення', 'Close connection dialog'], ['Локальне підключення до логера. Інтернет для моніторингу не потрібен.', 'Connect locally to your logger. Monitoring does not require internet access.'],
        ['IP логера', 'Logger IP'], ['Серійний номер логера', 'Logger serial number'], ['SN на наклейці логера', 'SN on the logger label'], ['Порт', 'Port'], ['Додатково', 'Advanced'], ['Профіль', 'Profile'], ['Автоматично', 'Automatic'],
        ['1 фаза · варіант 0', 'Single phase · variant 0'], ['1 фаза · варіант 1', 'Single phase · variant 1'], ['1 фаза · варіант 2', 'Single phase · variant 2'], ['3 фази · LV', 'Three phase · LV'], ['3 фази · HV', 'Three phase · HV'], ['1 фаза', 'Single phase'],
        ['Обирай вручну лише відомий сумісний профіль. Варіанти мають різне масштабування.', 'Select a manual profile only if compatibility is known. Variants use different scaling.'], ['Підключитися', 'Connect'],
        ['Доступ до локальної мережі', 'Local network access'], ['ТЕХНіКА потребує доступу до локальної мережі, щоб знаходити логер і читати його поточні показники через Wi-Fi.', 'TEHNIKA needs local network access to find your logger and read its current measurements over Wi-Fi.'], ['Надати доступ', 'Allow access'], ['Скасувати', 'Cancel'], ['Закрити інформацію', 'Close About'],
        ['локальний моніторинг', 'local monitoring'], ['Читання через SolarMan V5 або Modbus TCP. Доступу до керування інвертором немає.', 'Reads current measurements over SolarMan V5 or Modbus TCP. Inverter control is not available.'],
        ['На пристрої зберігаються параметри підключення, профіль і оформлення. Телеметрія не зберігається як історія й автоматично нікуди не надсилається. Локальні протоколи не шифрують дані.', 'Connection settings, profile and appearance are stored on this phone. Telemetry is not recorded as history or automatically sent to developer servers. Local protocol traffic is not encrypted.'],
        ['Конфіденційність', 'Privacy'], ['Розробник: Олександр Грудка · ТЕХНіКА. Застосунок не має акаунтів, реклами, аналітики та серверів розробника.', 'Developer: Oleksandr Hrudka · TEHNIKA. The app has no accounts, ads, analytics or developer servers.'],
        ['IP, SN логера, порт, Unit ID, профіль та оформлення зберігаються лише на цьому телефоні. SN передається обраному тобою логеру у локальних запитах SolarMan V5. Локальні протоколи не шифрують обмін; використовуй довірену Wi-Fi мережу.', 'The logger IP, serial number, port, Unit ID, profile and appearance are stored on this phone. The serial number is sent to your selected logger in local SolarMan V5 requests. Local protocol traffic is not encrypted. Use a trusted Wi-Fi network.'],
        ['Поточні показники оновлюються в пам’яті. Останні зчитані параметри АКБ і режиму роботи зберігаються на телефоні окремо для кожного інвертора. Історія телеметрії не записується. Деморежим використовує змодельовані дані.', 'Live readings are held in memory. The latest battery and work mode settings are saved on this phone separately for each inverter. No telemetry history is recorded. Demo mode uses simulated data.'],
        ['Доступ до локальної мережі потрібен для пошуку та підключення. Дозвіл можна відкликати в Android. У фоні опитування зупиняється. Очистити всі збережені параметри можна через Android → Застосунки → ТЕХНіКА → Сховище → Очистити дані або видаленням застосунку. Резервне копіювання даних Android вимкнено.', 'Local network access is needed for discovery and connection. You can revoke permission in Android. Polling stops in the background. To delete saved settings, use Android → Apps → TEHNIKA → Storage → Clear data, or uninstall the app. Android app data backup is disabled.'],
        ['Для запитів щодо конфіденційності використовуй контакт розробника на сторінці ТЕХНіКА у Google Play.', 'For privacy inquiries, use the developer contact on the TEHNIKA Google Play page.'], ['Редакція: 4 грудня 2026 року.', 'Updated: 4 December 2026.'], ['Джерела та ліцензії', 'Sources and licences'], ['Відкрий для перегляду ліцензій.', 'Expand to view licences.'], ['Не вдалося прочитати локальні ліцензії', 'Could not read local licence information'],
        ['Перевіряю підключення…', 'Checking connection…'], ['Підключення доступне у встановленому застосунку', 'Connecting is available in the installed Android app'], ['Повторюю підключення…', 'Retrying connection…'], ['Доступ не надано. Можна повторити підключення', 'Access denied. You can retry the connection'],
        ['Дозвіл вимкнено в Android. Увімкни його в налаштуваннях застосунку й повтори підключення.', 'Permission is disabled in Android. Enable it in the app settings, then retry.'], ['Підключено', 'Connected'], ['Опитування призупинено', 'Polling paused'], ['Демонстраційний інвертор', 'Demo inverter'], ['Приклад · 1 фаза · 6 кВт', 'Example · single phase · 6 kW'], ['Демо: показники змодельовані', 'Demo: simulated readings'], ['Відновлюю підключення…', 'Reconnecting…'],
        ['Демо · {age} с тому', 'Demo · {age} s ago'], ['Застарілі дані · {age} с тому', 'Stale readings · {age} s ago'], ['Затримка оновлення · {age} с тому', 'Update delayed · {age} s ago'], ['Оновлено · {age} с тому', 'Updated · {age} s ago'],
        ['Налаштування системи', 'System settings'], ['На головний екран', 'Back to dashboard'], ['Налаштування АКБ', 'Battery settings'], ['Режим роботи', 'Work mode'], ['Смартпристрої', 'Smart devices'], ['Налаштування мережі', 'Grid settings'], ['Порт генератора', 'Generator port'], ['Основні налаштування', 'Basic settings'], ['Додаткові функції', 'Advanced functions'], ['Інформація', 'Device information'], ['В розробці', 'In development'],
        ['Оформлення', 'Appearance'], ['Закрити оформлення', 'Close appearance'], ['Вигляд', 'Mode'], ['Авто', 'Auto'], ['Світла', 'Light'], ['Темна', 'Dark'], ['Тема', 'Theme'], ['КЛАСіК', 'Classic'], ['Класика', 'Classic'], ['ТЕХНіКА', 'TEHNIKA'], ['Палітра', 'Palette'], ['Олива', 'Olive'], ['Графіт', 'Graphite'], ['Режим 3D', '3D mode'], ['Сцена', 'Scene'], ['Окремо', 'Separate'], ['Авто — за темою Android', 'Auto follows the Android theme'],
        ['Мережу від’єднано', 'Grid disconnected'], ['Головний екран ТЕХНіКА', 'TEHNIKA dashboard'], ['Оформлення картки', 'Card appearance'], ['Налаштування інвертора', 'Inverter settings'], ['кВт', 'kW'], ['немає даних', 'no data'],
        ['Підключаюсь…', 'Connecting…'], ['Android не надав доступ до локальної мережі', 'Android denied local network access'], ['Android не надав доступ до локальної мережі. Повтори підключення', 'Android denied local network access. Retry the connection'], ['Некоректний вимір. Очікую наступне оновлення', 'Invalid reading. Waiting for the next update'], ['Логер зайнятий. Повторю читання наступним циклом', 'Logger is busy. Will retry in the next cycle'], ['Логер не відповідає. Перевір IP, SN і Wi-Fi', 'Logger is not responding. Check the IP, logger SN and Wi-Fi'], ['Зв’язок перервано. Перевір IP, SN і Wi-Fi', 'Connection lost. Check the IP, logger SN and Wi-Fi'], ['Wi-Fi не підключено. Підключи телефон до мережі логера', 'Wi-Fi is not connected. Connect your phone to the logger network'],
        ['Некоректні параметри підключення', 'Invalid connection settings'], ['Вкажи локальну IP-адресу логера', 'Enter the logger’s local IP address'], ['Вкажи числовий SN логера', 'Enter the logger’s numeric serial number'], ['SN логера має бути від 1 до 4294967295', 'Logger SN must be between 1 and 4294967295'], ['Порт має бути від 1 до 65535', 'Port must be between 1 and 65535'], ['Unit ID має бути від 1 до 247', 'Unit ID must be between 1 and 247'], ['Невідомий профіль', 'Unknown profile'], ['Перевір IP, SN, порт і Unit ID', 'Check the IP, logger SN, port and Unit ID'], ['Потрібен доступ до локальної мережі', 'Local network access is required'], ['Увімкни доступ до локальної мережі в налаштуваннях Android', 'Enable local network access in Android app settings'], ['Доступ не надано. Повтори підключення, коли будеш готовий', 'Access denied. Retry when you are ready'],
        ['SN відповіді не збігається зі SN логера', 'The response serial number does not match the logger SN'], ['Тип пристрою не розпізнано. Обери сумісний профіль вручну', 'Device type not recognised. Select a compatible profile manually'], ['Фазність не відповідає профілю', 'The number of phases does not match the profile'], ['Неповна відповідь ідентифікації', 'Incomplete device identification response'], ['Не визначено фазність або кількість MPPT. Автоматичне читання зупинено', 'Could not identify the phases or MPPT count. Automatic reading stopped'],
        ['Логер відхилив читання: Modbus exception {code}', 'Logger rejected the read request: Modbus exception {code}'], ['Помилка підключення. Перевір параметри й повтори спробу', 'Connection error. Check the settings and retry'], ['Мова', 'Language'],
        ['Конфігурація', 'Configuration'],
        ['Інтервал опитування', 'Polling interval'],
        ['Спрощений режим', 'Simple mode'],
        ['Панель керування', 'Control panel'],
        ['5 с', '5 s'],
        ['60 с', '60 s'],
        ['Зберегти', 'Save'],
        ['Пароль', 'Password'],
        ['Назад', 'Back'],
        ['Відновити зв’язок', 'Reconnect'],
        ['Не обрано', 'Not selected'],
        ['Кількість плиток', 'Number of tiles'],
        ['Інвертор не додано', 'No inverter added'],
        ['IP-адреса', 'IP address'],
        ['Unit ID', 'Unit ID'],
        ['SN логера', 'Logger serial number'],
        ['SN інвертора', 'Inverter serial number'],
        ['Профіль інвертора', 'Inverter profile'],
        ['Номінальна потужність', 'Rated power'],
        ['{seconds} с', '{seconds} s'],
        ['Увімкнути', 'Enable'],
        ['Вийти зі спрощеного режиму', 'Exit simple mode'],
        ['Вийти', 'Exit'],
        ['Введи пароль для виходу зі спрощеного режиму.', 'Enter the password to exit simple mode.'],
        ['Введи пароль, щоб увімкнути спрощений режим.', 'Enter the password to enable simple mode.'],
        ['Неправильний пароль.', 'Incorrect password.'],
        ['Інвертор змінився. Відкрий конфігурацію ще раз.', 'The inverter has changed. Open configuration again.'],
        ['Дія доступна у встановленому застосунку.', 'This action is available in the installed app.']
    ];
    const english = Object.fromEntries(pairs);
    let manual = null, lang = 'uk';
    try {
        const saved = localStorage.getItem('tehnika-language');
        if (saved === 'uk' || saved === 'en')
            manual = saved;
    }
    catch (_a) { }
    const normalise = value => String(value || '').toLowerCase().split(/[-_]/)[0] === 'uk' ? 'uk' : 'en';
    lang = manual || normalise(navigator.language);
    function t(key, values = {}) { let value = lang === 'en' ? (english[key] || key) : key; for (const [name, text] of Object.entries(values))
        value = value.split('{' + name + '}').join(String(text)); return value; }
    function apply(root = document) {
        if (root === document)
            document.documentElement.lang = lang;
        for (const node of root.querySelectorAll('[data-i18n]'))
            node.textContent = t(node.dataset.i18n);
        for (const [attr, key] of [['aria-label', 'i18nAria'], ['placeholder', 'i18nPlaceholder']])
            for (const node of root.querySelectorAll('[data-' + key.replace(/[A-Z]/g, c => '-' + c.toLowerCase()) + ']'))
                node.setAttribute(attr, t(node.dataset[key]));
        for (const node of root.querySelectorAll('[data-language]'))
            node.setAttribute('aria-pressed', String(node.dataset.language === lang));
    }
    function update(value) { const next = normalise(value); if (next === lang) {
        apply();
        return;
    } lang = next; apply(); window.dispatchEvent(new Event('languagechange')); }
    function choose(value) { if (value !== 'uk' && value !== 'en')
        return; manual = value; try {
        localStorage.setItem('tehnika-language', value);
    }
    catch (_a) { } update(value); }
    function system(value) { if (!manual)
        update(value); }
    function message(value) { const raw = String(value || ''); if (Object.prototype.hasOwnProperty.call(english, raw))
        return t(raw); const exception = raw.match(/^Логер відхилив читання: Modbus exception (\d+)$/); if (exception)
        return t('Логер відхилив читання: Modbus exception {code}', { code: exception[1] }); return t('Помилка підключення. Перевір параметри й повтори спробу'); }
    window.I18n = { t, apply, choose, system, message, get language() { return lang; }, get locale() { return lang === 'uk' ? 'uk-UA' : 'en-GB'; }, entries: pairs };
    apply();
    for (const b of document.querySelectorAll('[data-language]'))
        b.addEventListener('click', () => choose(b.dataset.language));
})();
