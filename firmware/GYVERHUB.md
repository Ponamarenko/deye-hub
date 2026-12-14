# GyverHUB firmware variant

A second, new firmware entry point in this repository. It uses one cooperative
`loop()` instead of the six FreeRTOS tasks of `src/main.cpp`, and shows data in a
[GyverHUB](https://github.com/GyverLibs/GyverHUB) panel.

The old firmware is not changed. Both build from the same sources.

## Build and upload

```bash
pio run -e esp32-s3-gyverhub
pio run -e esp32-s3-gyverhub -t upload
```

`src/main_hub.cpp` is the entry point. The environment builds only the folders it
needs (`config/`, `transport/`, `protocol/`, `network/`, `diag/`, `scale/`,
`link/`, `web/LiveFields.cpp`). `src/main.cpp` is not compiled there. The old
environment has `build_src_filter = +<*> -<main_hub.cpp>` so it does not compile
this entry point either.

Last local build: Flash 71.1 % (1 352 193 / 1 900 544 bytes), RAM 0.8 %.
Partition table and flash mode are the same as the old firmware.

## What it does

- Reads WiFi and MQTT settings from `config.json` in LittleFS.
- If WiFi fails, starts an access point `DeyeHub-setup` / `deye1234` with a setup
  page on port 80: SSID, password, transport, logger IP/SN, MQTT server,
  GyverHUB net and port, poll interval, `read_only`.
- Polls telemetry on a timer and publishes `deye/{id}/telemetry` with the same
  fields as the old firmware (`web/LiveFields.cpp`).
- Accepts MQTT commands (`set_work_mode`, `set_grid_charge`,
  `set_max_charge_current`, `set_max_discharge_current`, `read_settings`,
  `ping`) with the same signature check (`link/LinkAuth`).
- Writes to the inverter only from `loop()`, never from the panel builder.
  Writes stay blocked when `read_only` or `local_lock` is set.

## GyverHUB panel

GyverHUB runs over MQTT only: `GH_NO_STREAM`, `GH_NO_WS` and `GH_NO_HTTP` are
defined, so port 80 stays free for the setup page.

Tabs:

- **Огляд** — PV, battery SOC, battery, grid, load power, inverter state, alarms.
- **Керування** — work mode, grid charge, max charge/discharge current,
  "Застосувати" and "Перечитати" buttons, result line.
- **Пристрій** — board ID, version, IP, RSSI, uptime, transport, app MQTT state,
  "Перечитати телеметрію" button.

## Config fields

Two keys are added to `config.json`:

| Key | Default | Meaning |
| --- | --- | --- |
| `hub_net` | `DeyeHub` | network (prefix) name in GyverHUB |
| `hub_port` | `1883` | plain MQTT port of the broker |

## Limits

- GyverHUB has no TLS. Use a broker port that accepts plain MQTT (1883). The old
  firmware uses 8883 with TLS.
- OTA over the web page and the automatic logger search are not moved to this
  entry point.
- Not tested on a board, a broker or an inverter. The panel, the setup page,
  MQTT commands and register reads must be checked on hardware.
