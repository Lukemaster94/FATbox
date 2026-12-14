# PlatformIO-Vorab-Skript: setzt FATBOX_VERSION beim Bauen aus dem Git-Tag
# (Logik und Fallback siehe tools/fatbox_version.py).
Import("env")  # noqa: F821  (von PlatformIO/SCons bereitgestellt)
import os
import sys

sys.path.insert(0, os.path.join(env["PROJECT_DIR"], "tools"))  # noqa: F821
from fatbox_version import version  # noqa: E402

_v = version(env["PROJECT_DIR"])  # noqa: F821
env.Append(CPPDEFINES=[("FATBOX_VERSION", env.StringifyMacro(_v))])  # noqa: F821
print(f"FATbox-Version: {_v}")
