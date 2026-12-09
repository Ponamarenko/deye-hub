"""Доступ к TimescaleDB через пул asyncpg.

Пул создаётся один раз в lifespan приложения. Все запросы идут через него.
Репозиторий можно заменить заглушкой в тестах (см. tests/test_ingest.py).
"""

import json
import logging
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

import asyncpg
from fastapi import Request

from src.schemas import IngestEnvelope

logger = logging.getLogger(__name__)

MIGRATIONS_DIR = Path(__file__).resolve().parent.parent / "database" / "migrations"


def _num(value: Any) -> float | None:
    try:
        return float(value)
    except (TypeError, ValueError):
        return None


class Repository:
    """Работа с устройствами, телеметрией и агрегатами."""

    def __init__(self, dsn: str):
        self.dsn = dsn
        self.pool: asyncpg.Pool | None = None

    async def connect(self) -> None:
        self.pool = await asyncpg.create_pool(self.dsn, min_size=1, max_size=5)
        await self.migrate()

    async def migrate(self) -> None:
        if not self.pool:
            return
        for path in sorted(MIGRATIONS_DIR.glob("*.sql")):
            async with self.pool.acquire() as conn:
                await conn.execute(path.read_text(encoding="utf-8"))
            logger.info("migration applied: %s", path.name)

    async def close(self) -> None:
        if self.pool:
            await self.pool.close()
            self.pool = None

    # --- устройства ---

    async def find_device_by_token_hash(self, token_hash: str) -> dict | None:
        async with self.pool.acquire() as conn:
            row = await conn.fetchrow(
                "SELECT * FROM devices WHERE token_hash = $1", token_hash
            )
        return dict(row) if row else None

    async def get_device(self, device_id: str) -> dict | None:
        async with self.pool.acquire() as conn:
            row = await conn.fetchrow("SELECT * FROM devices WHERE device_id = $1", device_id)
        return dict(row) if row else None

    async def create_device(self, device_id: str, name: str, token_hash: str) -> None:
        async with self.pool.acquire() as conn:
            await conn.execute(
                "INSERT INTO devices (device_id, name, token_hash) VALUES ($1, $2, $3)",
                device_id,
                name or device_id,
                token_hash,
            )

    async def rotate_token(self, device_id: str, token_hash: str) -> bool:
        async with self.pool.acquire() as conn:
            status = await conn.execute(
                "UPDATE devices SET token_hash = $2 WHERE device_id = $1",
                device_id,
                token_hash,
            )
        return status.endswith("1")

    async def disable_device(self, device_id: str) -> bool:
        async with self.pool.acquire() as conn:
            status = await conn.execute(
                "UPDATE devices SET disabled = TRUE WHERE device_id = $1", device_id
            )
        return status.endswith("1")

    # --- приём данных ---

    async def record(self, device: dict, env: IngestEnvelope, received_at: datetime) -> bool:
        """Записать конверт. False = повтор (device_id, boot_id, seq)."""
        async with self.pool.acquire() as conn:
            async with conn.transaction():
                inserted = await conn.fetchval(
                    """
                    INSERT INTO ingest_log (device_id, boot_id, seq, kind, received_at)
                    VALUES ($1, $2, $3, $4, $5)
                    ON CONFLICT (device_id, boot_id, seq) DO NOTHING
                    RETURNING id
                    """,
                    device["device_id"],
                    env.boot_id,
                    env.seq,
                    env.kind,
                    received_at,
                )
                if inserted is None:
                    return False

                ts = None
                if env.ts_quality != "uptime" and env.ts:
                    ts = datetime.fromtimestamp(env.ts, tz=timezone.utc)

                if env.kind == "telemetry":
                    await self._insert_telemetry(conn, device["device_id"], env, ts, received_at)
                else:
                    await self._insert_aggregate(conn, device["device_id"], env, ts, received_at)

                await conn.execute(
                    "UPDATE devices SET last_seen = $2, fw = $3 WHERE device_id = $1",
                    device["device_id"],
                    received_at,
                    env.fw or None,
                )
        return True

    async def _insert_telemetry(self, conn, device_id, env, ts, received_at) -> None:
        t = env.telemetry or {}
        pv = t.get("pv", {})
        bat = t.get("battery", {})
        grid = t.get("grid", {})
        load = t.get("load", {})
        temp = t.get("temp", {})
        await conn.execute(
            """
            INSERT INTO telemetry (
                received_at, device_id, ts, ts_quality, uptime_ms,
                inverter_sn, state, pv1_w, pv1_v, pv1_a, pv2_w, pv2_v, pv2_a,
                pv_today_kwh, pv_total_kwh,
                battery_soc, battery_voltage_v, battery_current_a, battery_power_w,
                battery_temp_c, battery_today_charge_kwh, battery_today_discharge_kwh,
                grid_voltage_v, grid_freq_hz, grid_power_w, grid_ct_power_w, grid_relay,
                grid_today_import_kwh, grid_today_export_kwh,
                load_power_w, load_inverter_w, load_today_kwh, temp_dc_c, temp_ac_c,
                payload
            ) VALUES (
                $1, $2, $3, $4, $5,
                $6, $7, $8, $9, $10, $11, $12, $13,
                $14, $15,
                $16, $17, $18, $19,
                $20, $21, $22,
                $23, $24, $25, $26, $27,
                $28, $29,
                $30, $31, $32, $33, $34,
                $35::jsonb
            )
            """,
            received_at, device_id, ts, env.ts_quality, env.uptime_ms,
            t.get("inverter_sn"), t.get("state"),
            _num(pv.get("pv1_w")), _num(pv.get("pv1_v")), _num(pv.get("pv1_a")),
            _num(pv.get("pv2_w")), _num(pv.get("pv2_v")), _num(pv.get("pv2_a")),
            _num(pv.get("today_kwh")), _num(pv.get("total_kwh")),
            _num(bat.get("soc")), _num(bat.get("voltage_v")), _num(bat.get("current_a")),
            _num(bat.get("power_w")), _num(bat.get("temp_c")),
            _num(bat.get("today_charge_kwh")), _num(bat.get("today_discharge_kwh")),
            _num(grid.get("voltage_v")), _num(grid.get("freq_hz")), _num(grid.get("power_w")),
            _num(grid.get("ct_power_w")), grid.get("relay"),
            _num(grid.get("today_import_kwh")), _num(grid.get("today_export_kwh")),
            _num(load.get("power_w")), _num(load.get("inverter_w")), _num(load.get("today_kwh")),
            _num(temp.get("dc_c")), _num(temp.get("ac_c")),
            json.dumps(t, ensure_ascii=False),
        )

    async def _insert_aggregate(self, conn, device_id, env, ts, received_at) -> None:
        a = env.aggregate or {}
        await conn.execute(
            """
            INSERT INTO aggregates (
                received_at, device_id, ts, ts_quality, uptime_ms,
                period_start, period_end, pv_kwh, load_kwh,
                grid_import_kwh, grid_export_kwh,
                battery_charge_kwh, battery_discharge_kwh, payload
            ) VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $11, $12, $13, $14::jsonb)
            """,
            received_at, device_id, ts, env.ts_quality, env.uptime_ms,
            a.get("period_start"), a.get("period_end"),
            _num(a.get("pv_kwh")), _num(a.get("load_kwh")),
            _num(a.get("grid_import_kwh")), _num(a.get("grid_export_kwh")),
            _num(a.get("battery_charge_kwh")), _num(a.get("battery_discharge_kwh")),
            json.dumps(a, ensure_ascii=False),
        )

    # --- чтение ---

    async def latest_telemetry(self, device_id: str, limit: int = 100) -> list[dict]:
        async with self.pool.acquire() as conn:
            rows = await conn.fetch(
                "SELECT * FROM telemetry WHERE device_id = $1 ORDER BY received_at DESC LIMIT $2",
                device_id,
                limit,
            )
        return [dict(r) for r in rows]


async def get_repo(request: Request) -> Repository:
    return request.app.state.repo
