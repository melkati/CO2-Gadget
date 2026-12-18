# AGENTS.md

Instructions for coding agents working on CO2-Gadget.

If `AGENTS.local.md` exists next to this file, read it before doing anything. It is not committed.

## Project

CO₂ monitor firmware for ESP32 and ESP32-S3 boards (Arduino framework, PlatformIO), with a web UI, BLE, WiFi, MQTT, ESP-NOW and several display types. Licensed GPL-3.0-or-later.

- `CO2_Gadget.ino`: entry point. Most subsystems live in `CO2_Gadget_*.h` next to it.
- `libs/`: project libraries.
- `webserver/`: web UI sources.
- `data/`: gzipped web assets generated from `webserver/`. Never edit them by hand.

Read the relevant document before changing a subsystem:
[architecture](docs/architecture.md),
[build configuration](docs/build-configuration.md),
[REST API](docs/api-reference.md),
[BTHome](docs/BTHome.md),
[pinout](docs/hardware-pinout.md),
[contributing](docs/contributing.md),
[AI-assisted contributions](docs/ai-guidelines.md).

## Build

```bash
pio run -e <environment>
```

- Environments are defined in `platformio.ini`. Plain `pio run` builds all the default ones. CI does not build pull requests, so build before opening one.
- Build at least one environment that compiles the code you changed. Shared code: check a TFT, an e-ink and a headless or OLED board. ESP32-S3 specific code: `TDISPLAY_S3`.
- A successful build is not a test on hardware. Say which of the two you did.
- Do not change the upload or monitor ports in `platformio.ini`; pass `--upload-port` instead.

## Constraints

- **Flash is nearly full** on some ESP32 environments. Keep additions small and report RAM and flash usage. `tools/check_firmware_size.py` fails the build if the image does not fit its partition.
- **Deep sleep**: a change can work when powered continuously and fail in low power mode. State that must survive sleep needs `RTC_DATA_ATTR`.
- **Feature flags**: code behind a `SUPPORT_*` flag must still compile with the flag off.
- **Web UI**: edit `webserver/`, then build. The pre-build script regenerates `data/` (it runs PowerShell scripts). Commit sources and generated assets together.
- **Version**: defined by `CO2_GADGET_VERSION` and `CO2_GADGET_REV` in `platformio.ini`. Do not bump it unless asked.

## Style

- Google C++ style, using the repository's `.clang-format`. Format only the lines you change.
- New source files carry `SPDX-License-Identifier: GPL-3.0-or-later`.
- Do not leave one-off scripts, dumps or logs in the repository root.

## Git and pull requests

- Branch from `development` as `feat/...`, `fix/...` or `docs/...`. Pull requests target `development`, not `master`.
- Conventional commit messages, for example `fix(web): ...`.
- Ask before pushing, merging or opening a pull request.
- Add an entry to [CHANGELOG.md](CHANGELOG.md) for user-visible changes, and update `README.md` and `docs/` when behaviour, build flags or the API change.
- Never commit credentials. Enable the check with `git config core.hooksPath .githooks`.
- The person submitting is responsible for every line: see [AI-assisted contributions](docs/ai-guidelines.md). Do not use agents to review other people's pull requests.
