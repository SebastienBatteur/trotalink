# SPDX-License-Identifier: AGPL-3.0-or-later
"""Rubrique « Apprendre » du site : articles et lexique, en français, anglais, néerlandais et allemand.

Sources : articles/<langue>/<clé>.md (même nom de fichier dans toutes les langues) et articles/figures/<nom>.svg
(textes {français|anglais|néerlandais|allemand}).
Appelé par tools/langues.py (« site » et « verifier ») ; ce fichier ne s'utilise pas seul.

Pages fabriquées : docs/apprendre/, docs/en/learn/, docs/nl/leren/ et docs/de/ratgeber/ (une page .html et sa copie .md par article, un index, un lexique),
docs/llms.txt, docs/llms-full.txt et leurs versions traduites dans docs/<langue>/.

En-tête d'un article, entre deux lignes « --- » : slug, theme, titre, titre_seo, desc, clair, publie, maj, voir.
Markdown reconnu : ## et ###, paragraphes, listes « - » et « 1. », tableaux, **gras**, `code`, [texte](lien),
> [!info|warn|danger] encadré, ![légende](figure), {{allures}} (tableau calculé).
Liens : art:<clé>, lex:<terme>, site:<page.html#ancre>, https://…
Lexique : « ### clé | Terme » puis la définition ; les termes sont triés ici.
"""
import html
import json
import os
import re
import unicodedata

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SITE = "https://trotalink.com/"
LANGS = ["fr", "en", "nl", "de"]
DOSSIER = {"fr": "apprendre/", "en": "en/learn/", "nl": "nl/leren/", "de": "de/ratgeber/"}
LOCALES = {"fr": "fr_FR", "en": "en_GB", "nl": "nl_NL", "de": "de_DE"}
FAQ = ("questions-frequentes", "frequently-asked-questions", "veelgestelde-vragen", "haufige-fragen")

# Articles dans l'ordre d'affichage, par thème.
THEMES = [
    ("mesurer", ["distance", "etalonner", "footpod", "choisir", "allure"]),
    ("connecter", ["detecter", "bluetooth", "commander", "coupure"]),
    ("courir", ["cardio", "fractionne", "inclinaison"]),
    ("electricite", ["consommation", "disjoncte"]),
]
ARTICLES = [a for _, l in THEMES for a in l]

