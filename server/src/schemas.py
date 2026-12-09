"""Схемы запросов и ответов. Формат конверта из docs/mqtt-and-server-api.md."""

from typing import Any, Literal

from pydantic import BaseModel, Field


class IngestEnvelope(BaseModel):
    device_id: str = Field(min_length=1, max_length=64)
    fw: str = Field(default="", max_length=32)
    boot_id: str = Field(min_length=1, max_length=64)
    seq: int = Field(ge=0)
    ts: int | None = None
    ts_quality: Literal["ntp", "uptime", "none"] = "none"
    kind: Literal["telemetry", "aggregate"]
    uptime_ms: int | None = Field(default=None, ge=0)
    telemetry: dict[str, Any] | None = None
    aggregate: dict[str, Any] | None = None


class DeviceCreate(BaseModel):
    device_id: str = Field(min_length=1, max_length=64, pattern=r"^[A-Za-z0-9._-]+$")
    name: str = Field(default="", max_length=128)


class DeviceCreated(BaseModel):
    device_id: str
    name: str
    token: str


class OkResponse(BaseModel):
    ok: bool = True
    dup: bool = False
