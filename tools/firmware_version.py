"""Writes firmware_version.h, the text of the bridge link's VERSION message (wiki Mower-Protocol §14.3).

It runs on every build, because a value from CMake's configure step stays old when only the commit changes.
PlatformIO runs it as an extra script (platformio.ini), idf.py as a build step (control_channel/CMakeLists.txt).
Both write it to <build folder>/firmware_version/.
"""
import re
import subprocess
import sys
from pathlib import Path

NAME = "rmx-mower-gateway"
TEXT_MAX = 96


def commit(repo):
    try:
        run = subprocess.run(
            ["git", "-C", str(repo), "describe", "--always", "--dirty", "--abbrev=7", "--exclude", "*"],
            capture_output=True, text=True)
    except OSError:
        return "unknown"
    return run.stdout.strip() if run.returncode == 0 else "unknown"


def write_header(repo, build_dir):
    version = (Path(repo) / "version.txt").read_text(encoding="ascii").strip()
    text = f"{NAME},{version},{commit(repo)}"
    if len(text) > TEXT_MAX or not re.fullmatch(r"[a-z-]+,[0-9A-Za-z.+-]+,(unknown|[0-9a-f]{7,}(-dirty)?)", text):
        sys.exit(f"firmware_version.py: not a valid VERSION text: {text!r}")
    header = Path(build_dir) / "firmware_version" / "firmware_version.h"
    content = f'#pragma once\n\n#define FIRMWARE_VERSION_TEXT "{text}"\n'
    if not header.exists() or header.read_text(encoding="ascii") != content:
        header.parent.mkdir(parents=True, exist_ok=True)
        header.write_text(content, encoding="ascii")
    print(f"firmware version: {text}")


if __name__ == "__main__":
    write_header(Path(__file__).resolve().parent.parent, sys.argv[1])
else:
    Import("env")  # noqa: F821 (SCons)
    write_header(env.subst("$PROJECT_DIR"), env.subst("$BUILD_DIR"))  # noqa: F821
