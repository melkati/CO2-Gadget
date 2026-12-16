"""
Post-build script for PlatformIO: fail if firmware.bin does not fit its partition.

Called via `extra_scripts` in platformio.ini. PlatformIO's own check adds up ELF
sections and misses several KB that the final image does take (headers, padding,
hash), so a firmware that is slightly too big passes it. Such an image overlaps
the next partition when flashed and is rejected by the bootloader and by OTA.
"""

from pathlib import Path

Import("env")  # noqa: F821


def check_firmware_size(target, source, env):
    image = Path(str(target[0]))
    image_size = image.stat().st_size
    # Size of the app partition: the platform reads it from the partitions .csv
    limit = int(env.BoardConfig().get("upload.maximum_size", 0))
    if not limit:
        print("  [firmware-size] WARNING: partition size unknown, not checked")
        return 0
    if image_size > limit:
        print(
            f"  [firmware-size] ERROR: {image.name} has {image_size} bytes, "
            f"{image_size - limit} more than the app partition ({limit})"
        )
        return 1
    print(f"  [firmware-size] {image.name}: {image_size} of {limit} bytes, {limit - image_size} free")
    return 0


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", check_firmware_size)  # noqa: F821
