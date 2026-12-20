# SPDX-License-Identifier: AGPL-3.0-or-later
"""Traductions : page du boîtier et site. Le français est la seule source.

  python tools/langues.py site        fabrique docs/en, docs/nl, docs/de, les liens de langue et sitemap.xml
                                       et la rubrique « Apprendre » (tools/articles.py, sources dans articles/)
  python tools/langues.py page        fabrique relay/src/web/gen/index_<langue>.html.gz (fait aussi à la compilation)
  python tools/langues.py verifier    textes manquants ou périmés, nombres, balises, libellés de la page ; code 1 si défaut
  python tools/langues.py manquants en page|site   liste JSON des textes à traduire

Dictionnaires : traductions/<langue>/page.json, messages.json, site.json : {"texte français": "traduction"}.
Un texte français modifié n'a plus de traduction : il reste en français et « verifier » le signale.
« messages » : textes envoyés par les cartes (affichés par la page) ; {1}, {2}… = partie variable.
traductions/ignorer.json : « ignorer », textes à garder tels quels ; « mots », mots courts du JavaScript à traduire. Dans le JavaScript, /*x*/ devant un
texte interdit de le traduire (mot comparé ou envoyé au boîtier).
"""
import gzip
import html
import json
import os
import re
import sys
from collections import Counter

import articles

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LANGS = ["en", "nl", "de"]
NOMS = {"fr": "Français", "en": "English", "nl": "Nederlands", "de": "Deutsch"}
LOCALES = {"fr": "fr_FR", "en": "en_GB", "nl": "nl_NL", "de": "de_DE"}
SITE = "https://trotalink.com/"
# Pages du site par langue : nom du fichier. Une page absente renvoie vers l'anglais.
PAGES = {
    "index.html": {"en": "index.html", "nl": "index.html", "de": "index.html"},
    "guide.html": {"en": "guide.html", "nl": "gids.html", "de": "anleitung.html"},
    "manuel.html": {"en": "manual.html", "nl": "handleiding.html", "de": "handbuch.html"},
    "compatibilite.html": {"en": "compatibility.html", "nl": "compatibiliteit.html", "de": "kompatibilitaet.html"},
    "telechargement.html": {"en": "download.html", "nl": "download.html", "de": "download.html"},
    "deposer.html": {"en": "submit.html"},
    "a-propos.html": {"en": "about.html", "nl": "over.html", "de": "ueber.html"},
}
SCRIPTS = {"compat-data.js": LANGS}   # scripts du site traduits avec les pages
NOINDEX = {"deposer.html"}

INLINE = {"a", "strong", "b", "em", "i", "code", "span", "br", "small", "kbd", "sub", "sup"}
LETTRE = re.compile(r"[^\W\d_]")
TAG = re.compile(r"<!--.*?-->|<[^>]+>", re.S)
ATTR = re.compile(r'(\s(?:alt|title|aria-label|placeholder)=")([^"]*)(")')


def lire(p):
    with open(os.path.join(ROOT, p), encoding="utf-8", newline="") as f:
        return f.read().replace("\r\n", "\n")


def ecrire(p, t):
    q = os.path.join(ROOT, p)
    os.makedirs(os.path.dirname(q), exist_ok=True)
    data = t if isinstance(t, bytes) else t.encode("utf-8")
    if os.path.exists(q):
        with open(q, "rb") as f:
            if f.read() == data:
                return
    with open(q, "wb") as f:
        f.write(data)


def dico(lang, nom):
    p = os.path.join(ROOT, "traductions", lang, nom + ".json")
    if not os.path.exists(p):
        return {}
    with open(p, encoding="utf-8") as f:
        return json.load(f)


def ignorer():
    with open(os.path.join(ROOT, "traductions", "ignorer.json"), encoding="utf-8") as f:
        d = json.load(f)
    MOTS.update(d["mots"])
    return set(d["ignorer"])


MOTS = set()   # textes courts du JavaScript à traduire quand même (traductions/ignorer.json, « mots »)


def programme(v):
    """Texte du JavaScript qui n'est pas affiché : identifiant, adresse, classe, morceau de balise."""
    if v in MOTS:
        return False
    nu = re.sub(r'<[^>]*>|<[^>]*$|^[^<>]*">|^[^<>]*"><|\s[a-z-]+="$|^"[^<>]*$', " ", v)
    if not LETTRE.search(nu):
        return True
    return bool(re.fullmatch(r"[a-z0-9_#./\[?&-][!-~]*", v))