T = {
    "fr": {
        "fil": "Fil d'Ariane", "nav": "Apprendre", "accueil": "Accueil", "clair": "En clair", "sommaire": "Sommaire", "par": "Par",
        "publie": "Publié le", "maj": "mis à jour le", "voir": "À lire aussi", "lexique": "Lexique",
        "sources": "Sources", "md": "Version texte (Markdown)",
        "mois": "janvier février mars avril mai juin juillet août septembre octobre novembre décembre".split(),
        "index_titre": "Tapis de course et montre connectée : apprendre",
        "index_seo": "Tapis de course et montre Garmin : articles et lexique | Trotalink",
        "index_desc": "Distance fausse, étalonnage, capteur de foulée, Bluetooth FTMS, fractionné, inclinaison, "
                      "électricité : des articles simples et sourcés sur le tapis de course.",
        "index_lead": "Des réponses simples aux questions que l'on se pose en courant sur un tapis avec une montre. "
                      "Quand un chiffre vient de nos propres essais, c'est écrit ; sinon, la source est citée.",
        "themes": {"mesurer": ("Mesurer : distance et allure", "Pourquoi la montre et le tapis ne sont pas d'accord, et quoi faire."),
                   "connecter": ("Connecter : montre, capteurs, tapis", "Qui parle à qui, et comment savoir si votre tapis obéit à une application."),
                   "courir": ("Courir : cardio, fractionné, relief", "Se servir du tapis pour des séances plus précises."),
                   "electricite": ("Électricité : consommation et pannes", "Ce que le tapis consomme, et pourquoi il fait parfois sauter le courant.")},
        "lex_titre": "Lexique du tapis de course et de la montre connectée",
        "lex_carte": "{n} termes expliqués en une ou deux phrases, de l'allure à l'UUID.",
        "auteur_titre": "Du même auteur",
        "auteur": [("https://sbg-energy.com/", "SBG Energy", "autoconsommation, batteries et réseau électrique en Wallonie, avec un simulateur gratuit."),
                   ("https://ampliplan.org/", "Ampliplan", "schéma unifilaire et contrôle RGIE gratuits, et des articles pour comprendre l'électricité de la maison.")],
        "trota_titre": "Trotalink, en deux mots",
        "trota": "Un projet libre, à monter soi-même (logiciel gratuit, matériel à acheter), qui donne à une montre Garmin la vitesse du tapis et fait suivre au tapis "
                 "l'entraînement de la montre. Essayé sur un Domyos T900D et une Epix Pro.",
        "trota_lien": ("site:guide.html", "Voir le guide de démarrage"),
        "sans_lexique": "Un terme vous échappe ?",
        "allures": ["km/h", "Allure (min/km)", "mph", "5 km", "10 km", "Semi (21,1 km)"],
        "llms": ["> Articles et lexique sur le tapis de course connecté et les montres de sport : distance et allure, "
                 "étalonnage, capteur de foulée, Bluetooth FTMS, cardio, fractionné, inclinaison, électricité.",
                 "Trotalink est un logiciel libre et gratuit (AGPL-3.0) pour deux cartes ESP32-C3 : il présente la vitesse du tapis à une "
                 "montre Garmin comme un capteur de foulée Bluetooth, et fait suivre au tapis l'entraînement de la montre. Essayé sur un tapis "
                 "Domyos T900D et une montre Garmin Epix Pro (Gen 2) 47 mm. Ce n'est pas un appareil médical.",
                 "Chaque article existe en Markdown : remplacer `.html` par `.md`. Le texte complet est dans "],
        "llms_site": "Le boîtier Trotalink", "llms_autre": "Version anglaise",
        "pages": [("guide.html", "Guide de démarrage"), ("manuel.html", "Manuel"), ("compatibilite.html", "Compatibilité des tapis et des montres"),
                  ("telechargement.html", "Téléchargement"), ("a-propos.html", "À propos : auteur, matériel et méthode")],
    },
    "en": {
        "fil": "Breadcrumb", "nav": "Learn", "accueil": "Home", "clair": "In short", "sommaire": "Contents", "par": "By",
        "publie": "Published", "maj": "updated", "voir": "Read next", "lexique": "Glossary",
        "sources": "Sources", "md": "Text version (Markdown)",
        "mois": "January February March April May June July August September October November December".split(),
        "index_titre": "Treadmills and sports watches: learn",
        "index_seo": "Treadmills and Garmin watches: articles and glossary | Trotalink",
        "index_desc": "Wrong distance, calibration, foot pods, Bluetooth FTMS, intervals, incline, electricity: "
                      "simple, sourced articles about treadmill running.",
        "index_lead": "Simple answers to the questions that come up when you run on a treadmill with a watch. "
                      "When a figure comes from our own tests, we say so; otherwise, the source is given.",
        "themes": {"mesurer": ("Measuring: distance and pace", "Why the watch and the treadmill disagree, and what to do about it."),
                   "connecter": ("Connecting: watch, sensors, treadmill", "Who talks to whom, and how to tell whether your treadmill obeys an app."),
                   "courir": ("Running: heart rate, intervals, hills", "Using the treadmill for more precise sessions."),
                   "electricite": ("Electricity: consumption and faults", "What a treadmill uses, and why it sometimes trips the power.")},
        "lex_titre": "Treadmill and sports watch glossary",
        "lex_carte": "{n} terms explained in a sentence or two, from pace to UUID.",
        "auteur_titre": "By the same author",
        "auteur": [("https://sbg-energy.com/", "SBG Energy", "solar self-consumption, batteries and the power grid in Wallonia, with a free simulator (in French)."),
                   ("https://ampliplan.org/en/", "Ampliplan", "free single-line diagrams and checks against the Belgian wiring rules, with articles on home electricity.")],
        "trota_titre": "Trotalink in two sentences",
        "trota": "An open-source project you build yourself (free software, hardware to buy): it gives a Garmin watch the speed of the treadmill and makes the treadmill follow "
                 "the watch's workout. Tested on a Domyos T900D and an Epix Pro.",
        "trota_lien": ("site:guide.html", "See the getting started guide"),
        "sans_lexique": "Not sure about a term?",
        "allures": ["km/h", "Pace (min/km)", "mph", "5 km", "10 km", "Half (21.1 km)"],
        "llms": ["> Articles and glossary about connected treadmills and sports watches: distance and pace, calibration, foot pods, "
                 "Bluetooth FTMS, heart rate, intervals, incline, electricity.",
                 "Trotalink is free, open-source software (AGPL-3.0) for two ESP32-C3 boards: it presents the treadmill's speed to a Garmin "
                 "watch as a Bluetooth foot pod, and makes the treadmill follow the watch's workout. Tested on a Domyos T900D treadmill and a "
                 "Garmin Epix Pro (Gen 2) 47 mm watch. It is not a medical device.",
                 "Every article exists in Markdown: replace `.html` with `.md`. The full text is in "],
        "llms_site": "The Trotalink box", "llms_autre": "French version",
        "pages": [("guide.html", "Getting started guide"), ("manuel.html", "Manual"), ("compatibilite.html", "Treadmill and watch compatibility"),
                  ("telechargement.html", "Download"), ("a-propos.html", "About: author, equipment and method")],
    },
    "nl": {
        "fil": "Kruimelpad", "nav": "Artikelen", "accueil": "Home", "clair": "Kort gezegd", "sommaire": "Inhoud", "par": "Door",
        "publie": "Gepubliceerd op", "maj": "bijgewerkt op", "voir": "Lees ook", "lexique": "Woordenlijst",
        "sources": "Bronnen", "md": "Tekstversie (Markdown)",
        "mois": "januari februari maart april mei juni juli augustus september oktober november december".split(),
        "index_titre": "Loopband en sporthorloge: artikelen",
        "index_seo": "Loopband en Garmin-horloge: artikelen en woordenlijst",
        "index_desc": "Verkeerde afstand, kalibreren, voetsensor, bluetooth FTMS, intervallen, helling, stroom: "
                      "eenvoudige artikelen met bronnen over lopen op de loopband.",
        "index_lead": "Eenvoudige antwoorden op vragen die je je stelt als je met een horloge op een loopband loopt. "
                      "Komt een cijfer uit onze eigen tests, dan staat dat erbij; anders vermelden we de bron.",
        "themes": {"mesurer": ("Meten: afstand en tempo", "Waarom het horloge en de loopband verschillen, en wat je eraan doet."),
                   "connecter": ("Verbinden: horloge, sensoren, loopband", "Wie praat met wie, en hoe je weet of je loopband naar een app luistert."),
                   "courir": ("Lopen: hartslag, intervallen, hoogteverschil", "De loopband gebruiken voor nauwkeurigere trainingen."),
                   "electricite": ("Stroom: verbruik en storingen", "Wat een loopband verbruikt, en waarom hij soms de stroom laat uitvallen.")},
        "lex_titre": "Woordenlijst van de loopband en het sporthorloge",
        "lex_carte": "{n} begrippen uitgelegd in een of twee zinnen.",
        "auteur_titre": "Van dezelfde auteur",
        "auteur": [("https://sbg-energy.com/", "SBG Energy", "zelfverbruik, batterijen en het stroomnet in Wallonië, met een gratis simulator (in het Frans)."),
                   ("https://ampliplan.org/nl/", "Ampliplan", "gratis eendraadschema en AREI-controle, met artikelen over elektriciteit in huis.")],
        "trota_titre": "Trotalink in het kort",
        "trota": "Een open project om zelf te bouwen (gratis software, zelf aan te kopen onderdelen): het geeft een Garmin-horloge de snelheid van de loopband "
                 "en laat de loopband de training van het horloge volgen. Getest met een Domyos T900D en een Epix Pro.",
        "trota_lien": ("site:guide.html", "Bekijk de startgids"),
        "sans_lexique": "Een begrip niet duidelijk?",
        "allures": ["km/h", "Tempo (min/km)", "mph", "5 km", "10 km", "Halve (21,1 km)"],
        "llms": ["> Artikelen en woordenlijst over de slimme loopband en het sporthorloge: afstand en tempo, kalibreren, voetsensor, "
                 "bluetooth FTMS, hartslag, intervallen, helling, stroom.",
                 "Trotalink is gratis en vrije software (AGPL-3.0) voor twee ESP32-C3-kaarten: ze geeft de snelheid van de loopband aan een "
                 "Garmin-horloge door als een bluetooth-voetsensor, en laat de loopband de training van het horloge volgen. Getest met een "
                 "Domyos T900D-loopband en een Garmin Epix Pro (Gen 2) 47 mm. Het is geen medisch hulpmiddel.",
                 "Elk artikel bestaat in Markdown: vervang `.html` door `.md`. De volledige tekst staat in "],
        "llms_site": "Het Trotalink-kastje", "llms_autre": "Engelse versie",
        "pages": [("guide.html", "Startgids"), ("manuel.html", "Handleiding"), ("compatibilite.html", "Compatibiliteit van loopbanden en horloges"),
                  ("telechargement.html", "Download"), ("a-propos.html", "Over: auteur, apparatuur en werkwijze")],
    },
    "de": {
        "fil": "Navigationspfad", "nav": "Ratgeber", "accueil": "Startseite", "clair": "Kurz gesagt", "sommaire": "Inhalt", "par": "Von",
        "publie": "Veröffentlicht am", "maj": "aktualisiert am", "voir": "Lesen Sie auch", "lexique": "Glossar",
        "sources": "Quellen", "md": "Textversion (Markdown)",
        "mois": "Januar Februar März April Mai Juni Juli August September Oktober November Dezember".split(),
        "index_titre": "Laufband und Sportuhr: Ratgeber",
        "index_seo": "Laufband und Garmin-Uhr: Ratgeber und Glossar",
        "index_desc": "Falsche Distanz, Kalibrierung, Laufsensor, Bluetooth FTMS, Intervalle, Steigung, Strom: "
                      "einfache Artikel mit Quellen rund um das Laufband.",
        "index_lead": "Einfache Antworten auf Fragen, die beim Laufen auf dem Laufband mit einer Uhr aufkommen. "
                      "Stammt eine Zahl aus unseren eigenen Tests, steht das dabei; sonst nennen wir die Quelle.",
        "themes": {"mesurer": ("Messen: Distanz und Pace", "Warum Uhr und Laufband voneinander abweichen und was Sie tun können."),
                   "connecter": ("Verbinden: Uhr, Sensoren, Laufband", "Wer mit wem spricht und wie Sie erkennen, ob Ihr Laufband auf eine App hört."),
                   "courir": ("Laufen: Herzfrequenz, Intervalle, Steigung", "Das Laufband für genauere Einheiten nutzen."),
                   "electricite": ("Strom: Verbrauch und Störungen", "Was ein Laufband verbraucht und warum manchmal die Sicherung fliegt.")},
        "lex_titre": "Glossar zu Laufband und Sportuhr",
        "lex_carte": "{n} Begriffe, in ein oder zwei Sätzen erklärt.",
        "auteur_titre": "Vom selben Autor",
        "auteur": [("https://sbg-energy.com/", "SBG Energy", "Eigenverbrauch, Batterien und Stromnetz in der Wallonie, mit kostenlosem Simulator (auf Französisch)."),
                   ("https://ampliplan.org/de/", "Ampliplan", "kostenloser einpoliger Schaltplan mit Prüfung nach den belgischen Vorschriften und Artikel zur Elektrik im Haus.")],
        "trota_titre": "Trotalink in Kürze",
        "trota": "Ein freies Projekt zum Selbstbauen (kostenlose Software, Hardware zum Kaufen): Es gibt einer Garmin-Uhr die Geschwindigkeit des Laufbands "
                 "und lässt das Laufband dem Training der Uhr folgen. Getestet mit einem Domyos T900D und einer Epix Pro.",
        "trota_lien": ("site:guide.html", "Zur Anleitung für den Einstieg"),
        "sans_lexique": "Ein Begriff ist unklar?",
        "allures": ["km/h", "Pace (min/km)", "mph", "5 km", "10 km", "Halbmarathon (21,1 km)"],
        "llms": ["> Artikel und Glossar zum vernetzten Laufband und zur Sportuhr: Distanz und Pace, Kalibrierung, Laufsensor, "
                 "Bluetooth FTMS, Herzfrequenz, Intervalle, Steigung, Strom.",
                 "Trotalink ist freie, kostenlose Software (AGPL-3.0) für zwei ESP32-C3-Platinen: Sie übermittelt einer Garmin-Uhr die "
                 "Geschwindigkeit des Laufbands wie ein Bluetooth-Laufsensor und lässt das Laufband dem Training der Uhr folgen. Getestet mit "
                 "einem Laufband Domyos T900D und einer Garmin Epix Pro (Gen 2) 47 mm. Es ist kein Medizinprodukt.",
                 "Jeder Artikel ist als Markdown verfügbar: `.html` durch `.md` ersetzen. Der vollständige Text steht in "],
        "llms_site": "Die Trotalink-Box", "llms_autre": "Englische Version",
        "pages": [("guide.html", "Anleitung für den Einstieg"), ("manuel.html", "Handbuch"), ("compatibilite.html", "Kompatibilität von Laufbändern und Uhren"),
                  ("telechargement.html", "Download"), ("a-propos.html", "Über das Projekt: Autor, Geräte und Methode")],
    },
}
AUTEUR = {"@type": "Person", "@id": SITE + "#auteur", "name": "Sébastien Batteur",
          "sameAs": ["https://github.com/SebastienBatteur", "https://sbg-energy.com/a-propos/"]}   # « url » : page « À propos » de la langue
