# Contributing to CO2-Gadget

> Guidelines for developers who want to contribute code, documentation, or testing.
> **Audience:** Developers and contributors.

If you work with a coding agent, it should read [AGENTS.md](../AGENTS.md).

---

## Getting Started

1. **Fork the repository** on GitHub
2. **Create a feature branch:**
   ```bash
   git checkout -b feat/my-feature
   # or
   git checkout -b fix/my-fix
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

- Keep PRs focused on a single feature or fix
- Target the `development` branch (not `master`)
- Update [CHANGELOG.md](../CHANGELOG.md) with your changes under the appropriate section
- For major changes, open an issue first to discuss
- If the change may affect flash or RAM usage, include compile results for the affected environments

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
- AI code review on other people's PRs is not permitted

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
