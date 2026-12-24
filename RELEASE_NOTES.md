## Firmware v1.6.2-firmware

### Major changes — poll stability
- **RetryPolicy** (include/RetryPolicy.h): first timeout on a socket → close, wait 1000 ms, reconnect, retry once; second timeout → give up block for the cycle. No request stacking on one session.
- **drainAfterConnect()**: bounded drain 300 ms / 2 KB after connect; counter `statDrainedBytesAfterConnect` in /api/system.
- **Identification backgrounded**: telemetry never waits for serial. Serial kept per logger (same IP + logger SN), not re-read on reconnect. `/api/live` gains `identified` field.
- **Last-good value cache** (LiveFields.cpp): per-section (pv/battery/grid/load) cache with `age_s` + `stale` in `/api/live.fields`. Missing values stay `null`.
- **Config**: poll_interval default 5 s → 15 s for new devices (migration once, schema 3); cycle_limit_sec configurable 15..120 s (default 60); `cycleStartMs` measured after acquiring `transportMutex`.
- **ScanGate**: pauses poller during RegisterScanner scan; resumed on finish / unhealthy / 10-min safety limit.
- **/api/system diagnostics**: `timeouts_total`, `late_reply_max_ms`, `reconnects_total`, `stale_replies`, `stale_distance_last`, `drained_bytes_after_connect`, `partial_cycles_total`, `cycles_total`, `cycle_limit_hits`.

### Major changes — register expansion (v1.6.1, included)
- 12 registers confirmed by register_scan.json: battery rated/min/max voltage & capacity, PV3/PV4 V/A/W, battery SOH & cycles. Added to RegisterMap, DeyeProtocol, LiveFields.

### Read-only policy preserved
- No write registers added; production writes remain blocked.

### Build
- Flash: **1.441 MB** (75.8% of 1.9 MB app partition)
- RAM: **1.8%** (149,848 B / 8 MB)
- All host tests pass; CI firmware build SUCCESS.

### Migration
- `poll_interval_sec` 5 s → 15 s migrated once for configs on old default; explicit user values preserved.
- No breaking changes to `/api/live` consumers — new fields additive, missing values stay `null`.

### Not validated on hardware
- Owner to flash and verify.
