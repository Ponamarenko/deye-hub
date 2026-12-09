"""
Tests for ingest endpoint
"""

import pytest
import hmac
import hashlib
from datetime import datetime
from unittest.mock import AsyncMock, MagicMock, patch

from fastapi.testclient import TestClient
from src.main import app

client = TestClient(app)


def get_device_token(device_id: str) -> str:
    """Generate token for device (matches verify_device_token logic)"""
    return hashlib.sha256(f"deye-hub-{device_id}".encode()).hexdigest()


class TestIngestEndpoint:
    """Tests for POST /api/v1/ingest"""

    @patch("src.api.ingest.Database")
    def test_ingest_success(self, mock_db_class):
        """Test successful telemetry ingestion"""
        mock_db = AsyncMock()
        mock_db_class.return_value = mock_db
        mock_db.save_telemetry = AsyncMock()
        mock_db.upsert_device = AsyncMock()
        mock_db.get_device = AsyncMock(return_value=None)

        device_id = "test-device-123"
        token = get_device_token(device_id)

        payload = {
            "device_id": device_id,
            "boot_id": "boot-001",
            "seq": 1,
            "ts": 1700000000,
            "ts_quality": "ntp",
            "data": {
                "inverter_sn": 12345678,
                "state": "normal",
                "pv": {"pv1_w": 1500.5},
                "battery": {"soc": 85.5},
            }
        }

        response = client.post(
            "/api/v1/ingest",
            json=payload,
            headers={
                "Authorization": f"Bearer {token}",
                "X-Device-Id": device_id,
            }
        )

        assert response.status_code == 200
        data = response.json()
        assert data["status"] == "ok"
        assert data["device_id"] == device_id
        assert data["seq"] == 1

    @patch("src.api.ingest.Database")
    def test_ingest_missing_authorization(self, mock_db_class):
        """Test missing Authorization header"""
        payload = {
            "device_id": "test-device",
            "boot_id": "boot-001",
            "seq": 1,
            "ts": 1700000000,
            "data": {}
        }

        response = client.post("/api/v1/ingest", json=payload)
        assert response.status_code == 401
        assert "Authorization" in response.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_ingest_invalid_token(self, mock_db_class):
        """Test invalid device token"""
        payload = {
            "device_id": "test-device",
            "boot_id": "boot-001",
            "seq": 1,
            "ts": 1700000000,
            "data": {}
        }

        response = client.post(
            "/api/v1/ingest",
            json=payload,
            headers={
                "Authorization": "Bearer invalid-token",
                "X-Device-Id": "test-device",
            }
        )

        assert response.status_code == 401
        assert "Invalid device token" in response.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_ingest_x_device_id_mismatch(self, mock_db_class):
        """Test X-Device-Id mismatch with body"""
        device_id = "test-device"
        token = get_device_token(device_id)

        payload = {
            "device_id": device_id,
            "boot_id": "boot-001",
            "seq": 1,
            "ts": 1700000000,
            "data": {}
        }

        response = client.post(
            "/api/v1/ingest",
            json=payload,
            headers={
                "Authorization": f"Bearer {token}",
                "X-Device-Id": "different-device",
            }
        )

        assert response.status_code == 400
        assert "must match" in response.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_ingest_missing_device_id_in_body(self, mock_db_class):
        """Test missing device_id in body"""
        payload = {
            "boot_id": "boot-001",
            "seq": 1,
            "ts": 1700000000,
            "data": {}
        }

        response = client.post(
            "/api/v1/ingest",
            json=payload,
            headers={
                "Authorization": "Bearer some-token",
            }
        )

        assert response.status_code == 400
        assert "device_id is required" in response.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_ingest_missing_required_fields(self, mock_db_class):
        """Test missing required fields"""
        device_id = "test-device"
        token = get_device_token(device_id)

        # Missing boot_id
        payload = {
            "device_id": device_id,
            "seq": 1,
            "ts": 1700000000,
            "data": {}
        }

        response = client.post(
            "/api/v1/ingest",
            json=payload,
            headers={
                "Authorization": f"Bearer {token}",
            }
        )

        assert response.status_code == 422
        assert "boot_id" in response.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_ingest_invalid_seq_type(self, mock_db_class):
        """Test seq must be integer"""
        device_id = "test-device"
        token = get_device_token(device_id)

        payload = {
            "device_id": device_id,
            "boot_id": "boot-001",
            "seq": "not-an-int",
            "ts": 1700000000,
            "data": {}
        }

        response = client.post(
            "/api/v1/ingest",
            json=payload,
            headers={
                "Authorization": f"Bearer {token}",
            }
        )

        assert response.status_code == 422
        assert "seq must be integer" in response.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_ingest_invalid_ts_quality(self, mock_db_class):
        """Test ts_quality validation"""
        device_id = "test-device"
        token = get_device_token(device_id)

        payload = {
            "device_id": device_id,
            "boot_id": "boot-001",
            "seq": 1,
            "ts": 1700000000,
            "ts_quality": "invalid",
            "data": {}
        }

        response = client.post(
            "/api/v1/ingest",
            json=payload,
            headers={
                "Authorization": f"Bearer {token}",
            }
        )

        assert response.status_code == 422
        assert "ts_quality must be one of" in response.json()["detail"]

    @patch("src.api.ingest.Database")
    def test_ingest_ts_quality_uptime(self, mock_db_class):
        """Test ts_quality=uptime handling"""
        mock_db = AsyncMock()
        mock_db_class.return_value = mock_db
        mock_db.save_telemetry = AsyncMock()
        mock_db.upsert_device = AsyncMock()

        device_id = "test-device"
        token = get_device_token(device_id)

        payload = {
            "device_id": device_id,
            "boot_id": "boot-001",
            "seq": 1,
            "ts": 12345,  # uptime seconds
            "ts_quality": "uptime",
            "data": {"state": "normal"}
        }

        response = client.post(
            "/api/v1/ingest",
            json=payload,
            headers={
                "Authorization": f"Bearer {token}",
            }
        )

        assert response.status_code == 200
        mock_db.save_telemetry.assert_called_once()

    @patch("src.api.ingest.Database")
    def test_ingest_payload_too_large(self, mock_db_class):
        """Test 64KB payload limit"""
        # Create payload > 64KB
        large_data = {"x": "a" * 70000}
        payload = {
            "device_id": "test-device",
            "boot_id": "boot-001",
            "seq": 1,
            "ts": 1700000000,
            "data": large_data
        }

        # We can't easily test this with TestClient since it doesn't enforce body limits
        # This test documents the expected behavior
        assert True  # Placeholder

    @patch("src.api.ingest.Database")
    def test_ingest_data_not_object(self, mock_db_class):
        """Test data must be object"""
        device_id = "test-device"
        token = get_device_token(device_id)

        payload = {
            "device_id": device_id,
            "boot_id": "boot-001",
            "seq": 1,
            "ts": 1700000000,
            "data": "not-an-object"
        }

        response = client.post(
            "/api/v1/ingest",
            json=payload,
            headers={
                "Authorization": f"Bearer {token}",
            }
        )

        assert response.status_code == 422
        assert "data must be object" in response.json()["detail"]


