-- Инициализация TimescaleDB для Deye Hub

-- Создание расширения TimescaleDB
CREATE EXTENSION IF NOT EXISTS timescaledb;

-- Настройка гипертаблицы для телеметрии
-- Таблица создается в приложении, здесь только базовая структура

-- Создание пользователя и базы данных (если нужно)
-- Это уже делается в docker-compose.yml через переменные окружения

-- Настройка retention policy (опционально)
-- SELECT add_retention_policy('telemetry', INTERVAL '7 days');

-- Настройка compression (опционально)
-- SELECT add_compression_policy('telemetry');

-- Создание view для удобства работы с данными
CREATE OR REPLACE VIEW v_latest_telemetry AS
SELECT DISTINCT ON (device_id) *
FROM telemetry
ORDER BY device_id, time DESC;

-- Создание view для статистики
CREATE OR REPLACE VIEW v_telemetry_stats AS
SELECT 
    device_id,
    COUNT(*) as data_points,
    MIN(time) as first_timestamp,
    MAX(time) as last_timestamp,
    AVG(pv1_w) as avg_pv1_power,
    AVG(pv2_w) as avg_pv2_power,
    AVG(battery_soc) as avg_battery_soc,
    AVG(grid_power_w) as avg_grid_power,
    AVG(load_power_w) as avg_load_power
FROM telemetry
GROUP BY device_id;