def norme(s):
    return re.sub(r"\s+", " ", s).strip()


def nom_balise(t):
    m = re.match(r"</?\s*([a-zA-Z0-9]+)", t)
    return m.group(1).lower() if m else ""


# ---------------------------------------------------------------- HTML

def a_traduire(unite):
    """Du texte hors des balises et hors de <code> ?"""
    s = re.sub(r"<code[^>]*>.*?</code>", " ", unite, flags=re.S)
    return bool(LETTRE.search(html.unescape(TAG.sub(" ", s))))


def elements(u):
    """Découpe « <a>x</a> → <b>y</b> » en morceaux [(avant, contenu ou None, après)] s'il n'y a pas de lettre entre
    les éléments ; None sinon."""
    out, pos, prof, deb = [], 0, 0, 0
    hors = ""
    for m in TAG.finditer(u):
        t = m.group(0)
        if t.startswith("<!--") or nom_balise(t) == "br":
            return None
        if t.startswith("</"):
            prof -= 1
            if prof == 0:
                out.append((u[pos:deb], u[deb:m.start()]))
                pos = m.start()
        else:
            if prof == 0:
                hors += TAG.sub("", u[pos:m.start()])
                deb = m.end()
            prof += 1
        if prof < 0:
            return None
    if prof or not out:
        return None
    hors += TAG.sub("", u[pos:])
    if LETTRE.search(html.unescape(hors)):
        return None
    return out, u[pos:]


def unite(u, f):
    """Traduit une unité (texte et balises en ligne) ; garde les blancs autour."""
    if not a_traduire(u):
        return u
    # Balise ouverte avant l'unité (« <a><img>texte</a> ») : sa fermeture reste dehors.
    prof, t = 0, None
    for t in TAG.finditer(u):
        if not t.group(0).startswith("<!--") and nom_balise(t.group(0)) != "br":
            prof += -1 if t.group(0).startswith("</") else 1
    if prof < 0 and t and t.group(0).startswith("</") and not u[t.end():].strip():
        return unite(u[:t.start()], f) + u[t.start():]
    e = elements(u)
    if e:
        morceaux, fin = e
        return "".join(av + unite(c, f) for av, c in morceaux) + fin
    deb = re.match(r"\s*", u).group(0)
    fin = re.search(r"\s*$", u).group(0)
    coeur = u[len(deb):len(u) - len(fin)]
    return deb + f(norme(coeur), coeur) + fin


def attributs(t, f):
    if t.startswith("<!--"):
        return t
    t = ATTR.sub(lambda m: m.group(1) + (f(m.group(2), m.group(2)) if LETTRE.search(m.group(2)) else m.group(2))
                 + m.group(3), t)
    if re.match(r"<meta\b", t) and re.search(r'(name|property)="(description|og:title|og:description|og:image:alt)"', t):
        t = re.sub(r'(content=")([^"]*)(")', lambda m: m.group(1) + f(m.group(2), m.group(2)) + m.group(3), t)
    return t


def traduire_html(src, f, fjs):
    """f(clé, original) pour le HTML, fjs(clé) pour les textes du JavaScript."""
    out, run, pos = [], "", 0
    it = re.compile(r"<script\b[^>]*>.*?</script>|<style\b.*?</style>|<pre\b.*?</pre>|<!--.*?-->|<[^>]+>", re.S)

    def vider():
        nonlocal run
        if run:
            # Titres portés par des balises en ligne, seulement si elles ne font pas partie d'une phrase.
            out.append(re.sub(r"<[^>]+>", lambda m: attributs(m.group(0), f), unite(run, f)))
            run = ""
    for m in it.finditer(src):
        run += src[pos:m.start()]
        pos = m.end()
        t = m.group(0)
        if nom_balise(t) in INLINE:
            run += t
            continue
        vider()
        if t.startswith("<script") and "ld+json" not in t[:60]:
            k = t.index(">") + 1
            t = t[:k] + traduire_js(t[k:-9], fjs) + t[-9:]
        elif not t.startswith(("<script", "<style", "<pre", "<!--")):
            t = attributs(t, f)
        out.append(t)
    run += src[pos:]
    vider()
    return "".join(out)