EDITEUR = {"@type": "Organization", "@id": SITE + "#editeur", "name": "Trotalink", "url": SITE,
           "logo": {"@type": "ImageObject", "url": SITE + "apple-touch-icon.png"}}


def lire(p):
    with open(os.path.join(ROOT, p), encoding="utf-8") as f:
        return f.read()


def ancre(s):
    s = unicodedata.normalize("NFD", re.sub(r"[`*]", "", s).lower().replace("ß", "ss"))
    return re.sub(r"[^a-z0-9]+", "-", "".join(c for c in s if not unicodedata.combining(c))).strip("-")


def charger(lang, cle):
    m = re.match(r"---\n(.*?)\n---\n(.*)", lire("articles/%s/%s.md" % (lang, cle)), re.S)
    a = dict(re.split(r"\s*:\s*", l, maxsplit=1) for l in m.group(1).split("\n") if l.strip())
    a["corps"] = m.group(2).strip()
    a["cle"] = cle
    a["voir"] = a.get("voir", "").split()
    a["maj"] = a.get("maj") or a["publie"]
    return a


def termes(lang):
    """Lexique : [(clé, terme, définition)] triés."""
    corps = charger(lang, "lexique")["corps"]
    t = [(m.group(1).strip(), m.group(2).strip(), m.group(3).strip())
         for m in re.finditer(r"^### (.*?)\|(.*?)\n(.*?)(?=^### |\Z)", corps, re.S | re.M)]
    return sorted(t, key=lambda x: ancre(x[1]))


