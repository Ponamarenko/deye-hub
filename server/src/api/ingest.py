"""POST /api/v1/ingest — приём конвертов от устройств."""

import json
import logging
from datetime import datetime, timezone

from fastapi import APIRouter, Depends, Request
from fastapi.responses import JSONResponse
from pydantic import ValidationError

from src.database import Repository, get_repo
from src.schemas import IngestEnvelope
from src.security import hash_token

logger = logging.getLogger(__name__)
ingest_router = APIRouter()


def _error(status: int, detail: str) -> JSONResponse:
    return JSONResponse(status_code=status, content={"detail": detail})


@ingest_router.post("/ingest")
async def ingest(request: Request, repo: Repository = Depends(get_repo)):
    settings = request.app.state.settings
    limit = settings.max_body_bytes

    declared = request.headers.get("content-length")
    if declared and declared.isdigit() and int(declared) > limit:
        return _error(413, "body too large")

    raw = await request.body()
    if len(raw) > limit:
        return _error(413, "body too large")

    auth = request.headers.get("authorization", "")
    if not auth.lower().startswith("bearer "):
        return _error(401, "bearer token required")
    token = auth.split(None, 1)[1].strip()
    if not token:
        return _error(401, "bearer token required")

    device = await repo.find_device_by_token_hash(hash_token(token))
    if not device:
        return _error(401, "unknown token")
    if device.get("disabled"):
        return _error(403, "device disabled")

    try:
        payload = json.loads(raw)
    except (json.JSONDecodeError, UnicodeDecodeError):
        return _error(422, "invalid json")

    try:
        env = IngestEnvelope.model_validate(payload)
    except ValidationError as exc:
        return JSONResponse(status_code=422, content={"detail": exc.errors()})

    if request.headers.get("x-device-id") != env.device_id:
        return _error(403, "X-Device-Id does not match device_id")

    if env.kind == "telemetry" and env.telemetry is None:
        return _error(422, "telemetry object is required")
    if env.kind == "aggregate" and env.aggregate is None:
        return _error(422, "aggregate object is required")

    received_at = datetime.now(timezone.utc)
    inserted = await repo.record(device, env, received_at)
    if not inserted:
        logger.info("duplicate envelope device=%s boot=%s seq=%s", env.device_id, env.boot_id, env.seq)
        return {"ok": True, "dup": True}

    return {"ok": True, "dup": False}
