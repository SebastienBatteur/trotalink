# SPDX-License-Identifier: AGPL-3.0-or-later
"""Rapports d'essai du matériel (specs/scenario-essai-materiel.md, § 6 et 7).

Vérifie un rapport avec docs/essais/schema.json (les mêmes règles que la page docs/deposer.html,
écrites dans docs/essai-verif.js), le sépare en une fiche « tapis » et une fiche « montre », et
ajoute l'essai aux fiches de docs/essais/tapis/ et docs/essais/montres/.

    python tools/essai_rapport.py verifier rapport.json [...]   # liste des erreurs, code 1 si invalide
    python tools/essai_rapport.py tester                        # exemples de docs/essais/exemples/
    python tools/essai_rapport.py verifier-issue                # action : issue ouverte ou modifiée
    python tools/essai_rapport.py accepter                      # action : étiquette « essai-accepte »
    python tools/essai_rapport.py droits permission.json        # code 0 si droits d'écriture

Action GitHub (.github/workflows/essai.yml) : « verifier-issue » vérifie et prépare un commentaire,
sans rien écrire dans le dépôt ; « accepter » (étiquette posée par un mainteneur) vérifie à nouveau
et écrit les fiches. Le corps de l'issue est lu dans le fichier d'événement ($GITHUB_EVENT_PATH),
jamais passé par la ligne de commande. Sorties dans $GITHUB_OUTPUT ; textes (commentaire, corps de
la pull request, message de commit) dans $RUNNER_TEMP.
Sans dépendance : bibliothèque standard de Python 3.8 ou plus.
"""
import json, os, re, sys, tempfile, unicodedata

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ESSAIS = os.path.join(ROOT, "docs", "essais")
SCHEMA_PATH = os.path.join(ESSAIS, "schema.json")
MONTRES_JS = os.path.join(ROOT, "docs", "compat-montres.js")


# ------------------------------------------------------------------ vérification

def charger_schema():
    with open(SCHEMA_PATH, encoding="utf-8") as f:
        return json.load(f)


def _type_ok(v, t):
    if t == "null":
        return v is None
    if t == "string":
        return isinstance(v, str)
    if t == "number":
        return isinstance(v, (int, float)) and not isinstance(v, bool)
    if t == "integer":
        return isinstance(v, int) and not isinstance(v, bool)
    if t == "boolean":
        return isinstance(v, bool)
    if t == "object":
        return isinstance(v, dict)
    if t == "array":
        return isinstance(v, list)
    return False


def _cherche(motif, s):
    # « $ » final : fin de chaîne exacte, comme en JavaScript (en Python, « $ » accepte un \n final).
    if motif.endswith("$") and not motif.endswith("\\$"):
        motif = motif[:-1] + r"\Z"
    return re.search(motif, s) is not None


