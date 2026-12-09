"""Чтение телеметрии. Доступ проверяет middleware в main.py."""

from fastapi import APIRouter, Depends, HTTPException, Query

from src.database import Repository, get_repo

telemetry_router = APIRouter()


@telemetry_router.get("/devices")
async def list_devices(repo: Repository = Depends(get_repo)):
    raise HTTPException(status_code=501, detail="device list is not implemented yet")


@telemetry_router.get("/telemetry/{device_id}/latest")
async def latest(
    device_id: str,
    limit: int = Query(default=1, ge=1, le=1000),
    repo: Repository = Depends(get_repo),
):
    rows = await repo.latest_telemetry(device_id, limit)
    return {"device_id": device_id, "count": len(rows), "data": rows}