def partage(lang):
    """Image de partage de la langue (tools/partage.ps1)."""
    return "partage.png" if lang == "fr" else "partage-%s.png" % lang


class Site:
    def __init__(self, lang, adresse):
        self.lang, self.adresse, self.err = lang, adresse, []
        self.t = T[lang]
        self.arts = {c: charger(lang, c) for c in ARTICLES + ["lexique"]}
        self.termes = termes(lang)
        self.cles = {c for c, _, _ in self.termes}

    def fichier(self, cle):
        return self.arts[cle]["slug"] + ".html"

    def url(self, cle=None):
        return SITE + DOSSIER[self.lang] + (self.fichier(cle) if cle else "")

    def lien(self, u, absolu=False):
        """Adresse d'un lien du Markdown, depuis une page de la rubrique."""
        sch, _, r = u.partition(":")
        base = SITE + DOSSIER[self.lang] if absolu else ""
        if sch == "art" or sch == "lex":
            cle, _, anc = (r if sch == "art" else "lexique#" + r).partition("#")
            if cle not in self.arts or sch == "lex" and anc not in self.cles:
                self.err.append("%s : lien inconnu : %s" % (self.lang, u))
                return "#"
            if sch == "art" and anc:
                anc = self.section(cle, anc)
            return base + self.fichier(cle) + ("#" + anc if anc else "")
        if sch == "site":
            page, _, anc = r.partition("#")
            return self.adresse(page, self.lang, absolu) + ("#" + anc if anc else "")
        if sch != "https":
            self.err.append("%s : lien non reconnu : %s" % (self.lang, u))
        return u

    def section(self, cle, anc):
        """Ancre d'un titre ##, donnée d'après l'article français ; dans l'autre langue, le titre de même rang."""
        rang = [ancre(x) for x in re.findall(r"^## (.*)$", charger("fr", cle)["corps"], re.M)]
        if anc not in rang:
            self.err.append("%s : titre inconnu : %s#%s" % (self.lang, cle, anc))
            return anc
        return ancre(re.findall(r"^## (.*)$", self.arts[cle]["corps"], re.M)[rang.index(anc)])

    # ------------------------------------------------------------ Markdown -> HTML

    def ligne(self, s):
        codes = []

        def garde(m):
            codes.append("<code>%s</code>" % html.escape(m.group(1), quote=False))
            return "\0%d\0" % (len(codes) - 1)
        s = html.escape(re.sub(r"`([^`]+)`", garde, s), quote=False)
        s = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", s)
        s = re.sub(r"\[([^\]]+)\]\(([^)\s]+)\)", lambda m: '<a href="%s">%s</a>' % (
            html.escape(self.lien(html.unescape(m.group(2)))), m.group(1)), s)
        return re.sub(r"\0(\d+)\0", lambda m: codes[int(m.group(1))], s)

    def figure(self, nom, legende):
        s = lire("articles/figures/%s.svg" % nom).strip()
        s = re.sub(r"\{([^{}]*\|[^{}]*)\}", lambda m: m.group(1).split("|")[LANGS.index(self.lang)], s)
        s = s.replace("<svg ", '<svg class="diagram petit" role="img" aria-labelledby="f-%s" ' % nom, 1)
        s = re.sub(r"<title>", '<title id="f-%s">' % nom, s, count=1)
        return "<figure>\n%s\n<figcaption>%s</figcaption>\n</figure>" % (s, self.ligne(legende))

    def allures(self):
        def hms(sec):
            sec = int(round(sec))
            h, m, s = sec // 3600, sec // 60 % 60, sec % 60
            return "%d:%02d:%02d" % (h, m, s) if h else "%d:%02d" % (m, s)
        virg = (lambda x: x.replace(".", ",")) if self.lang != "en" else (lambda x: x)
        l = [self.t["allures"], ["---"] * 6]
        for v in [4, 5, 6, 7, 7.5, 8, 8.5, 9, 9.5, 10, 10.5, 11, 11.5, 12, 12.5, 13, 13.5, 14, 15, 16, 17, 18]:
            l.append([virg("%.1f" % v), hms(3600 / v), virg("%.1f" % (v / 1.609344)), hms(5 * 3600 / v), hms(10 * 3600 / v),
                      hms(21.0975 * 3600 / v)])
        return "\n".join("| " + " | ".join(c) + " |" for c in l)

    def rendre(self, md):
        md = md.replace("{{allures}}", self.allures())
        out, faq = [], False
        for b in re.split(r"\n\s*\n", md.strip()):
            b = b.strip()
            l = b.split("\n")
            if b.startswith("### "):
                t, _, suite = b[4:].partition("\n")
                if faq:
                    out.append("<h3 id=\"%s\">%s</h3>" % (ancre(t), self.ligne(t)))
                else:
                    out.append("<h3>%s</h3>" % self.ligne(t))
                if suite.strip():
                    out.append(self.rendre(suite))
            elif b.startswith("## "):
                faq = ancre(b[3:]) in FAQ
                out.append('<h2 id="%s">%s</h2>' % (ancre(b[3:]), self.ligne(b[3:])))
            elif b.startswith("> [!"):
                g, t = re.match(r"> \[!(\w+)\]\s*(.*)", re.sub(r"\n>\s*", " ", b), re.S).groups()
                out.append('<div class="callout%s"><p>%s</p></div>' % ("" if g == "info" else " " + g, self.ligne(t)))
            elif b.startswith("!["):
                leg, nom = re.match(r"!\[(.*)\]\((\w+)\)$", b, re.S).groups()
                out.append(self.figure(nom, leg))
            elif b.startswith("|"):
                c = [[self.ligne(x.strip()) for x in r.strip().strip("|").split("|")] for r in l]
                if len({len(r) for r in c}) != 1:
                    self.err.append("%s : tableau irrégulier : %s" % (self.lang, l[0]))
                out.append('<div class="table-wrap"><table>\n<thead><tr>%s</tr></thead>\n<tbody>\n%s\n</tbody></table></div>' % (
                    "".join('<th scope="col">%s</th>' % x for x in c[0]),
                    "\n".join("<tr>%s</tr>" % "".join("<td>%s</td>" % x for x in r) for r in c[2:])))
            elif re.match(r"- |1\. ", b):
                tag = "ul" if b.startswith("- ") else "ol"
                items = re.split(r"\n(?=- |\d+\. )", b)
                out.append("<%s>\n%s\n</%s>" % (tag, "\n".join(
                    "<li>%s</li>" % self.ligne(re.sub(r"\s*\n\s*", " ", re.sub(r"^(- |\d+\. )", "", i))) for i in items), tag))
            else:
                out.append("<p>%s</p>" % self.ligne(re.sub(r"\s*\n\s*", " ", b)))
        return "\n".join(out)

    # ------------------------------------------------------------ pages

    def date(self, iso):
        a, m, j = iso.split("-")
        return '<time datetime="%s">%s %s %s</time>' % (
            iso, "1er" if self.lang == "fr" and j == "01" else str(int(j)) + ("." if self.lang == "de" else ""), self.t["mois"][int(m) - 1], a)

    def page(self, cadre, cle, titre, desc, corps, ld, alt, type_og="article"):
        """cadre : (en-tête, pied) de la page guide.html de la langue, liens déjà remis."""
        e = lambda s: html.escape(s)
        url = self.url(cle)
        pre = "../" if self.lang == "fr" else "../../"
        md = '<link rel="alternate" type="text/markdown" href="%s">\n' % self.fichier(cle).replace(".html", ".md") if cle else ""
        return """<!DOCTYPE html>
<!-- Fabriqué par tools/langues.py site : modifier articles/%(lang)s/ -->
<html lang="%(lang)s">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>%(titre)s</title>
<meta name="description" content="%(desc)s">
<link rel="canonical" href="%(url)s">
%(alt)s%(md)s<meta property="og:type" content="%(og)s">
<meta property="og:site_name" content="Trotalink">
<meta property="og:locale" content="%(loc)s">
<meta property="og:title" content="%(titre)s">
<meta property="og:description" content="%(desc)s">
<meta property="og:url" content="%(url)s">
<meta property="og:image" content="%(site)simg/%(partage)s">
<meta property="og:image:width" content="1200">
<meta property="og:image:height" content="630">
<meta name="twitter:card" content="summary_large_image">
<script type="application/ld+json">%(ld)s</script>
<meta name="theme-color" content="#2563eb">
<link rel="stylesheet" href="%(pre)sstyle.css">
<link rel="icon" href="%(pre)sicon.svg" type="image/svg+xml">
<link rel="apple-touch-icon" href="%(pre)sapple-touch-icon.png">
</head>
<body>
%(haut)s

<main id="contenu" class="wrap">
%(corps)s
</main>

%(pied)s
</body>
</html>
""" % dict(lang=self.lang, titre=e(titre), desc=e(desc), url=url, alt=alt, md=md, og=type_og, site=SITE, partage=partage(self.lang), pre=pre, corps=corps,
           loc=LOCALES[self.lang], haut=cadre[0], pied=cadre[1],
           ld=json.dumps({"@context": "https://schema.org", "@graph": ld}, ensure_ascii=False).replace("</", "<\\/"))

    def fil(self, *noms):
        """Fil d'Ariane : HTML et données structurées. noms : [(nom, adresse relative, adresse absolue)]."""
        tous = [(self.t["accueil"], self.adresse("index.html", self.lang, False), self.adresse("index.html", self.lang, True))] + list(noms)
        h = ['<a href="%s">%s</a>' % (r, html.escape(n)) for n, r, _ in tous[:-1]] + ["<span>%s</span>" % html.escape(tous[-1][0])]
        ld = {"@type": "BreadcrumbList", "itemListElement": [
            {"@type": "ListItem", "position": i + 1, "name": n, "item": u} for i, (n, _, u) in enumerate(tous)]}
        return '<nav class="fil" aria-label="%s">%s</nav>' % (self.t["fil"], " › ".join(h)), ld

    def bas(self, corps=""):
        """Bas de page ; « Du même auteur » : seulement les sites que le texte cite."""
        t = self.t
        cites = [x for x in t["auteur"] if x[0].split("/")[2] in corps]
        l = "".join('\n  <li><a href="%s">%s</a> : %s</li>' % (u, n, d) if self.lang == "fr" else
                    '\n  <li><a href="%s">%s</a>: %s</li>' % (u, n, d) for u, n, d in cites)
        s = '<section class="card bas"><h2>%s</h2>\n<p>%s <a href="%s">%s</a>.</p></section>' % (
            t["trota_titre"], t["trota"], self.lien(t["trota_lien"][0]), t["trota_lien"][1])
        return s + ('\n<section class="auteur"><h2>%s</h2>\n<ul>%s\n</ul></section>' % (t["auteur_titre"], l) if cites else "")

    def signature(self, a):
        s = '<p class="mute small">%s <a href="%s" rel="author">Sébastien Batteur</a> · %s %s' % (
            self.t["par"], self.adresse("a-propos.html", self.lang, False), self.t["publie"], self.date(a["publie"]))
        return s + (" · %s %s" % (self.t["maj"], self.date(a["maj"])) if a["maj"] != a["publie"] else "") + "</p>"

    def article(self, cadre, cle, alt):
        a, t = self.arts[cle], self.t
        theme = next(th for th, l in THEMES if cle in l)
        fil, ldf = self.fil((t["nav"], "./", self.url()), (a["titre"], "", self.url(cle)))
        corps = self.rendre(a["corps"])
        h2 = re.findall(r'<h2 id="([^"]+)">(.*?)</h2>', corps)
        toc = ""
        if len(h2) > 4:
            toc = '<nav class="toc" aria-labelledby="toc-t"><h2 id="toc-t">%s</h2><ol>%s</ol></nav>\n' % (
                t["sommaire"], "".join('<li><a href="#%s">%s</a></li>' % x for x in h2))
        voir = "".join('<li><a href="%s">%s</a></li>' % (self.lien("art:" + c), html.escape(self.arts[c]["titre"])) for c in a["voir"])
        c = '%s\n<article class="texte">\n<h1>%s</h1>\n%s\n<div class="callout clair"><p><strong>%s</strong></p><p>%s</p></div>\n%s%s\n' % (
            fil, html.escape(a["titre"]), self.signature(a), t["clair"], self.ligne(a["clair"]), toc, corps)
        c += '<h2 id="suite">%s</h2>\n<ul>%s</ul>\n<p class="mute small">%s <a href="%s">%s</a> · <a href="%s">%s</a></p>\n</article>\n%s' % (
            t["voir"], voir, t["sans_lexique"], self.fichier("lexique"), t["lexique"], self.fichier(cle).replace(".html", ".md"), t["md"], self.bas(a["corps"]))
        ld = [{"@type": ["Article", "TechArticle"], "@id": self.url(cle) + "#article", "headline": a["titre"], "description": a["desc"],
               "abstract": re.sub(r"\[([^\]]+)\]\([^)]+\)|\*\*", lambda m: m.group(1) or "", a["clair"]), "inLanguage": self.lang,
               "datePublished": a["publie"], "dateModified": a["maj"], "mainEntityOfPage": self.url(cle), "articleSection": t["themes"][theme][0],
               "image": SITE + "img/" + partage(self.lang), "isAccessibleForFree": True, "author": dict(AUTEUR, url=self.adresse("a-propos.html", self.lang, True)), "publisher": EDITEUR,
               "citation": [u for u in re.findall(r"\]\((https://[^)]+)\)", a["corps"].split("## " + t["sources"])[-1])]}, ldf]
        return self.page(cadre, cle, a["titre_seo"], a["desc"], c, ld, alt)

    def lexique(self, cadre, alt):
        a, t = self.arts["lexique"], self.t
        fil, ldf = self.fil((t["nav"], "./", self.url()), (t["lexique"], "", self.url("lexique")))
        par, lettres = {}, []
        for c, nom, d in self.termes:
            x = ancre(nom)[0].upper()
            x = "0-9" if x.isdigit() else x
            if x not in par:
                lettres.append(x)
            par.setdefault(x, []).append('<dt id="%s">%s</dt>\n<dd>%s</dd>' % (c, html.escape(nom), self.ligne(re.sub(r"\s*\n\s*", " ", d))))
        corps = "\n".join('<h2 id="l-%s">%s</h2>\n<dl class="lexique">\n%s\n</dl>' % (x.lower(), x, "\n".join(par[x])) for x in lettres)
        nav = '<p class="lettres">%s</p>' % " ".join('<a href="#l-%s">%s</a>' % (x.lower(), x) for x in lettres)
        c = '%s\n<article class="texte">\n<h1>%s</h1>\n%s\n<p class="lead">%s</p>\n%s\n%s\n</article>\n%s' % (
            fil, html.escape(a["titre"]), self.signature(a), self.ligne(a["clair"]), nav, corps, self.bas(self.arts["lexique"]["corps"]))
        brut = lambda d: re.sub(r"\s+", " ", re.sub(r"\[([^\]]+)\]\([^)]+\)|\*\*|`", lambda m: m.group(1) or "", d)).strip()
        ld = [{"@type": "DefinedTermSet", "@id": self.url("lexique") + "#lexique", "name": a["titre"], "description": a["desc"],
               "inLanguage": self.lang, "url": self.url("lexique"), "hasDefinedTerm": [
                   {"@type": "DefinedTerm", "name": n, "description": brut(d), "url": self.url("lexique") + "#" + k} for k, n, d in self.termes]}, ldf]
        return self.page(cadre, "lexique", a["titre_seo"], a["desc"], c, ld, alt)

    def index(self, cadre, alt):
        t = self.t
        fil, ldf = self.fil((t["nav"], "./", self.url()))
        c = '%s\n<h1>%s</h1>\n<p class="lead">%s</p>\n' % (fil, t["index_titre"], t["index_lead"])
        for th, l in THEMES:
            c += '<h2 id="%s">%s</h2>\n<p class="mute">%s</p>\n<div class="grid two">\n' % (th, *t["themes"][th])
            for k in l:
                c += '  <a class="card lien" href="%s"><h3>%s</h3><p>%s</p></a>\n' % (
                    self.fichier(k), html.escape(self.arts[k]["titre"]), html.escape(self.arts[k]["desc"]))
            c += "</div>\n"
        c += '<h2 id="lexique">%s</h2>\n<div class="grid two">\n  <a class="card lien" href="%s"><h3>%s</h3><p>%s</p></a>\n</div>\n%s' % (
            t["lexique"], self.fichier("lexique"), t["lex_titre"], t["lex_carte"].format(n=len(self.termes)), self.bas())
        ld = [{"@type": "CollectionPage", "@id": self.url() + "#page", "name": t["index_titre"], "description": t["index_desc"], "url": self.url(),
               "inLanguage": self.lang, "publisher": EDITEUR, "mainEntity": {"@type": "ItemList", "itemListElement": [
                   {"@type": "ListItem", "position": i + 1, "name": self.arts[k]["titre"], "url": self.url(k)}
                   for i, k in enumerate(ARTICLES + ["lexique"])]}}, ldf]
        return self.page(cadre, None, t["index_seo"], t["index_desc"], c, ld, alt, "website")

    # ------------------------------------------------------------ texte pour les assistants

    def texte(self, cle):
        a, t = self.arts[cle], self.t
        c = a["corps"].replace("{{allures}}", self.allures())
        if cle == "lexique":
            c = "\n\n".join("## %s\n\n%s" % (n, d) for _, n, d in self.termes)
        c = re.sub(r"^!\[(.*?)\]\(\w+\)$", r"*\1*", c, flags=re.M | re.S)
        c = re.sub(r"^> \[!\w+\]\s*", "> ", c, flags=re.M)
        c = "# %s\n\n**%s.** %s\n\n%s [Sébastien Batteur](https://github.com/SebastienBatteur) · %s %s · %s\n\n%s\n" % (
            a["titre"], t["clair"], a["clair"], t["par"], t["publie"], a["publie"], self.url(cle), c)
        return re.sub(r"\]\(((?:art|lex|site):[^)]+)\)", lambda m: "](%s)" % self.lien(m.group(1), True), c)

    def llms(self, autre):
        t = self.t
        base = SITE + ("" if self.lang == "fr" else self.lang + "/")
        o = ["# Trotalink", t["llms"][0], t["llms"][1], t["llms"][2] + "[llms-full.txt](%sllms-full.txt)." % base]
        for th, l in THEMES:
            o.append("## " + t["themes"][th][0])
            o.append("\n".join("- [%s](%s): %s" % (self.arts[k]["titre"], self.url(k).replace(".html", ".md"), self.arts[k]["desc"]) for k in l))
        o.append("## " + t["lexique"])
        o.append("- [%s](%s): %s" % (t["lex_titre"], self.url("lexique").replace(".html", ".md"), self.arts["lexique"]["desc"]))
        o.append("## " + t["llms_site"])
        o.append("\n".join("- [%s](%s)" % (n, self.adresse(p, self.lang, True)) for p, n in t["pages"])
                 + "\n- [GitHub](https://github.com/SebastienBatteur/trotalink)\n- [%s](%s)" % (t["llms_autre"], autre))
        return "\n\n".join(o) + "\n"


