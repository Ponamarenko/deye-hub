#!/usr/bin/env python3
"""Sign an OTA manifest with the Ed25519 private key (base64, env or file).

Usage:
  DEYE_OTA_SIGNING_KEY_B64=<base64 private key> \
      python3 firmware/tools/sign_manifest.py release/manifest.json > release/manifest.json.sig

The signed bytes are the exact manifest file bytes. The firmware verifies
them with the configured public key (DEYE_OTA_MANIFEST_PUBKEY_B64 or
/certs/ota_pubkey.txt) before accepting the manifest. The private key must
never be committed to the repository or embedded in firmware.
"""
import base64
import os
import sys


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__, file=sys.stderr)
        return 2
    try:
        from nacl.signing import SigningKey
    except ImportError:
        print("PyNaCl is required: pip install pynacl", file=sys.stderr)
        return 1

    key_b64 = os.environ.get("DEYE_OTA_SIGNING_KEY_B64", "").strip()
    if not key_b64:
        print("DEYE_OTA_SIGNING_KEY_B64 is not set", file=sys.stderr)
        return 1
    try:
        raw = base64.b64decode(key_b64, validate=True)
        key = SigningKey(raw)
    except Exception as exc:
        print(f"invalid signing key: {exc}", file=sys.stderr)
        return 1

    with open(sys.argv[1], "rb") as fh:
        data = fh.read()
    signature = base64.b64encode(key.sign(data).signature).decode("ascii")
    print(signature)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
