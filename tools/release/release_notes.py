#!/usr/bin/env python3
"""Baut die Release Notes für GitHub aus dem Abschnitt "### Neu in <Version>" im README.

  python3 tools/release/release_notes.py 1.4.0 > notes.md
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../.."))
REPO = "Lukemaster94/FATbox"


def section(readme: str, ver: str) -> str:
    m = re.search(rf"^### Neu in {re.escape(ver)}\s*\n(.*?)(?=^### |^<details>|^## )", readme, re.S | re.M)
    if not m:
        raise SystemExit(f'FEHLER: Abschnitt "### Neu in {ver}" fehlt im README.md')
    return m.group(1).strip()


def main() -> None:
    ver = sys.argv[1].lstrip("v")
    readme = open(os.path.join(ROOT, "README.md"), encoding="utf-8").read()
    print(f"""## Neu in {ver}

{section(readme, ver)}

## Installieren

- **Am einfachsten:** Firmware im Browser aufspielen mit dem [Web-Flasher](https://lukemaster94.github.io/FATbox/) (Chrome oder Edge am PC).
- **Ohne Browser:** Die passende Komplett-Datei unten herunterladen und ab Adresse `0x0` flashen, z. B. `esptool.py --chip esp32 write_flash 0x0 FATbox-{ver}-FAT-ILI9341.bin`.
  - `FAT` = CYD 1 (Anzeigetableau + Zentrale + Web-Oberfläche), `FBF` = CYD 2 (Bedienfeld)
  - `ILI9341` = übliches CYD mit einer USB-Buchse, `ST7789` = meist CYD2USB mit zwei Buchsen
- **Gehäuse:** `FATbox-{ver}-Druckdateien.zip` enthält STL und 3MF für Frontplatte, Wanne und Stößel samt Anleitung ([Gehäuse-Doku](https://github.com/{REPO}/tree/v{ver}/gehaeuse)).

> FATbox ist ein Trainingsgerät für die Ausbildung und keine Brandmeldeanlage. Nutzung nur nicht-kommerziell ([PolyForm Noncommercial 1.0.0](https://github.com/{REPO}/blob/v{ver}/LICENSE)).""")


if __name__ == "__main__":
    main()
