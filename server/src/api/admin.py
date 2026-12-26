"""
Admin API endpoints
"""

from fastapi import APIRouter, HTTPException, Depends, Header, Request
from typing import Dict, Any, Optional, List
from datetime import datetime, timezone, timedelta
import logging
import hmac
import hashlib

from src.database.database import Database
from src.config.config import Settings
from src.security.device_tokens import generate_device_token, hash_device_token

logger = logging.getLogger(__name__)
admin_router = APIRouter(prefix="/api", tags=["admin"])


ADMIN_API_KEY = None  # Will be loaded from env


def get_admin_key() -> str:
    """Получение админского ключа из настроек"""
    global ADMIN_API_KEY
    if ADMIN_API_KEY is None:
        settings = Settings()
        ADMIN_API_KEY = settings.admin_api_key
    return ADMIN_API_KEY


async def verify_admin_key(x_admin_key: Optional[str] = Header(None, alias="X-Admin-Key")):
    """Проверка админского ключа"""
    expected_key = get_admin_key()
    if not expected_key:
        raise HTTPException(status_code=503, detail="Admin API not configured")
    
    if not x_admin_key or not hmac.compare_digest(x_admin_key, expected_key):
        raise HTTPException(status_code=401, detail="Invalid admin key")
    
    return True


@admin_router.get("/admin/devices")
async def admin_list_devices(
    limit: int = 100,
    offset: int = 0,
    authorized: bool = Depends(verify_admin_key),
    db: Database = Depends(lambda: Database()),
):
    """Список всех устройств (admin)"""
    try:
        async for session in db.get_session():
            from sqlalchemy import select, func
            from src.database.database import Device
            
            # Подсчет общего количества
            total_result = await session.execute(select(func.count(Device.id)))
            total = total_result.scalar()
            
            # Получение устройств с пагинацией
            result = await session.execute(
                select(Device)
                .order_by(Device.last_seen.desc().nullslast(), Device.created_at.desc())
                .limit(limit)
                .offset(offset)
            )
            devices = result.scalars().all()
            
            return {
                "devices": [
                    {
                        "id": d.id,
                        "name": d.name,
                        "transport_mode": d.transport_mode,
                        "ble_mac": d.ble_mac,
                        "solarman_ip": d.solarman_ip,
                        "modbus_slave_id": d.modbus_slave_id,
                        "created_at": d.created_at.isoformat() if d.created_at else None,
                        "updated_at": d.updated_at.isoformat() if d.updated_at else None,
                        "last_seen": d.last_seen.isoformat() if d.last_seen else None,
                    }
                    for d in devices
                ],
                "total": total,
                "limit": limit,
                "offset": offset,
            }
    except Exception as e:
        logger.error(f"Admin list devices error: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@admin_router.get("/admin/devices/{device_id}")
async def admin_get_device(
    device_id: str,
    authorized: bool = Depends(verify_admin_key),
    db: Database = Depends(lambda: Database()),
):
    """Получение устройства (admin)"""
    try:
        device = await db.get_device(device_id)
        if not device:
            raise HTTPException(status_code=404, detail="Device not found")
        
        return {
            "id": device.id,
            "name": device.name,
            "transport_mode": device.transport_mode,
            "ble_mac": device.ble_mac,
            "solarman_ip": device.solarman_ip,
            "modbus_slave_id": device.modbus_slave_id,
            "mqtt_config": device.mqtt_config,
            "config": device.config,
            "created_at": device.created_at.isoformat() if device.created_at else None,
            "updated_at": device.updated_at.isoformat() if device.updated_at else None,
            "last_seen": device.last_seen.isoformat() if device.last_seen else None,
        }
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Admin get device error: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@admin_router.delete("/admin/devices/{device_id}")
async def admin_delete_device(
    device_id: str,
    authorized: bool = Depends(verify_admin_key),
    db: Database = Depends(lambda: Database()),
):
    """Удаление устройства (admin)"""
    try:
        async for session in db.get_session():
            from sqlalchemy import select, delete
            from src.database.database import Device
            
            result = await session.execute(
                select(Device).where(Device.id == device_id)
            )
            device = result.scalar_one_or_none()
            
            if not device:
                raise HTTPException(status_code=404, detail="Device not found")
            
            await session.execute(delete(Device).where(Device.id == device_id))
            await session.commit()
        
        return {"message": "Device deleted", "device_id": device_id}
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Admin delete device error: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@admin_router.get("/admin/stats")
async def admin_stats(
    authorized: bool = Depends(verify_admin_key),
    db: Database = Depends(lambda: Database()),
):
    """Статистика системы (admin)"""
    try:
        async for session in db.get_session():
            from sqlalchemy import select, func, text
            from src.database.database import Device, Telemetry
            
            # Количество устройств
            devices_count = await session.execute(select(func.count(Device.id)))
            total_devices = devices_count.scalar()
            
            # Онлайн устройств (last_seen < 5 мин)
            online_result = await session.execute(
                select(func.count(Device.id))
                .where(Device.last_seen > datetime.now(timezone.utc) - timedelta(minutes=5))
            )
            online_devices = online_result.scalar()
            
            # Количество записей телеметрии
            telemetry_count = await session.execute(select(func.count(Telemetry.time)))
            total_telemetry = telemetry_count.scalar()
            
            # Последние 24 часа телеметрии
            day_ago = datetime.now(timezone.utc) - timedelta(hours=24)
            recent_count = await session.execute(
                select(func.count(Telemetry.time))
                .where(Telemetry.time > day_ago)
            )
            recent_telemetry = recent_count.scalar()
            
            return {
                "devices": {
                    "total": total_devices,
                    "online": online_devices,
                },
                "telemetry": {
                    "total_records": total_telemetry,
                    "last_24h": recent_telemetry,
                },
                "timestamp": datetime.now(timezone.utc).isoformat(),
            }
    except Exception as e:
        logger.error(f"Admin stats error: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@admin_router.get("/admin/health")
async def admin_health(
    authorized: bool = Depends(verify_admin_key),
    db: Database = Depends(lambda: Database()),
):
    """Проверка здоровья системы (admin)"""
    try:
        # Проверка БД
        db_healthy = False
        try:
            async for session in db.get_session():
                from sqlalchemy import text
                await session.execute(text("SELECT 1"))
                db_healthy = True
        except Exception:
            pass
        
        return {
            "database": "healthy" if db_healthy else "unhealthy",
            "timestamp": datetime.now(timezone.utc).isoformat(),
        }
    except Exception as e:
        logger.error(f"Admin health error: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@admin_router.post("/admin/devices/{device_id}/token")
async def admin_generate_device_token(
    device_id: str,
    authorized: bool = Depends(verify_admin_key),
    db: Database = Depends(lambda: Database()),
):
    """Генерация токена для устройства (admin)"""
    device = await db.get_device(device_id)
    if not device:
        raise HTTPException(status_code=404, detail="Device not found")
    
    # Random token, returned once; only an HMAC hash is stored.
    token = generate_device_token()
    token_hash = hash_device_token(token, Settings().secret_key)
    await db.set_device_token_hash(device_id, token_hash)

    return {
        "device_id": device_id,
        "token": token,
        "token_type": "Bearer",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "note": "Store this token now: it is shown once and only its hash is kept.",
    }