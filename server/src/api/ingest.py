"""Приём данных от устройств по HTTP (альтернатива MQTT)."""

import json
import logging
from datetime import datetime

from fastapi import APIRouter, Depends, HTTPException, Request

from src.database.database import Database

logger = logging.getLogger(__name__)
ingest_router = APIRouter()


async def get_db():
    db = Database()
    await db.connect()
    try:
        yield db
    finally:
        await db.disconnect()


@ingest_router.post("/ingest")
async def ingest(request: Request, db: Database = Depends(get_db)):
    raw = await request.body()
    try:
        payload = json.loads(raw)
    except Exception:
        raise HTTPException(status_code=400, detail="invalid json")

    if not isinstance(payload, dict):
        raise HTTPException(status_code=400, detail="invalid payload")

    device_id = payload.get("device_id") or request.headers.get("X-Device-Id")
    if not device_id:
        raise HTTPException(status_code=400, detail="device_id required")

    await db.ensure_device(device_id)

    kind = payload.get("kind", "telemetry")
    boot_id = payload.get("boot_id")
    seq = payload.get("seq")

    if boot_id is not None and seq is not None:
        try:
            is_new = await db.record_ingest(device_id, str(boot_id), int(seq), str(kind))
        except Exception as e:
            logger.error(f"ingest record failed: {e}")
            is_new = True
        if not is_new:
            return {"ok": True, "dup": True}

    if kind == "telemetry":
        telemetry = payload.get("telemetry")
        if not isinstance(telemetry, dict):
            raise HTTPException(status_code=422, detail="telemetry object is required")
        try:
            await db.save_telemetry(device_id, telemetry)
        except Exception as e:
            logger.error(f"failed to save telemetry: {e}")
            raise HTTPException(status_code=500, detail="failed to save telemetry")
        return {"ok": True, "dup": False}

    if kind == "aggregate":
        # Агрегаты пока не сохраняем отдельно; подтверждаем приём.
        return {"ok": True, "dup": False}

    raise HTTPException(status_code=422, detail="unknown kind")
