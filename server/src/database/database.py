"""
База данных TimescaleDB для хранения телеметрии
"""

from sqlalchemy import (
    create_engine,
    Column,
    String,
    BigInteger,
    Float,
    Boolean,
    DateTime,
    ForeignKey,
    Integer,
    JSON,
    text,
    select,
)
from sqlalchemy.ext.declarative import declarative_base
from sqlalchemy.orm import sessionmaker, relationship
from sqlalchemy.ext.asyncio import AsyncSession, create_async_engine
import asyncio
import logging
from datetime import datetime, timezone, timedelta
from typing import AsyncGenerator, Optional

from src.config.config import Settings

logger = logging.getLogger(__name__)
Base = declarative_base()


class Device(Base):
    """Модель устройства"""
    __tablename__ = "devices"
    
    id = Column(String, primary_key=True)
    name = Column(String, nullable=False)
    transport_mode = Column(String, nullable=False)
    ble_mac = Column(String)
    solarman_ip = Column(String)
    modbus_slave_id = Column(Integer, default=1)
    
    mqtt_config = Column(JSON)
    config = Column(JSON)
    token_hash = Column(String)
    token_created_at = Column(DateTime)
    
    created_at = Column(DateTime, default=datetime.utcnow)
    updated_at = Column(DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)
    last_seen = Column(DateTime)
    
    # Связи
    telemetry = relationship("Telemetry", back_populates="device")
    settings = relationship("DeviceSettings", back_populates="device")


class Telemetry(Base):
    """Модель телеметрии (гипертаблица TimescaleDB)"""
    __tablename__ = "telemetry"
    
    # TimescaleDB гипертаблица - составной первичный ключ
    time = Column(DateTime(timezone=True), primary_key=True)
    device_id = Column(String, ForeignKey("devices.id"), primary_key=True)
    
    # Данные телеметрии
    inverter_sn = Column(BigInteger)
    state = Column(String)
    alarm = Column(String)
    fault = Column(String)
    
    # PV данные
    pv1_w = Column(Float)
    pv1_v = Column(Float)
    pv1_a = Column(Float)
    pv2_w = Column(Float)
    pv2_v = Column(Float)
    pv2_a = Column(Float)
    pv_today_kwh = Column(Float)
    pv_total_kwh = Column(Float)
    
    # Батарея
    battery_soc = Column(Float)
    battery_voltage_v = Column(Float)
    battery_current_a = Column(Float)
    battery_power_w = Column(Float)
    battery_temp_c = Column(Float)
    battery_today_charge_kwh = Column(Float)
    battery_today_discharge_kwh = Column(Float)
    
    # Сеть
    grid_voltage_v = Column(Float)
    grid_freq_hz = Column(Float)
    grid_power_w = Column(Float)
    grid_ct_power_w = Column(Float)
    grid_relay = Column(Boolean)
    grid_today_import_kwh = Column(Float)
    grid_today_export_kwh = Column(Float)
    
    # Нагрузка
    load_power_w = Column(Float)
    load_inverter_w = Column(Float)
    load_today_kwh = Column(Float)
    
    # Температуры
    temp_dc_c = Column(Float)
    temp_ac_c = Column(Float)
    
    # Связь с устройством
    device = relationship("Device", back_populates="telemetry")