# ---------------------------------------------------------------- JavaScript

def litteraux(js):
    """Textes '…' et "…" : (début, fin, valeur, protégé). Saute commentaires, expressions rationnelles et `…`."""
    i, n, prec, garde = 0, len(js), "", False
    while i < n:
        c = js[i]
        if js.startswith("//", i):
            j = js.find("\n", i)
            i = n if j < 0 else j
        elif js.startswith("/*", i):
            j = js.index("*/", i) + 2
            garde = js[i:j] == "/*x*/"
            i = j
        elif c in "'\"":
            j = i + 1
            while js[j] != c:
                j += 2 if js[j] == "\\" else 1
            brut = js[i + 1:j]
            yield i, j + 1, decode(brut), garde
            garde, prec, i = False, "'", j + 1
        elif c == "`":
            i = js.index("`", i + 1) + 1
            prec = "`"
        elif c == "/" and (prec in "(,=:[!&|?{};+\n" or re.search(r"\breturn\s*$", js[max(0, i - 12):i])):
            j, classe = i + 1, False
            while js[j] != "/" or classe:
                if js[j] == "\\":
                    j += 1
                elif js[j] == "[":
                    classe = True
                elif js[j] == "]":
                    classe = False
                j += 1
            i, prec = j + 1, "/"
        else:
            if not c.isspace():
                prec, garde = c, False
            i += 1


def decode(s):
    def r(m):
        c = m.group(1)
        if c[0] in "ux":
            return chr(int(c[1:], 16))
        return {"n": "\n", "t": "\t", "r": "\r", "0": "\0"}.get(c, c)
    return re.sub(r"\\(u[0-9a-fA-F]{4}|x[0-9a-fA-F]{2}|.)", r, s, flags=re.S)


def encode(s, q="'"):
    return q + s.replace("\\", "\\\\").replace("\n", "\\n").replace("\0", "\\0").replace(q, "\\" + q) + q


def traduire_js(js, f):
    out, pos = [], 0
    for a, b, v, garde in litteraux(js):
        t = None if garde or not LETTRE.search(v) or programme(v) else f(v)
        if t in (None, v) and v.endswith(" : ") and not garde:   # espace française devant les deux-points
            t = v[:-3] + ": "
        if t is not None and t != v:
            out.append(js[pos:a] + encode(t, js[a]))
            pos = b
    return "".join(out) + js[pos:]


# ---------------------------------------------------------------- fabrication

PAGE = "relay/src/web/index.html"


class Jeu:
    """Dictionnaire d'une langue : traduit, et note ce qui manque ou ne sert plus."""

    def __init__(self, d, ign):
        self.d, self.ign, self.manque, self.vus = d, ign, [], set()

    def __call__(self, cle, original=None):
        if cle in self.ign:
            return cle if original is None else original
        self.vus.add(cle)
        if cle in self.d:
            return self.d[cle]
        if cle not in self.manque:
            self.manque.append(cle)
        return cle if original is None else original


def guillemets(t, lang):
    """« texte » : guillemets de la langue, collés au mot, même coupés en morceaux de JavaScript."""
    o, f = {"en": "“”", "nl": "‘’", "de": "„“"}[lang]
    t = re.sub("«[ \u00a0\u202f]?", o, t)
    return re.sub("[ \u00a0\u202f]?»(?:[ \u00a0\u202f](?=[?!:;]))?", f, t)


def page(lang, jeu=None):
    src = lire(PAGE)
    assert "/*MSG*/{}" in src
    msg = json.dumps(dico(lang, "messages"), ensure_ascii=False, separators=(",", ":")).replace("</", "<\\/")
    if lang == "fr":   # seulement les accents des états et messages les plus affichés
        return src.replace("/*MSG*/{}", msg, 1)
    jeu = jeu or Jeu(dico(lang, "page"), ignorer())
    t = traduire_html(src, jeu, jeu)
    t = t.replace('<html lang="fr">', '<html lang="%s">' % lang, 1)
    # Guillemets d'abord : les clés de MSG doivent rester le texte exact envoyé par les cartes.
    return guillemets(t, lang).replace("/*MSG*/{}", msg, 1)


