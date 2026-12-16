# SPDX-License-Identifier: AGPL-3.0-or-later
"""Script PlatformIO (pre) : garde la version de l'image (esp_app_desc, « git describe ») à jour.

ESP-IDF ne calcule PROJECT_VER qu'à la configuration CMake ; PlatformIO ne reconfigure que si un
CMakeLists.txt change. Sans ce script, une compilation incrémentale garde la version d'un ancien
commit (vu le 2026-12-15 : relais annoncé « c41a04f-dirty » alors qu'il venait de 8160bd1).
Quand « git describe » change depuis la dernière compilation, on touche le CMakeLists.txt du projet
(sans modifier son contenu) pour forcer la reconfiguration.
"""
import os
import subprocess

Import("env")  # noqa: F821 (fourni par PlatformIO)

proj = env.subst("$PROJECT_DIR")  # noqa: F821
build = env.subst("$BUILD_DIR")  # noqa: F821
try:
    ver = subprocess.run(["git", "describe", "--always", "--tags", "--dirty"], cwd=proj,
                         capture_output=True, text=True, timeout=10).stdout.strip()
except Exception:
    ver = ""
if ver:
    stamp = os.path.join(build, "git_version.txt")
    old = open(stamp, encoding="utf-8").read().strip() if os.path.exists(stamp) else None
    if old != ver:
        cml = os.path.join(proj, "CMakeLists.txt")
        if os.path.exists(cml):
            os.utime(cml, None)
            print("Version %s -> %s : reconfiguration CMake" % (old, ver))
        os.makedirs(build, exist_ok=True)
        with open(stamp, "w", encoding="utf-8") as f:
            f.write(ver + "\n")
