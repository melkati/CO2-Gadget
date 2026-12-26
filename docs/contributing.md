# Contributing to CO2-Gadget

> Guidelines for developers who want to contribute code, documentation, or testing.
> **Audience:** Developers and contributors.

If you work with a coding agent, it should read [AGENTS.md](../AGENTS.md).

---

## Before You Write Code

- **Small fix** (a bug, a typo, a wrong value): open the pull request directly.
- **New feature, redesign or change of behaviour:** open an [issue](https://github.com/melkati/CO2-Gadget/issues) first and wait until the maintainer agrees to it there. We settle what it should do and how before you spend time on it. A pull request of this kind without an agreed issue may be closed, even if the code is good.

---

## Getting Started

1. **Fork the repository** on GitHub
2. **Create a feature branch** from the current `development`. Do not work on your fork's own `development` branch:
   ```bash
   git remote add upstream https://github.com/melkati/CO2-Gadget.git
   git fetch upstream
   git checkout -b feat/my-feature upstream/development
   # or
   git checkout -b fix/my-fix upstream/development
   ```
3. **Make your changes** — follow the existing code style
4. **Test your changes** — ensure builds succeed for at least one board flavor
5. **Document your code and PR**
6. **Open a Pull Request** targeting the `development` branch

---

## Development Environment

### Prerequisites
- [PlatformIO](https://platformio.org/) (CLI or VS Code extension) — **required**
- Git
- Visual Studio Code (recommended)

### Building
```bash
# Clone
git clone https://github.com/melkati/CO2-Gadget.git
cd CO2-Gadget

# Build and upload (replace COM13 with your port; do not commit port changes)
pio run -e TTGO_TDISPLAY --target upload --upload-port COM13

# Monitor serial output
pio device monitor -e TTGO_TDISPLAY --port COM13
```

**Note:** Arduino IDE is not officially supported. Use PlatformIO.

---

## Code Style

- Follow the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html)
- Format the lines you change with `clang-format`, using the repository's `.clang-format`
- Use descriptive variable names — avoid single-letter names except for loop counters
- Comment public functions with purpose, parameters, and return values
- Use `RTC_DATA_ATTR` for variables that must persist across deep sleep

---

## Git Hooks

Enable the repository checks once per clone:

```bash
git config core.hooksPath .githooks
```

`pre-commit` blocks likely credentials.

---

## Pull Request Guidelines

- One feature or fix per PR. If the description needs an "and also", split it
- Always target the `development` branch, not `master` or any other branch, unless the maintainer asks for it
- Leave out your local settings: serial ports, credentials, boards or features you turned on for yourself
- Leave "Allow edits by maintainers" on, so small details can be fixed without another round
- Update [CHANGELOG.md](../CHANGELOG.md) with your changes under the appropriate section
- If the change may affect flash or RAM usage, include compile results for the affected environments

### What happens to your PR

1. **Automatic build.** GitHub compiles it for `TTGO_TDISPLAY` (TFT), `ttgo-t5-EINKBOARDDEPG0213BN` (e-ink) and `TDISPLAY_S3` (ESP32-S3). It is reviewed once these builds pass. On your first contribution, the maintainer has to approve the run. Changes to documentation only are not built.
2. **Review.** You get the comments together. Small details may be fixed directly on your branch.
3. **Merge or close.** If it does not fit the project, it is closed with the reason. If changes were requested and there is no answer in 30 days, it is closed too. You can ask to reopen it at any time.

### PR Title Convention
```
feat: Add support for [sensor/feature]
fix: Correct [bug description]
docs: Update [topic] documentation
refactor: Improve [component] structure
```

---

## Testing

Help testing new versions on real boards and sensors is very welcome. Tell us which ones you have on [Telegram](https://t.me/emariete_chat).

### Before submitting a PR:
1. Compile for at least one board flavor (preferably `esp32dev` for fastest iteration)
2. For hardware-specific changes, test on actual hardware
3. Document any known limitations or side effects

### Compilation tracking:
Record RAM/Flash percentages for affected environments:
```
Environment: <flavor>
RAM: XX.X% (XXXXX bytes) | Flash: XX.X% (XXXXXXX bytes)
[SUCCESS] Took XX.XX seconds
```

---

## AI-Assisted Contributions

We welcome the responsible use of AI tools. See [ai-guidelines.md](ai-guidelines.md) for our full policy.

Key points:
- You are responsible for every line of code you submit, regardless of how it was generated
- PRs that appear to be unverified AI output will be closed without review
- Disclosure in the PR description is appreciated but not required
- You may use AI to help you review a PR, but check every comment before you post it. Only the maintainer turns on automatic review bots

## Stable Releases

For maintainers. Pushing a `v*` tag (not ending in `-beta`) runs `.github/workflows/release3.yml`, which publishes the manifests and firmware at the root of the `gh-pages` branch. It does not update the web installer on emariete.com.

After the workflow finishes:

1. Check that `https://melkati.github.io/CO2-Gadget/CO2-Gadget-<environment>.manifest.json` shows the new version, and that the `beta/` folder is still on `gh-pages`.
2. Switch the stable install table on emariete.com (WordPress reusable block 242122) to those URLs. Until then it reads the previous stable version from `emariete.com/wp-content/uploads/firmware/CO2-Gadget/`. Do not switch it before the release: the new URLs return 404 until then.
3. Check that the installer page offers the new version. The cache of the JSON Content Importer plugin may need clearing.

---

## Licensing

- Contributions are accepted under the project license, **GPL-3.0-or-later**.
- Contributors keep the copyright on their work.
- New source files should carry an `SPDX-License-Identifier: GPL-3.0-or-later` header.

## Project Resources

- [GitHub Repository](https://github.com/melkati/CO2-Gadget)
- [Issue Tracker](https://github.com/melkati/CO2-Gadget/issues)
- [Telegram Group](https://t.me/emariete_chat)
- [Blog (User Documentation)](https://emariete.com/category/co2-gadget/)