def _valider(v, sch, chemin, err):
    t = sch.get("type")
    if t is not None:
        types = t if isinstance(t, list) else [t]
        if not any(_type_ok(v, x) for x in types):
            err.append("%s : type attendu %s" % (chemin, " ou ".join(types)))
            return
    if "const" in sch and v != sch["const"]:
        err.append("%s : valeur attendue %s" % (chemin, json.dumps(sch["const"], ensure_ascii=False)))
    if "enum" in sch and v not in sch["enum"]:
        err.append("%s : valeur non permise %s" % (chemin, json.dumps(v, ensure_ascii=False)))
    if isinstance(v, str):
        n = len(v)
        if "minLength" in sch and n < sch["minLength"]:
            err.append("%s : trop court (%d caractère(s) au moins)" % (chemin, sch["minLength"]))
        if "maxLength" in sch and n > sch["maxLength"]:
            err.append("%s : trop long (%d caractères au plus)" % (chemin, sch["maxLength"]))
        if "pattern" in sch and not _cherche(sch["pattern"], v):
            err.append("%s : format non valide" % chemin)
    if _type_ok(v, "number"):
        if "minimum" in sch and v < sch["minimum"]:
            err.append("%s : inférieur à %s" % (chemin, sch["minimum"]))
        if "maximum" in sch and v > sch["maximum"]:
            err.append("%s : supérieur à %s" % (chemin, sch["maximum"]))
    if isinstance(v, dict):
        props = sch.get("properties", {})
        for k in sch.get("required", []):
            if k not in v:
                err.append("%s : champ obligatoire manquant « %s »" % (chemin, k))
        for k, x in v.items():
            if k in props:
                _valider(x, props[k], "%s.%s" % (chemin, k), err)
            elif sch.get("additionalProperties") is False:
                err.append("%s : champ non permis « %s »" % (chemin, k))
    if isinstance(v, list):
        if "minItems" in sch and len(v) < sch["minItems"]:
            err.append("%s : %d élément(s) au moins" % (chemin, sch["minItems"]))
        if "maxItems" in sch and len(v) > sch["maxItems"]:
            err.append("%s : %d éléments au plus" % (chemin, sch["maxItems"]))
        if "items" in sch:
            for i, x in enumerate(v):
                _valider(x, sch["items"], "%s[%d]" % (chemin, i), err)
        u = sch.get("x-uniques")
        if u:
            vus = set()
            for i, x in enumerate(v):
                if isinstance(x, dict) and isinstance(x.get(u), str):
                    if x[u] in vus:
                        err.append("%s[%d].%s : « %s » en double" % (chemin, i, u, x[u]))
                    vus.add(x[u])


def _chaines(v, chemin):
    if isinstance(v, str):
        yield chemin, v
    elif isinstance(v, dict):
        for k, x in v.items():
            yield "%s (nom de champ)" % chemin, k
            yield from _chaines(x, "%s.%s" % (chemin, k))
    elif isinstance(v, list):
        for i, x in enumerate(v):
            yield from _chaines(x, "%s[%d]" % (chemin, i))


def pieces_ciq():
    """Numéro de pièce -> identifiant Connect IQ, d'après docs/compat-montres.js."""
    out = {}
    try:
        with open(MONTRES_JS, encoding="utf-8") as f:
            for ligne in f:
                ligne = ligne.strip().rstrip(",")
                if ligne.startswith('{"id"'):
                    d = json.loads(ligne)
                    for p in d.get("pieces", []):
                        out.setdefault(p, d["id"])
    except OSError:
        pass
    return out


def verifier(texte, schema=None, pieces=None):
    """Renvoie (rapport, erreurs). rapport est complété (ciq retrouvé d'après la pièce) s'il est valide."""
    schema = schema or charger_schema()
    pieces = pieces_ciq() if pieces is None else pieces
    if isinstance(texte, bytes):
        texte = texte.decode("utf-8")
    taille = len(texte.encode("utf-8"))
    if taille > schema.get("x-tailleMax", 1 << 30):
        return None, ["rapport trop gros : %d octets (%d au plus)" % (taille, schema["x-tailleMax"])]
    try:
        r = json.loads(texte, parse_constant=lambda c: (_ for _ in ()).throw(ValueError(c)))
    except ValueError as e:
        return None, ["JSON illisible : %s" % e]
    err = []
    _valider(r, schema, "rapport", err)
    for chemin, s in _chaines(r, "rapport"):
        for it in schema.get("x-interdit", []):
            if _cherche(it["motif"], s):
                err.append("%s : %s" % (chemin, it["message"]))
    if isinstance(r, dict):
        cles = schema.get("x-auMoinsUn", [])
        if cles and all(r.get(k) is None for k in cles):
            err.append("rapport : il faut au moins %s" % " ou ".join("« %s »" % k for k in cles))
        rep = schema.get("x-repartition", {})
        for i, t in enumerate(r.get("tests") or []):
            if isinstance(t, dict):
                for cote, ids in rep.items():
                    if t.get("id") in ids and r.get(cote) is None:
                        err.append("rapport.tests[%d] : test « %s » sans « %s »" % (i, t.get("id"), cote))
        m = r.get("montre")
        if not err and isinstance(m, dict) and m.get("piece"):
            ciq = pieces.get(m["piece"])
            if ciq and m.get("ciq") and m["ciq"] != ciq:
                err.append("rapport.montre.ciq : « %s » ne correspond pas à la pièce %s (%s)" % (m["ciq"], m["piece"], ciq))
            elif ciq and not m.get("ciq"):
                m["ciq"] = ciq
    return (r if not err else None), err


