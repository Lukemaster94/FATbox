#!/usr/bin/env python3
"""Ermittelt die FATbox-Firmware-Version – eine Quelle für Firmware, Web-Flasher und Release.

Reihenfolge:
  1. Umgebungsvariable FATBOX_VERSION (z. B. für eigene Builds)
  2. Git-Tag: "v1.4.0" auf genau diesem Commit -> "1.4.0";
     3 Commits danach -> "1.4.0+3-1a2b3c4" (Testbuild, auf dem Display erkennbar)
  3. Fallback: FATBOX_VERSION aus src/common/fatbox.h (z. B. ZIP-Download ohne Git)

  python3 tools/fatbox_version.py            -> Version wie beim Bauen
  python3 tools/fatbox_version.py --header   -> nur der Wert aus fatbox.h
"""
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))


def header_version(root: str = ROOT) -> str:
    with open(os.path.join(root, "src", "common", "fatbox.h"), encoding="utf-8") as f:
        m = re.search(r'#define\s+FATBOX_VERSION\s+"([^"]+)"', f.read())
    return m.group(1) if m else "dev"


def git_version(root: str = ROOT):
    try:
        out = subprocess.run(
            ["git", "describe", "--tags", "--match", "v[0-9]*", "--abbrev=7"],
            cwd=root, capture_output=True, text=True, timeout=10,
        )
    except (OSError, subprocess.SubprocessError):
        return None
    if out.returncode != 0:
        return None
    m = re.fullmatch(r"v(\d+\.\d+(?:\.\d+)?)(?:-(\d+)-g([0-9a-f]+))?", out.stdout.strip())
    if not m:
        return None
    base, ahead, sha = m.groups()
    return f"{base}+{ahead}-{sha}" if ahead else base


def version(root: str = ROOT) -> str:
    return os.environ.get("FATBOX_VERSION") or git_version(root) or header_version(root)


if __name__ == "__main__":
    print(header_version() if "--header" in sys.argv[1:] else version())
