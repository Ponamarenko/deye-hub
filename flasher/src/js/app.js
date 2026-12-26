// Deye Hub ESP32 Flasher Application
class ESP32Flasher {
    constructor() {
        this.esptool = null;
        this.device = null;
        this.selectedDevice = 'esp32-s3';
        this.selectedFirmware = 'stable';
        this.isFlashing = false;
        this.isConnected = false;
        
        this.initializeElements();
        this.setupEventListeners();
        this.loadFirmwareList();
    }
    
    initializeElements() {
        // Кнопки
        this.connectBtn = document.getElementById('connectBtn');
        this.flashBtn = document.getElementById('flashBtn');
        this.verifyBtn = document.getElementById('verifyBtn');
        this.resetBtn = document.getElementById('resetBtn');
        
        // Статус элементы
        this.deviceStatus = document.getElementById('deviceStatus');
        this.firmwareStatus = document.getElementById('firmwareStatus');
        this.progressStatus = document.getElementById('progressStatus');
        this.progressFill = document.getElementById('progressFill');
        this.log = document.getElementById('log');
        
        // Выборы
        this.deviceOptions = document.querySelectorAll('input[name="device"]');
        this.firmwareOptions = document.querySelectorAll('input[name="firmware"]');
    }
    
    setupEventListeners() {
        // Кнопки
        this.connectBtn.addEventListener('click', () => this.connectDevice());
        this.flashBtn.addEventListener('click', () => this.flashFirmware());
        this.verifyBtn.addEventListener('click', () => this.verifyFirmware());
        this.resetBtn.addEventListener('click', () => this.resetDevice());
        
        // Выборы
        this.deviceOptions.forEach(option => {
            option.addEventListener('change', (e) => {
                this.selectedDevice = e.target.value;
                this.updateFirmwareStatus();
            });
        });
        
        this.firmwareOptions.forEach(option => {
            option.addEventListener('change', (e) => {
                this.selectedFirmware = e.target.value;
                this.updateFirmwareStatus();
            });
        });
        
        // Авто-проверка подключения
        document.addEventListener('DOMContentLoaded', () => {
            this.checkConnection();
        });
    }
    
    async loadFirmwareList() {
        try {
            // Здесь можно загрузить список прошивок с сервера
            this.firmwareList = {
                'esp32-s3': {
                    'stable': {
                        name: 'Deye Hub ESP32-S3 Stable',
                        version: 'v1.0.0',
                        url: '/firmware/esp32-s3-stable.bin',
                        size: 2200000,
                        md5: 'd41d8cd98f00b204e9800998ecf8427e'
                    },
                    'beta': {
                        name: 'Deye Hub ESP32-S3 Beta',
                        version: 'v1.1.0-beta',
                        url: '/firmware/esp32-s3-beta.bin',
                        size: 2300000,
                        md5: 'd41d8cd98f00b204e9800998ecf8427e'
                    }
                },
                'esp32-h2': {
                    'stable': {
                        name: 'Deye Hub ESP32-H2 Stable',
                        version: 'v1.0.0',
                        url: '/firmware/esp32-h2-stable.bin',
                        size: 1800000,
                        md5: 'd41d8cd98f00b204e9800998ecf8427e'
                    },
                    'beta': {
                        name: 'Deye Hub ESP32-H2 Beta',
                        version: 'v1.1.0-beta',
                        url: '/firmware/esp32-h2-beta.bin',
                        size: 1900000,
                        md5: 'd41d8cd98f00b204e9800998ecf8427e'
                    }
                }
            };
            
            this.updateFirmwareStatus();
        } catch (error) {
            this.logMessage('Ошибка загрузки списка прошивок: ' + error.message, 'error');
        }
    }
    
    updateFirmwareStatus() {
        const firmware = this.firmwareList[this.selectedDevice][this.selectedFirmware];
        this.firmwareStatus.textContent = `${firmware.name} (${this.formatBytes(firmware.size)})`;
    }
    
    async checkConnection() {
        try {
            this.logMessage('Проверка подключения устройства...', 'info');
            
            // Инициализация esptool
            if (typeof ESPTool !== 'undefined') {
                this.esptool = new ESPTool();
                this.logMessage('esptool-js загружен', 'success');
                
                // Проверка доступных устройств
                const devices = await this.esptool.detectDevices();
                if (devices.length > 0) {
                    this.device = devices[0];
                    this.logMessage(`Найдено устройство: ${this.device.serialNumber}`, 'success');
                    this.updateConnectionStatus(true);
                } else {
                    this.logMessage('Устройства не найдены', 'warning');
                    this.updateConnectionStatus(false);
                }
            } else {
                this.logMessage('esptool-js не загружен', 'error');
            }
        } catch (error) {
            this.logMessage('Ошибка проверки подключения: ' + error.message, 'error');
            this.updateConnectionStatus(false);
        }
    }
    
    async connectDevice() {
        try {
            if (!this.esptool) {
                throw new Error('esptool-js не инициализирован');
            }
            
            this.connectBtn.disabled = true;
            this.logMessage('Подключение к устройству...', 'info');
            
            if (this.device) {
                await this.esptool.connect(this.device);
                this.logMessage('Успешное подключение', 'success');
                this.updateConnectionStatus(true);
            } else {
                throw new Error('Устройство не найдено');
            }
        } catch (error) {
            this.logMessage('Ошибка подключения: ' + error.message, 'error');
            this.updateConnectionStatus(false);
        } finally {
            this.connectBtn.disabled = false;
        }
    }
    