def faire_page():
    for lang in ["fr"] + LANGS:
        ecrire("relay/src/web/gen/index_%s.html.gz" % lang, gzip.compress(page(lang).encode("utf-8"), 9, mtime=0))


def url(p, lang):
    nom = p if lang == "fr" else PAGES[p][lang]
    return SITE + ("" if lang == "fr" else lang + "/") + ("" if nom == "index.html" else nom)


def langues_de(p):
    return ["fr"] + [g for g in LANGS if g in PAGES[p]]


def rel(p, lang, de):
    """Lien de la page de langue « de » vers la page p en langue « lang »."""
    nom = p if lang == "fr" else PAGES[p][lang]
    nom = "./" if nom == "index.html" else nom
    if lang == de:
        return nom
    base = "" if de == "fr" else "../"
    return (base + ("" if lang == "fr" else lang + "/") + ("" if nom == "./" else nom)) or "./"


def entete(p):
    return "".join('<link rel="alternate" hreflang="%s" href="%s">\n' % (g, url(p, g)) for g in langues_de(p)) \
        + '<link rel="alternate" hreflang="x-default" href="%s">\n' % url(p, "en")


def choix(p, lang):
    s = '<span class="langs" role="group" aria-label="Language">'
    for g in langues_de(p):
        s += '<a href="%s" hreflang="%s" lang="%s" title="%s"%s>%s</a>' % (
            rel(p, g, lang), g, g, NOMS[g], ' aria-current="true"' if g == lang else "", g.upper())
    return s + "</span>"


def bloc(t, nom, contenu):
    r = re.compile(r"<!--%s-->.*?<!--/%s-->" % (nom, nom), re.S)
    assert len(r.findall(t)) == 1, nom
    return r.sub(lambda m: "<!--%s-->%s<!--/%s-->" % (nom, contenu, nom), t)


def avec_langues(t, p, lang):
    t = bloc(t, "hreflang", "\n" + entete(p))
    return bloc(t, "langues", choix(p, lang))


def liens(t, lang):
    def r(m):
        a, u, q = m.group(1), m.group(2), m.group(3)
        if re.match(r"[a-z]+:|//|#|data:", u) or u == "" or "'" in u:   # « ' » : adresse assemblée en JavaScript
            return m.group(0)
        base, sep, anc = re.match(r"([^#?]*)([#?]?)(.*)", u).groups()
        if base in ("./", "index.html"):
            return a + rel("index.html", lang, lang) + sep + anc + q
        if base.startswith("apprendre/"):
            return a + articles.lien_depuis_site(base, lang) + sep + anc + q
        if base in PAGES:
            g = lang if lang in PAGES[base] else "en"
            return a + rel(base, g, lang) + sep + anc + q
        if base in SCRIPTS and lang in SCRIPTS[base]:
            return m.group(0)
        return a + "../" + u + q
    return re.sub(r'((?:href|src)=")([^"]*)(")', r, t)


def ld(t, jeu, p, lang):
    def obj(o):
        if isinstance(o, list):
            return [obj(x) for x in o]
        if not isinstance(o, dict):
            return o
        return {k: (jeu(v) if k in ("name", "description") and o.get("@type") != "Person" and v != "Trotalink"
                    else lang if k == "inLanguage"
                    else adresse(v) if k in ("url", "item", "@id") and isinstance(v, str) else obj(v))
                for k, v in o.items()}

    def adresse(v):
        for q in PAGES:
            if v == url(q, "fr") and lang in PAGES[q]:
                return url(q, lang)
        return v

    def r(m):
        return m.group(1) + json.dumps(obj(json.loads(m.group(2))), ensure_ascii=False) + m.group(3)
    return re.sub(r'(<script type="application/ld\+json">)(.*?)(</script>)', r, t, flags=re.S)


