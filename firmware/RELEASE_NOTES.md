## Firmware v1.7.0-firmware

### Major changes
- **`/api/live` now returns extended register scan results**:
  - `registers`: array of scanned registers (`addr`, `name`, `success`, `raw`, `raw_values`, `scaled`, `calculated`, `unit`, `category`, `error`), `null` until the first scan finishes.
  - `registers_age_ms`: age of the last finished scan in milliseconds, `-1` if no scan has finished yet.
- `RegisterScanner` records `lastFinishedMs` when a scan finishes or stops on an unhealthy link (5 consecutive timeouts).
- `handleApiLive()` starts a background register scan automatically when the transport is connected and the cached scan is missing or older than 5 minutes.
- `RegisterScanner::scanRegister()` tolerates a null `transportMutex` (GyverHub build).
- All values are read-only. No inverter writes, no partition-table or flash-mode changes.

### Build
- Flash: **1,438,697 B** (75.7% of the 1,900,544 B app slot).
- RAM: **1.8%** (149,744 B / 8 MB).
- Build command: `pio run -e esp32-s3-supermini`.

### Migration
- No breaking changes. New fields in `/api/live` are additive.
- Hardware validation of the auto-scan and `registers` payload is pending on the owner's board.

See root `RELEASE_NOTES.md` for the full change history.
