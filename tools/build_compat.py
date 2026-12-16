# SPDX-License-Identifier: AGPL-3.0-or-later
"""Agrège les fiches d'essai (docs/essais/tapis/*.json, docs/essais/montres/*.json) pour la page
Compatibilité : écrit docs/compat-essais.js (fichier généré : ne pas modifier à la main).

    python tools/build_compat.py            # lancé par .github/workflows/compat.yml à chaque fusion sur main
    python tools/build_compat.py --tester   # vérifie les règles sur des fiches d'exemple

Règles (specs/scenario-essai-materiel.md, § 7.5), pour chaque fonction :
- fiche (machine + firmware) : « ok » si au moins un essai ok et aucun ko, « ko » si ko sans ok,
  « contradictoire » si les deux, « nt » si tous les essais disent « non testable », sinon « tbc » ;
- modèle : la même règle sur les essais du firmware le plus récent connu du modèle.
Un essai « non-fait » ne compte pas.
"""
import glob, json, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ESSAIS = os.path.join(ROOT, "docs", "essais")
OUT = os.path.join(ROOT, "docs", "compat-essais.js")


def version(fw):
    """Clé de tri d'un firmware : numérique quand c'est possible ; inconnu = le plus ancien."""
    if not fw:
        return (0, ())
    return (1, tuple(int(x) if x.isdigit() else -1 for x in re.findall(r"\d+|[a-z]+", fw.lower())))


def combine(statuts):
    s = set(statuts)
    if "ok" in s and "ko" in s:
        return "contradictoire"
    if "ok" in s:
        return "ok"
    if "ko" in s:
        return "ko"
    if s == {"nt"}:
        return "nt"   # non testable par l'essai (ex. 0xFF : rien ne retire le contrôle au boîtier)
    return "tbc"


def resume_tests(essais):
    """{id: {statut, attendu, lu, detail, n}} sur une liste d'essais (la dernière valeur lue gagne)."""
    par = {}
    for e in essais:
        for t in e.get("tests", []):
            d = par.setdefault(t["id"], {"statuts": [], "n": 0})
            if t.get("source") != "non-fait":
                d["statuts"].append(t["statut"])
                d["n"] += 1
            for k in ("attendu", "lu", "detail"):
                if t.get(k):
                    d[k] = t[k]
    out = {}
    for i, d in par.items():
        x = {"statut": combine(d.pop("statuts")), "n": d.pop("n")}
        x.update(d)
        out[i] = x
    return out


def modele_de(fiche, cote):
    ident = fiche.get(cote) or {}
    if cote == "tapis":
        return " ".join(v for v in (ident.get("fabricant"), ident.get("modele")) if v) or "Tapis inconnu"
    return ident.get("ciq") or ident.get("saisi") or ident.get("piece") or "Montre inconnue"


def agreger(fiches, cote):
    modeles = {}
    for f in fiches:
        ident = f.get(cote) or {}
        essais = f.get("essais", [])
        fiche = {"cle": f["cle"], "id": ident.get("id"), "firmware": ident.get("firmware"),
                 "essais": len(essais), "dernier": max((e["date"] for e in essais), default=None),
                 "issues": sorted({e["issue"] for e in essais if e.get("issue")}),
                 "tests": resume_tests(essais), "_essais": essais}
        m = modeles.setdefault(modele_de(f, cote), {"modele": modele_de(f, cote), "ciq": ident.get("ciq"), "fiches": []})
        m["fiches"].append(fiche)
    out = []
    for nom in sorted(modeles, key=str.lower):
        m = modeles[nom]
        recent = max((fi["firmware"] for fi in m["fiches"]), key=version)
        dern = [e for fi in m["fiches"] if fi["firmware"] == recent for e in fi["_essais"]]
        m["firmware"] = recent
        m["tests"] = {i: {"statut": t["statut"], "n": t["n"]} for i, t in resume_tests(dern).items()}
        m["essais"] = sum(fi["essais"] for fi in m["fiches"])
        m["dernier"] = max((fi["dernier"] for fi in m["fiches"] if fi["dernier"]), default=None)
        for fi in m["fiches"]:
            del fi["_essais"]
        m["fiches"].sort(key=lambda fi: (version(fi["firmware"]), fi["cle"]), reverse=True)
        out.append(m)
    return out


def lire(dossier):
    out = []
    for p in sorted(glob.glob(os.path.join(ESSAIS, dossier, "*.json"))):
        with open(p, encoding="utf-8") as f:
            out.append(json.load(f))
    return out


def ecrire(tapis, montres, chemin=OUT):
    data = {"tapis": agreger(tapis, "tapis"), "montres": agreger(montres, "montre")}
    with open(chemin, "w", encoding="utf-8", newline="\n") as f:
        f.write("// Fichier généré par tools/build_compat.py depuis docs/essais/ : ne pas modifier à la main.\n")
        f.write("// Rapports d'essai placés dans le domaine public (CC0 1.0) par leurs auteurs.\n")
        f.write("window.TL_ESSAIS = %s;\n" % json.dumps(data, ensure_ascii=False, indent=1, sort_keys=True))
    return data


def tester():
    def essai(date, issue, *tests):
        return {"date": date, "issue": issue, "tests": [{"id": i, "statut": s, "source": src} for i, s, src in tests]}
    a = {"cle": "x-a", "tapis": {"fabricant": "D", "modele": "T", "id": "t-a", "firmware": "1.2.3"},
         "essais": [essai("2026-12-01", 1, ("setspd", "ok", "mesure"), ("stop", "ko", "utilisateur")),
                    essai("2026-12-02", 2, ("setspd", "ko", "mesure"), ("stop", "ko", "utilisateur"),
                          ("pause", "ok", "non-fait"))]}
    b = {"cle": "x-b", "tapis": {"fabricant": "D", "modele": "T", "id": "t-b", "firmware": "1.10.0"},
         "essais": [essai("2026-12-03", 3, ("setspd", "ok", "mesure"))]}
    c = {"cle": "x-c", "tapis": {"fabricant": "D", "modele": "T", "id": "t-c", "firmware": None},
         "essais": [essai("2026-12-04", 4, ("setspd", "ko", "mesure"))]}
    m = agreger([a, b, c], "tapis")[0]
    fa = next(f for f in m["fiches"] if f["cle"] == "x-a")
    cas = [
        ("fiche : ok + ko = contradictoire", fa["tests"]["setspd"]["statut"] == "contradictoire"),
        ("fiche : ko seul = ko", fa["tests"]["stop"]["statut"] == "ko"),
        ("fiche : non-fait ne compte pas", fa["tests"]["pause"]["statut"] == "tbc"),
        ("non testable seul = nt", combine(["nt", "nt"]) == "nt"),
        ("non testable + ok = ok", combine(["nt", "ok"]) == "ok"),
        ("modèle : firmware le plus récent (1.10.0 > 1.2.3 > inconnu)", m["firmware"] == "1.10.0"),
        ("modèle : statut sur ce firmware seulement", m["tests"]["setspd"]["statut"] == "ok"),
        ("modèle : 4 essais, dernier le 2026-12-04", m["essais"] == 4 and m["dernier"] == "2026-12-04"),
    ]
    for nom, ok in cas:
        print("%s %s" % ("ok   " if ok else "ÉCHEC", nom))
    n = sum(1 for _, ok in cas if not ok)
    print("%d échec(s)" % n)
    return 1 if n else 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--tester"]:
        sys.exit(tester())
    d = ecrire(lire("tapis"), lire("montres"))
    print("%d modèle(s) de tapis, %d modèle(s) de montre -> %s" % (len(d["tapis"]), len(d["montres"]), OUT))
