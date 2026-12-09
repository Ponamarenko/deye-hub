"""Хеширование токенов и сравнение секретов за постоянное время."""

import hashlib
import hmac

from fastapi import Header, HTTPException, Request

TOKEN_BYTES = 32


def hash_token(token: str) -> str:
    """В базе хранится только sha256-хеш токена."""
    return hashlib.sha256(token.encode("utf-8")).hexdigest()


def constant_time_equal(a: str, b: str) -> bool:
    return hmac.compare_digest(a.encode("utf-8"), b.encode("utf-8"))


def admin_key_ok(provided: str | None, expected: str) -> bool:
    if not provided or not expected:
        return False
    return constant_time_equal(provided, expected)


async def require_admin(
    request: Request,
    x_admin_key: str | None = Header(default=None, alias="X-Admin-Key"),
) -> None:
    settings = request.app.state.settings
    if not admin_key_ok(x_admin_key, settings.admin_api_key):
        raise HTTPException(status_code=401, detail="admin key required")
