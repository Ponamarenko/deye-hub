## Firmware v1.7.2-firmware

### Fixes
- **Scanner skips the write-only register 0x0050 (`deep_sleep_DANGER`).** The logger does not answer a read of this address, so the read burned the 6 s deadline and the scan stalled ~9 s with `link_error: Poll cycle limit reached`. The register is now reported as skipped (`skipped: write-only register, never read`) and is never read or written.
- Confirmed on 1.7.1 field data: 70 registers read OK, LP3 registers skipped on the 1P profile, scan finish time much shorter.
- Read-only: no inverter writes, no partition-table or flash-mode changes.

### Build
- Build command: `pio run -e esp32-s3-supermini`.

---

## Firmware v1.7.1-firmware

### Fixes
- **Register scan no longer breaks telemetry polling.** The scanner now waits for `transportMutex` instead of failing a register after 1.5 s (the poller holds the mutex for a whole telemetry cycle).
- **A dead link is no longer counted as failed registers.** When the transport is not connected or drops mid-scan, the scanner waits for the poller to reconnect and retries the same register.
- **No more stale transport pointer.** The scanner asks `getCurrentTransport()` for every read, so a reconnect or transport switch cannot leave it on an old object.
- **Bounded register read.** Each read gets a 6 s deadline (the transport retries up to 5 times). A timeout stops the batch, the scanner backs off for 3 s and lets the poller reconnect.
- **Requests are paced** (200 ms between registers, one batch of up to 8 registers per lock) so the logger keeps up and the poller is delayed only briefly.
- `/api/live` auto-scan cache is now 30 minutes (was 5 minutes).
- All values are read-only. No inverter writes, no partition-table or flash-mode changes.

### Build
- Build command: `pio run -e esp32-s3-supermini`.

See root `RELEASE_NOTES.md` for the full change history.
