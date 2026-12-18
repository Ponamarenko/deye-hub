## Firmware v1.5.45-firmware

- Transport request timeout default 10 s with one-time schema migration (5000 -> 10000 ms, explicit user values preserved).
- V5 timeout budget helper fixed for 70% / min 2500 / leave-1000 cap; host tests cover 500..10000 ms.
- Strict sequence matching (DEYE_STRICT_SEQ=1, seq=0 accepted), stale diagnostics capped at 10 logs and exposed in /status; 0-byte timeout reconnects immediately, 3 consecutive timeouts reconnect; drain bounded to 2 KB / 20 ms.
- Hard 60 s poll-cycle deadline aborts waits, releases transportMutex and reconnects the transport under the same mutex; WDT fed during waits.
- BLE opt-in toggle (ble_enabled=false by default; NimBLE not initialized when off; BLE APIs return 409).
- Inverter serial validation unified to [0-9A-Za-z]{8,10}; battery status_raw exposed without changing provisional 0x00BD mapping; /status memory/PSRAM diagnostics.
- Scanner: model selector, LP3 skipped on single-phase default, mutex-timeout retries, suspect/skipped flags and exports.
- Server: random per-device bearer tokens with HMAC-SHA256 hash stored in DB; ingest and admin updated with tests.
- Build: ESP32-S3 success; host tests pass. Hardware not validated - owner to flash and test.
