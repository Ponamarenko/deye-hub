"""
API для приема телеметрии от устройств (Ingest endpoint)
"""

from fastapi import APIRouter, HTTPException, Depends, Request, Header, Body
from typing import Dict, Any, Optional
from datetime import datetime, timezone
import logging
import hmac
import hashlib
import json

from src.database.database import Database
from src.config.config import Settings
from src.security.device_tokens import verify_device_token

logger = logging.getLogger(__name__)
ingest_router = APIRouter(prefix="/api/v1", tags=["ingest"])


def get_device_token_hash(device: Any) -> Optional[str]:
    if device is None:
        return None
    if isinstance(device, dict):
        return device.get("token_hash")
    return getattr(device, "token_hash", None)


async def get_device_from_db(db: Database, device_id: str) -> Optional[dict]:
    """Получение устройства из БД"""
    return await db.get_device(device_id)


@ingest_router.post("/ingest")
async def ingest_telemetry(
    request: Request,
    telemetry_data: Dict[str, Any] = Body(...),
    authorization: Optional[str] = Header(None, alias="Authorization"),
    x_device_id: Optional[str] = Header(None, alias="X-Device-Id"),
    db: Database = Depends(lambda: Database()),
):
    """
    Прием телеметрии от устройства Deye Hub.
    
    Headers:
    - Authorization: Bearer <token> (SHA256 токен устройства)
    - X-Device-Id: ID устройства (должен совпадать с device_id в теле)
    
    Body: JSON с телеметрией
    
    Returns:
    - 200: OK
    - 400: Invalid request
    - 401: Unauthorized
    - 413: Payload too large
    - 422: Validation error
    """
    # Проверка размера тела (макс 64KB)
    body = await request.body()
    if len(body) > 65536:
        raise HTTPException(status_code=413, detail="Payload too large (max 64KB)")
    
    # Проверка заголовка Authorization
    if not authorization or not authorization.startswith("Bearer "):
        raise HTTPException(status_code=401, detail="Missing or invalid Authorization header")
    
    token = authorization[7:]  # Убираем "Bearer "
    
    # Получение device_id из тела
    body_device_id = telemetry_data.get("device_id")
    if not body_device_id:
        raise HTTPException(status_code=400, detail="device_id is required in body")
    
    # Проверка X-Device-Id заголовка
    if x_device_id and x_device_id != body_device_id:
        raise HTTPException(status_code=400, detail="X-Device-Id must match device_id in body")
    
    device_id = body_device_id
    
    # Random per-device bearer token: only an HMAC-SHA256 hash is stored.
    device = await get_device_from_db(db, device_id)
    stored_hash = get_device_token_hash(device)
    if not stored_hash:
        logger.warning(f"Device token not configured for {device_id}")
        raise HTTPException(status_code=401, detail="Device token not configured")
    if not verify_device_token(token, stored_hash, Settings().secret_key):
        logger.warning(f"Invalid token for device {device_id}")
        raise HTTPException(status_code=401, detail="Invalid device token")
    
    # Валидация обязательных полей
    required_fields = ["boot_id", "seq", "ts", "data"]
    for field in required_fields:
        if field not in telemetry_data:
            raise HTTPException(status_code=422, detail=f"Missing required field: {field}")
    
    boot_id = telemetry_data["boot_id"]
    seq = telemetry_data["seq"]
    ts = telemetry_data["ts"]
    ts_quality = telemetry_data.get("ts_quality", "uptime")
    data = telemetry_data["data"]
    
    # Проверка типов
    if not isinstance(boot_id, str):
        raise HTTPException(status_code=422, detail="boot_id must be string")
    if not isinstance(seq, int):
        raise HTTPException(status_code=422, detail="seq must be integer")
    if not isinstance(ts, int):
        raise HTTPException(status_code=422, detail="ts must be integer (unix timestamp)")
    if not isinstance(data, dict):
        raise HTTPException(status_code=422, detail="data must be object")
    
    # Проверка ts_quality
    if ts_quality not in ["uptime", "rtc", "ntp"]:
        raise HTTPException(status_code=422, detail="ts_quality must be one of: uptime, rtc, ntp")
    
    # Дедупликация по (device_id, boot_id, seq)
    # В production нужно хранить последние обработанные seq в Redis/БД
    # Здесь упрощенная проверка - пропускаем (предполагаем, что БД обработает уникальность)
    
    # Преобразование timestamp
    if ts_quality == "uptime":
        # ts - это uptime в секундах, нужно преобразовать в абсолютное время
        # Примерно: server_time - (current_uptime - ts)
        # Для простоты используем текущее время сервера
        telemetry_time = datetime.now(timezone.utc)
    else:
        # rtc или ntp - ts это unix timestamp
        telemetry_time = datetime.fromtimestamp(ts, timezone.utc)
    
    # Подготовка данных для сохранения
    save_data = {
        "inverter_sn": data.get("inverter_sn"),
        "state": data.get("state"),
        "alarm": data.get("alarm"),
        "fault": data.get("fault"),
        "pv": data.get("pv", {}),
        "battery": data.get("battery", {}),
        "grid": data.get("grid", {}),
        "load": data.get("load", {}),
        "temp": data.get("temp", {}),
    }
    
    # Сохранение телеметрии
    try:
        await db.save_telemetry(device_id, save_data)
    except Exception as e:
        logger.error(f"Failed to save telemetry for {device_id}: {e}")
        raise HTTPException(status_code=500, detail="Failed to save telemetry")
    
    # Обновление last_seen устройства
    try:
        await db.upsert_device({
            "device_id": device_id,
            "name": device_id,
            "transport_mode": "ble",
        })
    except Exception as e:
        logger.warning(f"Failed to update device last_seen: {e}")
    
    logger.info(f"Ingested telemetry from {device_id}: boot_id={boot_id}, seq={seq}, ts_quality={ts_quality}")
    
    return {
        "status": "ok",
        "device_id": device_id,
        "seq": seq,
        "timestamp": datetime.now(timezone.utc).isoformat()
    }