# ------------------------------------------------------------------ fiches

def slug(s):
    """Même calcul que slug() de docs/essai-verif.js."""
    s = unicodedata.normalize("NFKD", s or "")
    s = "".join(c for c in s if not ("̀" <= c <= "ͯ")).lower()
    s = re.sub(r"[^a-z0-9.]+", "-", s)
    s = re.sub(r"^[-.]+|[-.]+$", "", s)[:40]
    return re.sub(r"[-.]+$", "", s)


def cle_tapis(t):
    modele = slug("%s %s" % (t.get("fabricant") or "", t.get("modele") or "")) or "inconnu"
    return "%s--%s--fw-%s" % (modele, t["id"], slug(t.get("firmware")) or "inconnu")


def cle_montre(m):
    modele = slug(m.get("ciq")) or slug(m.get("saisi")) or slug(m.get("piece")) or "inconnu"
    return "%s--%s--fw-%s" % (modele, m.get("id") or "sans-id", slug(m.get("firmware")) or "inconnu")


def fiches(r, issue, schema=None):
    """Sépare un rapport valide : {"tapis": (clé, identité, essai), "montre": (...)} (côtés présents)."""
    schema = schema or charger_schema()
    rep = schema["x-repartition"]
    cles = {"tapis": cle_tapis(r["tapis"]) if r.get("tapis") else None,
            "montre": cle_montre(r["montre"]) if r.get("montre") else None}
    out = {}
    for cote, autre in (("tapis", "montre"), ("montre", "tapis")):
        if not r.get(cote):
            continue
        essai = {"date": r["date"], "etat": r["etat"], "trotalink": r["trotalink"], "issue": issue,
                 autre: cles[autre], "tests": [t for t in r["tests"] if t["id"] in rep[cote]],
                 "commentaire": r.get("commentaire")}
        out[cote] = (cles[cote], r[cote], essai)
    return out


def ajouter(dossier, cote, cle, identite, essai):
    """Ajoute l'essai à la fiche (créée au besoin) ; un essai de la même issue est remplacé."""
    os.makedirs(dossier, exist_ok=True)
    chemin = os.path.join(dossier, cle + ".json")
    fiche = {"schema": "trotalink-fiche-%s/1" % cote, "cle": cle, cote: identite, "essais": []}
    if os.path.exists(chemin):
        with open(chemin, encoding="utf-8") as f:
            fiche = json.load(f)
        fiche[cote] = identite
    fiche["essais"] = [e for e in fiche["essais"] if e.get("issue") is None or e.get("issue") != essai["issue"]]
    fiche["essais"].append(essai)
    fiche["essais"].sort(key=lambda e: (e["date"], e.get("issue") or 0))
    with open(chemin, "w", encoding="utf-8", newline="\n") as f:
        json.dump(fiche, f, ensure_ascii=False, indent=2)
        f.write("\n")
    return chemin


def libelle(r, cote):
    x = r.get(cote) or {}
    if cote == "tapis":
        s = " ".join(v for v in (x.get("fabricant"), x.get("modele")) if v) or "tapis inconnu"
    else:
        s = x.get("ciq") or x.get("saisi") or x.get("piece") or "montre inconnue"
    return re.sub(r"[\x00-\x1f\x7f`]", " ", s)[:60]


# ------------------------------------------------------------------ issue GitHub

def extraire(corps):
    """Bloc JSON de la section « Rapport » du formulaire d'issue."""
    corps = (corps or "").replace("\r\n", "\n")
    m = re.search(r"^###\s*Rapport[^\n]*\n(.*?)(?=^###\s|\Z)", corps, re.S | re.M)
    sec = m.group(1) if m else corps
    lignes = [l for l in sec.strip().split("\n") if not re.match(r"^\s*```", l)]
    sec = "\n".join(lignes).strip()
    a, b = sec.find("{"), sec.rfind("}")
    return sec[a:b + 1] if a >= 0 and b > a else sec


