"""
Pre-build script for PlatformIO: regenerate minified/gzipped web assets.

Called via `extra_scripts` in platformio.ini. Runs the PowerShell pipeline if
any source file in webserver/ is newer than its .gz output in data/.

Can also be run by hand: python tools/prebuild_web_assets.py
"""

import shutil
import subprocess
import sys
from pathlib import Path

# SCons runs this file with __name__ == "SCons.Script", without __file__ and
# with sys.argv[0] pointing at scons.py, so the project directory has to come
# from the build environment. Import() only exists under SCons.
try:
    Import("env")  # noqa: F821
except NameError:
    env = None

if env is not None:
    PROJECT_DIR = Path(env.subst("$PROJECT_DIR"))
else:
    PROJECT_DIR = Path(__file__).resolve().parent.parent

WEBSERVER_DIR = PROJECT_DIR / "webserver"
DATA_DIR = PROJECT_DIR / "data"
PIPELINE_SCRIPT = WEBSERVER_DIR / "MinifyCompressAllFiles.ps1"

# Files bundled into the .js.gz of every page (debugWindow.js only into some)
SHARED_JS = [
    "common.js",
    "themes.js",
    "captiveportal.js",
    "captivePortalStatusBar.js",
    "serverStatusDot.js",
    "debugWindow.js",
]

# Page scripts, each with its own <name>.gz bundle
PAGE_JS = [
    "index.js",
    "preferences.js",
    "status.js",
    "ota.js",
    "low_power.js",
    "calibration.js",
    "charts.js",
]

# A git checkout writes webserver/ and data/ within moments of each other and
# in no useful order. A source that is newer by less than this many seconds is
# only considered changed if git does not report both files as committed.
CHECKOUT_WINDOW_S = 30


def log(message):
    # ASCII only: the console may not be able to encode anything else
    print(f"  [web-assets] {message}", flush=True)


def bundle_sources():
    """Map each .gz in data/ to the existing source files it is built from."""
    bundles = {f"{page}.gz": SHARED_JS + [page] for page in PAGE_JS}
    bundles["screens.js.gz"] = ["screens.js"]  # Uses the shared files of ota.js
    for html_file in WEBSERVER_DIR.glob("*.html"):
        bundles[f"{html_file.name}.gz"] = [html_file.name]
    for name in ("style.css", "favicon.png"):
        bundles[f"{name}.gz"] = [name]
    return {
        DATA_DIR / gz_name: [WEBSERVER_DIR / s for s in sources if (WEBSERVER_DIR / s).exists()]
        for gz_name, sources in bundles.items()
    }


def committed_in_git(paths):
    """True if git reports no local changes in any of the given files."""
    try:
        result = subprocess.run(
            ["git", "status", "--porcelain", "--"] + [str(p) for p in paths],
            cwd=str(PROJECT_DIR),
            stdin=subprocess.DEVNULL,
            capture_output=True,
            timeout=30,
        )
    except (OSError, subprocess.TimeoutExpired):
        return False
    return result.returncode == 0 and not result.stdout.strip()


def is_stale(gz, sources):
    if not gz.exists():
        return True
    gz_mtime = gz.stat().st_mtime
    newer = [s for s in sources if s.stat().st_mtime > gz_mtime]
    if not newer:
        return False
    if any(s.stat().st_mtime > gz_mtime + CHECKOUT_WINDOW_S for s in newer):
        return True
    return not committed_in_git(newer + [gz])


def stale_bundles():
    return [gz for gz, sources in bundle_sources().items() if is_stale(gz, sources)]


def run_pipeline(stale):
    """Execute the PowerShell minification pipeline."""
    log("sources changed, rebuilding: " + ", ".join(sorted(gz.name for gz in stale)))

    # Detect available PowerShell (cross-platform: pwsh on macOS/Linux, powershell on Windows)
    pwsh = shutil.which("pwsh") or shutil.which("powershell")
    if not pwsh:
        log("ERROR: no PowerShell found (tried pwsh, powershell), cannot rebuild web assets")
        log("Aborting build to prevent stale web assets")
        sys.exit(1)

    # The pipeline always rebuilds every bundle, and its output for an unchanged
    # source can still differ (e.g. with another version of a minifier).
    # Keep the current bytes of the bundles that are up to date.
    up_to_date = {gz: gz.read_bytes() for gz in bundle_sources() if gz not in stale}

    output = ""
    try:
        # The pipeline uses paths relative to the project root, hence cwd
        result = subprocess.run(
            [
                pwsh,
                "-NoProfile",
                "-ExecutionPolicy",
                "Bypass",
                "-File",
                str(PIPELINE_SCRIPT),
                "-DeleteMinifiedFiles",
            ],
            cwd=str(PROJECT_DIR),
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=120,
        )
        output = result.stdout.decode("ascii", errors="replace").replace("�", "?")
    except subprocess.TimeoutExpired:
        log("WARNING: pipeline timed out")
    finally:
        for gz, content in up_to_date.items():
            gz.write_bytes(content)

    # The pipeline exits with 0 even when a minifier is missing or fails, so
    # check the files themselves.
    failed = stale_bundles()
    if failed:
        print(output)
        log("WARNING: NOT rebuilt, data/ is stale: " + ", ".join(sorted(gz.name for gz in failed)))
        log("The pipeline needs: npm install -g uglify-js uglifycss html-minifier")
    else:
        log("rebuilt successfully, remember to commit data/")


def main():
    if not PIPELINE_SCRIPT.exists():
        log(f"pipeline script not found, skipping: {PIPELINE_SCRIPT}")
        return

    stale = stale_bundles()
    if stale:
        run_pipeline(stale)
    else:
        log("up to date, skipping rebuild")


# Nothing to do when only cleaning or when the IDE asks for project metadata
if env is None or not (env.IsCleanTarget() or env.IsIntegrationDump()):
    main()
