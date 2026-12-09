"""Тесты приёма данных. БД заменена заглушкой, сеть не нужна."""

import json
from datetime import datetime

import pytest
from fastapi.testclient import TestClient

from src.config import Settings
from src.main import create_app
from src.security import hash_token

DEVICE_ID = "deye-19B4E8"
TOKEN = "test-device-token-0123456789abcdef"
ADMIN_KEY = "test-admin-key-0123456789"


class FakeRepo:
    """Минимальная замена Repository для тестов."""

    def __init__(self):
        self.pool = object()
        self.devices: dict[str, dict] = {}
        self.seen: set[tuple[str, str, int]] = set()
        self.records = []

    async def find_device_by_token_hash(self, token_hash: str):
        for device in self.devices.values():
            if device["token_hash"] == token_hash:
                return device
        return None

    async def get_device(self, device_id: str):
        return self.devices.get(device_id)

    async def create_device(self, device_id: str, name: str, token_hash: str):
        self.devices[device_id] = {
            "device_id": device_id,
            "name": name,
            "token_hash": token_hash,
            "disabled": False,
            "fw": None,
            "last_seen": None,
        }

    async def rotate_token(self, device_id: str, token_hash: str) -> bool:
        if device_id not in self.devices:
            return False
        self.devices[device_id]["token_hash"] = token_hash
        return True

    async def disable_device(self, device_id: str) -> bool:
        if device_id not in self.devices:
            return False
        self.devices[device_id]["disabled"] = True
        return True

    async def record(self, device: dict, env, received_at: datetime) -> bool:
        key = (env.device_id, env.boot_id, env.seq)
        if key in self.seen:
            return False
        self.seen.add(key)
        self.records.append(env)
        device["last_seen"] = received_at
        device["fw"] = env.fw
        return True

    async def latest_telemetry(self, device_id: str, limit: int = 100):
        return []


@pytest.fixture
def client():
    repo = FakeRepo()
    settings = Settings(admin_api_key=ADMIN_KEY, secret_key="x" * 32)
    app = create_app(settings=settings, repo=repo)
    with TestClient(app) as test_client:
        test_client.repo = repo
        yield test_client


@pytest.fixture
def device(client):
    client.repo.devices[DEVICE_ID] = {
        "device_id": DEVICE_ID,
        "name": DEVICE_ID,
        "token_hash": hash_token(TOKEN),
        "disabled": False,
        "fw": None,
        "last_seen": None,
    }
    return client.repo.devices[DEVICE_ID]


def envelope(**overrides):
    body = {
        "device_id": DEVICE_ID,
        "fw": "1.2.5",
        "boot_id": "b7d1c0",
        "seq": 1,
        "ts": 1765200000,
        "ts_quality": "ntp",
        "kind": "telemetry",
        "uptime_ms": 120000,
        "telemetry": {
            "inverter_sn": 2507245705,
            "pv": {"pv1_w": 1200.0, "today_kwh": 3.2},
            "battery": {"soc": 81.0},
            "grid": {"power_w": -120.0},
            "load": {"power_w": 300.0},
        },
    }
    body.update(overrides)
    return body


def headers(token: str | None = TOKEN, device_id: str | None = DEVICE_ID):
    result = {"Content-Type": "application/json"}
    if token:
        result["Authorization"] = f"Bearer {token}"
    if device_id:
        result["X-Device-Id"] = device_id
    return result


def test_valid_ingest(client, device):
    response = client.post("/api/v1/ingest", json=envelope(), headers=headers())
    assert response.status_code == 200, response.text
    assert response.json() == {"ok": True, "dup": False}


def test_no_token(client, device):
    response = client.post("/api/v1/ingest", json=envelope(), headers=headers(token=None))
    assert response.status_code == 401


def test_bad_token(client, device):
    response = client.post("/api/v1/ingest", json=envelope(), headers=headers(token="wrong"))
    assert response.status_code == 401


def test_foreign_device_id(client, device):
    response = client.post("/api/v1/ingest", json=envelope(), headers=headers(device_id="deye-000000"))
    assert response.status_code == 403


def test_duplicate(client, device):
    first = client.post("/api/v1/ingest", json=envelope(), headers=headers())
    second = client.post("/api/v1/ingest", json=envelope(), headers=headers())
    assert first.status_code == 200
    assert second.status_code == 200
    assert second.json() == {"ok": True, "dup": True}


def test_body_too_large(client, device):
    body = envelope()
    body["telemetry"]["padding"] = "x" * (64 * 1024)
    response = client.post("/api/v1/ingest", json=body, headers=headers())
    assert response.status_code == 413


def test_broken_json(client, device):
    response = client.post(
        "/api/v1/ingest",
        content=b'{"device_id": ',
        headers=headers(),
    )
    assert response.status_code == 422


def test_uptime_ts_is_not_calendar(client, device):
    body = envelope(ts=5000, ts_quality="uptime")
    response = client.post("/api/v1/ingest", json=body, headers=headers())
    assert response.status_code == 200
    assert client.repo.records[-1].ts == 5000


def test_admin_requires_key(client):
    response = client.post("/api/admin/devices", json={"device_id": "deye-AAAAAA", "name": "test"})
    assert response.status_code == 401

    created = client.post(
        "/api/admin/devices",
        json={"device_id": "deye-AAAAAA", "name": "test"},
        headers={"X-Admin-Key": ADMIN_KEY},
    )
    assert created.status_code == 200, created.text
    token = created.json()["token"]
    assert len(token) >= 32
    assert client.repo.devices["deye-AAAAAA"]["token_hash"] == hash_token(token)

    rotated = client.post(
        "/api/admin/devices/deye-AAAAAA/rotate-token",
        headers={"X-Admin-Key": ADMIN_KEY},
    )
    assert rotated.status_code == 200
    assert rotated.json()["token"] != token

    disabled = client.post(
        "/api/admin/devices/deye-AAAAAA/disable",
        headers={"X-Admin-Key": ADMIN_KEY},
    )
    assert disabled.status_code == 200
    assert client.repo.devices["deye-AAAAAA"]["disabled"] is True


def test_other_api_requires_auth(client, device):
    assert client.get("/api/v1/telemetry/deye-19B4E8/latest").status_code == 401
    assert client.get(
        "/api/v1/telemetry/deye-19B4E8/latest", headers=headers()
    ).status_code == 200
