"""Notes de version d'une release : changements depuis le tag précédent, fichiers, installation.

    python3 tools/release_notes.py v1.2.0 out/ > notes.md
"""
import os
import subprocess
import sys


def git(*args):
    return subprocess.run(["git", *args], capture_output=True, text=True, encoding="utf-8").stdout.strip()


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    tag, outdir = sys.argv[1], sys.argv[2]
    prev = git("describe", "--tags", "--abbrev=0", tag + "^")
    rng = f"{prev}..{tag}" if prev else tag
    log = git("log", "--no-merges", "--pretty=format:%s", rng).splitlines()

    groups = {"Sécurité": [], "Nouveautés": [], "Corrections": [], "Autres changements": []}
    for line in log:
        low = line.lower()
        if any(k in low for k in ("securit", "sécurit", "chiffr", "code d'acc", "auth")):
            groups["Sécurité"].append(line)
        elif any(k in low for k in ("corrig", "fix", "bug", "refus", "erreur")):
            groups["Corrections"].append(line)
        elif any(k in low for k in ("ajout", "nouve", "page", "firmware", "voyant", "wi-fi", "wifi")):
            groups["Nouveautés"].append(line)
        else:
            groups["Autres changements"].append(line)

    print(f"# Trotalink {tag}\n")
    # Notes écrites à la main (docs/notes/vX.Y.Z.md) si elles existent, sinon liste des commits.
    written = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "notes", tag + ".md")
    if os.path.isfile(written):
        with open(written, encoding="utf-8") as f:
            print(f.read().strip() + "\n")
        repo = os.environ.get("GITHUB_REPOSITORY")
        if prev and repo:
            print(f"Tous les changements : https://github.com/{repo}/compare/{prev}...{tag}\n")
        groups = {}
    else:
        print(f"Changements depuis {prev}.\n" if prev else "Première version publiée.\n")
    for title, items in groups.items():
        if items:
            print(f"## {title}\n")
            for i in items:
                print(f"- {i}")
            print()

    files = sorted(f for f in os.listdir(outdir) if f.endswith(".bin"))
    print("## Fichiers\n")
    print("| Fichier | Usage |")
    print("|---|---|")
    for f in files:
        if f.startswith("principale-"):
            use = "Première installation de la **carte principale** par USB (adresse 0x0)"
        elif f.startswith("relais-"):
            use = "Première installation du **relais** par USB (adresse 0x0)"
        else:
            use = "**Mise à jour** (page → Entretien, ou bouton GitHub) : un seul fichier pour les deux cartes"
        print(f"| `{f}` | {use} |")
    print("\nEmpreintes SHA-256 : `SHA256SUMS.txt`.\n")

    print("## Mettre à jour\n")
    print("1. Bande arrêtée, aucune séance en cours.")
    print("2. Page → **Réglages → Entretien** : **Installer** (depuis GitHub, Wi-Fi de la maison) ou choisir `trotalink-…bin` → **Mettre à jour**.")
    print("3. Le relais installe sa partie puis transmet celle de la carte principale par le fil (voyants bleus rapides, "
          "1 à 2 min) ; chaque carte n'est réinstallée que si sa version change. Ne pas couper l'alimentation.\n")
    # Le champ est compilé hors CI (SDK Connect IQ et clé de développeur sur le PC du mainteneur),
    # puis ajouté à la release : voir CLAUDE.md, « Champ de données dans les releases ».
    print("Champ de données « Etape tapis » : le plus simple est de l'installer depuis le "
          "[Connect IQ Store](https://apps.garmin.com/apps/2610639f-d0fd-41ba-b3f6-ad2a8a9464b9).\n")
    print(f"Installation à la main, pour l'**Epix Pro (Gen 2) 47 mm** : "
          f"`trotalink-champ-{tag}-epix2pro47mm.prg`, à copier dans `GARMIN\\APPS` (ajouté à la release "
          f"après sa création ; autres montres récentes : un fichier par modèle dans `trotalink-champ-{tag}-toutes-montres.zip`). Détail : https://trotalink.com/telechargement.html")


if __name__ == "__main__":
    main()