class DeviceSettings(Base):
    """Модель настроек устройства"""
    __tablename__ = "device_settings"
    
    id = Column(Integer, primary_key=True, autoincrement=True)
    device_id = Column(String, ForeignKey("devices.id"), nullable=False)
    
    # Настройки
    work_mode = Column(String)
    energy_pattern = Column(String)
    grid_charge = Column(Boolean)
    generator_charge = Column(Boolean)
    max_charge_a = Column(Float)
    max_discharge_a = Column(Float)
    grid_charge_a = Column(Float)
    
    # Time of Use
    tou_enabled = Column(Boolean)
    tou_slots = Column(JSON)
    
    # Метаданные
    created_at = Column(DateTime, default=datetime.utcnow)
    updated_at = Column(DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)
    
    # Связь с устройством
    device = relationship("Device", back_populates="settings")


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
    
    async def create_tables(self):
        """Создание таблиц"""
        if not self.engine:
            raise RuntimeError("Database not connected")
            
        async with self.engine.begin() as conn:
            # Создание таблиц через метадату
            await conn.run_sync(Base.metadata.create_all)
            await conn.execute(text("ALTER TABLE devices ADD COLUMN IF NOT EXISTS token_hash VARCHAR"))
            await conn.execute(text("ALTER TABLE devices ADD COLUMN IF NOT EXISTS token_created_at TIMESTAMP"))

            # Создание гипертаблицы для телеметрии
            try:
                await conn.execute(text("""
                    SELECT create_hypertable('telemetry', 'time', if_not_exists => TRUE);
                """))
                logger.info("TimescaleDB hypertable created successfully")
            except Exception as e:
                logger.warning(f"Hypertable creation (may already exist): {e}")


class Database:
    """Класс для работы с базой данных"""
    
    def __init__(self):
        self.settings = Settings()
        self.timescaledb = TimescaleDB(self.settings.database_url)
        self.connected = False
        
    async def connect(self):
        """Подключение к базе данных"""
        await self.timescaledb.connect()
        await self.timescaledb.create_tables()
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
    
    async def save_telemetry(self, device_id: str, telemetry_data: dict):
        """Сохранение телеметрии"""
        async for session in self.timescaledb.get_session():
            try:
                telemetry = Telemetry(
                    time=datetime.now(timezone.utc),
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
        async for session in self.timescaledb.get_session():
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

    async def set_device_token_hash(self, device_id: str, token_hash: str) -> bool:
        """Store only the HMAC hash of a device's bearer token."""
        async for session in self.timescaledb.get_session():
            try:
                result = await session.execute(select(Device).where(Device.id == device_id))
                device = result.scalar_one_or_none()
                if device is None:
                    return False
                device.token_hash = token_hash
                device.token_created_at = datetime.now(timezone.utc)
                device.updated_at = datetime.now(timezone.utc)
                await session.commit()
                return True
            except Exception as e:
                logger.error(f"Failed to set device token hash: {e}")
                await session.rollback()
                raise

    async def get_device(self, device_id: str) -> Optional[Device]:
        """Получение устройства по ID"""
        async for session in self.timescaledb.get_session():
            try:
                result = await session.execute(
                    select(Device).where(Device.id == device_id)
                )
                return result.scalar_one_or_none()
            except Exception as e:
                logger.error(f"Failed to get device: {e}")
                raise

    async def upsert_device(self, device_data: dict) -> Device:
        """Создание или обновление устройства"""
        async for session in self.timescaledb.get_session():
            try:
                device_id = device_data.get("device_id")
                result = await session.execute(
                    select(Device).where(Device.id == device_id)
                )
                device = result.scalar_one_or_none()
                
                if device is None:
                    device = Device(
                        id=device_id,
                        name=device_data.get("name", device_id),
                        transport_mode=device_data.get("transport_mode", "unknown"),
                        ble_mac=device_data.get("ble_mac"),
                        solarman_ip=device_data.get("solarman_ip"),
                        modbus_slave_id=device_data.get("modbus_slave_id", 1),
                        mqtt_config=device_data.get("mqtt_config"),
                        config=device_data.get("config"),
                    )
                    session.add(device)
                else:
                    device.name = device_data.get("name", device.name)
                    device.transport_mode = device_data.get("transport_mode", device.transport_mode)
                    device.ble_mac = device_data.get("ble_mac", device.ble_mac)
                    device.solarman_ip = device_data.get("solarman_ip", device.solarman_ip)
                    device.modbus_slave_id = device_data.get("modbus_slave_id", device.modbus_slave_id)
                    device.mqtt_config = device_data.get("mqtt_config", device.mqtt_config)
                    device.config = device_data.get("config", device.config)
                    device.updated_at = datetime.now(timezone.utc)
                
                device.last_seen = datetime.now(timezone.utc)
                await session.commit()
                await session.refresh(device)
                return device
                
            except Exception as e:
                logger.error(f"Failed to upsert device: {e}")
                await session.rollback()
                raise