#!/usr/bin/env python3
"""Sign a Deye Hub MQTT command the way firmware 1.3.0 expects.

Usage:
  python tools/sign_command.py --device deye-1A2B3C --secret s3cret \
      --command set_grid_charge --params '{"enable": true}' [--cmd-id c7a1b2c3]

Prints the JSON to publish on deye/<device>/cmd and the canonical text.
"""

import argparse
import hashlib
import hmac
import json
import secrets
import time


def build_canonical(device_id: str, cmd_id: str, ts: int, command: str, params: dict) -> str:
    def fmt(value) -> str:
        if isinstance(value, bool):
            return "true" if value else "false"
        if isinstance(value, int):
            return str(value)
        if isinstance(value, str):
            if any(c in value for c in "&=|"):
                raise ValueError(f"string parameter contains a separator: {value!r}")
            return value
        raise ValueError(f"parameter is not a flat value: {value!r}")

    if len(params) > 8:
        raise ValueError("firmware accepts at most 8 parameters")
    for key in params:
        if len(key) > 15:
            raise ValueError(f"key too long for the firmware: {key!r}")
    text = "&".join(f"{key}={fmt(params[key])}" for key in sorted(params))
    return f"v1|{device_id}|{cmd_id}|{ts}|{command}|{text}"


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--device", required=True, help="device_id, e.g. deye-1A2B3C")
    ap.add_argument("--secret", required=True, help="link_secret from the device config")
    ap.add_argument("--command", required=True, help="command name, e.g. set_grid_charge")
    ap.add_argument("--params", default="{}", help="flat JSON object of parameters")
    ap.add_argument("--cmd-id", default="", help="default: random 8 hex chars")
    ap.add_argument("--ts", type=int, default=0, help="default: now")
    args = ap.parse_args()

    params = json.loads(args.params)
    if not isinstance(params, dict):
        raise SystemExit("--params must be a JSON object")

    cmd_id = args.cmd_id or secrets.token_hex(4)
    ts = args.ts or int(time.time())
    canonical = build_canonical(args.device, cmd_id, ts, args.command, params)
    sig = hmac.new(args.secret.encode(), canonical.encode(), hashlib.sha256).hexdigest()

    message = {
        "cmd_id": cmd_id,
        "ts": ts,
        "command": args.command,
        "params": params,
        "sig": sig,
    }
    print(canonical)
    print(json.dumps(message, ensure_ascii=False))


if __name__ == "__main__":
    main()