def cases_cochees(corps):
    """Les deux cases obligatoires du formulaire (CC0, clé de sécurité) sont-elles cochées ?"""
    corps = corps or ""
    ok = lambda mot: re.search(r"^\s*- \[[xX]\][^\n]*" + mot, corps, re.M) is not None
    return ok("CC0") and ok("clé")


def _sortie(nom, valeur):
    p = os.environ.get("GITHUB_OUTPUT")
    valeur = re.sub(r"[\r\n]", " ", str(valeur))
    if p:
        with open(p, "a", encoding="utf-8") as f:
            f.write("%s=%s\n" % (nom, valeur))
    print("%s=%s" % (nom, valeur))


ETIQUETTE_ACCEPTE = "essai-accepte"


def droit_ecriture(rep):
    """Réponse de GET /repos/{o}/{r}/collaborators/{u}/permission : droits d'écriture sur le dépôt ?"""
    if not isinstance(rep, dict):
        return False
    return rep.get("role_name") in ("admin", "maintain", "write") or rep.get("permission") in ("admin", "write")


def _evenement():
    with open(os.environ["GITHUB_EVENT_PATH"], encoding="utf-8") as f:
        ev = json.load(f)
    issue = ev["issue"]
    return int(issue["number"]), issue.get("body") or "", os.environ.get("RUNNER_TEMP") or "."


def _verifier_corps(corps):
    r, err = verifier(extraire(corps))
    if not cases_cochees(corps):
        err.append("les cases « domaine public (CC0 1.0) » et « clé de sécurité accrochée » doivent être cochées")
        r = None
    return r, err


def _refus(tmp, err):
    with open(os.path.join(tmp, "commentaire.md"), "w", encoding="utf-8") as f:
        f.write("Le rapport n'a pas pu être accepté :\n\n")
        f.write("".join("- %s\n" % e.replace("`", "'") for e in err[:50]))
        f.write("\nCorrigez l'issue (bouton « Edit ») : la vérification sera refaite. "
                "La page « Déposer un essai » du site fait la même vérification avant l'envoi.\n")
    _sortie("valide", "false")


def verifier_issue():
    """Ouverture ou modification de l'issue : vérification et commentaire seulement (ni branche, ni PR)."""
    num, corps, tmp = _evenement()
    r, err = _verifier_corps(corps)
    if err:
        _refus(tmp, err)
        return 0
    lignes = ["- %s : `%s` (%d test(s))" % (cote, cle, len(essai["tests"]))
              for cote, (cle, _, essai) in sorted(fiches(r, num).items(), reverse=True)]
    with open(os.path.join(tmp, "commentaire.md"), "w", encoding="utf-8") as f:
        f.write("Rapport valide (docs/essais/schema.json). Fiches qui seront créées ou complétées :\n\n%s\n\n"
                "Un mainteneur va le relire, puis ajouter l'étiquette `%s` : l'action ouvrira alors la pull "
                "request. Toute modification de l'issue retire cette étiquette (nouvelle relecture).\n"
                % ("\n".join(lignes), ETIQUETTE_ACCEPTE))
    _sortie("valide", "true")
    return 0