def page_site(p, lang, jeu):
    src = lire("docs/" + p)
    t = bloc(bloc(src, "hreflang", ""), "langues", "")
    t = traduire_html(t, jeu, jeu)
    t = ld(t, jeu, p, lang)
    t = t.replace('<html lang="fr">', '<html lang="%s">' % lang, 1)
    t = t.replace('content="fr_FR"', 'content="%s"' % LOCALES[lang], 1)
    t = re.sub(r'(<link rel="canonical" href="|<meta property="og:url" content=")[^"]*',
               lambda m: m.group(1) + url(p, lang), t)
    t = t.replace("img/partage.png", "img/partage-%s.png" % lang)   # tools/partage.ps1
    t = liens(t, lang).replace("agpl-3.0.fr.html", "agpl-3.0.html" if lang == "en" else "agpl-3.0.%s.html" % lang)
    t = guillemets(t.replace("/deed.fr", "/deed." + lang), lang)
    t = avec_langues(t, p, lang)
    return t.replace("<!DOCTYPE html>\n", "<!DOCTYPE html>\n<!-- Fabriqué par tools/langues.py : modifier docs/%s et "
                     "traductions/%s/site.json -->\n" % (p, lang), 1)


def script_site(s, lang, jeu):
    t = guillemets(traduire_js(lire("docs/" + s), jeu), lang)
    return "// Fabriqué par tools/langues.py : modifier docs/%s et traductions/%s/site.json\n" % (s, lang) + t


def adresse_article(p, lang, absolu):
    """Lien d'une page de la rubrique (docs/apprendre/, docs/<langue>/…/) vers une page du site ; à défaut, en anglais."""
    if lang != "fr" and lang not in PAGES[p]:
        return url(p, "en") if absolu else "../" + rel(p, "en", lang)
    return url(p, lang) if absolu else "../" + ("" if p == "index.html" else rel(p, lang, lang))


ERREURS = []   # défauts de la rubrique « Apprendre », relevés par faire_site


def faire_site(ecrit=True):
    out, jeux = {}, {}
    for p in PAGES:
        out["docs/" + p] = avec_langues(lire("docs/" + p), p, "fr")
    for g in LANGS:
        jeu = jeux[g] = Jeu(dico(g, "site"), ignorer())
        for p in PAGES:
            if g in PAGES[p]:
                out["docs/%s/%s" % (g, PAGES[p][g])] = page_site(p, g, jeu)
        for s, gs in SCRIPTS.items():
            if g in gs:
                out["docs/%s/%s" % (g, s)] = script_site(s, g, jeu)
    date = re.search(r"<lastmod>(.*?)</lastmod>", lire("docs/sitemap.xml")).group(1)
    x = ['<?xml version="1.0" encoding="UTF-8"?>',
         '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9" xmlns:xhtml="http://www.w3.org/1999/xhtml">']
    for p in PAGES:
        if p in NOINDEX:
            continue
        alt = "".join('<xhtml:link rel="alternate" hreflang="%s" href="%s"/>' % (g, url(p, g)) for g in langues_de(p))
        alt += '<xhtml:link rel="alternate" hreflang="x-default" href="%s"/>' % url(p, "en")
        for g in langues_de(p):
            x.append("  <url><loc>%s</loc><lastmod>%s</lastmod>%s</url>" % (url(p, g), date, alt))
    plan, ERREURS[:] = articles.fabriquer(out, adresse_article, NOMS)
    for u, d, alts in plan:
        x.append("  <url><loc>%s</loc><lastmod>%s</lastmod>%s</url>" % (
            u, d, "".join('<xhtml:link rel="alternate" hreflang="%s" href="%s"/>' % y for y in alts)))
    out["docs/sitemap.xml"] = "\n".join(x + ["</urlset>", ""])
    if ecrit:
        for p, t in out.items():
            ecrire(p, t)
    return out, jeux


# ---------------------------------------------------------------- vérification

def nombres(s):
    s = html.unescape(TAG.sub(" ", s))
    s = re.sub(r"(?<=\d)[.,](?=\d)", ".", s)
    return Counter(re.findall(r"\d+(?:\.\d+)*", s))


def balises(s):
    return Counter(re.sub(r"\s(title|alt|aria-label|placeholder)=\"[^\"]*\"", "", t) for t in TAG.findall(s))


def ui(s):
    return [html.unescape(x) for x in re.findall(r'<span class="ui">(.*?)</span>', s)]


