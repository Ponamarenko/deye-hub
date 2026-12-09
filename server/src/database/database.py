"""

База данных TimescaleDB для хранения телеметрии

"""



from sqlalchemy import create_engine, text

from sqlalchemy.ext.declarative import declarative_base

from sqlalchemy.orm import sessionmaker

from sqlalchemy.ext.asyncio import AsyncSession, create_async_engine

import asyncio

import logging

from datetime import datetime, timedelta

from typing import AsyncGenerator



from src.config.config import Settings



logger = logging.getLogger(__name__)

Base = declarative_base()





class TimescaleDB:

    """Класс для работы с TimescaleDB"""

    

    def __init__(self, database_url: str):

        self.database_url = database_url

        self.engine = None

        self.session_factory = None

        

    async def connect(self):

        """Подключение к базе данных"""

        try:

            self.engine = create_async_engine(

                self.database_url,

                echo=False,

                future=True,

                pool_pre_ping=True,

                pool_recycle=3600

            )

            

            self.session_factory = sessionmaker(

                self.engine,

                class_=AsyncSession,

                expire_on_commit=False

            )

            

            # Проверка подключения

            async with self.engine.connect() as conn:

                await conn.execute(text("SELECT 1"))

                

            logger.info("Connected to TimescaleDB")

            

        except Exception as e:

            logger.error(f"Failed to connect to database: {e}")

            raise

    

    async def disconnect(self):

        """Отключение от базы данных"""

        if self.engine:

            await self.engine.dispose()

            logger.info("Disconnected from TimescaleDB")

    

    async def get_session(self) -> AsyncGenerator[AsyncSession, None]:

        """Получение сессии базы данных"""

        if not self.session_factory:

            raise RuntimeError("Database not connected")

            

        async with self.session_factory() as session:

            try:

                yield session

            finally:

                await session.close()

    

    def create_tables(self):

        """Создание таблиц"""

        Base.metadata.create_all(self.engine)





class Device(Base):

    """Модель устройства"""

    __tablename__ = "devices"

    

    id = sqlalchemy.Column(sqlalchemy.String, primary_key=True)

    name = sqlalchemy.Column(sqlalchemy.String, nullable=False)

    transport_mode = sqlalchemy.Column(sqlalchemy.String, nullable=False)

    ble_mac = sqlalchemy.Column(sqlalchemy.String)

    solarman_ip = sqlalchemy.Column(sqlalchemy.String)

    modbus_slave_id = sqlalchemy.Column(sqlalchemy.Integer, default=1)

    

    mqtt_config = sqlalchemy.Column(sqlalchemy.JSON)

    config = sqlalchemy.Column(sqlalchemy.JSON)

    

    created_at = sqlalchemy.Column(sqlalchemy.DateTime, default=datetime.utcnow)

    updated_at = sqlalchemy.Column(sqlalchemy.DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)

    last_seen = sqlalchemy.Column(sqlalchemy.DateTime)

    

    # Связи

    telemetry = relationship("Telemetry", back_populates="device")

    settings = relationship("DeviceSettings", back_populates="device")