def accepter():
    """Étiquette « essai-accepte » posée par un mainteneur : nouvelle vérification, puis fiches écrites
    dans docs/essais/ (le workflow crée la branche et la pull request)."""
    num, corps, tmp = _evenement()
    r, err = _verifier_corps(corps)
    if err:
        _refus(tmp, err)
        return 0
    fs = fiches(r, num)
    lignes = []
    for cote, dossier in (("tapis", "tapis"), ("montre", "montres")):
        if cote in fs:
            cle, ident, essai = fs[cote]
            ajouter(os.path.join(ESSAIS, dossier), cote, cle, ident, essai)
            lignes.append("- %s : `docs/essais/%s/%s.json` (%d test(s))" % (cote, dossier, cle, len(essai["tests"])))
    titre = "Essai : %s + %s" % (libelle(r, "tapis") if r.get("tapis") else "sans tapis",
                                 libelle(r, "montre") if r.get("montre") else "sans montre")
    with open(os.path.join(tmp, "pr.md"), "w", encoding="utf-8") as f:
        f.write("Rapport de l'issue #%d (vérifié avec docs/essais/schema.json), placé dans le domaine public "
                "(CC0 1.0) par son auteur.\n\n%s\n\nCloses #%d\n" % (num, "\n".join(lignes), num))
    with open(os.path.join(tmp, "commit.txt"), "w", encoding="utf-8") as f:
        f.write("%s (issue #%d)\n" % (titre, num))
    _sortie("valide", "true")
    _sortie("titre", titre)
    _sortie("branche", "essai/%d" % num)
    return 0


# ------------------------------------------------------------------ exemples

def _simuler(d, corps, fonction, attendu, verif_fiches):
    """Lance fonction() sur un faux événement d'issue ; fiches écrites dans d/essais au lieu de docs/essais."""
    global ESSAIS
    ev, out = os.path.join(d, "event.json"), os.path.join(d, "out.txt")
    os.makedirs(os.path.join(d, "essais"), exist_ok=True)
    with open(ev, "w", encoding="utf-8") as f:
        json.dump({"issue": {"number": 42, "body": corps}}, f)
    if os.path.exists(out):
        os.remove(out)
    ancien, env = ESSAIS, dict(os.environ)
    try:
        ESSAIS = os.path.join(d, "essais")
        os.environ.update(GITHUB_EVENT_PATH=ev, GITHUB_OUTPUT=out, RUNNER_TEMP=d)
        import contextlib, io
        with contextlib.redirect_stdout(io.StringIO()):
            fonction()
    finally:
        ESSAIS = ancien
        os.environ.clear()
        os.environ.update(env)
    with open(out, encoding="utf-8") as f:
        ok = attendu in f.read()
    return ok and (verif_fiches is None or verif_fiches(d))


