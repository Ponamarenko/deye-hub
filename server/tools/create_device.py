#!/usr/bin/env python3
"""Создать устройство в реестре и напечатать токен один раз.

    py -3 tools/create_device.py --device-id deye-19B4E8 --name "Инвертор"

Токен печатается только здесь. В базе лежит его sha256-хеш.
"""

import argparse
import asyncio
import os
import secrets
import sys
from pathlib import Path

import asyncpg

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from src.security import TOKEN_BYTES, hash_token  # noqa: E402


async def run(device_id: str, name: str, dsn: str) -> None:
    token = secrets.token_urlsafe(TOKEN_BYTES)
    conn = await asyncpg.connect(dsn)
    try:
        await conn.execute(
            "INSERT INTO devices (device_id, name, token_hash) VALUES ($1, $2, $3)",
            device_id,
            name or device_id,
            hash_token(token),
        )
    finally:
        await conn.close()

    print(f"device_id: {device_id}")
    print(f"token:     {token}")
    print("Сохраните токен: второй раз он не показывается.")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--device-id", required=True)
    parser.add_argument("--name", default="")
    parser.add_argument("--database-url", default=os.environ.get("DATABASE_URL", ""))
    args = parser.parse_args()

    if not args.database_url:
        print("DATABASE_URL не задан")
        return 2

    asyncio.run(run(args.device_id, args.name, args.database_url))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
