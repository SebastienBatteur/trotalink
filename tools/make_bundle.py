# SPDX-License-Identifier: AGPL-3.0-or-later
"""Paquet de mise à jour unique : relais + carte principale (voir relay/src/bundle.h).

    python tools/make_bundle.py [--cle cle.pem] relay/.pio/build/c3mini/firmware.bin .pio/build/c3mini/firmware.bin out.bin

Les deux images doivent être signées (tools/signer.py) : les cartes refusent une mise à jour non
signée. --cle vérifie en plus la signature avec cette clé (publique ou privée, .pem), par exemple
pour s'assurer qu'une release est signée avec la clé du projet.
"""
import os
import shutil
import struct
import subprocess
import sys
import tempfile

MAGIC = b"TLBUNDL1"
MAX_IMAGE = 0x1E0000
DESC_OFF = 24 + 8  # en-tête d'image + en-tête du 1er segment
SECTOR = 4096


def project(img):
    # esp_app_desc_t : magic u32, secure_version u32, reserv1[2] u32, version[32], project_name[32]
    magic = struct.unpack_from("<I", img, DESC_OFF)[0]
    if magic != 0xABCD5432:
        raise SystemExit("image sans description d'application")
    return img[DESC_OFF + 48:DESC_OFF + 80].split(b"\0")[0].decode()


def signed(img):
    # Secure Boot V2 : secteur de signature final, 1er bloc commençant par 0xE7, version 0x02.
    return len(img) % SECTOR == 0 and len(img) > SECTOR and img[-SECTOR] == 0xE7 and img[-SECTOR + 1] == 0x02


def espsecure():
    # Module esptool (pip, CI), sinon l'exécutable sur le PATH ou celui de PlatformIO.
    try:
        import espsecure  # noqa: F401
        return [sys.executable, "-m", "espsecure"]
    except ImportError:
        pass
    for exe in (shutil.which("espsecure"),
                os.path.join(os.path.expanduser("~"), ".platformio", "packages", "tool-esptool",
                             "espsecure.exe" if os.name == "nt" else "espsecure")):
        if exe and os.path.isfile(exe):
            return [exe]
    raise SystemExit("espsecure introuvable (pip install esptool) : signature non vérifiée")


def verify(img, name, key):
    with tempfile.NamedTemporaryFile(delete=False, suffix=".bin") as f:
        f.write(img)
    try:
        r = subprocess.run(espsecure() + ["verify-signature", "--version", "2", "--keyfile", key, f.name],
                           capture_output=True, text=True)
    finally:
        os.unlink(f.name)
    if r.returncode:
        raise SystemExit(f"{name} : signature refusée par {key}\n{r.stdout}{r.stderr}")


def main():
    args = sys.argv[1:]
    key = None
    if len(args) >= 2 and args[0] == "--cle":
        key, args = args[1], args[2:]
    if len(args) != 3:
        raise SystemExit(__doc__)
    relay = open(args[0], "rb").read()
    main_img = open(args[1], "rb").read()
    for img, want in ((relay, "trotalink_relay"), (main_img, "trotalink_main")):
        got = project(img)
        if got != want:
            raise SystemExit(f"image {got!r} au lieu de {want!r} (fichiers inversés ?)")
        if len(img) > MAX_IMAGE:
            raise SystemExit(f"{want} : image trop grande pour la partition")
        if not signed(img):
            raise SystemExit(f"{want} : image non signée (clé absente à la compilation ? voir tools/signer.py)")
        if key:
            verify(img, want, key)
    with open(args[2], "wb") as f:
        f.write(MAGIC + struct.pack("<II", len(relay), len(main_img)) + relay + main_img)
    print(f"{args[2]} : relais {len(relay)} + carte principale {len(main_img)} octets, signés")


if __name__ == "__main__":
    main()