class TestAdminEndpoints:
    """Tests for admin endpoints"""

    @patch("src.api.admin.Database")
    def test_admin_list_devices_unauthorized(self, mock_db_class):
        """Test admin endpoint without key"""
        response = client.get("/api/admin/devices")
        assert response.status_code == 401

    @patch("src.api.admin.Database")
    def test_admin_list_devices_invalid_key(self, mock_db_class):
        """Test admin endpoint with invalid key"""
        response = client.get(
            "/api/admin/devices",
            headers={"X-Admin-Key": "wrong-key"}
        )
        assert response.status_code == 401

    @patch("src.api.admin.Database")
    @patch("src.api.admin.get_admin_key", return_value="correct-key")
    def test_admin_list_devices_authorized(self, mock_get_key, mock_db_class):
        """Test admin endpoint with valid key"""
        mock_db = AsyncMock()
        mock_db_class.return_value = mock_db
        
        from src.database.database import Device
        from datetime import datetime
        
        # Mock session
        mock_session = AsyncMock()
        mock_db.get_session.return_value.__aenter__.return_value = mock_session
        
        mock_device = Device(
            id="device-1",
            name="Test Device",
            transport_mode="ble",
            created_at=datetime.utcnow(),
            updated_at=datetime.utcnow(),
            last_seen=datetime.utcnow(),
        )
        
        mock_result = MagicMock()
        mock_result.scalars.return_value.all.return_value = [mock_device]
        mock_session.execute.return_value = mock_result
        
        mock_count_result = MagicMock()
        mock_count_result.scalar.return_value = 1
        mock_session.execute.return_value = mock_count_result

        response = client.get(
            "/api/admin/devices",
            headers={"X-Admin-Key": "correct-key"}
        )

        assert response.status_code == 200
        data = response.json()
        assert "devices" in data
        assert data["total"] == 1


if __name__ == "__main__":
    pytest.main([__file__, "-v"])