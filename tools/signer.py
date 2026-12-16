# SPDX-License-Identifier: AGPL-3.0-or-later
"""Script PlatformIO (post) : signe firmware.bin (RSA-3072, bloc Secure Boot V2 d'espsecure).

Les deux cartes n'installent une mise à jour (page, GitHub, UART) que si elle est signée par une clé
de confiance (components/fwsign : clés de trusted_keys.inc, ou clé de l'image qui tourne). Ce script
ajoute le remplissage « --secure-pad-v2 » d'ESP-IDF à la conversion ELF → bin, puis signe
firmware.bin sur place, avant un éventuel « -t upload ».

Clé privée : variable d'environnement TROTALINK_SIGNING_KEY (chemin d'un .pem), sinon
keys/trotalink_signing_key.pem à la racine du dépôt (dossier ignoré par git). Sans clé, l'image
n'est pas signée : elle démarre si on la flashe par USB et n'acceptera ensuite que les mises à jour
signées par une clé de trusted_keys.inc. Les releases sont signées par la CI, dans un job à part.

Créer les clés du projet (principale et de secours) : python tools/cles.py creer
"""
import os

Import("env")  # noqa: F821 (fourni par PlatformIO)

proj = env.subst("$PROJECT_DIR")  # noqa: F821
root = proj if os.path.isdir(os.path.join(proj, "tools")) else os.path.dirname(proj)
key = os.environ.get("TROTALINK_SIGNING_KEY") or os.path.join(root, "keys", "trotalink_signing_key.pem")
espsecure = os.path.join(env.PioPlatform().get_package_dir("tool-esptool") or "", "espsecure")  # noqa: F821

# L'option d'ESP-IDF ne fait confiance qu'à la clé de l'image en marche : elle empêcherait la clé
# de secours de servir. Un sdkconfig.<env> qui l'a gardée doit être supprimé.
cfg = os.path.join(proj, "sdkconfig." + env.subst("$PIOENV"))  # noqa: F821
if os.path.exists(cfg) and "CONFIG_SECURE_SIGNED_ON_UPDATE_NO_SECURE_BOOT=y" in open(cfg, encoding="utf-8").read():
    print("\n*** %s active la vérification d'ESP-IDF (une seule clé) : supprimez-le puis recompilez. ***\n" % cfg)

# Comme ESP-IDF : image remplie jusqu'à une limite de page, le bloc de signature suit.
env.Append(ELF2BINFLAGS=["--secure-pad-v2"])  # noqa: F821

msg = ("\n*** Pas de clé de signature (%s) : image NON signée. Flashée par USB, la carte n'acceptera "
       "que les mises à jour signées par une clé de components/fwsign/trusted_keys.inc. ***\n" % key)


def sign(target, source, env):
    binf = str(target[0])
    if not os.path.isfile(key):
        print(msg)
        return 0
    tmp = binf + ".signe"
    rc = env.Execute('"%s" sign-data --version 2 --keyfile "%s" -o "%s" "%s"' % (espsecure, key, tmp, binf))
    if rc:
        return rc
    os.replace(tmp, binf)
    print("Image signée : %s" % binf)
    return 0


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", sign)  # noqa: F821
