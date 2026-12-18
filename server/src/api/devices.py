"""
API для работы с устройствами
"""

from fastapi import APIRouter, HTTPException, Depends, Body, Query
from typing import List, Optional, Dict, Any
from datetime import datetime, timezone
import logging

from src.database.database import Database, Device
from src.mqtt.mqtt_client import MQTTClient

logger = logging.getLogger(__name__)
devices_router = APIRouter()


@devices_router.get("/devices")
async def get_devices(
    limit: int = Query(100, ge=1, le=1000, description="Maximum number of devices"),
    offset: int = Query(0, ge=0, description="Offset for pagination"),
    db: Database = Depends(lambda: Database())
):
    """
    Получение списка устройств
    """
    try:
        # Получение сессии базы данных
        async with db.get_session() as session:
            result = await session.execute(
                f"""
                SELECT * FROM devices 
                ORDER BY last_seen DESC NULLS LAST, created_at DESC
                LIMIT {limit} OFFSET {offset}
                """
            )
            
            devices = [dict(row._mapping) for row in result.fetchall()]
            
            return {
                "devices": devices,
                "total": len(devices),
                "limit": limit,
                "offset": offset
            }
            
    except Exception as e:
        logger.error(f"Error getting devices: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@devices_router.get("/devices/{device_id}")
async def get_device(
    device_id: str,
    db: Database = Depends(lambda: Database())
):
    """
    Получение информации об устройстве
    """
    try:
        async with db.get_session() as session:
            result = await session.execute(
                "SELECT * FROM devices WHERE id = :device_id",
                {"device_id": device_id}
            )
            
            device = result.fetchone()
            
            if not device:
                raise HTTPException(status_code=404, detail="Device not found")
            
            return dict(device._mapping)
            
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error getting device {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@devices_router.post("/devices")
async def create_device(
    device_data: Dict[str, Any] = Body(...),
    db: Database = Depends(lambda: Database())
):
    """
    Создание нового устройства
    """
    try:
        device_id = device_data.get("id")
        if not device_id:
            raise HTTPException(status_code=400, detail="Device ID is required")
        
        # Проверка существования устройства
        async with db.get_session() as session:
            result = await session.execute(
                "SELECT id FROM devices WHERE id = :device_id",
                {"device_id": device_id}
            )
            
            if result.fetchone():
                raise HTTPException(status_code=400, detail="Device already exists")
        
        # Создание устройства
        device = Device(
            id=device_id,
            name=device_data.get("name", device_id),
            transport_mode=device_data.get("transport_mode", "ble"),
            ble_mac=device_data.get("ble_mac"),
            solarman_ip=device_data.get("solarman_ip"),
            modbus_slave_id=device_data.get("modbus_slave_id", 1),
            mqtt_config=device_data.get("mqtt_config"),
            config=device_data.get("config"),
            created_at=datetime.now(timezone.utc),
            last_seen=datetime.now(timezone.utc)
        )
        
        async with db.get_session() as session:
            session.add(device)
            await session.commit()
            
        # Публикация события создания устройства
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_status(device_id, {
                "status": "created",
                "timestamp": datetime.now(timezone.utc).isoformat()
            })
        
        return {"message": "Device created successfully", "device_id": device_id}
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error creating device: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@devices_router.put("/devices/{device_id}")
async def update_device(
    device_id: str,
    device_data: Dict[str, Any] = Body(...),
    db: Database = Depends(lambda: Database())
):
    """
    Обновление информации об устройстве
    """
    try:
        async with db.get_session() as session:
            # Получение устройства
            result = await session.execute(
                "SELECT * FROM devices WHERE id = :device_id",
                {"device_id": device_id}
            )
            
            device = result.fetchone()
            
            if not device:
                raise HTTPException(status_code=404, detail="Device not found")
            
            # Обновление полей
            update_fields = ["name", "transport_mode", "ble_mac", "solarman_ip", "modbus_slave_id", "mqtt_config", "config"]
            
            for field in update_fields:
                if field in device_data:
                    setattr(device, field, device_data[field])
            
            device.updated_at = datetime.now(timezone.utc)
            
            await session.commit()
            
        # Публикация события обновления устройства
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_status(device_id, {
                "status": "updated",
                "timestamp": datetime.now(timezone.utc).isoformat()
            })
        
        return {"message": "Device updated successfully", "device_id": device_id}
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error updating device {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@devices_router.delete("/devices/{device_id}")
async def delete_device(
    device_id: str,
    db: Database = Depends(lambda: Database())
):
    """
    Удаление устройства
    """
    try:
        async with db.get_session() as session:
            # Получение устройства
            result = await session.execute(
                "SELECT * FROM devices WHERE id = :device_id",
                {"device_id": device_id}
            )
            
            device = result.fetchone()
            
            if not device:
                raise HTTPException(status_code=404, detail="Device not found")
            
            # Удаление устройства
            await session.execute(
                "DELETE FROM devices WHERE id = :device_id",
                {"device_id": device_id}
            )
            
            await session.commit()
            
        # Публикация события удаления устройства
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_status(device_id, {
                "status": "deleted",
                "timestamp": datetime.now(timezone.utc).isoformat()
            })
        
        return {"message": "Device deleted successfully", "device_id": device_id}
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error deleting device {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@devices_router.post("/devices/{device_id}/ping")
async def ping_device(
    device_id: str,
    db: Database = Depends(lambda: Database())
):
    """
    Проверка доступности устройства
    """
    try:
        # Публикация команды ping
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_command(device_id, "ping")
            return {"message": "Ping sent to device", "device_id": device_id}
        else:
            raise HTTPException(status_code=503, detail="MQTT client not connected")
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error pinging device {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@devices_router.post("/devices/{device_id}/restart")
async def restart_device(
    device_id: str,
    db: Database = Depends(lambda: Database())
):
    """
    Перезагрузка устройства
    """
    try:
        # Публикация команды перезагрузки
        mqtt_client = MQTTClient()
        if mqtt_client.is_connected():
            await mqtt_client.publish_device_command(device_id, "restart")
            return {"message": "Restart command sent to device", "device_id": device_id}
        else:
            raise HTTPException(status_code=503, detail="MQTT client not connected")
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error restarting device {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@devices_router.get("/devices/{device_id}/status")
async def get_device_status(
    device_id: str,
    db: Database = Depends(lambda: Database())
):
    """
    Получение текущего статуса устройства
    """
    try:
        # Получение информации об устройстве
        device_info = await get_device(device_id, db)
        
        # Получение последней телеметрии
        async with db.get_session() as session:
            result = await session.execute(
                """
                SELECT * FROM telemetry 
                WHERE device_id = :device_id 
                ORDER BY time DESC 
                LIMIT 1
                """,
                {"device_id": device_id}
            )
            
            latest_telemetry = result.fetchone()
        
        # Расчет времени последнего обновления
        last_seen = device_info.get("last_seen")
        last_seen_ago = None
        
        if last_seen:
            last_seen_dt = datetime.fromisoformat(last_seen.replace('Z', '+00:00'))
            now = datetime.now(timezone.utc)
            delta = now - last_seen_dt
            
            if delta.total_seconds() < 60:
                last_seen_ago = f"{int(delta.total_seconds())} seconds ago"
            elif delta.total_seconds() < 3600:
                last_seen_ago = f"{int(delta.total_seconds() / 60)} minutes ago"
            else:
                last_seen_ago = f"{int(delta.total_seconds() / 3600)} hours ago"
        
        return {
            "device_id": device_id,
            "device_info": device_info,
            "last_telemetry": dict(latest_telemetry._mapping) if latest_telemetry else None,
            "last_seen_ago": last_seen_ago,
            "status": "online" if last_seen_ago and "seconds" in last_seen_ago else "offline"
        }
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error getting device status for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@devices_router.get("/devices/search")
async def search_devices(
    query: str = Query(..., description="Search query"),
    limit: int = Query(100, ge=1, le=1000, description="Maximum number of results"),
    db: Database = Depends(lambda: Database())
):
    """
    Поиск устройств
    """
    try:
        async with db.get_session() as session:
            result = await session.execute(
                f"""
                SELECT * FROM devices 
                WHERE id ILIKE :query OR name ILIKE :query
                ORDER BY last_seen DESC NULLS LAST, created_at DESC
                LIMIT {limit}
                """,
                {"query": f"%{query}%"}
            )
            
            devices = [dict(row._mapping) for row in result.fetchall()]
            
            return {
                "devices": devices,
                "total": len(devices),
                "query": query
            }
            
    except Exception as e:
        logger.error(f"Error searching devices: {e}")
        raise HTTPException(status_code=500, detail=str(e))

@devices_router.get("/devices/{device_id}/commands/{cmd_id}")
async def get_command_status(
    device_id: str,
    cmd_id: str,
    db: Database = Depends(lambda: Database())
):
    try:
        cmd = await db.get_command(cmd_id)
        if not cmd or cmd.get("device_id") != device_id:
            raise HTTPException(status_code=404, detail="Command not found")
        return cmd
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error getting command {cmd_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))
