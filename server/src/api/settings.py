"""
API для работы с настройками устройств
"""

from fastapi import APIRouter, HTTPException, Depends, Body
from typing import Dict, Any, Optional
from datetime import datetime, timezone
import logging

from src.database.database import Database, DeviceSettings
from src.mqtt.mqtt_client import MQTTClient

logger = logging.getLogger(__name__)
settings_router = APIRouter()


@settings_router.get("/devices/{device_id}/settings")
async def get_device_settings(
    device_id: str,
    db: Database = Depends(lambda: Database())
):
    """
    Получение настроек устройства
    """
    try:
        async with db.get_session() as session:
            result = await session.execute(
                "SELECT * FROM device_settings WHERE device_id = :device_id ORDER BY updated_at DESC LIMIT 1",
                {"device_id": device_id}
            )
            
            settings = result.fetchone()
            
            if not settings:
                raise HTTPException(status_code=404, detail="No settings found for device")
            
            return dict(settings._mapping)
            
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error getting settings for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@settings_router.put("/devices/{device_id}/settings")
async def update_device_settings(
    device_id: str,
    settings_data: Dict[str, Any] = Body(...),
    db: Database = Depends(lambda: Database())
):
    """
    Обновление настроек устройства
    """
    try:
        # Проверка существования устройства
        async with db.get_session() as session:
            result = await session.execute(
                "SELECT id FROM devices WHERE id = :device_id",
                {"device_id": device_id}
            )
            
            if not result.fetchone():
                raise HTTPException(status_code=404, detail="Device not found")
        
        # Создание новых настроек
        device_settings = DeviceSettings(
            device_id=device_id,
            work_mode=settings_data.get("work_mode"),
            energy_pattern=settings_data.get("energy_pattern"),
            grid_charge=settings_data.get("grid_charge", False),
            generator_charge=settings_data.get("generator_charge", False),
            max_charge_a=settings_data.get("max_charge_a"),
            max_discharge_a=settings_data.get("max_discharge_a"),
            grid_charge_a=settings_data.get("grid_charge_a"),
            tou_enabled=settings_data.get("tou_enabled", False),
            tou_slots=settings_data.get("tou_slots"),
            created_at=datetime.now(timezone.utc),
            updated_at=datetime.now(timezone.utc)
        )
        
        async with db.get_session() as session:
            session.add(device_settings)
            await session.commit()
            
        # Публикация обновленных настроек
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_settings(device_id, settings_data)
        
        return {"message": "Settings updated successfully", "device_id": device_id}
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error updating settings for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@settings_router.post("/devices/{device_id}/settings/work-mode")
async def set_work_mode(
    device_id: str,
    work_mode: str = Body(..., embed=True),
    db: Database = Depends(lambda: Database())
):
    """
    Установка режима работы инвертора
    """
    try:
        # Валидация режима работы
        valid_modes = [
            "using_pv", "using_battery", "using_grid", "save_battery", 
            "load_first", "zero_export_to_ct", "unknown"
        ]
        
        if work_mode not in valid_modes:
            raise HTTPException(status_code=400, detail=f"Invalid work mode. Valid modes: {valid_modes}")
        
        # Обновление настроек
        await update_device_settings(
            device_id,
            {"work_mode": work_mode},
            db
        )
        
        import uuid
        cmd_id = uuid.uuid4().hex[:8]
        await db.create_command(cmd_id, device_id, "set_work_mode", {"mode": work_mode}, 0x00F4, None)
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_command(device_id, "set_work_mode", {"mode": work_mode}, cmd_id=cmd_id)
        
        return {"message": f"Work mode set to {work_mode}", "device_id": device_id, "cmd_id": cmd_id}
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error setting work mode for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@settings_router.post("/devices/{device_id}/settings/grid-charge")
async def set_grid_charge(
    device_id: str,
    grid_charge: bool = Body(..., embed=True),
    db: Database = Depends(lambda: Database())
):
    """
    Включение/отключение зарядки от сети
    """
    try:
        # Обновление настроек
        await update_device_settings(
            device_id,
            {"grid_charge": grid_charge},
            db
        )
        
        import uuid
        cmd_id = uuid.uuid4().hex[:8]
        await db.create_command(cmd_id, device_id, "set_grid_charge", {"enabled": grid_charge}, 0x00E8, 1 if grid_charge else 0)
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_command(device_id, "set_grid_charge", {"enabled": grid_charge}, cmd_id=cmd_id)
        
        return {"message": f"Grid charge {'enabled' if grid_charge else 'disabled'}", "device_id": device_id, "cmd_id": cmd_id}
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error setting grid charge for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@settings_router.post("/devices/{device_id}/settings/current-limits")
async def set_current_limits(
    device_id: str,
    limits: Dict[str, float] = Body(..., embed=True),
    db: Database = Depends(lambda: Database())
):
    """
    Установка ограничений токов
    """
    try:
        # Валидация параметров
        if "max_charge_a" in limits and (limits["max_charge_a"] < 0 or limits["max_charge_a"] > 100):
            raise HTTPException(status_code=400, detail="Max charge current must be between 0 and 100A")
        
        if "max_discharge_a" in limits and (limits["max_discharge_a"] < 0 or limits["max_discharge_a"] > 100):
            raise HTTPException(status_code=400, detail="Max discharge current must be between 0 and 100A")
        
        if "grid_charge_a" in limits and (limits["grid_charge_a"] < 0 or limits["grid_charge_a"] > 100):
            raise HTTPException(status_code=400, detail="Grid charge current must be between 0 and 100A")
        
        # Обновление настроек
        await update_device_settings(
            device_id,
            limits,
            db
        )
        
        import uuid
        cmd_ids = []
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            if "max_charge_a" in limits:
                cid = uuid.uuid4().hex[:8]
                await db.create_command(cid, device_id, "set_max_charge_current", {"amps": limits["max_charge_a"]}, 0x00D2, int(limits["max_charge_a"]))
                await mqtt_client.publish_device_command(device_id, "set_max_charge_current", {"amps": limits["max_charge_a"]}, cmd_id=cid)
                cmd_ids.append(cid)
            if "max_discharge_a" in limits:
                cid = uuid.uuid4().hex[:8]
                await db.create_command(cid, device_id, "set_max_discharge_current", {"amps": limits["max_discharge_a"]}, 0x00D3, int(limits["max_discharge_a"]))
                await mqtt_client.publish_device_command(device_id, "set_max_discharge_current", {"amps": limits["max_discharge_a"]}, cmd_id=cid)
                cmd_ids.append(cid)
            if "grid_charge_a" in limits:
                cid = uuid.uuid4().hex[:8]
                await db.create_command(cid, device_id, "set_grid_charge_current", {"amps": limits["grid_charge_a"]}, 0x00E6, int(limits["grid_charge_a"]))
                await mqtt_client.publish_device_command(device_id, "set_grid_charge_current", {"amps": limits["grid_charge_a"]}, cmd_id=cid)
                cmd_ids.append(cid)
        
        return {"message": "Current limits updated", "device_id": device_id, "limits": limits, "cmd_ids": cmd_ids}
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error setting current limits for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@settings_router.post("/devices/{device_id}/settings/time-of-use")
async def set_time_of_use(
    device_id: str,
    tou_config: Dict[str, Any] = Body(..., embed=True),
    db: Database = Depends(lambda: Database())
):
    """
    Настройка Time of Use (TOU)
    """
    try:
        # Валидация TOU конфигурации
        if "enabled" not in tou_config:
            raise HTTPException(status_code=400, detail="TOU enabled status is required")
        
        if "slots" in tou_config:
            slots = tou_config["slots"]
            if len(slots) > 6:
                raise HTTPException(status_code=400, detail="Maximum 6 TOU slots allowed")
            
            for slot in slots:
                if "start_time" not in slot or "end_time" not in slot:
                    raise HTTPException(status_code=400, detail="Each TOU slot must have start_time and end_time")
        
        # Обновление настроек
        await update_device_settings(
            device_id,
            {
                "tou_enabled": tou_config["enabled"],
                "tou_slots": tou_config.get("slots")
            },
            db
        )
        
        import uuid
        cmd_id = uuid.uuid4().hex[:8]
        await db.create_command(cmd_id, device_id, "set_time_of_use", tou_config)
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_command(device_id, "set_time_of_use", tou_config, cmd_id=cmd_id)
        
        return {"message": "TOU settings updated", "device_id": device_id, "tou_config": tou_config, "cmd_id": cmd_id}
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error setting TOU for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@settings_router.get("/devices/{device_id}/settings/work-modes")
async def get_available_work_modes():
    """
    Получение списка доступных режимов работы
    """
    return {
        "work_modes": [
            {
                "value": "using_pv",
                "name": "Использовать солнечную энергию",
                "description": "Приоритет использование солнечной энергии"
            },
            {
                "value": "using_battery",
                "name": "Использовать батарею",
                "description": "Приоритет использование энергии батареи"
            },
            {
                "value": "using_grid",
                "name": "Использовать сеть",
                "description": "Приоритет использование энергии сети"
            },
            {
                "value": "save_battery",
                "name": "Экономия батареи",
                "description": "Минимальное использование батареи"
            },
            {
                "value": "load_first",
                "name": "Нагрузка в первую очередь",
                "description": "Питание нагрузки от доступных источников"
            },
            {
                "value": "zero_export_to_ct",
                "name": "Нулевой экспорт по трансформатору",
                "description": "Запрет экспорта энергии в сеть"
            }
        ]
    }