class Telemetry(Base):

    """Модель телеметрии (гипертаблица TimescaleDB)"""

    __tablename__ = "telemetry"

    

    # TimescaleDB гипертаблица

    time = sqlalchemy.Column(sqlalchemy.DateTime(timezone=True), primary_key=True)

    device_id = sqlalchemy.Column(sqlalchemy.String, sqlalchemy.ForeignKey("devices.id"), primary_key=True)

    

    # Данные телеметрии

    inverter_sn = sqlalchemy.Column(sqlalchemy.BigInteger)

    state = sqlalchemy.Column(sqlalchemy.String)

    alarm = sqlalchemy.Column(sqlalchemy.String)

    fault = sqlalchemy.Column(sqlalchemy.String)

    

    # PV данные

    pv1_w = sqlalchemy.Column(sqlalchemy.Float)

    pv1_v = sqlalchemy.Column(sqlalchemy.Float)

    pv1_a = sqlalchemy.Column(sqlalchemy.Float)

    pv2_w = sqlalchemy.Column(sqlalchemy.Float)

    pv2_v = sqlalchemy.Column(sqlalchemy.Float)

    pv2_a = sqlalchemy.Column(sqlalchemy.Float)

    pv_today_kwh = sqlalchemy.Column(sqlalchemy.Float)

    pv_total_kwh = sqlalchemy.Column(sqlalchemy.Float)

    

    # Батарея

    battery_soc = sqlalchemy.Column(sqlalchemy.Float)

    battery_voltage_v = sqlalchemy.Column(sqlalchemy.Float)

    battery_current_a = sqlalchemy.Column(sqlalchemy.Float)

    battery_power_w = sqlalchemy.Column(sqlalchemy.Float)

    battery_temp_c = sqlalchemy.Column(sqlalchemy.Float)

    battery_today_charge_kwh = sqlalchemy.Column(sqlalchemy.Float)

    battery_today_discharge_kwh = sqlalchemy.Column(sqlalchemy.Float)

    

    # Сеть

    grid_voltage_v = sqlalchemy.Column(sqlalchemy.Float)

    grid_freq_hz = sqlalchemy.Column(sqlalchemy.Float)

    grid_power_w = sqlalchemy.Column(sqlalchemy.Float)

    grid_ct_power_w = sqlalchemy.Column(sqlalchemy.Float)

    grid_relay = sqlalchemy.Column(sqlalchemy.Boolean)

    grid_today_import_kwh = sqlalchemy.Column(sqlalchemy.Float)

    grid_today_export_kwh = sqlalchemy.Column(sqlalchemy.Float)

    

    # Нагрузка

    load_power_w = sqlalchemy.Column(sqlalchemy.Float)

    load_inverter_w = sqlalchemy.Column(sqlalchemy.Float)

    load_today_kwh = sqlalchemy.Column(sqlalchemy.Float)

    

    # Температуры

    temp_dc_c = sqlalchemy.Column(sqlalchemy.Float)

    temp_ac_c = sqlalchemy.Column(sqlalchemy.Float)

    

    # Связь с устройством

    device = relationship("Device", back_populates="telemetry")





class DeviceSettings(Base):

    """Модель настроек устройства"""

    __tablename__ = "device_settings"

    

    id = sqlalchemy.Column(sqlalchemy.Integer, primary_key=True, autoincrement=True)

    device_id = sqlalchemy.Column(sqlalchemy.String, sqlalchemy.ForeignKey("devices.id"), nullable=False)

    

    # Настройки

    work_mode = sqlalchemy.Column(sqlalchemy.String)

    energy_pattern = sqlalchemy.Column(sqlalchemy.String)

    grid_charge = sqlalchemy.Column(sqlalchemy.Boolean)

    generator_charge = sqlalchemy.Column(sqlalchemy.Boolean)

    max_charge_a = sqlalchemy.Column(sqlalchemy.Float)

    max_discharge_a = sqlalchemy.Column(sqlalchemy.Float)

    grid_charge_a = sqlalchemy.Column(sqlalchemy.Float)

    

    # Time of Use

    tou_enabled = sqlalchemy.Column(sqlalchemy.Boolean)

    tou_slots = sqlalchemy.Column(sqlalchemy.JSON)

    

    # Метаданные

    created_at = sqlalchemy.Column(sqlalchemy.DateTime, default=datetime.utcnow)

    updated_at = sqlalchemy.Column(sqlalchemy.DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)

    

    # Связь с устройством

    device = relationship("Device", back_populates="settings")