def tester():
    """Vérifie les exemples de docs/essais/exemples/ (les mêmes que le test de la page)."""
    ex = os.path.join(ESSAIS, "exemples")
    with open(os.path.join(ex, "index.json"), encoding="utf-8") as f:
        idx = json.load(f)
    schema, pieces, echecs = charger_schema(), pieces_ciq(), 0
    rep = schema["x-repartition"]
    enum = schema["properties"]["tests"]["items"]["properties"]["id"]["enum"]
    if sorted(rep["tapis"] + rep["montre"]) != sorted(enum):
        print("ÉCHEC schéma : x-repartition et la liste des ids de test diffèrent")
        echecs += 1
    for e in idx["exemples"]:
        with open(os.path.join(ex, e["fichier"]), "rb") as f:
            r, err = verifier(f.read(), schema, pieces)
        bon = (r is not None) == e["valide"]
        if bon and not e["valide"] and e.get("erreur"):
            bon = any(e["erreur"] in x for x in err)
        if bon and e["valide"]:
            fs = fiches(r, 1, schema)
            cles = {k: v[0] for k, v in fs.items()}
            bon = cles == e.get("cles", cles)
            if not bon:
                err = ["clés %s, attendu %s" % (cles, e.get("cles"))]
        print("%s %s%s" % ("ok   " if bon else "ÉCHEC", e["fichier"], "" if bon else " : " + "; ".join(err)))
        echecs += not bon
    # Fusion : un même essai (même issue) remplace, un autre s'ajoute.
    with tempfile.TemporaryDirectory() as d:
        with open(os.path.join(ex, idx["exemples"][0]["fichier"]), "rb") as f:
            r, _ = verifier(f.read(), schema, pieces)
        cle, ident, essai = fiches(r, 7, schema)["tapis"]
        ajouter(d, "tapis", cle, ident, essai)
        ajouter(d, "tapis", cle, ident, essai)
        essai2 = dict(essai, issue=8)
        p = ajouter(d, "tapis", cle, ident, essai2)
        with open(p, encoding="utf-8") as f:
            n = len(json.load(f)["essais"])
        print("%s fusion des fiches (%d essais, 2 attendus)" % ("ok   " if n == 2 else "ÉCHEC", n))
        echecs += n != 2
    # Extraction depuis le corps d'une issue (formulaire rendu par GitHub).
    corps = ("### Rapport\n\n```json\n{\"a\": 1}\n```\n\n### Licence\n\n- [X] Je place ce rapport dans le "
             "domaine public (CC0 1.0)\n\n### Sécurité\n\n- [X] La clé de sécurité était accrochée pendant les essais\n")
    bon = extraire(corps) == '{"a": 1}' and cases_cochees(corps) and not cases_cochees(corps.replace("[X] Je", "[ ] Je"))
    print("%s extraction du corps de l'issue" % ("ok   " if bon else "ÉCHEC"))
    echecs += not bon
    # Droits de la personne qui pose l'étiquette « essai-accepte » (réponse de l'API GitHub).
    cas = [({"permission": "admin", "role_name": "admin"}, True), ({"permission": "write", "role_name": "maintain"}, True),
           ({"permission": "write", "role_name": "write"}, True), ({"permission": "read", "role_name": "triage"}, False),
           ({"permission": "read", "role_name": "read"}, False), ({"permission": "none"}, False), ({"message": "Not Found"}, False),
           (None, False)]
    bon = all(droit_ecriture(rep) == att for rep, att in cas)
    print("%s droits d'écriture (admin, maintain, write acceptés ; triage, read, none refusés)" % ("ok   " if bon else "ÉCHEC"))
    echecs += not bon
    # Parcours de l'action, sur un faux événement : vérification seule, puis acceptation.
    with tempfile.TemporaryDirectory() as d:
        with open(os.path.join(ex, idx["exemples"][0]["fichier"]), encoding="utf-8") as f:
            rap = f.read()
        corps = ("### Rapport\n\n```json\n%s\n```\n\n### Licence\n\n- [X] Je place ce rapport dans le domaine public "
                 "(CC0 1.0)\n\n### Sécurité\n\n- [X] La clé de sécurité était accrochée pendant les essais.\n" % rap)
        bon = _simuler(d, corps, verifier_issue, "valide=true", lambda d: not os.listdir(os.path.join(d, "essais")))
        bon &= _simuler(d, corps.replace("[X] Je place", "[ ] Je place"), verifier_issue, "valide=false", None)
        bon &= _simuler(d, corps.replace("allure un peu lente", "AA:BB:CC:DD:EE:FF"), accepter, "valide=false",
                        lambda d: not os.listdir(os.path.join(d, "essais")))
        bon &= _simuler(d, corps, accepter, "valide=true", lambda d: sorted(os.listdir(os.path.join(d, "essais"))) == ["montres", "tapis"])
        print("%s action simulée (vérification seule sans fiche ; acceptation : refus puis fiches)" % ("ok   " if bon else "ÉCHEC"))
        echecs += not bon
    print("%d échec(s)" % echecs)
    return 1 if echecs else 0


def main(argv):
    if len(argv) >= 2 and argv[1] == "verifier":
        code = 0
        for p in argv[2:]:
            with open(p, "rb") as f:
                r, err = verifier(f.read())
            print("%s : %s" % (p, "valide" if r else "NON VALIDE"))
            for e in err:
                print("  - " + e)
            code |= 0 if r else 1
        return code
    if len(argv) == 2 and argv[1] == "tester":
        return tester()
    if len(argv) == 2 and argv[1] == "verifier-issue":
        return verifier_issue()
    if len(argv) == 2 and argv[1] == "accepter":
        return accepter()
    if len(argv) == 3 and argv[1] == "droits":
        try:
            with open(argv[2], encoding="utf-8") as f:
                rep = json.load(f)
        except (OSError, ValueError):
            rep = None
        ok = droit_ecriture(rep)
        print("droits d'écriture : %s" % ("oui" if ok else "non"))
        return 0 if ok else 1
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
