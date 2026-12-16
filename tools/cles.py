# SPDX-License-Identifier: AGPL-3.0-or-later
"""Clés de signature des mises à jour (RSA-3072, bloc Secure Boot V2 d'espsecure).

  python tools/cles.py creer       crée la clé du projet et la clé de secours si elles manquent
                                   (keys/, ignoré par git), leurs clés publiques, puis « confiance »
  python tools/cles.py confiance   écrit components/fwsign/trusted_keys.inc d'après keys/*_pub.pem
  python tools/cles.py liste       affiche les empreintes de trusted_keys.inc et des clés de keys/

Les cartes acceptent une mise à jour signée par une clé de trusted_keys.inc (ou par la clé de
l'image qui tourne). Clé du projet : keys/trotalink_signing_key.pem (= secret TROTALINK_SIGNING_KEY
de la CI). Clé de secours : keys/trotalink_backup_key.pem, à COPIER HORS DE CE PC (clé USB au
coffre, gestionnaire de mots de passe) puis à effacer d'ici ; elle ne sert que si la clé du projet
est perdue ou volée.

Remplacer une clé perdue ou volée : signer avec la clé de secours une version dont
trusted_keys.inc ne contient plus l'ancienne clé (supprimer son *_pub.pem, ajouter la nouvelle,
« confiance », compiler, publier). Les cartes qui l'installent ne font plus confiance à l'ancienne.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEYS = os.path.join(ROOT, "keys")
INC = os.path.join(ROOT, "components", "fwsign", "trusted_keys.inc")
NAMES = ("trotalink_signing", "trotalink_backup")


def espsecure():
    try:
        import espsecure  # noqa: F401
        return [sys.executable, "-m", "espsecure"]
    except ImportError:
        pass
    exe = shutil.which("espsecure") or shutil.which("espsecure.py")
    if exe:
        return [exe]
    pio = os.path.join(os.path.expanduser("~"), ".platformio", "packages", "tool-esptool")
    for n in ("espsecure.exe", "espsecure"):
        if os.path.isfile(os.path.join(pio, n)):
            return [os.path.join(pio, n)]
    sys.exit("espsecure introuvable (pip install esptool, ou PlatformIO)")


def run(*args):
    subprocess.run(espsecure() + list(args), check=True, stdout=subprocess.DEVNULL)


def digest(pem):
    with tempfile.TemporaryDirectory() as d:
        out = os.path.join(d, "d.bin")
        run("digest-sbv2-public-key", "--keyfile", pem, "-o", out)
        with open(out, "rb") as f:
            return f.read()


def pubs():
    if not os.path.isdir(KEYS):
        return []
    return sorted(os.path.join(KEYS, f) for f in os.listdir(KEYS) if f.endswith("_pub.pem"))


def confiance():
    lines = [
        "// Clés de confiance pour les mises à jour (empreintes SHA-256 des clés publiques RSA-3072,",
        "// comme « espsecure digest-sbv2-public-key »). Fichier écrit par « python tools/cles.py confiance »",
        "// d'après keys/*_pub.pem : ne pas modifier à la main.",
    ]
    found = pubs()
    if not found:
        lines.append("// Vide : seule la clé de l'image qui tourne est de confiance (comportement d'avant).")
    for p in found:
        d = digest(p)
        lines.append("// %s" % os.path.basename(p))
        lines.append("{" + ", ".join("0x%02x" % b for b in d) + "},")
    with open(INC, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("%s : %d clé(s)" % (os.path.relpath(INC, ROOT), len(found)))
    for p in found:
        print("  %s  %s" % (digest(p).hex()[:16], os.path.basename(p)))


def creer():
    os.makedirs(KEYS, exist_ok=True)
    for n in NAMES:
        key = os.path.join(KEYS, n + "_key.pem")
        pub = os.path.join(KEYS, n + "_pub.pem")
        if not os.path.exists(key) and not os.path.exists(pub):
            run("generate-signing-key", "--version", "2", "--scheme", "rsa3072", key)
            print("créée : %s" % os.path.relpath(key, ROOT))
        if os.path.exists(key) and not os.path.exists(pub):
            run("extract-public-key", "--version", "2", "--keyfile", key, pub)
            print("publique : %s" % os.path.relpath(pub, ROOT))
    confiance()
    backup = os.path.join(KEYS, "trotalink_backup_key.pem")
    if os.path.exists(backup):
        print("\n*** Copiez %s hors de ce PC (clé USB rangée, gestionnaire de mots de passe), puis "
              "effacez-la d'ici. Ne la mettez ni dans la CI ni dans git. ***" % os.path.relpath(backup, ROOT))
    print("Ajoutez à git : keys/*_pub.pem et components/fwsign/trusted_keys.inc")


def liste():
    with open(INC, encoding="utf-8") as f:
        known = [bytes(int(x, 16) for x in l.strip(" {},\n").split(", ")) for l in f if l.startswith("{")]
    print("trusted_keys.inc : %d clé(s)" % len(known))
    for k in known:
        print("  " + k.hex()[:16])
    if os.path.isdir(KEYS):
        for f in sorted(os.listdir(KEYS)):
            if f.endswith(".pem"):
                d = digest(os.path.join(KEYS, f))
                print("keys/%s : %s %s" % (f, d.hex()[:16], "(de confiance)" if d in known else "(PAS de confiance)"))


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else ""
    {"creer": creer, "confiance": confiance, "liste": liste}.get(cmd, lambda: sys.exit(__doc__))()
