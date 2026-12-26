## Firmware v1.7.2-firmware

### Fixes
- Register scanner skips the write-only register 0x0050 (`deep_sleep_DANGER`). The logger does not answer a read, so the read used the full 6 s deadline and stalled the scan about 9 s with `link_error: Poll cycle limit reached`.
- The register stays in the list as skipped (`skipped: write-only register, never read`) and is never read or written.
- Read-only: no inverter writes, no partition or flash-mode changes.

---

## Firmware v1.7.1-firmware

### Fixes
- Register scan no longer breaks telemetry polling: the scanner waits for `transportMutex` instead of failing a register after 1.5 s.
- A dead link is no longer counted as failed registers: the scanner waits for reconnect and retries the same register.
- Scanner always uses `getCurrentTransport()` and gives every read a 6 s deadline; timeouts stop the batch and back off for 3 s.
- Requests are paced (200 ms) in batches of up to 8 registers per lock; `/api/live` auto-scan cache raised to 30 minutes.
- Read-only: no inverter writes, no partition or flash-mode changes.

---

## Firmware v1.7.0-firmware

### Major changes
- **`/api/live` returns extended register scan results**:
  - `registers`: array of scanned registers (`addr`, `name`, `success`, `raw`, `raw_values`, `scaled`, `calculated`, `unit`, `category`, `error`), `null` until the first scan finishes.
  - `registers_age_ms`: age of the last finished scan in milliseconds, `-1` if no scan has finished yet.
- `RegisterScanner` records `lastFinishedMs` on scan finish and on unhealthy link stop.
- `handleApiLive()` auto-starts a background register scan when transport is connected and cached scan is missing or older than 5 minutes.
- `scanRegister()` tolerates a null `transportMutex`.
- Read-only: no inverter writes, no partition or flash-mode changes.

### Build
- Flash: **1,438,697 B** (75.7% of 1.9 MB app slot), RAM: **1.8%** (149,744 B).
- Host tests pass; ESP32-S3 build (`esp32-s3-supermini`) SUCCESS.

---

## Firmware v1.6.0-firmware

### Major changes
- **Removed MQTT/Cloud/QR stack**: `PubSubClient`, `IngestClient`, `QrCodeJs` deleted — no more background MQTT/TLS traffic, ~64 KB flash saved.
- **HTTP/JSON-only API**: `/api/live`, `/status`, `/api/history`, `/api/settings`, `/api/force-read` — all with `Access-Control-Allow-Origin: *` for local phone app WebView.
- **Expanded `/api/live` fields** (in `fields` object):
  - Energy: `today_energy_import`, `today_energy_export`, `total_energy_import`, `total_energy_export`
  - Battery: `battery_charge_today`, `battery_discharge_today`, `battery_charge_total`, `battery_discharge_total`, `battery_temperature_c`
  - Grid: `grid_current`, `grid_ct_power`, `grid_tie_power`, `grid_binary`, `grid_frequency`
  - Load: `load_current`, `internal_power`, `today_load_consumption`, `total_load_consumption`
  - Temperatures: `ac_temperature`, `dc_temperature`, `temperature`
  - Alarms: `alarm`, `fault`, `device_alarm`, `device_fault`
  - State: `state_code` (numeric 0..4), `device_state`, `serial_number`, `device_serial_number`
  - PV aliases: `today_production`, `total_production`
- **Web Portal**: removed "Сеть · MQTT" and "Система · QR-конфиг" tabs; streamlined navigation.
- **Config**: `device_id` replaces `mqtt_client_id`; dropped all `mqtt_*`, `ingest_*`, `link_secret`, `remote_write_*` settings.
- **OTA**: unchanged — HTTPS manifest + signed image, rollback on failed boot.

### Build
- Flash: **1.436 MB** (75.6% of 1.9 MB app partition) — down from 1.500 MB (78.9%).
- RAM: **1.8%** (150 KB / 8 MB).
- All host tests pass; CI firmware build succeeds.

### Migration
- Existing configs with `mqtt_client_id` are migrated to `device_id` on boot.
- No breaking changes for `/api/live` consumers — new fields are additive, missing values stay `null`.
