## Firmware v1.5.49-firmware

- Absolute production read-only: every transport is forced read-only (init, reconnect, transport switch, inverter-IP change); `DeyeProtocol` write path blocked before transport; FC16 is never sent in production. FC03 reads continue to work.
- TLS: removed the last `setInsecure()` (IngestClient). OTA and ingest HTTPS now require a pinned CA certificate and fail closed when no trusted configuration is present. HTTP redirects are disabled for OTA/ingest requests.
- OTA manifest: real Ed25519 signature verification (libsodium) over the exact manifest bytes, checked before the manifest is parsed or used; SHA-256/version/size policy unchanged. Without a configured public key and CA pin, OTA/install and HTTPS ingest are rejected (fail-closed). Test keys are not included in production firmware.
- Solarman V5: restored expanded sequence-validation regression tests (stale/duplicate/wrap 255->0/delayed/partial/multi-frame/reconnect/wrong-SN/previous-session).
- Checks: host tests 15/15 pass; ESP32-S3 build SUCCESS (Flash 1,499,249 B < 1,900,544 B OTA slot, RAM 154,104 B).
- Production OTA is not configured yet (no real Ed25519 public key / CA pin): do not rely on remote OTA until provisioned.
- Hardware not validated - owner to flash (USB recovery or local OTA page) and verify on the real board.
