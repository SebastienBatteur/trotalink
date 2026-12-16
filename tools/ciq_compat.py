"""Liste des montres Garmin pour la page « Compatibilité » du site (docs/compatibilite.html).

Lit les définitions d'appareils du SDK Connect IQ (%APPDATA%\\Garmin\\ConnectIQ\\Devices) et
vérifie, pour chaque montre, que les API utilisées par le champ « Etape tapis »
(garmin/stepfield) sont présentes. Écrit docs/compat-montres.js (fichier généré : ne pas
modifier à la main ; les essais réels vont dans docs/compat-data.js).

    python tools\\ciq_compat.py            # mettre à jour après une mise à jour des appareils du SDK
"""
import json, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEV = os.path.join(os.environ.get("APPDATA", ""), "Garmin", "ConnectIQ", "Devices")
OUT = os.path.join(ROOT, "docs", "compat-montres.js")
MIN_CIQ = (3, 2, 0)  # minApiLevel de garmin/stepfield/manifest.xml

# Montres et appareils portés au poignet ; les compteurs vélo et GPS de randonnée sont exclus.
WRIST = ("approach", "d2", "descent", "enduro", "epix", "fenix", "fr", "instinct", "legacy",
         "marq", "venu", "vivoactive", "garminswim")

# API utilisées par le champ : (libellé, motifs à trouver dans <id>.api.debug.xml)
NEED = [
    ("BluetoothLowEnergy (registerProfile, pairDevice, setScanState)",
     ('name="registerProfile" parent="BluetoothLowEnergy"', 'name="pairDevice" parent="BluetoothLowEnergy"',
      'name="setScanState" parent="BluetoothLowEnergy"')),
    ("Activity.getCurrentWorkoutStep / getNextWorkoutStep",
     ('name="getCurrentWorkoutStep" parent="Activity"', 'name="getNextWorkoutStep" parent="Activity"')),
    ("Cryptography.HashBasedMessageAuthenticationCode", ('symbolId="HashBasedMessageAuthenticationCode"',)),
    ("UserProfile.getHeartRateZones", ('name="getHeartRateZones" parent="UserProfile"',)),
]


def ver(s):
    return tuple(int(x) for x in re.findall(r"\d+", s)[:3]) or (0,)


def main():
    if not os.path.isdir(DEV):
        sys.exit("Appareils du SDK introuvables : " + DEV)
    rows = []
    for d in sorted(os.listdir(DEV)):
        if not d.startswith(WRIST):
            continue
        cj = os.path.join(DEV, d, "compiler.json")
        api = os.path.join(DEV, d, d + ".api.debug.xml")
        if not os.path.exists(cj):
            continue
        c = json.load(open(cj, encoding="utf-8"))
        txt = open(api, encoding="utf-8", errors="replace").read() if os.path.exists(api) else ""
        ciq = max((p.get("connectIQVersion", "0") for p in c.get("partNumbers", [])), key=ver, default="0")
        miss = []
        if not any(a.get("type") == "datafield" for a in c.get("appTypes", [])):
            miss.append("champ de données")
        if ver(ciq) < MIN_CIQ:
            miss.append("Connect IQ %d.%d" % MIN_CIQ[:2])
        miss += [lbl for lbl, pats in NEED if not all(p in txt for p in pats)]
        name = re.sub(r"\s+", " ", re.sub(r"[™®]", "", c.get("displayName", d))).strip()
        # Niveau d'API (« API level 5.2 ») : même version de Connect IQ, sert à estimer la compatibilité.
        group = re.sub(r"^API level\s*", "", c.get("deviceGroup", "")) or ".".join(ciq.split(".")[:2])
        # Numéros de pièce (« 006-B4313-00 ») : le champ les envoie dans son message d'identification,
        # la page « Déposer un essai » et tools/essai_rapport.py retrouvent ainsi l'identifiant Connect IQ.
        pieces = sorted({p["number"] for p in c.get("partNumbers", []) if p.get("number")})
        rows.append({"id": d, "name": name, "ciq": ciq, "api": group, "missing": miss, "pieces": pieces})
    sdk = sorted(os.listdir(os.path.join(os.path.dirname(DEV), "Sdks")))[-1:] if os.path.isdir(
        os.path.join(os.path.dirname(DEV), "Sdks")) else []
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("// Fichier généré par tools/ciq_compat.py : ne pas modifier à la main.\n")
        f.write("window.TL_MONTRES = {\nsdk: %s,\ndevices: [\n" % json.dumps(sdk[0] if sdk else ""))
        f.write(",\n".join(json.dumps(r, ensure_ascii=False) for r in rows))
        f.write("\n]};\n")
    ok = sum(1 for r in rows if not r["missing"])
    print("%d montres, %d avec toutes les API -> %s" % (len(rows), ok, OUT))


if __name__ == "__main__":
    main()