def chemins():
    """Liens « apprendre/… » d'une page française du site -> clé d'article (None : index)."""
    d = {"apprendre/": None}
    for c in ARTICLES + ["lexique"]:
        d["apprendre/" + charger("fr", c)["slug"] + ".html"] = c
    return d


def lien_depuis_site(base, lang):
    """Adresse d'un lien « apprendre/… » depuis docs/<lang>/."""
    cle = chemins()[base]
    return DOSSIER[lang].split("/", 1)[1] + (charger(lang, cle)["slug"] + ".html" if cle else "")


# Liste des langues de l'en-tête : s'ouvre sans JavaScript ; le script la ferme par un appui à côté ou par Échap.
GLOBE = ('<svg aria-hidden="true" viewBox="0 0 24 24" width="16" height="16" fill="none" stroke="currentColor" stroke-width="1.8">'
         '<circle cx="12" cy="12" r="9"/><path d="M3 12h18M12 3c3 3 3.8 6 3.8 9s-.8 6-3.8 9c-3-3-3.8-6-3.8-9S9 6 12 3Z"/></svg>')
FERMER = ("<script>(function(){var d=document.querySelector('.langs');"
          "document.addEventListener('click',function(e){if(!d.contains(e.target))d.open=false});"
          "document.addEventListener('keydown',function(e){if(e.key==='Escape'&&d.open){d.open=false;d.firstChild.focus()}})})()</script>")


