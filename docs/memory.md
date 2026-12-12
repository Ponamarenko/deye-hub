# Deye Hub memory measurement and stack sizing

This document records CI measurements and owner-supplied runtime measurements separately. A CI build size is not a measurement of free heap on the physical ESP32-S3.

## Hardware facts supplied by the owner

- ESP32-S3 SuperMini
- 4 MB flash
- 2 MB PSRAM
- Reported free heap on firmware 1.4.28: approximately 66 KB; firmware 1.3.7: approximately 167 KB
- These are owner-reported device observations, not measurements made by CI.

## CI size report

The firmware build workflow creates size-report.txt and uploads it as a workflow artifact. It records the PlatformIO RAM/Flash summary, xtensa-esp32s3-elf-size -A, the largest 40 ELF symbols, and the requested ESP32-S3 SDK configuration macros. The report compares current main with the PR candidate. Copy values here only from a completed run's artifact.

| Build | RAM from PlatformIO | Flash from PlatformIO | Source |
|---|---:|---:|---|
| main baseline / debug | pending CI | pending CI | size-report.txt |
| PR / debug | pending CI | pending CI | size-report.txt |
| PR / lean | pending CI | pending CI | size-report.txt |

## Runtime memory snapshot

The firmware adds a memory object to /status without renaming or removing existing JSON fields:

- heap_free, heap_min, heap_largest_block
- psram_free, psram_size
- tasks[]: task name, stack high-water mark in bytes, configured stack size
- tls: MQTT, ingest and OTA active flags plus TLS admission error

The owner should copy /status.memory after startup and after the normal MQTT/ingest workload. Serial milestones are emitted as one-line MEM records for setup start, Wi-Fi, successful NTP synchronization and MQTT connection. The debug environment also performs one temporary 32 KB internal allocation and one 32 KB PSRAM-capability allocation, logs their external-RAM classification, then frees both. The lean environment disables this probe.

## Task stack measurements to be filled by the owner

stack_hwm_bytes is the minimum unused stack recorded since task start. Estimated maximum stack use is stack_size minus stack_hwm_bytes.

| Task | Current configured stack (bytes) | /status stack_hwm_bytes | Estimated max use (bytes) | Proposed stack after review |
|---|---:|---:|---:|---:|
| InverterPoller | 24576 | pending owner measurement | pending | unchanged in this PR |
| NetworkManager | 8192 | pending owner measurement | pending | unchanged in this PR |
| WebServer | 16384 | pending owner measurement | pending | unchanged in this PR |
| InverterWriter | 8192 | pending owner measurement | pending | unchanged in this PR |
| Watchdog | 2048 | pending owner measurement | pending | unchanged in this PR |
| LoggerAutoConfig | 8192 | pending owner measurement | pending | unchanged in this PR |

**Sizing rule for a later PR:** new stack size = (maximum observed stack use × 1.30), rounded up to the next 1 KB boundary. Do not reduce a stack based only on a single boot or a CI build. Include discovery, OTA, TLS, Portal and error/reconnect paths in the owner's measurement window.

## Safety and interpretation

- No task stack size is changed in this PR.
- PSRAM allocations are diagnostic only; no production buffer is moved to PSRAM.
- Missing PSRAM capability is reported as a failed/null allocation, not as proof that the board has no PSRAM.
- The TLS largest-block threshold starts at 48 KB and is deliberately conservative; tune it only after owner-supplied runtime measurements.
- CI does not establish actual free heap, largest contiguous block, PSRAM availability, task high-water marks, TLS success or board stability.
