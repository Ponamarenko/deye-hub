# Repository agent instructions

These instructions apply to every human or AI agent working in this repository.

## Mandatory collaboration and handoff

1. **GitHub is the shared source of truth.** Do not leave completed work only in a local workspace, chat, temporary branch, or agent memory.
2. Before finishing a task, publish all relevant source changes, scripts, tests, technical findings, register evidence, decisions, and limitations to this repository.
3. Use a descriptive branch and a focused commit/PR. Merge completed work into `main` when checks pass. Do not overwrite another agent's work; fetch the latest `main` and inspect concurrent changes first.
4. Update [`docs/PROJECT_HANDOFF.md`](docs/PROJECT_HANDOFF.md) whenever architecture, current status, release state, test results, known risks, or next steps change. Add a dated entry to its work log.
5. If research changes a register interpretation, preserve the source URL/document, exact model tested, register/address, scale/decoder, confidence level, and unresolved conflicts. Never turn a family-level guess into a confirmed model map.
6. Keep source documentation and machine-readable register data in Git. Firmware binaries belong in GitHub Releases/Actions artifacts, not in source commits.
7. Never claim a build, test, merge, release, or hardware validation succeeded until its result has been checked. Record exact commit SHA, workflow/run or PR link, and checksum where applicable.
8. Do not ask the user to repeat facts already in the handoff document. The user manually installs firmware; agents build and publish it but must not claim to flash hardware.

## Safety boundaries

- The deployed device is a Deye SUN-12K-SG02LP1-EU-AM3 unless the user explicitly changes it.
- Preserve read-only behavior for all unconfirmed register profiles. No Modbus writes, inverter configuration changes, TOU writes, or experimental control commands without a separate explicit user approval and a model-verified write map.
- Do not add a second Modbus poller/client or disrupt the existing communication path.
- Treat address/decoder conflicts as unresolved until supported by model-specific evidence and safe validation.
- Do not invent telemetry, replace missing values with zero, or expose unsupported MPPT channels.

## Before handing work back

- Summarize what changed and where it is documented.
- Link the PR/commit and successful CI run.
- If firmware is intended for installation, link the exact GitHub Release asset and provide its verified SHA-256.
- State what has **not** been validated on physical hardware.