def menu_langues(choix, lang):
    """choix : [(langue, nom, lien)]."""
    return '<details class="langs"><summary title="Language">%s%s</summary><div>%s</div></details>%s' % (
        GLOBE, lang.upper(), "".join('<a href="%s" hreflang="%s" lang="%s"%s>%s</a>' % (
            u, g, g, ' aria-current="true"' if g == lang else "", n) for g, n, u in choix), FERMER)


def cadre(page, lang, langs):
    """En-tête et pied de la page guide.html, remis pour un dossier plus bas."""
    def r(m):
        u = m.group(2)
        return m.group(0) if re.match(r"[a-z]+:|#", u) else m.group(1) + ("../" if u == "./" else "../" + u) + m.group(3)
    haut = re.search(r'<a class="skip".*?</header>', page, re.S).group(0)
    pied = re.search(r"<footer.*?</footer>", page, re.S).group(0)
    haut = re.sub(r"<!--langues-->.*?<!--/langues-->", lambda m: "\0", haut, flags=re.S)
    haut = haut.replace(' aria-current="page"', "")
    haut, pied = (re.sub(r'((?:href|src)=")([^"]*)(")', r, x) for x in (haut, pied))
    d = DOSSIER[lang].split("/")[-2] + "/"
    assert 'href="../%s"' % d in haut, "lien vers la rubrique absent du menu"
    return haut.replace('href="../%s"' % d, 'href="./" aria-current="page"').replace("\0", langs), pied


