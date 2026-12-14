# GyverHub — local copy with one patch

Upstream: https://github.com/GyverLibs/GyverHub (taken with PlatformIO on
2026-12-14, `main`). Only `src/` is copied here. Update it by replacing `src/`
with a fresh copy from upstream and applying the patch again.

## The patch

File: `src/esp/sync/mqtt.h`

- The MQTT bridge used a plain `WiFiClient`, so GyverHUB could not use TLS.
  EMQX Cloud Serverless has no plain port, only 8883 (TLS).
- `WiFiClient mclient` is now `WiFiClientSecure mclient`.
- New public method `void tls(bool on, const char* ca = nullptr)`. Empty `ca`
  means the certificate is not checked (`setInsecure()`); otherwise the PEM text
  is used as the CA.
- Nothing else is changed.

`firmware/src/main_hub.cpp` calls `hub->mqtt.tls(...)` after `mqtt.config(...)`.
