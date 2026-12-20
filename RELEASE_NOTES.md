## Firmware v1.5.50-firmware (fix)

- Fix: Solarman V5 frames with a wrong logger serial number are now dropped and counted (`wrong_serial` in /status), never used as telemetry data.
- Fix: release workflow is valid again; tag-vs-version check and host tests run before publishing; releases are published to `Ponamarenko/deye-hub`.
- Fix: RS485 response buffers initialized; removed a fake transport test, kept/added tests against the real transport code.
- Version is now single-source (`version.h`); the build embeds the git commit SHA (`build_sha` in /status).
- OTA manifest signing: detached `manifest.json.sig` delivery supported by the firmware, signing tool (`firmware/tools/sign_manifest.py`) and docs (`docs/ota.md`) added. Without a configured Ed25519 key / CA pin, remote OTA remains fail-closed.
- Checks: host tests pass; ESP32-S3 build succeeds in CI. Hardware not validated - owner to flash and verify.