@settings_router.get("/devices/{device_id}/settings/time-of-use/template")
async def get_tou_template():
    """
    Получение шаблона Time of Use
    """
    return {
        "template": {
            "enabled": True,
            "slots": [
                {
                    "id": 1,
                    "name": "Ночной тариф",
                    "start_time": "23:00",
                    "end_time": "07:00",
                    "rate": 0.15
                },
                {
                    "id": 2,
                    "name": "Дневной тариф",
                    "start_time": "07:00",
                    "end_time": "23:00",
                    "rate": 0.30
                }
            ]
        }
    }


@settings_router.post("/devices/{device_id}/settings/reset")
async def reset_device_settings(
    device_id: str,
    db: Database = Depends(lambda: Database())
):
    """
    Сброс настроек устройства к значениям по умолчанию
    """
    try:
        # Сброс настроек
        default_settings = {
            "work_mode": "load_first",
            "energy_pattern": "load_first",
            "grid_charge": False,
            "generator_charge": False,
            "max_charge_a": 60,
            "max_discharge_a": 80,
            "grid_charge_a": 40,
            "tou_enabled": False,
            "tou_slots": []
        }
        
        await update_device_settings(device_id, default_settings, db)
        
        import uuid
        cmd_id = uuid.uuid4().hex[:8]
        await db.create_command(cmd_id, device_id, "reset_settings", default_settings)
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_command(device_id, "reset_settings", cmd_id=cmd_id)
        
        return {"message": "Settings reset to defaults", "device_id": device_id, "cmd_id": cmd_id}
        
    except Exception as e:
        logger.error(f"Error resetting settings for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))