    async flashFirmware() {
        if (this.isFlashing) {
            this.logMessage('Прошивка уже в процессе...', 'warning');
            return;
        }
        
        try {
            this.isFlashing = true;
            this.flashBtn.disabled = true;
            this.progressFill.style.width = '0%';
            
            const firmware = this.firmwareList[this.selectedDevice][this.selectedFirmware];
            this.logMessage(`Начало прошивки: ${firmware.name}`, 'info');
            
            // Загрузка прошивки
            this.logMessage('Загрузка прошивки...', 'info');
            const firmwareData = await this.loadFirmware(firmware.url);
            
            // Определение параметров прошивки
            const flashParams = this.getFlashParams();
            
            // Прошивка
            this.logMessage('Начало записи прошивки...', 'info');
            
            await this.esptool.flash(firmwareData, flashParams, (progress) => {
                this.updateProgress(progress);
            });
            
            this.logMessage('Прошивка завершена успешно!', 'success');
            this.logMessage('Перезагрузка устройства...', 'info');
            
            // Перезагрузка устройства
            await this.esptool.reset();
            
            this.logMessage('Устройство перезагружено', 'success');
            
            // Очистка прогресса
            setTimeout(() => {
                this.updateProgress(0);
            }, 2000);
            
        } catch (error) {
            this.logMessage('Ошибка прошивки: ' + error.message, 'error');
        } finally {
            this.isFlashing = false;
            this.flashBtn.disabled = false;
        }
    }
    
    async verifyFirmware() {
        try {
            this.verifyBtn.disabled = true;
            this.logMessage('Проверка прошивки...', 'info');
            
            const firmware = this.firmwareList[this.selectedDevice][this.selectedFirmware];
            const firmwareData = await this.loadFirmware(firmware.url);
            
            // Чтение текущей прошивки
            const flashParams = this.getFlashParams();
            const currentFirmware = await this.esptool.readFlash(flashParams);
            
            // Сравнение
            const isValid = this.compareFirmware(firmwareData, currentFirmware);
            
            if (isValid) {
                this.logMessage('Прошивка верна', 'success');
            } else {
                this.logMessage('Прошивка не совпадает', 'error');
            }
            
        } catch (error) {
            this.logMessage('Ошибка проверки: ' + error.message, 'error');
        } finally {
            this.verifyBtn.disabled = false;
        }
    }
    
    async resetDevice() {
        try {
            this.resetBtn.disabled = true;
            this.logMessage('Сброс устройства...', 'info');
            
            if (this.esptool) {
                await this.esptool.reset();
                this.logMessage('Устройство сброшено', 'success');
            } else {
                throw new Error('Устройство не подключено');
            }
            
        } catch (error) {
            this.logMessage('Ошибка сброса: ' + error.message, 'error');
        } finally {
            this.resetBtn.disabled = false;
        }
    }
    
    async loadFirmware(url) {
        try {
            const response = await fetch(url);
            if (!response.ok) {
                throw new Error(`HTTP error! status: ${response.status}`);
            }
            return new Uint8Array(await response.arrayBuffer());
        } catch (error) {
            throw new Error('Ошибка загрузки прошивки: ' + error.message);
        }
    }
    
    getFlashParams() {
        const params = {
            fileOffset: 0,
            flashSize: '4MB',
            flashMode: 'dio',
            flashFreq: '40m',
            eraseAll: true
        };
        
        // Специфические параметры для разных устройств
        if (this.selectedDevice === 'esp32-s3') {
            params.flashSize = '4MB';
            params.flashMode = 'dio';
            params.flashFreq = '40m';
        } else if (this.selectedDevice === 'esp32-h2') {
            params.flashSize = '2MB';
            params.flashMode = 'qio';
            params.flashFreq = '80m';
        }
        
        return params;
    }
    
    compareFirmware(expected, actual) {
        if (expected.length !== actual.length) {
            return false;
        }
        
        for (let i = 0; i < expected.length; i++) {
            if (expected[i] !== actual[i]) {
                return false;
            }
        }
        
        return true;
    }
    
    updateProgress(progress) {
        this.progressStatus.textContent = `${Math.round(progress)}%`;
        this.progressFill.style.width = `${progress}%`;
    }
    
    updateConnectionStatus(connected) {
        this.isConnected = connected;
        this.deviceStatus.textContent = connected ? 'Подключено' : 'Не подключено';
        
        // Обновление состояния кнопок
        this.flashBtn.disabled = !connected;
        this.verifyBtn.disabled = !connected;
        this.resetBtn.disabled = !connected;
        
        // Обновление шагов
        const steps = document.querySelectorAll('.step');
        steps[0].classList.toggle('active', connected);
        steps[1].classList.toggle('active', connected);
        steps[2].classList.toggle('active', connected);
    }
    
    logMessage(message, type = 'info') {
        const entry = document.createElement('div');
        entry.className = `log-entry log-${type}`;
        entry.textContent = `[${new Date().toLocaleTimeString()}] ${message}`;
        
        this.log.appendChild(entry);
        this.log.scrollTop = this.log.scrollHeight;
        
        // Ограничение количества сообщений
        while (this.log.children.length > 100) {
            this.log.removeChild(this.log.firstChild);
        }
    }
    
    formatBytes(bytes) {
        if (bytes === 0) return '0 Bytes';
        const k = 1024;
        const sizes = ['Bytes', 'KB', 'MB', 'GB'];
        const i = Math.floor(Math.log(bytes) / Math.log(k));
        return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
    }
}

// Инициализация приложения при загрузке страницы
document.addEventListener('DOMContentLoaded', () => {
    window.flasher = new ESP32Flasher();
});

// Обработка ошибок
window.addEventListener('error', (event) => {
    if (window.flasher) {
        window.flasher.logMessage('Ошибка: ' + event.message, 'error');
    }
});