def fabriquer(out, adresse, noms_langues):
    """Ajoute les pages de la rubrique à out ; renvoie (adresses du plan du site, erreurs)."""
    sites = {g: Site(g, adresse) for g in LANGS}
    plan = []
    for cle in [None] + ARTICLES + ["lexique"]:
        urls = {g: sites[g].url(cle) for g in LANGS}
        alts = [(g, urls[g]) for g in LANGS] + [("x-default", urls["en"])]
        alt = "".join('<link rel="alternate" hreflang="%s" href="%s">\n' % x for x in alts)
        for g, s in sites.items():
            def rel(h):
                f = sites[h].fichier(cle) if cle else ""
                return (f or "./") if h == g else ("../" if g == "fr" else "../../") + DOSSIER[h] + f
            langs = menu_langues([(h, noms_langues[h], rel(h)) for h in LANGS], g)
            c = cadre(out[adresse("guide.html", g, True).replace(SITE, "docs/")], g, langs)
            p = s.index(c, alt) if cle is None else s.lexique(c, alt) if cle == "lexique" else s.article(c, cle, alt)
            out["docs/" + DOSSIER[g] + (s.fichier(cle) if cle else "index.html")] = p
            if cle:
                out["docs/" + DOSSIER[g] + s.fichier(cle).replace(".html", ".md")] = s.texte(cle)
            plan.append((urls[g], s.arts[cle]["maj"] if cle else max(a["maj"] for a in s.arts.values()), alts))
    for g, s in sites.items():
        d = "docs/" + ("" if g == "fr" else g + "/")
        out[d + "llms.txt"] = s.llms(SITE + ("en/" if g == "fr" else "") + "llms.txt")
        out[d + "llms-full.txt"] = "\n---\n\n".join(s.texte(k) for k in ARTICLES + ["lexique"])
    return plan, [e for s in sites.values() for e in dict.fromkeys(s.err)] + controler(sites)


