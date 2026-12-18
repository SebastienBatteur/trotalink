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


def trust_this_repo(start):
    """Dépôt dont le propriétaire Windows diffère (worktree créé par un autre compte, disque copié) :
    git refuse alors tout (« dubious ownership ») et l'image s'annonçait « 1 ». On autorise ce dépôt
    seulement (pas « * ») pour ce processus et ses enfants, dont la configuration CMake d'ESP-IDF
    qui relance « git describe » pour PROJECT_VER. Rien n'est écrit dans la configuration de git."""
    d = os.path.abspath(start)
    while True:
        dotgit = os.path.join(d, ".git")
        if os.path.exists(dotgit):
            break
        parent = os.path.dirname(d)
        if parent == d:
            return
        d = parent
    dirs = [d]
    if os.path.isfile(dotgit):   # worktree : « gitdir: <dépôt>/.git/worktrees/<nom> »
        try:
            line = open(dotgit, encoding="utf-8").read().strip()
            if line.startswith("gitdir:"):
                g = os.path.normpath(os.path.join(d, line[7:].strip()))
                dirs.append(g)
                common = os.path.normpath(os.path.join(g, "..", ".."))   # <dépôt>/.git
                dirs += [common, os.path.dirname(common)]
        except OSError:
            pass
    # Variables GIT_CONFIG_* numérotées (git 2.31) : pas d'apostrophe à échapper, et elles s'ajoutent à
    # celles déjà présentes (un autre dépôt déjà autorisé ne dispense pas celui-ci).
    try:
        n = int(os.environ.get("GIT_CONFIG_COUNT") or 0)
    except ValueError:
        return
    have = [os.environ.get("GIT_CONFIG_VALUE_%d" % i) for i in range(n)
            if os.environ.get("GIT_CONFIG_KEY_%d" % i) == "safe.directory"]
    if "" in have:   # valeur vide : git oublie les dépôts autorisés avant elle
        have = have[len(have) - have[::-1].index(""):]
    for p in (p.replace("\\", "/") for p in dirs):
        if p not in have:
            os.environ["GIT_CONFIG_KEY_%d" % n] = "safe.directory"
            os.environ["GIT_CONFIG_VALUE_%d" % n] = p
            n += 1
    os.environ["GIT_CONFIG_COUNT"] = str(n)


trust_this_repo(proj)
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
