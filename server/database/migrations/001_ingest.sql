-- Реестр устройств, журнал дедупликации, телеметрия и агрегаты.

CREATE TABLE IF NOT EXISTS devices (
    device_id   TEXT PRIMARY KEY,
    name        TEXT NOT NULL,
    token_hash  TEXT NOT NULL UNIQUE,
    created_at  TIMESTAMPTZ NOT NULL DEFAULT now(),
    last_seen   TIMESTAMPTZ,
    fw          TEXT,
    disabled    BOOLEAN NOT NULL DEFAULT FALSE
);

-- Один конверт = одна строка. Уникальный индекс даёт дедупликацию
-- по (device_id, boot_id, seq) для телеметрии и агрегатов.
CREATE TABLE IF NOT EXISTS ingest_log (
    id          BIGSERIAL PRIMARY KEY,
    device_id   TEXT NOT NULL REFERENCES devices(device_id) ON DELETE CASCADE,
    boot_id     TEXT NOT NULL,
    seq         BIGINT NOT NULL,
    kind        TEXT NOT NULL,
    received_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    UNIQUE (device_id, boot_id, seq)
);

CREATE TABLE IF NOT EXISTS telemetry (
    id           BIGSERIAL,
    received_at  TIMESTAMPTZ NOT NULL,
    device_id    TEXT NOT NULL,
    ts           TIMESTAMPTZ,
    ts_quality   TEXT,
    uptime_ms    BIGINT,
    inverter_sn  BIGINT,
    state        TEXT,
    pv1_w        DOUBLE PRECISION,
    pv1_v        DOUBLE PRECISION,
    pv1_a        DOUBLE PRECISION,
    pv2_w        DOUBLE PRECISION,
    pv2_v        DOUBLE PRECISION,
    pv2_a        DOUBLE PRECISION,
    pv_today_kwh DOUBLE PRECISION,
    pv_total_kwh DOUBLE PRECISION,
    battery_soc  DOUBLE PRECISION,
    battery_voltage_v DOUBLE PRECISION,
    battery_current_a DOUBLE PRECISION,
    battery_power_w   DOUBLE PRECISION,
    battery_temp_c    DOUBLE PRECISION,
    battery_today_charge_kwh    DOUBLE PRECISION,
    battery_today_discharge_kwh DOUBLE PRECISION,
    grid_voltage_v DOUBLE PRECISION,
    grid_freq_hz   DOUBLE PRECISION,
    grid_power_w   DOUBLE PRECISION,
    grid_ct_power_w DOUBLE PRECISION,
    grid_relay     BOOLEAN,
    grid_today_import_kwh DOUBLE PRECISION,
    grid_today_export_kwh DOUBLE PRECISION,
    load_power_w   DOUBLE PRECISION,
    load_inverter_w DOUBLE PRECISION,
    load_today_kwh DOUBLE PRECISION,
    temp_dc_c      DOUBLE PRECISION,
    temp_ac_c      DOUBLE PRECISION,
    payload        JSONB NOT NULL,
    PRIMARY KEY (id, received_at)
);

CREATE TABLE IF NOT EXISTS aggregates (
    id           BIGSERIAL,
    received_at  TIMESTAMPTZ NOT NULL,
    device_id    TEXT NOT NULL,
    ts           TIMESTAMPTZ,
    ts_quality   TEXT,
    uptime_ms    BIGINT,
    period_start TIMESTAMPTZ,
    period_end   TIMESTAMPTZ,
    pv_kwh       DOUBLE PRECISION,
    load_kwh     DOUBLE PRECISION,
    grid_import_kwh DOUBLE PRECISION,
    grid_export_kwh DOUBLE PRECISION,
    battery_charge_kwh    DOUBLE PRECISION,
    battery_discharge_kwh DOUBLE PRECISION,
    payload      JSONB NOT NULL,
    PRIMARY KEY (id, received_at)
);

CREATE INDEX IF NOT EXISTS telemetry_device_time ON telemetry (device_id, received_at DESC);
CREATE INDEX IF NOT EXISTS aggregates_device_time ON aggregates (device_id, received_at DESC);

-- Гипертаблицы только при наличии TimescaleDB.
DO $$
BEGIN
    IF EXISTS (SELECT 1 FROM pg_extension WHERE extname = 'timescaledb') THEN
        PERFORM create_hypertable('telemetry', 'received_at',
                                  if_not_exists => TRUE, migrate_data => TRUE);
        PERFORM create_hypertable('aggregates', 'received_at',
                                  if_not_exists => TRUE, migrate_data => TRUE);
    END IF;
END $$;
