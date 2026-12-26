# AGENTS.md

Instructions for coding agents working on CO2-Gadget.

This file is the single source of instructions for every coding agent. Do not copy it into tool-specific files (`CLAUDE.md`, `GEMINI.md`, `.github/copilot-instructions.md`).

If `AGENTS.local.md` exists, read it before doing anything. It is not committed, so a git worktree does not have it: look in the main checkout, the parent directory of the path printed by `git rev-parse --git-common-dir`.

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

- Environments are defined in `platformio.ini`. Plain `pio run` builds all the default ones. CI builds pull requests for three boards only (`.github/workflows/pr_build.yml`), so build before opening one.
- Build at least one environment that compiles the code you changed. Shared code: check a TFT, an e-ink and a headless or OLED board. ESP32-S3 specific code: `TDISPLAY_S3`.
- A successful build is not a test on hardware. Say which of the two you did.
- Do not change the upload or monitor ports in `platformio.ini`; pass `--upload-port` instead.

## Constraints

- **Flash is nearly full** on some ESP32 environments. Keep additions small and report RAM and flash usage. `tools/check_firmware_size.py` fails the build if the image does not fit its partition.
- **Deep sleep**: a change can work when powered continuously and fail in low power mode. State that must survive sleep needs `RTC_DATA_ATTR`.
- **Feature flags**: code behind a `SUPPORT_*` flag must still compile with the flag off.
- **Web UI**: edit `webserver/`, then build. The pre-build script regenerates `data/` (it runs PowerShell scripts). Commit sources and generated assets together.
- **Version**: defined by `CO2_GADGET_VERSION` and `CO2_GADGET_REV` in `platformio.ini`. Do not bump it unless asked.

## Working alongside other agents

- One agent per checkout. For parallel work, give each agent its own git worktree and branch.
- Do not edit, switch or delete a worktree or branch you did not create. Do not discard changes you did not make.
- Boards and serial ports are shared. If a port is busy, another process is using it: do not kill it, ask.
- When you hand work over, say what is done, what is not, and what was not tested.

## Style

- Google C++ style, using the repository's `.clang-format`. Format only the lines you change.
- New source files carry `SPDX-License-Identifier: GPL-3.0-or-later`.
- Do not leave one-off scripts, dumps or logs in the repository root.
- `.gitignore` excludes `*.py`. A new script that belongs in the repository needs a `!path` exception, or it is silently left out.

## Git and pull requests

- Branch from `development` as `feat/...`, `fix/...` or `docs/...`. Pull requests target `development`, not `master`.
- Do not rewrite the history of `development`, `master` or any branch that other people use (no force push): their forks stop sharing history with the repository.
- Conventional commit messages, for example `fix(web): ...`.
- Ask before pushing, merging or opening a pull request.
- Add an entry to [CHANGELOG.md](CHANGELOG.md) for user-visible changes, and update `README.md` and `docs/` when behaviour, build flags or the API change.
- A push to `development` publishes a public beta when its last commit message contains `beta` in any letter case (and not `low-power`), and so does running `release3_beta.yml` by hand. Do not write that word in a commit message unless a release is intended.
- A stable release also needs manual steps: see "Stable Releases" in [docs/contributing.md](docs/contributing.md#stable-releases).
- Never commit credentials. Enable the checks with `git config core.hooksPath .githooks`.
- The person submitting is responsible for every line: see [AI-assisted contributions](docs/ai-guidelines.md). When you help someone review another person's pull request, give the findings to them: do not approve, reject or comment on it yourself unless they tell you to.
