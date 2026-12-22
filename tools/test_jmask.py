# SPDX-License-Identifier: AGPL-3.0-or-later
"""Vérifie le masquage du journal de la page (jMask, relay/src/web/index.html) sur des lignes piégées.

Lit les .replace(/…/, '…') de jMask dans la page et les applique avec re (expressions compatibles JS / Python).
  python tools/test_jmask.py
"""
import pathlib
import re
import sys

PAGE = pathlib.Path(__file__).resolve().parent.parent / "relay" / "src" / "web" / "index.html"

CAS = [
    ("Profil 'Montre d'Alice' actif (limite 8.00 km/h)", "Profil '[profil]' actif (limite 8.00 km/h)"),
    ("Profil 'D' actif Alice' actif (limite 8.00 km/h)", "Profil '[profil]' actif (limite 8.00 km/h)"),
    ("Mesure retenue : 135 bpm a 10.2 km/h (profil 'D' (x) Alice')", "Mesure retenue : 135 bpm a 10.2 km/h (profil '[profil]')"),
    ("Nouveau profil 'Bob's' (reglages du boitier, a ajuster dans la page)",
     "Nouveau profil '[profil]' (reglages du boitier, a ajuster dans la page)"),
    ("Profil 'X d' oublie Y' oublie (4 profils au plus)", "Profil '[profil]' oublie (4 profils au plus)"),
    ("Code accepte (nouvel appareil autorise : iPhone d'Anne)", "Code accepte (nouvel appareil autorise : [appareil])"),
    ("Appareil Chrome sur Windows oublie (90 jours sans servir)", "Appareil [appareil] oublie (90 jours sans servir)"),
    ("Wi-Fi maison : connexion a MaBox-1234", "Wi-Fi maison : connexion a [réseau]"),
]


def remplacements():
    src = PAGE.read_text(encoding="utf-8")
    corps = re.search(r"function jMask\(t\)\{(.*?)\n// Texte lisible", src, re.S).group(1)
    # .replace(/motif/drapeaux, /*x*/'remplacement') ou "remplacement" ; les remplacements par fonction sont ignorés
    for m in re.finditer(r"\.replace\(/((?:\\.|[^/\\])+)/(g?),(?:/\*x\*/)?('(?:[^'\\]|\\.)*'|\"(?:[^\"\\]|\\.)*\")\)", corps):
        motif, g, rempl = m.group(1), m.group(2), m.group(3)[1:-1]
        yield re.compile(motif), 0 if g else 1, re.sub(r"\$(\d)", r"\\\1", rempl)


def masque(t):
    t = re.sub(r"(connexion a ).*", r"\1[réseau]", t, count=1)   # 1er remplacement, écrit à part (accent)
    for rx, n, r in remplacements():
        t = rx.sub(r, t, count=n)
    return t


def main():
    if len(list(remplacements())) < 4:
        sys.exit("jMask introuvable ou changé de forme dans la page")
    ko = 0
    for entree, attendu in CAS:
        obtenu = masque(entree)
        if obtenu != attendu:
            ko += 1
            print(f"ÉCHEC : {entree!r}\n  obtenu  {obtenu!r}\n  attendu {attendu!r}")
    print(f"{len(CAS) - ko}/{len(CAS)} cas réussis")
    sys.exit(1 if ko else 0)


if __name__ == "__main__":
    main()
