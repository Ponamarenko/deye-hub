"""Device token generation and verification.

Each device gets a random bearer token returned once by the admin API.
Only an HMAC-SHA256 hash keyed by the server secret is stored in the DB.
"""

import hashlib
import hmac
import secrets


def generate_device_token() -> str:
    """Return a cryptographically random bearer token (256 bits)."""
    return secrets.token_urlsafe(32)


def hash_device_token(token: str, secret: str) -> str:
    """Hash a device token with HMAC-SHA256 using the server secret."""
    if not token:
        return ""
    return hmac.new(secret.encode("utf-8"), token.encode("utf-8"), hashlib.sha256).hexdigest()


def verify_device_token(provided_token: str, stored_hash: str, secret: str) -> bool:
    """Constant-time verification of a presented token against its stored hash."""
    if not provided_token or not stored_hash or not secret:
        return False
    expected = hash_device_token(provided_token, secret)
    return hmac.compare_digest(expected, stored_hash)