def nombres(s, lang):
    s = re.sub(r"\]\([^)]*\)", "]", s)
    milliers = {"fr": "[ \u00a0\u202f]", "en": ",", "nl": "[. \u00a0\u202f]", "de": "[. \u00a0\u202f]"}[lang]
    s = re.sub(r"(?<=\d)%s(?=\d{3}\b)" % milliers, "", s)
    s = re.sub(r"(?<=\d),(?=\d)", ".", s)
    return sorted(re.findall(r"\d+(?:[.:]\d+)*", s))


def controler(sites):
    return [x for g in LANGS[1:] for x in comparer(sites["fr"], sites[g], g == "en")]


def comparer(f, e, francais):
    """Les deux langues disent la même chose : structure, nombres, liens ; longueurs utiles au référencement."""
    err, g = [], e.lang
    for c in ARTICLES + ["lexique"]:
        a, b = f.arts[c], e.arts[c]
        for s, x in (((f, a),) if francais else ()) + ((e, b),):
            if not 25 <= len(x["titre_seo"]) <= 70:
                err.append("%s/%s : titre_seo de %d caractères" % (s.lang, c, len(x["titre_seo"])))
            if not 90 <= len(x["desc"]) <= 165:
                err.append("%s/%s : desc de %d caractères" % (s.lang, c, len(x["desc"])))
            if c != "lexique" and "## " + s.t["sources"] not in x["corps"]:
                err.append("%s/%s : pas de sources" % (s.lang, c))
        for k in ("publie", "maj", "voir"):
            if a[k] != b[k]:
                err.append("%s/%s : %s différent" % (g, c, k))
        if c == "lexique":
            if f.cles != e.cles:
                err.append("%s/lexique : termes différents : %s" % (g, sorted(f.cles ^ e.cles)))
            pa = [(k, d) for k, _, d in sorted(f.termes)]
            pb = [(k, d) for k, _, d in sorted(e.termes)]
        else:
            coupe = lambda x: [("%d" % i, p) for i, p in enumerate(re.split(r"\n\s*\n", x["clair"] + "\n\n" + x["corps"]))]
            pa, pb = coupe(a), coupe(b)
            forme = lambda l: [re.match(r"#+|>|\||!|- |1\. |", p).group(0) for _, p in l]
            if forme(pa) != forme(pb):
                err.append("%s/%s : structure différente du français" % (g, c))
                continue
        for (k, x), (_, y) in zip(pa, pb):
            if nombres(x, "fr") != nombres(y, g):
                err.append("%s/%s (%s) : nombres différents : %s / %s" % (g, c, k, nombres(x, "fr"), nombres(y, g)))
            lx, ly = ([u for u in re.findall(r"\]\(((?:art|lex|site):[^)]+)\)", z)] for z in (x, y))
            if sorted(lx) != sorted(ly):
                err.append("%s/%s (%s) : liens différents : %s / %s" % (g, c, k, lx, ly))
    return err
