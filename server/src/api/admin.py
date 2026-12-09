"""Реестр устройств. Все методы требуют заголовок X-Admin-Key."""

import logging
import secrets

from fastapi import APIRouter, Depends, HTTPException

from src.database import Repository, get_repo
from src.schemas import DeviceCreate, DeviceCreated
from src.security import TOKEN_BYTES, hash_token, require_admin

logger = logging.getLogger(__name__)
admin_router = APIRouter(dependencies=[Depends(require_admin)])


@admin_router.post("/admin/devices", response_model=DeviceCreated)
async def create_device(body: DeviceCreate, repo: Repository = Depends(get_repo)):
    if await repo.get_device(body.device_id):
        raise HTTPException(status_code=409, detail="device already exists")

    token = secrets.token_urlsafe(TOKEN_BYTES)
    await repo.create_device(body.device_id, body.name, hash_token(token))
    logger.info("device created: %s", body.device_id)
    return DeviceCreated(device_id=body.device_id, name=body.name or body.device_id, token=token)


@admin_router.post("/admin/devices/{device_id}/rotate-token", response_model=DeviceCreated)
async def rotate_token(device_id: str, repo: Repository = Depends(get_repo)):
    device = await repo.get_device(device_id)
    if not device:
        raise HTTPException(status_code=404, detail="device not found")

    token = secrets.token_urlsafe(TOKEN_BYTES)
    await repo.rotate_token(device_id, hash_token(token))
    logger.info("token rotated: %s", device_id)
    return DeviceCreated(device_id=device_id, name=device["name"], token=token)


@admin_router.post("/admin/devices/{device_id}/disable")
async def disable_device(device_id: str, repo: Repository = Depends(get_repo)):
    if not await repo.disable_device(device_id):
        raise HTTPException(status_code=404, detail="device not found")
    logger.info("device disabled: %s", device_id)
    return {"ok": True}
