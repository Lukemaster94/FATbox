#!/usr/bin/env python3
"""Erzeugt das statische Web-Flasher-Paket (ESP Web Tools) aus .pio/build/*."""
import glob
import json
import os
import re
import shutil
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../.."))
OUT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(ROOT, "dist", "flasher")

ENVS = [
    ("fat", "FATbox – FAT + Zentrale (ILI9341, Normal)"),
    ("fat_rot", "FATbox – FAT + Zentrale (ILI9341, 180° gedreht)"),
    ("fbf", "FATbox – Feuerwehr-Bedienfeld FBF (ILI9341, 180° gedreht)"),
    ("fbf_norm", "FATbox – Feuerwehr-Bedienfeld FBF (ILI9341, Normal)"),
    ("fat_st7789", "FATbox – FAT + Zentrale (ST7789, Normal)"),
    ("fat_st7789_rot", "FATbox – FAT + Zentrale (ST7789, 180° gedreht)"),
    ("fbf_st7789", "FATbox – Feuerwehr-Bedienfeld FBF (ST7789, 180° gedreht)"),
    ("fbf_st7789_norm", "FATbox – Feuerwehr-Bedienfeld FBF (ST7789, Normal)"),
]


def read_version() -> str:
    hdr = open(os.path.join(ROOT, "src", "common", "fatbox.h"), encoding="utf-8").read()
    m = re.search(r'#define\s+FATBOX_VERSION\s+"([^"]+)"', hdr)
    return m.group(1) if m else "dev"


def find_boot_app0() -> str:
    pio_dir = os.environ.get("PLATFORMIO_CORE_DIR") or os.path.expanduser("~/.platformio")
    hits = sorted(glob.glob(os.path.join(pio_dir, "packages", "framework-arduinoespressif32*", "tools", "partitions", "boot_app0.bin")))
    if not hits:
        raise FileNotFoundError(f"boot_app0.bin nicht in {pio_dir}/packages gefunden")
    return hits[0]


def main() -> int:
    version = read_version()
    boot_app0 = find_boot_app0()

    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(os.path.join(OUT, "manifests"), exist_ok=True)
    os.makedirs(os.path.join(OUT, "fw"), exist_ok=True)

    built = []
    for env, title in ENVS:
        bdir = os.path.join(ROOT, ".pio", "build", env)
        req = ["bootloader.bin", "partitions.bin", "firmware.bin"]
        if not all(os.path.exists(os.path.join(bdir, f)) for f in req):
            print(f"Überspringe {env} (nicht gebaut)")
            continue
        dst = os.path.join(OUT, "fw", env)
        os.makedirs(dst, exist_ok=True)
        for f in req:
            shutil.copy2(os.path.join(bdir, f), os.path.join(dst, f))
        shutil.copy2(boot_app0, os.path.join(dst, "boot_app0.bin"))

        manifest = {
            "name": title,
            "version": version,
            "new_install_prompt_erase": True,
            "builds": [
                {
                    "chipFamily": "ESP32",
                    "parts": [
                        {"path": f"../fw/{env}/bootloader.bin", "offset": 4096},
                        {"path": f"../fw/{env}/partitions.bin", "offset": 32768},
                        {"path": f"../fw/{env}/boot_app0.bin", "offset": 57344},
                        {"path": f"../fw/{env}/firmware.bin", "offset": 65536},
                    ],
                }
            ],
        }
        with open(os.path.join(OUT, "manifests", f"{env}.json"), "w", encoding="utf-8") as mf:
            json.dump(manifest, mf, indent=2, ensure_ascii=False)
        built.append(env)
        print(f"Manifest + Binaries bereit: {env} (v{version})")

    if not built:
        print("FEHLER: Keine Firmware-Builds unter .pio/build/ gefunden!", file=sys.stderr)
        return 1

    with open(os.path.join(OUT, "manifests", "info.json"), "w", encoding="utf-8") as f:
        json.dump({"version": version, "envs": built}, f, indent=2)
    shutil.copy2(os.path.join(os.path.dirname(__file__), "index.html"), os.path.join(OUT, "index.html"))
    open(os.path.join(OUT, ".nojekyll"), "w").close()
    print(f"Web-Flasher gebaut unter {OUT} ({len(built)} Varianten, v{version})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