def controler(lang, nom, d, page_d, err):
    for k, v in d.items():
        ou = "%s/%s : « %s »" % (lang, nom, k[:90])
        if not v.strip():
            err.append(ou + " : traduction vide")
        if nombres(k) != nombres(v):
            err.append(ou + " : nombres différents : " + v[:120])
        if nom != "messages" and balises(k) != balises(v):
            err.append(ou + " : balises différentes : " + v[:160])
        if sorted(re.findall(r"\{\d\}", k)) != sorted(re.findall(r"\{\d\}", v)):
            err.append(ou + " : {n} différents")
        if re.findall(r"<code>(.*?)</code>", k) and Counter(re.findall(r"<code>(.*?)</code>", k)) != Counter(
                re.findall(r"<code>(.*?)</code>", v)):
            err.append(ou + " : <code> différent")
        # L'espace française autour de « » et avant ? ! : ; disparaît dans les autres langues.
        if (k[:1] == " ") != (v[:1] == " ") and k.strip()[0] not in "»?!:;" and v[0] not in ",.:;?!" \
                or (k[-1:] == " ") != (v[-1:] == " ") and not k.rstrip().endswith("«"):
            err.append(ou + " : espace de début ou de fin")
        for x in ui(k):
            if x in page_d and page_d[x] not in ui(v):
                err.append(ou + " : libellé de la page « %s » attendu : « %s »" % (x, page_d[x]))


def sources_c():
    """Textes du code des deux cartes, formats « %… » retirés aux mêmes endroits que les {n} des messages."""
    t = []
    for d in ("src", "relay/src", "components"):
        for rac, _, noms in os.walk(os.path.join(ROOT, d)):
            for n in noms:
                if n.endswith(".c"):
                    with open(os.path.join(rac, n), encoding="utf-8") as f:
                        t += [v.replace("%%", "%") for _, _, v, _ in re_c(f.read())]
    return "\n".join(t)


def re_c(src):
    for m in re.finditer(r'//[^\n]*|/\*.*?\*/|\'(?:\\.|[^\'\\])+\'|"((?:\\.|[^"\\])*)"', src, re.S):
        if m.group(1):
            yield 0, 0, decode(m.group(1)), False


def verifier():
    err = []
    c_src = sources_c()
    ign = ignorer()
    out, jeux = faire_site(False)
    err += ["articles : " + e for e in ERREURS]
    for g in LANGS:
        pd = dico(g, "page")
        jp = Jeu(pd, ign)
        if json.dumps(dico(g, "messages"), ensure_ascii=False, separators=(",", ":")).replace("</", "<\\/") not in page(g, jp):
            err.append("%s/messages : textes des cartes modifiés dans la page" % g)
        err += [q + " : lien assemblé en JavaScript modifié" for q, t in out.items()
                if q.startswith("docs/%s/" % g) and re.search(r"""(href|src)="\.\./'""", t)]
        for nom, j in (("page", jp), ("site", jeux[g])):
            err += ["%s/%s : pas traduit : « %s »" % (g, nom, k[:110]) for k in j.manque]
            err += ["%s/%s : ne sert plus : « %s »" % (g, nom, k[:110]) for k in j.d if k not in j.vus]
            controler(g, nom, j.d, pd, err)
        controler(g, "messages", dico(g, "messages"), pd, err)
        for k in dico(g, "messages"):
            for m in re.split(r"\{\d\}", k):
                if m.strip(" :()") and m not in c_src:
                    err.append("%s/messages : plus dans les cartes : « %s »" % (g, k))
                    break
        if set(dico(g, "messages")) != set(dico("en", "messages")):
            err.append("%s/messages : pas les mêmes textes que l'anglais" % g)
    err += ["fr/messages : inconnu en anglais : « %s »" % k for k in dico("fr", "messages") if k not in dico("en", "messages")]
    for p, t in out.items():
        q = os.path.join(ROOT, p)
        if not os.path.exists(q) or lire(p) != t:
            err.append(p + " : pas à jour (python tools/langues.py site)")
    for e in err:
        print(e)
    print("%d défaut(s)" % len(err))
    return 1 if err else 0


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    a = sys.argv[1:] or [""]
    if a[0] == "site":
        faire_site()
    elif a[0] == "page":
        faire_page()
    elif a[0] == "verifier":
        return verifier()
    elif a[0] == "manquants" and len(a) == 3:
        if a[2] == "page":
            j = Jeu(dico(a[1], "page"), ignorer())
            page(a[1], j)
        else:
            j = faire_site(False)[1][a[1]]
        print(json.dumps(j.manque, ensure_ascii=False, indent=0))
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