class Database:

    """Класс для работы с базой данных"""

    

    def __init__(self):

        self.settings = Settings()

        self.timescaledb = TimescaleDB(self.settings.database_url)

        self.connected = False

        

    async def connect(self):

        """Подключение к базе данных"""

        await self.timescaledb.connect()

        self.connected = True

        

    async def disconnect(self):

        """Отключение от базы данных"""

        await self.timescaledb.disconnect()

        self.connected = False

        

    def is_connected(self):

        """Проверка подключения"""

        return self.connected

    

    async def get_session(self) -> AsyncGenerator[AsyncSession, None]:

        """Получение сессии базы данных"""

        async for session in self.timescaledb.get_session():

            yield session

    

    async def create_tables(self):

        """Создание таблиц"""

        await self.timescaledb.create_tables()

        

        # Создание гипертаблицы для телеметрии

        async with self.timescaledb.get_session() as session:

            try:

                await session.execute(text("""

                    CREATE TABLE IF NOT EXISTS telemetry (

                        time TIMESTAMPTZ NOT NULL,

                        device_id TEXT NOT NULL,

                        inverter_sn BIGINT,

                        state TEXT,

                        alarm TEXT,

                        fault TEXT,

                        pv1_w FLOAT,

                        pv1_v FLOAT,

                        pv1_a FLOAT,

                        pv2_w FLOAT,

                        pv2_v FLOAT,

                        pv2_a FLOAT,

                        pv_today_kwh FLOAT,

                        pv_total_kwh FLOAT,

                        battery_soc FLOAT,

                        battery_voltage_v FLOAT,

                        battery_current_a FLOAT,

                        battery_power_w FLOAT,

                        battery_temp_c FLOAT,

                        battery_today_charge_kwh FLOAT,

                        battery_today_discharge_kwh FLOAT,

                        grid_voltage_v FLOAT,

                        grid_freq_hz FLOAT,

                        grid_power_w FLOAT,

                        grid_ct_power_w FLOAT,

                        grid_relay BOOLEAN,

                        grid_today_import_kwh FLOAT,

                        grid_today_export_kwh FLOAT,

                        load_power_w FLOAT,

                        load_inverter_w FLOAT,

                        load_today_kwh FLOAT,

                        temp_dc_c FLOAT,

                        temp_ac_c FLOAT

                    );

                """))

                

                await session.execute(text("""

                    SELECT create_hypertable('telemetry', 'time');

                """))

                

                await session.execute(text("""
                    CREATE TABLE IF NOT EXISTS ingest_log (
                        id SERIAL PRIMARY KEY,
                        device_id TEXT NOT NULL,
                        boot_id TEXT NOT NULL,
                        seq BIGINT NOT NULL,
                        kind TEXT NOT NULL,
                        received_at TIMESTAMPTZ NOT NULL,
                        UNIQUE (device_id, boot_id, seq)
                    );
                """))

                await session.execute(text("""
                    CREATE TABLE IF NOT EXISTS commands (
                        cmd_id TEXT PRIMARY KEY,
                        device_id TEXT NOT NULL,
                        command TEXT NOT NULL,
                        params JSONB,
                        status TEXT NOT NULL DEFAULT 'pending',
                        error TEXT,
                        addr INTEGER,
                        value INTEGER,
                        created_at TIMESTAMPTZ NOT NULL DEFAULT NOW(),
                        updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW()
                    );
                """))

                await session.commit()

                logger.info("TimescaleDB tables created successfully")

                

            except Exception as e:

                logger.error(f"Failed to create tables: {e}")

                await session.rollback()

                raise

    

    async def save_telemetry(self, device_id: str, telemetry_data: dict):

        """Сохранение телеметрии"""

        async with self.timescaledb.get_session() as session:

            try:

                telemetry = Telemetry(

                    time=datetime.utcnow(),

                    device_id=device_id,

                    inverter_sn=telemetry_data.get("inverter_sn"),

                    state=telemetry_data.get("state"),

                    alarm=telemetry_data.get("alarm"),

                    fault=telemetry_data.get("fault"),

                    pv1_w=telemetry_data.get("pv", {}).get("pv1_w"),

                    pv1_v=telemetry_data.get("pv", {}).get("pv1_v"),

                    pv1_a=telemetry_data.get("pv", {}).get("pv1_a"),

                    pv2_w=telemetry_data.get("pv", {}).get("pv2_w"),

                    pv2_v=telemetry_data.get("pv", {}).get("pv2_v"),

                    pv2_a=telemetry_data.get("pv", {}).get("pv2_a"),

                    pv_today_kwh=telemetry_data.get("pv", {}).get("today_kwh"),

                    pv_total_kwh=telemetry_data.get("pv", {}).get("total_kwh"),

                    battery_soc=telemetry_data.get("battery", {}).get("soc"),

                    battery_voltage_v=telemetry_data.get("battery", {}).get("voltage_v"),

                    battery_current_a=telemetry_data.get("battery", {}).get("current_a"),

                    battery_power_w=telemetry_data.get("battery", {}).get("power_w"),

                    battery_temp_c=telemetry_data.get("battery", {}).get("temp_c"),

                    battery_today_charge_kwh=telemetry_data.get("battery", {}).get("today_charge_kwh"),

                    battery_today_discharge_kwh=telemetry_data.get("battery", {}).get("today_discharge_kwh"),

                    grid_voltage_v=telemetry_data.get("grid", {}).get("voltage_v"),

                    grid_freq_hz=telemetry_data.get("grid", {}).get("freq_hz"),

                    grid_power_w=telemetry_data.get("grid", {}).get("power_w"),

                    grid_ct_power_w=telemetry_data.get("grid", {}).get("ct_power_w"),

                    grid_relay=telemetry_data.get("grid", {}).get("relay"),

                    grid_today_import_kwh=telemetry_data.get("grid", {}).get("today_import_kwh"),

                    grid_today_export_kwh=telemetry_data.get("grid", {}).get("today_export_kwh"),

                    load_power_w=telemetry_data.get("load", {}).get("power_w"),

                    load_inverter_w=telemetry_data.get("load", {}).get("inverter_w"),

                    load_today_kwh=telemetry_data.get("load", {}).get("today_kwh"),

                    temp_dc_c=telemetry_data.get("temp", {}).get("dc_c"),

                    temp_ac_c=telemetry_data.get("temp", {}).get("ac_c")

                )

                

                session.add(telemetry)

                await session.commit()

                

            except Exception as e:

                logger.error(f"Failed to save telemetry: {e}")

                await session.rollback()

                raise

    

    async def get_telemetry(self, device_id: str, start_time: datetime, end_time: datetime):

        """Получение телеметрии за период"""

        async with self.timescaledb.get_session() as session:

            try:

                result = await session.execute(text("""

                    SELECT * FROM telemetry 

                    WHERE device_id = :device_id 

                    AND time BETWEEN :start_time AND :end_time

                    ORDER BY time DESC

                """), {

                    "device_id": device_id,

                    "start_time": start_time,

                    "end_time": end_time

                })

                

                return [dict(row._mapping) for row in result.fetchall()]

                

            except Exception as e:

                logger.error(f"Failed to get telemetry: {e}")

                raise

    async def ensure_device(self, device_id: str, name: str = None):
        """Создать запись устройства, если её нет."""
        async with self.timescaledb.get_session() as session:
            try:
                result = await session.execute(text(
                    "SELECT id FROM devices WHERE id = :device_id"
                ), {"device_id": device_id})
                if result.fetchone():
                    return
                await session.execute(text(
                    "INSERT INTO devices (id, name, transport_mode, created_at, last_seen) "
                    "VALUES (:id, :name, :transport, NOW(), NOW())"
                ), {
                    "id": device_id,
                    "name": name or device_id,
                    "transport": "unknown"
                })
                await session.commit()
            except Exception as e:
                logger.error(f"Failed to ensure device {device_id}: {e}")
                await session.rollback()

    async def record_ingest(self, device_id: str, boot_id: str, seq: int, kind: str) -> bool:
        """Записать факт приёма конверта. False = повтор."""
        async with self.timescaledb.get_session() as session:
            try:
                result = await session.execute(text("""
                    INSERT INTO ingest_log (device_id, boot_id, seq, kind, received_at)
                    VALUES (:device_id, :boot_id, :seq, :kind, NOW())
                    ON CONFLICT (device_id, boot_id, seq) DO NOTHING
                    RETURNING id
                """), {
                    "device_id": device_id,
                    "boot_id": boot_id,
                    "seq": seq,
                    "kind": kind
                })
                row = result.fetchone()
                await session.commit()
                return row is not None
            except Exception as e:
                logger.error(f"Failed to record ingest: {e}")
                await session.rollback()
                return True

    async def create_command(self, cmd_id: str, device_id: str, command: str, params: dict = None,
                             addr: int = None, value: int = None):
        async with self.timescaledb.get_session() as session:
            try:
                await session.execute(text("""
                    INSERT INTO commands (cmd_id, device_id, command, params, status, addr, value)
                    VALUES (:cmd_id, :device_id, :command, :params, 'pending', :addr, :value)
                    ON CONFLICT (cmd_id) DO NOTHING
                """), {
                    "cmd_id": cmd_id,
                    "device_id": device_id,
                    "command": command,
                    "params": params,
                    "addr": addr,
                    "value": value
                })
                await session.commit()
            except Exception as e:
                logger.error(f"Failed to create command {cmd_id}: {e}")
                await session.rollback()

    async def update_command_status(self, cmd_id: str, status: str, error: str = None,
                                    addr: int = None, value: int = None):
        async with self.timescaledb.get_session() as session:
            try:
                await session.execute(text("""
                    UPDATE commands
                    SET status = :status, error = :error, addr = COALESCE(:addr, addr),
                        value = COALESCE(:value, value), updated_at = NOW()
                    WHERE cmd_id = :cmd_id
                """), {
                    "cmd_id": cmd_id,
                    "status": status,
                    "error": error,
                    "addr": addr,
                    "value": value
                })
                await session.commit()
            except Exception as e:
                logger.error(f"Failed to update command {cmd_id}: {e}")
                await session.rollback()

    async def get_command(self, cmd_id: str):
        async with self.timescaledb.get_session() as session:
            try:
                result = await session.execute(text(
                    "SELECT * FROM commands WHERE cmd_id = :cmd_id"
                ), {"cmd_id": cmd_id})
                row = result.fetchone()
                return dict(row._mapping) if row else None
            except Exception as e:
                logger.error(f"Failed to get command {cmd_id}: {e}")
                return None
