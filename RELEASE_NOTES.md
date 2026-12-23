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
