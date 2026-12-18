"""Tests for ingest endpoint and device token security."""
from types import SimpleNamespace
from unittest.mock import AsyncMock, MagicMock, patch
from fastapi.testclient import TestClient
from src.config.config import Settings
from src.main import app
from src.security.device_tokens import (
    generate_device_token, hash_device_token, verify_device_token,
)

client = TestClient(app)
SECRET = Settings().secret_key

def make_token():
    token = generate_device_token()
    return token, hash_device_token(token, SECRET)

def attach_db(mock_db_class, token_hash):
    mock_db = MagicMock()
    mock_db_class.return_value = mock_db
    mock_db.get_device = AsyncMock(return_value=SimpleNamespace(token_hash=token_hash))
    mock_db.save_telemetry = AsyncMock()
    mock_db.upsert_device = AsyncMock()
    return mock_db

def payload(device_id="test-device", **overrides):
    data = {"device_id": device_id, "boot_id": "boot-001", "seq": 1,
            "ts": 1700000000, "ts_quality": "ntp", "data": {"state": "normal"}}
    data.update(overrides)
    return data

class TestDeviceTokens:
    def test_random_tokens_unique(self):
        a, b = generate_device_token(), generate_device_token()
        assert a != b and len(a) >= 40

    def test_hash_is_hmac_not_token(self):
        t = generate_device_token()
        h = hash_device_token(t, SECRET)
        assert h != t and len(h) == 64
        assert hash_device_token(t, "other") != h

    def test_verify_match_and_mismatch(self):
        t = generate_device_token()
        h = hash_device_token(t, SECRET)
        assert verify_device_token(t, h, SECRET)
        assert not verify_device_token(t + "x", h, SECRET)
        assert not verify_device_token(t, "", SECRET)

class TestIngestEndpoint:
    @patch("src.api.ingest.Database")
    def test_success(self, mock_db_class):
        device_id = "dev-1"
        token, th = make_token()
        db = attach_db(mock_db_class, th)
        r = client.post("/api/v1/ingest", json=payload(device_id),
            headers={"Authorization": f"Bearer {token}", "X-Device-Id": device_id})
        assert r.status_code == 200 and r.json()["status"] == "ok"
        db.save_telemetry.assert_called_once()

    @patch("src.api.ingest.Database")
    def test_missing_authorization(self, mock_db_class):
        r = client.post("/api/v1/ingest", json=payload())
        assert r.status_code == 401 and "Authorization" in r.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_invalid_token_rejected(self, mock_db_class):
        token, th = make_token()
        attach_db(mock_db_class, th)
        r = client.post("/api/v1/ingest", json=payload(),
            headers={"Authorization": "Bearer invalid-token"})
        assert r.status_code == 401 and "Invalid device token" in r.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_device_without_token_rejected(self, mock_db_class):
        attach_db(mock_db_class, None)
        r = client.post("/api/v1/ingest", json=payload(),
            headers={"Authorization": "Bearer anything"})
        assert r.status_code == 401 and "not configured" in r.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_x_device_id_mismatch(self, mock_db_class):
        token, th = make_token()
        attach_db(mock_db_class, th)
        r = client.post("/api/v1/ingest", json=payload(),
            headers={"Authorization": f"Bearer {token}", "X-Device-Id": "other"})
        assert r.status_code == 400 and "must match" in r.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_missing_device_id(self, mock_db_class):
        r = client.post("/api/v1/ingest", json={"boot_id": "b", "seq": 1, "ts": 1, "data": {}},
            headers={"Authorization": "Bearer x"})
        assert r.status_code == 400 and "device_id is required" in r.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_missing_required_field(self, mock_db_class):
        token, th = make_token()
        attach_db(mock_db_class, th)
        body = payload(); del body["boot_id"]
        r = client.post("/api/v1/ingest", json=body,
            headers={"Authorization": f"Bearer {token}"})
        assert r.status_code == 422 and "boot_id" in r.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_invalid_seq_and_ts_quality_and_data(self, mock_db_class):
        token, th = make_token()
        attach_db(mock_db_class, th)
        h = {"Authorization": f"Bearer {token}"}
        r = client.post("/api/v1/ingest", json=payload(seq="bad"), headers=h)
        assert r.status_code == 422 and "seq must be integer" in r.json()["detail"]
        r = client.post("/api/v1/ingest", json=payload(ts_quality="bad"), headers=h)
        assert r.status_code == 422 and "ts_quality" in r.json()["detail"]
        r = client.post("/api/v1/ingest", json=payload(data="x"), headers=h)
        assert r.status_code == 422 and "data must be object" in r.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_uptime_success(self, mock_db_class):
        token, th = make_token()
        attach_db(mock_db_class, th)
        r = client.post("/api/v1/ingest", json=payload(ts=12345, ts_quality="uptime"),
            headers={"Authorization": f"Bearer {token}"})
        assert r.status_code == 200
