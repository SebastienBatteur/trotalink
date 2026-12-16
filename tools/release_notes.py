"""Notes de version d'une release : changements depuis le tag précédent, fichiers, installation.

    python3 tools/release_notes.py v1.2.0 out/ > notes.md
"""
import os
import subprocess
import sys


def git(*args):
    return subprocess.run(["git", *args], capture_output=True, text=True).stdout.strip()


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
    print("Le champ de données Connect IQ (`StepField.prg`) n'est pas inclus : il se compile avec le SDK "
          "Connect IQ et votre clé de développeur (voir le manuel).")


if __name__ == "__main__":
    main()
