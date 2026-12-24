/* Local-only UK/EN strings. No network or external translation service. */
(() => {
    'use strict';
    var _a;
    const pairs = [
        ['Логер недоступний за збереженою адресою. Перевір Wi-Fi або VPN.', 'The logger is unreachable at its saved address. Check Wi-Fi or VPN.'],
        ['Знайти логер', 'Find logger'],
        ['Пошук завершено не повністю. Спробуй ще раз.', 'The search was incomplete. Try again.'],
        ['Пошук збереженого логера', 'Find saved logger'],
        ['Шукаємо за серійним номером у Wi-Fi та через активний VPN.', 'Looking for the saved serial number on Wi-Fi and any active VPN.'],
        ['Кілька збігів за серійним номером. Збережену адресу не змінено.', 'Several results match the serial number. The saved address is unchanged.'],
        ['Збережений логер не знайдено. Перевір мережу й живлення логера.', 'Saved logger not found. Check its network connection and power.'],
        ['Адреса не змінилася. Натисни на логер, щоб повторити підключення.', 'The address is unchanged. Tap the logger to reconnect.'],
        ['Знайдено нову адресу. Натисни на логер для перевірки підключення.', 'New address found. Tap the logger to verify the connection.'],
        ['З’єднання скинуто. Перевір мережу й доступ до логера', 'Connection reset. Check the network and access to the logger.'],
        ['З’єднання перервано. Перевір мережу й повтори спробу', 'Connection aborted. Check the network and try again.'],
        ['Логер перестав відповідати. Перевір мережу й доступ до логера', 'The logger stopped responding. Check the network and access to the logger.'],
        ['Не вимикати екран', 'Keep screen on'],
        ['За системними налаштуваннями', 'Use device settings'],
        ['Завжди', 'Always'],
        ['Залишилося', 'Time left'],
        ['Зупинити таймер', 'Stop timer'],
        ['Підключення відхилено. Перевір IP, порт і локальний доступ до логера', 'Connection refused. Check the IP address, port and local access to the logger.'],
        ['Немає маршруту до логера. Перевір Wi-Fi або VPN', 'No route to the logger. Check Wi-Fi or VPN.'],
        ['Час підключення вичерпано. Перевір IP, порт і мережу', 'Connection timed out. Check the IP address, port and network.'],
        ['Логер не відповів вчасно. Перевір протокол і Unit ID', 'The logger did not respond in time. Check the protocol and Unit ID.'],
        ['Логер не відповів вчасно. Перевір протокол і SN логера', 'The logger did not respond in time. Check the protocol and logger serial number.'],
        ['Некоректна адреса у відповіді. Перевір Unit ID', 'Unexpected address in the response. Check the Unit ID.'],
        ['Некоректна відповідь. Перевір протокол і порт', 'Invalid response. Check the protocol and port.'],
        ['Логер закрив з’єднання. Перевір інші підключення до нього', 'The logger closed the connection. Check for other active connections to it.'],
        ['Не вдалося підключитися. Перевір IP, порт і мережу', 'Could not connect. Check the IP address, port and network.'],
        ['Як у системі', 'Use system language'],
        ['Про пристрій', 'Device information'], ['Про групу', 'Group information'],
        ['АКБ на екрані', 'Battery display'], ['Інвертори', 'Inverters'], ['Інвертори й групи', 'Inverters and groups'],
        ['Зв’язок і діагностика', 'Connection and diagnostics'], ['Звіт про з’єднання', 'Connection report'],
        ['Для групи збережи два інвертори.', 'Save two inverters to create a group.'],
        ['Перший інвертор', 'First inverter'], ['Нове', 'New'],
        ['Стиль смуги й плиток', 'Strip and tile style'], ['Лінія', 'Line'], ['Сегменти', 'Segments'], ['Заливка', 'Fill'],
        ['Переглянути звіт про з’єднання', 'View connection report'],
        ['Wi-Fi вимкнено', 'Wi-Fi is off'],
        ['Увімкни Wi-Fi та підключи телефон до тієї самої мережі, що й логер.', 'Turn on Wi-Fi and connect your phone to the same network as the logger.'],
        ['Пізніше', 'Later'],
        ['Відкрий налаштування Wi-Fi вручну.', 'Open Wi-Fi settings manually.'],
        ['Тип пристрою не відповідає профілю', 'Device type does not match the profile'],
        ['Цей тип пристрою поки не підтримується', 'This device type is not supported yet'],
        ['Зв’язок є. Тип пристрою вказує на три фази · LV. Звір із моделлю та підтвердь профіль.', 'Connected. Device type suggests three-phase LV. Check your model and confirm the profile.'],
        ['{age} с тому', '{age}s ago'],
        ['Потрібен профіль', 'Select profile'],
        ['Потрібен дозвіл', 'Permission needed'],
        ['Очікуємо', 'Waiting'],
        ['Група {kw} кВт', 'Group {kw} kW'],
        ['Остання сума {age} с тому', 'Last total {age} s ago'],
        ['Очікуємо спільний цикл', 'Waiting for matching readings'],
        ['Якщо один інвертор уже показує загальну потужність, вибери його для цього показника.', 'If one inverter already reports the combined power, select it for that reading.'],
        ['Значки на плитках', 'Tile icons'],
        ['Компактний вигляд', 'Compact layout'],
        ["Під час пошуку застосунок перевіряє локальну мережу Wi-Fi. За активного VPN він також шукає логери SolarMan у доступних приватних підмережах і за збереженими адресами. Введена підмережа VPN зберігається на телефоні. Її можна видалити кнопкою «Забути підмережу». Результати пошуку не надсилаються розробнику. Якщо зв’язок зі збереженим SolarMan V5 зник, застосунок може перевірити локальну мережу Wi-Fi, щоб знайти той самий логер за серійним номером. Нова адреса зберігається тільки після підтвердження пристрою й отримання показників. Для VPN та Modbus TCP автоматичну заміну адреси вимкнено.", "When you start discovery, the app checks the local Wi-Fi network. With an active VPN it also looks for SolarMan loggers on reachable private subnets and at saved addresses. A VPN subnet you enter is stored on your phone. Tap “Forget subnet” to remove it. Search results are not sent to the developer. If a saved SolarMan V5 stops responding, the app may check the local Wi-Fi network for the same logger by serial number. A new address is saved only after confirming the device and receiving readings. Automatic address changes are disabled for VPN and Modbus TCP."],
        ['Час розряду лише без мережі', 'Show discharge time only when off-grid'],
        ['Резерв АКБ', 'Battery reserve'],
        ['Показник на картці', 'Reading on the card'], ['Змінити показник АКБ', 'Change battery reading'],
        ['Заряд (%)', 'Charge (%)'], ['Напруга (В)', 'Voltage (V)'], ['Заряд + напруга', 'Charge + voltage'],
        ['Торкнися цифр над АКБ, щоб змінити показник.', 'Tap the numbers above the battery to change the reading.'],
        ['Відсоток заряду (SOC) передає інвертор. Без зв’язку з BMS це може бути його оцінка. Застосунок не розраховує заряд за напругою.', 'The inverter reports the state of charge (SOC). Without a BMS connection, it may be an estimate by the inverter. The app does not calculate charge from voltage.'],
        ['У режимі «Сума» показуємо середній заряд, якщо обидва інвертори передають доступний SOC.', 'In sum mode, the average charge is shown when both inverters provide usable SOC readings.'],
        ['Час АКБ', 'Battery time'], ['Показувати час АКБ', 'Show battery time'],
        ['Розрахунковий час АКБ', 'Estimated battery time'], ['Розрахункові показники', 'Calculated readings'], ['Розрахунок у застосунку', 'Calculated in the app'],
        ['Під час заряду — до підтвердженої цілі TOU для мережі або до 100%. Під час розряду — до Shutdown. При підтримці заряду від мережі — резерв за LOAD. Ємність — з налаштувань інвертора.', 'While charging: until a confirmed grid TOU goal or 100%. While discharging: until Shutdown. Grid maintenance charging shows LOAD-based reserve. Capacity comes from inverter settings.'],
        ['Логер не відповів через Wi-Fi та системний маршрут. Перевір збережений IP і доступ до локальної мережі у VPN.', 'Logger unreachable over Wi-Fi and the default route. Check its saved IP and local network access in your VPN.'],
        ['Логер не відповів. Перевір IP, порт і доступ VPN до мережі логера.', 'The logger did not respond. Check the IP, port and VPN access to the logger network.'],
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
        ["Кількість MPPT невідома. Сумарна потужність PV недоступна.", "MPPT count unknown. Total solar power unavailable."],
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
        ["MPPT не визначено. Показники PV недоступні.", "MPPT count unknown. PV readings are unavailable."],
        ["Профіль збережеться після успішної перевірки показників.", "The profile is saved after readings are successfully verified."],
        ["Застосувати", "Apply"],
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
        ['Додаткові показники', 'Extra readings'], ['Вибір показника', 'Choose reading'], ['Пошук за назвою або регістром', 'Search by name or register'], ['Усі показники профілю', 'All profile readings'], ['Лише читання', 'Read only'],
        ['Плитка {number}', 'Tile {number}'], ['Обрати показник для плитки {number}', 'Choose a reading for tile {number}'], ['Очистити плитку', 'Clear tile'], ['Обраний показник', 'Selected reading'],
        ['Підключи інвертор, щоб обирати показники.', 'Connect an inverter to choose readings.'], ['Чекаю на каталог поточного інвертора.', 'Waiting for readings from this inverter.'], ['Натисни на показник, щоб додати його до плитки.', 'Tap a reading to add it to the tile.'], ['За цим пошуком нічого не знайдено.', 'No matching readings.'],
        ['Очікуємо дані', 'Waiting for data'], ['Недоступно для цього профілю', 'Unavailable for this profile'], ['Рег. {registers}', 'Reg. {registers}'], ['Інші показники', 'Other readings'],
        ['Зчитую значення…', 'Reading values…'], ['Не вдалося отримати значення', 'No reading available'], ['Разове зчитування. Сутність можна обрати вже зараз.', 'Reading once. You can select an entity now.'],
        ['Температури', 'Temperatures'], ['Сонячні панелі', 'Solar panels'], ['Мережа', 'Grid'], ['Акумулятор', 'Battery'], ['Акумулятор {number}', 'Battery {number}'], ['Навантаження', 'Load'], ['Енергія', 'Energy'], ['Стан і параметри', 'State and parameters'], ['Параметри', 'Parameters'], ['Вихід', 'Output'], ['ДБЖ', 'UPS'], ['Параметри мережі', 'Grid parameters'], ['Генератор / Smart Load / мікроінвертор', 'Generator / Smart Load / microinverter'],
        ['Так', 'Yes'], ['Ні', 'No'], ['Вибір показників для плиток зберігається лише на цьому телефоні.', 'Your choice of tile readings is stored on this phone only.'],
        ["Знайти інвертор", "Find inverter"],
        ["Ввести IP для Modbus TCP", "Enter IP for Modbus TCP"],
        ["SolarMan V5 шукає у Wi-Fi та через активний VPN.", "SolarMan V5 searches Wi-Fi and any active VPN."],
        ["Bluetooth потрібен для пошуку поруч і читання показників, поки застосунок відкритий. Android 8–11 запитує доступ до місцезнаходження для пошуку. Застосунок не визначає координат. Для паузи між читаннями телефон зберігає Bluetooth-адресу й час останньої спроби. Після натискання «Підключити й зберегти» на телефоні також зберігаються ідентифікатор і параметри інвертора. Видалити підключення можна в меню «Інвертори й групи».", "Bluetooth is used to find nearby devices and read measurements while the app is open. Android 8–11 asks for location permission for scanning. The app does not determine your coordinates. The phone stores the Bluetooth address and the time of the last attempt to space out readings. Tapping “Connect and save” also stores the inverter identifier and profile on the phone. You can remove the connection in Inverters and groups."],
        ["Пошук SolarMan V5", "Search SolarMan V5"],
        ["Пошук Modbus TCP", "Search Modbus TCP"],
        ["Підмережа VPN", "VPN subnet"],
        ["Віддалена мережа", "Remote network"],
        ["Збережеться на телефоні для наступних пошуків через VPN.", "Saved on this phone for future VPN searches."],
        ["Зберегти й повторити пошук", "Save and search again"],
        ["Забути підмережу", "Forget subnet"],
        ["Вкажи приватну підмережу від /22 до /32, наприклад 192.168.7.0/24.", "Enter a private subnet from /22 to /32, e.g. 192.168.7.0/24."],
        ["Шукаю логери…", "Looking for loggers…"],
        ["VPN не надав окремої підмережі.", "VPN did not provide a specific subnet."],
        ["Перевірено частину адрес.", "Only some addresses could be checked."],
        ["Пошук у Wi-Fi та через активний VPN.", "Search Wi-Fi and the active VPN."],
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
        ['Додати пристрій', 'Add device'], ['Підключись до мережі логера через Wi-Fi або VPN.', 'Connect to the logger network over Wi-Fi or VPN.'],
        ['Спробувати деморежим', 'View demo'], ['Деморежим без обладнання', 'Demo without hardware'], ['ДЕМО · змодельовані дані', 'DEMO · simulated readings'],
        ['Ці показники не надходять з інвертора.', 'These readings do not come from an inverter.'], ['Вийти з деморежиму', 'Exit demo'],
        ['Закрити підключення', 'Close connection dialog'], ['Введи IP та SN логера. Для іншої мережі потрібен доступ до неї через VPN або роутер.', 'Enter the logger IP and SN. For another network, you need access through a VPN or router.'],
        ['IP логера', 'Logger IP'], ['Серійний номер логера', 'Logger serial number'], ['SN на наклейці логера', 'SN on the logger label'], ['Порт', 'Port'], ['Додатково', 'Advanced'], ['Профіль', 'Profile'], ['Автоматично', 'Automatic'],
        ['1 фаза · варіант 0', 'Single phase · variant 0'], ['1 фаза · варіант 1', 'Single phase · variant 1'], ['1 фаза · варіант 2', 'Single phase · variant 2'], ['3 фази · LV', 'Three phase · LV'], ['3 фази · HV', 'Three phase · HV'], ['1 фаза', 'Single phase'],
        ['Обирай вручну лише відомий сумісний профіль. Варіанти мають різне масштабування.', 'Select a manual profile only if compatibility is known. Variants use different scaling.'], ['Підключитися', 'Connect'],
        ['Доступ до локальної мережі', 'Local network access'], ['ТЕХНіКА потребує доступу до локальної мережі, щоб знаходити логер і читати його поточні показники через Wi-Fi.', 'TEHNIKA needs local network access to find your logger and read its current measurements over Wi-Fi.'], ['Надати доступ', 'Allow access'], ['Скасувати', 'Cancel'], ['Закрити інформацію', 'Close About'],
        ['локальний моніторинг', 'local monitoring'], ['Читання через SolarMan V5 або Modbus TCP. Доступу до керування інвертором немає.', 'Reads current measurements over SolarMan V5 or Modbus TCP. Inverter control is not available.'],
        ['На пристрої зберігаються параметри підключення, профіль і оформлення. Телеметрія не зберігається як історія й автоматично нікуди не надсилається. Локальні протоколи не шифрують дані.', 'Connection settings, profile and appearance are stored on this phone. Telemetry is not recorded as history or automatically sent to developer servers. Local protocol traffic is not encrypted.'],
        ['Конфіденційність', 'Privacy'], ['Розробник: Олександр Грудка · ТЕХНіКА. Застосунок не має акаунтів, реклами, аналітики та серверів розробника.', 'Developer: Oleksandr Hrudka · TEHNIKA. The app has no accounts, ads, analytics or developer servers.'],
        ['IP, SN логера, порт, Unit ID, профіль та оформлення зберігаються лише на цьому телефоні. SN передається обраному тобою логеру у локальних запитах SolarMan V5. Локальні протоколи не шифрують обмін; використовуй довірену Wi-Fi мережу.', 'The logger IP, serial number, port, Unit ID, profile and appearance are stored on this phone. The serial number is sent to your selected logger in local SolarMan V5 requests. Local protocol traffic is not encrypted. Use a trusted Wi-Fi network.'],
        ['Поточні показники оновлюються в пам’яті. Якщо додано віджет, останні показники та час зчитування також зберігаються на пристрої для показу на домашньому екрані. Останні зчитані параметри АКБ і режиму роботи зберігаються на телефоні окремо для кожного інвертора. Історія телеметрії не записується. Деморежим використовує змодельовані дані.', 'Live readings are held in memory. If you add a widget, the latest readings and their timestamp are also saved on your device for display on the home screen. The latest battery and work mode settings are saved on this phone separately for each inverter. No telemetry history is recorded. Demo mode uses simulated data.'],
        ['Доступ до локальної мережі потрібен для пошуку та підключення. Дозвіл можна відкликати в Android. Після згортання застосунку автоматичне опитування зупиняється. Стрілка на віджеті запускає разове зчитування. Очистити всі збережені параметри можна через Android → Застосунки → ТЕХНіКА → Сховище → Очистити дані або видаленням застосунку. Резервне копіювання даних Android вимкнено.', 'Local network access is needed for discovery and connection. You can revoke permission in Android. Automatic polling stops in the background. Tapping the widget refresh button requests a single update. To delete saved settings, use Android → Apps → TEHNIKA → Storage → Clear data, or uninstall the app. Android app data backup is disabled.'],
        ['Для запитів щодо конфіденційності використовуй контакт розробника на сторінці ТЕХНіКА у Google Play.', 'For privacy inquiries, use the developer contact on the TEHNIKA Google Play page.'], ["«Зібрати паспорт» створює ZIP із показниками, налаштуваннями, локальними позначками пристроїв, історією до 8 пошуків і 100 подій поточного сеансу та вибраним фото етикетки. Історія може містити спроби підключення до інших пристроїв. Перевір, які номери видно на фото. Застосунок зберігає ZIP у приватному кеші, обмежує доступ до нього 24 годинами й видаляє прострочені файли під час очищення. Ти самостійно обираєш, кому надіслати паспорт.", "Collect passport creates a ZIP with readings, settings, local device labels, up to 8 searches and 100 events from the current session, plus your photo of the nameplate. The history may include attempts to connect to other devices. Check which numbers are visible in the photo. The app keeps the ZIP in its private cache, limits access to 24 hours and deletes expired files during cleanup. You choose who receives the passport."], ['Оновлено 22 грудня 2026 року.', 'Updated 22 December 2026.'], ['Джерела та ліцензії', 'Sources and licences'], ['Відкрий для перегляду ліцензій.', 'Expand to view licences.'], ['Не вдалося прочитати локальні ліцензії', 'Could not read local licence information'],
        ['Перевіряю підключення…', 'Checking connection…'], ['Підключення доступне у встановленому застосунку', 'Connecting is available in the installed Android app'], ['Повторюю підключення…', 'Retrying connection…'], ['Доступ не надано. Можна повторити підключення', 'Access denied. You can retry the connection'],
        ['Дозвіл вимкнено в Android. Увімкни його в налаштуваннях застосунку й повтори підключення.', 'Permission is disabled in Android. Enable it in the app settings, then retry.'], ['Підключено', 'Connected'], ['Опитування призупинено', 'Polling paused'], ['Демонстраційний інвертор', 'Demo inverter'], ['Приклад · 1 фаза · 6 кВт', 'Example · single phase · 6 kW'], ['Демо: показники змодельовані', 'Demo: simulated readings'], ['Відновлюю підключення…', 'Reconnecting…'],
        ['Демо · {age} с тому', 'Demo · {age} s ago'], ['Застарілі дані · {age} с тому', 'Stale readings · {age} s ago'], ['Затримка оновлення · {age} с тому', 'Update delayed · {age} s ago'], ['Оновлено · {age} с тому', 'Updated · {age} s ago'],
        ['Налаштування системи', 'System settings'], ['На головний екран', 'Back to dashboard'], ['Налаштування АКБ', 'Battery settings'], ['Режим роботи', 'Work mode'], ['Смартпристрої', 'Smart devices'], ['Налаштування мережі', 'Grid settings'], ['Порт генератора', 'Generator port'], ['Основні налаштування', 'Basic settings'], ['Додаткові функції', 'Advanced functions'], ['Інформація', 'Device information'], ['В розробці', 'In development'],
        ['Оформлення', 'Appearance'], ['Закрити оформлення', 'Close appearance'], ['Вигляд', 'Mode'], ['Авто', 'Auto'], ['Світла', 'Light'], ['Темна', 'Dark'], ['Тема', 'Theme'], ['КЛАСіК', 'Classic'], ['Класика', 'Classic'], ['ТЕХНіКА', 'TEHNIKA'], ['Палітра', 'Palette'], ['Олива', 'Olive'], ['Графіт', 'Graphite'], ['Режим 3D', '3D mode'], ['Сцена', 'Scene'], ['Окремо', 'Separate'], ['Авто — за темою Android', 'Auto follows the Android theme'],
        ['Мережу від’єднано', 'Grid disconnected'], ['Головний екран ТЕХНіКА', 'TEHNIKA dashboard'], ['Оформлення картки', 'Card appearance'], ['Налаштування інвертора', 'Inverter settings'], ['кВт', 'kW'], ['немає даних', 'no data'],
        ['Підключаюсь…', 'Connecting…'], ['Android не надав доступ до локальної мережі', 'Android denied local network access'], ['Android не надав доступ до локальної мережі. Повтори підключення', 'Android denied local network access. Retry the connection'], ['Некоректний вимір. Очікую наступне оновлення', 'Invalid reading. Waiting for the next update'], ['Логер зайнятий. Повторю читання наступним циклом', 'Logger is busy. Will retry in the next cycle'], ['Логер не відповідає. Перевір IP, SN і Wi-Fi', 'Logger is not responding. Check the IP, logger SN and Wi-Fi'], ['Зв’язок перервано. Перевір IP, SN і Wi-Fi', 'Connection lost. Check the IP, logger SN and Wi-Fi'], ['Wi-Fi не підключено. Підключи телефон до мережі логера', 'Wi-Fi is not connected. Connect your phone to the logger network'],
        ['Некоректні параметри підключення', 'Invalid connection settings'], ['Вкажи локальну IP-адресу логера', 'Enter the logger’s local IP address'], ['Вкажи числовий SN логера', 'Enter the logger’s numeric serial number'], ['SN логера має бути від 1 до 4294967295', 'Logger SN must be between 1 and 4294967295'], ['Порт має бути від 1 до 65535', 'Port must be between 1 and 65535'], ['Unit ID має бути від 1 до 247', 'Unit ID must be between 1 and 247'], ['Невідомий профіль', 'Unknown profile'], ['Перевір IP, SN, порт і Unit ID', 'Check the IP, logger SN, port and Unit ID'], ['Потрібен доступ до локальної мережі', 'Local network access is required'], ['Увімкни доступ до локальної мережі в налаштуваннях Android', 'Enable local network access in Android app settings'], ['Доступ не надано. Повтори підключення, коли будеш готовий', 'Access denied. Retry when you are ready'],
        ['Вибрана модель не збігається з даними інвертора. Звір маркування або вибери Авто.', 'The selected model does not match the inverter. Check the nameplate or choose Automatic.'],
        ['SN відповіді не збігається зі SN логера', 'The response serial number does not match the logger SN'], ['Тип пристрою не розпізнано. Обери сумісний профіль вручну', 'Device type not recognised. Select a compatible profile manually'], ['Фазність не відповідає профілю', 'The number of phases does not match the profile'], ['Неповна відповідь ідентифікації', 'Incomplete device identification response'], ['Не визначено фазність або кількість MPPT. Автоматичне читання зупинено', 'Could not identify the phases or MPPT count. Automatic reading stopped'],
        ['Логер відхилив читання: Modbus exception {code}', 'Logger rejected the read request: Modbus exception {code}'], ['Помилка підключення. Перевір параметри й повтори спробу', 'Connection error. Check the settings and retry'], ['Мова', 'Language'],
        ['Конфігурація', 'Configuration'],
        ['Інтервал опитування', 'Polling interval'],
        ['Спрощений режим', 'Simple mode'],
        ['Панель керування', 'Control panel'],
        ['Шкала', 'Scale'],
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
    for (const row of [["Політика конфіденційності", "Privacy policy"], ["Ваш Deye під рукою", "Your inverter at hand"], ["Ввести IP та SN вручну", "Enter IP and SN manually"], ["Демо працює без інвертора й без мережі.", "No inverter or network access needed for the demo."], ["Код режиму", "Mode code"], ["Введи код, з яким увімкнули спрощений режим.", "Enter the code used to enable simple mode."], ["Введи 5555, щоб увімкнути спрощений режим. Для виходу використай той самий код.", "Enter 5555 to enable simple mode. Use the same code to exit."], ["Що спробувати", "Things to try"], ["Неправильний код.", "Incorrect code."], ["Навігація", "Navigation"], ["Застосунок тримає в пам’яті до 100 подій сеансу. У звіті TXT є версія застосунку, відносний час, тривалість етапів, тип з’єднання, стан Wi-Fi і VPN, коди помилок, результати пошуку та повторних спроб. У ньому немає IP-адрес, назв мереж, серійних номерів, імен пристроїв чи показників. Звіт про з’єднання добровільний. Переглянь його й скасуй або натисни «Поділитися файлом…». Тільки тоді створюється копія в приватному кеші. Через 15 хвилин застосунок припиняє видавати файл і видаляє його під час очищення кешу, зокрема після перезапуску. Ти обираєш застосунок і одержувача. Обраний сервіс може показати одержувачу твій профіль і зберегти власну копію.", "The app keeps up to 100 session events in memory. The TXT includes the app version, relative times, durations, connection type, Wi-Fi and VPN status, error codes, search and retry results. It excludes IP addresses, network and device names, serial numbers and readings. Sharing is optional. Preview and cancel or tap “Share file…” to create a copy in the private cache. After 15 minutes the app stops serving the file and removes it during cleanup, including on restart. You choose the app and recipient. That service may show your profile to the recipient and keep its own copy."], ["Щоб видалити інвертор, відкрий «Інвертори й групи» та натисни ⋮ біля назви. Щоб видалити всі місцеві дані, очисть сховище застосунку в Android або видали застосунок. Копії, якими ти вже поділився, залишаються в одержувачів.", "To remove an inverter, open Inverters and groups and tap ⋮ next to its name. To remove all local data, clear app storage in Android or uninstall the app. Recipients retain copies you previously shared."], ["З питань конфіденційності пишіть на hrudkaauto@gmail.com.", "For privacy questions, contact hrudkaauto@gmail.com."]])
        if (!pairs.some(([k]) => k === row[0]))
            pairs.push(row);
    for (const row of [
        [
            "Перегляд звіту",
            "Report preview"
        ],
        [
            "Питання щодо конфіденційності та видалення даних можна надіслати на hrudkaauto@gmail.com.",
            "For privacy and deletion questions, contact hrudkaauto@gmail.com."
        ],
        [
            "Групи інверторів",
            "Inverter groups"
        ],
        [
            "Історія змін",
            "Release history"
        ],
        [
            "Що перевірити",
            "What to test"
        ],
        [
            "Показник",
            "Reading"
        ],
        [
            "Змінити показник",
            "Change reading"
        ],
        [
            "Утримуй плитку, щоб змінити показник  ×",
            "Touch and hold a tile to change its reading  ×"
        ],
        [
            "Щоб створити групу, збережи два інвертори. У списку відкрий меню потрібного інвертора та вибери групування.",
            "Save two inverters to create a group. Open an inverter’s menu in the saved list and choose the group option."
        ],
        [
            "Ліворуч — у мережу, праворуч — з мережі.",
            "Left is export. Right is import."
        ],
        [
            "Ліворуч — заряд, праворуч — розряд.",
            "Left is charging. Right is discharging."
        ],
        [
            "Центр шкали — 230 В.",
            "The centre of the scale is 230 V."
        ],
        [
            "Сонце",
            "Solar"
        ],
        [
            "АКБ",
            "Battery"
        ],
        [
            "Відсутня",
            "Disconnected"
        ],
        [
            "Із мережі",
            "Import"
        ],
        [
            "У мережу",
            "Export"
        ],
        [
            "Розряд",
            "Discharging"
        ],
        [
            "Заряд",
            "Charging"
        ],
        [
            "Напруга",
            "Voltage"
        ],
        [
            "Струм",
            "Current"
        ],
        [
            "Темп.",
            "Temp."
        ],
        [
            "Частота",
            "Frequency"
        ],
        [
            "За день",
            "Today"
        ],
        [
            "Вт",
            "W"
        ],
        [
            "В",
            "V"
        ],
        [
            "А",
            "A"
        ],
        [
            "Гц",
            "Hz"
        ],
        [
            "кВт·год",
            "kWh"
        ],
        [
            "Розширена плитка {number}",
            "Expanded tile {number}"
        ],
        [
            "Вибери показник. Плитки поміняються місцями.",
            "Choose a reading to swap the tiles."
        ],
        [
            "Дані першого інвертора групи",
            "Readings from the first inverter in the group"
        ],
        [
            "Змінити плитку",
            "Change tile"
        ],
        [
            "Заряд АКБ",
            "Battery charge"
        ],
        [
            "Стан підключення",
            "Connection status"
        ],
        [
            "З’єднання…",
            "Connecting…"
        ],
        [
            "Немає зв’язку",
            "Disconnected"
        ],
        [
            "Затримка",
            "Delayed"
        ],
        [
            "Демо",
            "Demo"
        ],
        [
            "Читання даних",
            "Data readings"
        ],
        [
            "Уточнено показники TOU, нульові лічильники та визначення профілів.",
            "Improved TOU readings, zero readings and profile detection."
        ],
        [
            "Звірити пороги SOC із дисплеєм.",
            "Compare the SOC thresholds with the inverter display."
        ],
        [
            "Генератор та час АКБ",
            "Generator and battery time"
        ],
        [
            "Додано порт GEN, Smart Load, Microinverter і першу оцінку часу АКБ.",
            "Added GEN port, Smart Load, Microinverter and the first battery time estimate."
        ],
        [
            "Звірити режим порту.",
            "Check the port mode."
        ],
        [
            "Сумісність LP1",
            "LP1 compatibility"
        ],
        [
            "Покращено підключення LP1. Час АКБ можна було додати як плитку.",
            "Improved LP1 connectivity and added battery time as a tile option."
        ],
        [
            "Перевірити підключення однофазної моделі.",
            "Check connectivity on a single-phase inverter."
        ],
        [
            "Меню АКБ",
            "Battery menu"
        ],
        [
            "Додано перегляд лімітів та оцінку резерву за поточним навантаженням.",
            "Added battery limits and a runtime estimate based on the current load."
        ],
        [
            "Зіставити струми з інвертором.",
            "Compare current readings with the inverter."
        ],
        [
            "Горизонтальний режим",
            "Landscape view"
        ],
        [
            "Оновлено меню Т, підтримку Voltage та середній SOC у групі.",
            "Updated the T menu, voltage mode and the group SOC average."
        ],
        [
            "Повернути телефон горизонтально.",
            "Rotate the phone to landscape."
        ],
        [
            "Смуга часу АКБ",
            "Battery time strip"
        ],
        [
            "Час перенесено з плиток під LCD. Враховано активну ціль TOU за підтвердженого заряду від мережі.",
            "Moved battery time from tiles to a strip below the LCD. Confirmed grid charging now uses the active TOU target."
        ],
        [
            "Звірити прогноз із ціллю TOU.",
            "Compare the estimate with the active TOU target."
        ],
        [
            "До дев’яти плиток",
            "Up to nine tiles"
        ],
        [
            "Пришвидшено появу часу АКБ, додано відновлення зв’язку з локальним логером V5.",
            "Battery time appears earlier. Added local recovery for a V5 logger."
        ],
        [
            "Зменшити й відновити кількість плиток.",
            "Reduce the tile count, then restore it."
        ],
        [
            "Значки та шкали",
            "Icons and scales"
        ],
        [
            "Додано 30 значків, компактний режим і спільні стилі шкал.",
            "Added 30 icons, compact mode and shared scale styles."
        ],
        [
            "Перевірити підбір значків.",
            "Try the icon picker."
        ],
        [
            "Енергія АКБ",
            "Battery energy"
        ],
        [
            "Оновлено шапку, навігацію, шкали окремих плиток і перевірку потужності GRID та LOAD. Додано оцінку кВт·год.",
            "Updated the header, navigation and individual tile scales. Improved GRID and LOAD power checks and added a kWh estimate."
        ],
        [
            "Звірити енергію зі станом заряду.",
            "Compare the energy estimate with the battery state of charge."
        ],
        [
            "Перевірити окремі шкали.",
            "Check the per-tile scales."
        ],
        [
            "Огляд і деталі",
            "Overview and Details"
        ],
        [
            "На головному екрані проведіть ліворуч, щоб побачити час АКБ і плитки. Проведіть праворуч для повернення. Застосунок запам’ятає обраний екран. Після оновлення над вашими плитками з’являться чотири великі. Після першого встановлення під ними буде шість порожніх плиток. Торкніться порожньої плитки, щоб вибрати показник. Угорі можна вибрати інвертор і переглянути стан зв’язку. Кнопки внизу переміщуються за останню плитку, якщо бракує місця.",
            "Swipe left on Home to see battery time and tiles. Swipe right to return. The app remembers the last view. After updating, four expanded tiles appear above your existing tiles. On a fresh install, six blank tiles appear below them. Tap a blank tile to choose a reading. Use the header to switch inverters or check connection status. On a full screen, scroll below the last tile for the navigation buttons."
        ],
        [
            "Відкрийте «Деталі» й перезапустіть застосунок. Перевірте, чи відкрився той самий екран.",
            "Open Details and restart the app. Check that it reopens on the same view."
        ],
        [
            "Звірте збережені інвертори, малі плитки та шкали. Над ними мають з’явитися чотири великі плитки.",
            "Check that your inverters, small tiles and scales were preserved. Four expanded tiles should appear above them."
        ],
        [
            "Згорніть і розгорніть «Плитки» біля часу АКБ. Перевірте «Інструменти» та «Параметри» внизу екрана.",
            "Collapse and expand Tiles next to battery time. Check Tools and Settings at the bottom."
        ],
        [
            "Пошук призупинено. Повтори пошук у поточній мережі.",
            "Discovery paused. Search again on the current network."
        ],
        [
            "Підключись до Wi-Fi з логером і повтори пошук.",
            "Connect to the same Wi-Fi network as the logger and search again."
        ],
        [
            "Шукаю пристрої в локальній мережі…",
            "Searching for devices on your local network…"
        ],
        [
            "Логер не відповідає. Перевір вкладку, IP, порт і Unit ID.",
            "The logger did not respond. Check the protocol, IP address, port and Unit ID."
        ],
        [
            "Маршрут змінився. Відновлюю з’єднання…",
            "The network route changed. Reconnecting…"
        ],
        [
            "Підключись до Wi-Fi з логером.",
            "Connect to the same Wi-Fi network as the logger."
        ],
        [
            "Відкрити налаштування застосунку",
            "Open app settings"
        ],
        [
            "SN не визначено. Введи SN з наклейки або з назви точки AP_… у Параметри → Wi-Fi.",
            "Enter the serial number from the logger label or its AP_… network name in Settings → Wi-Fi."
        ],
        [
            "Для запитів щодо конфіденційності використовуй hrudkaauto@gmail.com.",
            "Contact hrudkaauto@gmail.com with privacy questions."
        ],
        [
            "кВт",
            "kW"
        ],
        [
            "Навантаження",
            "Load"
        ],
        [
            "Мережа",
            "Grid"
        ],
        [
            "SN інвертора",
            "Inverter SN"
        ],
        [
            "SN логера",
            "Logger SN"
        ]
    ])
        if (!pairs.some(([k]) => k === row[0]))
            pairs.push(row);
    const english = Object.fromEntries(pairs);
    let manual = null, lang = 'uk';
    try {
        const saved = localStorage.getItem('tehnika-language');
        if (saved === 'uk' || saved === 'en')
            manual = saved;
    }
    catch (_b) { }
    const normalise = value => String(value || '').toLowerCase().split(/[-_]/)[0] === 'uk' ? 'uk' : 'en';
    // Absence of a stored preference means automatic. Keep both legacy values on upgrade.
    let deviceLanguage = normalise(navigator.language);
    lang = manual || deviceLanguage;
    function t(key, values = {}) { let value = lang === 'en' ? (english[key] || key) : key; for (const [name, text] of Object.entries(values))
        value = value.split('{' + name + '}').join(String(text)); return value; }
    function apply(root = document) {
        if (root === document) {
            document.documentElement.lang = lang;
            const toggle = document.getElementById('welcomeLanguage');
            if (toggle) {
                toggle.lang = lang === 'en' ? 'uk' : 'en';
                toggle.textContent = lang === 'en' ? 'Українська' : 'English';
            }
        }
        for (const node of root.querySelectorAll('[data-i18n]'))
            node.textContent = t(node.dataset.i18n);
        for (const [attr, key] of [['aria-label', 'i18nAria'], ['placeholder', 'i18nPlaceholder']])
            for (const node of root.querySelectorAll('[data-' + key.replace(/[A-Z]/g, c => '-' + c.toLowerCase()) + ']'))
                node.setAttribute(attr, t(node.dataset[key]));
        for (const node of root.querySelectorAll('[data-language]')) {
            // The quick switch shows the effective language. About shows the saved mode.
            const active = node.closest('.language-choice') ? (manual || 'auto') : lang;
            node.setAttribute('aria-pressed', String(node.dataset.language === active));
        }
    }
    function update(value) { const next = normalise(value); if (next === lang) {
        apply();
        return;
    } lang = next; apply(); window.dispatchEvent(new Event('languagechange')); }
    function choose(value) {
        if (value !== 'uk' && value !== 'en' && value !== 'auto')
            return;
        manual = value === 'auto' ? null : value;
        try {
            if (manual)
                localStorage.setItem('tehnika-language', manual);
            else
                localStorage.removeItem('tehnika-language');
        }
        catch (_a) { }
        update(manual || deviceLanguage);
    }
    function system(value) {
        deviceLanguage = normalise(value);
        if (!manual && lang !== deviceLanguage)
            update(deviceLanguage);
    }
    function message(value) { const raw = String(value || ''); if (Object.prototype.hasOwnProperty.call(english, raw))
        return t(raw); const exception = raw.match(/^Логер відхилив читання: Modbus exception (\d+)$/); if (exception)
        return t('Логер відхилив читання: Modbus exception {code}', { code: exception[1] }); return t('Помилка підключення. Перевір параметри й повтори спробу'); }
    (_a = document.getElementById('welcomeLanguage')) === null || _a === void 0 ? void 0 : _a.addEventListener('click', () => choose(lang === 'en' ? 'uk' : 'en'));
    window.I18n = { t, apply, choose, system, message, get language() { return lang; }, get locale() { return lang === 'uk' ? 'uk-UA' : 'en-GB'; }, entries: pairs };
    apply();
    for (const b of document.querySelectorAll('[data-language]'))
        b.addEventListener('click', () => choose(b.dataset.language));
})();
