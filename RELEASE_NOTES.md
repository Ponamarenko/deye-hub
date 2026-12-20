## Firmware v1.5.51-firmware

- Local phone app support: read-only GET APIs (`/api/live`, `/status`, `/api/history`) now send `Access-Control-Allow-Origin: *`, so the Deye Hub mobile shell (WebView) can read telemetry from the board on the LAN.
- No changes to the Modbus transport or read-only policy.
- Checks: host tests pass; ESP32-S3 build succeeds in CI. Hardware not validated - owner to flash and verify.
