# Publication du champ « Etape tapis » sur le Connect IQ Store

Pourquoi le Store : l'app Garmin Connect n'affiche les paramètres d'un champ (ici le « code montre »)
que pour une app installée depuis le Store, pas pour un `.prg` copié à la main dans `GARMIN\APPS`.

## 1. Produire le paquet

```powershell
pwsh -File tools\champ_montres.ps1 -Version vX.Y.Z -Store
```

Donne, dans `garmin\stepfield\bin\release` : `trotalink-champ-vX.Y.Z.iq` (paquet du Store, tous les
modèles Connect IQ API 5.2 ou plus, sans informations de débogage), plus le `.prg` Epix Pro et le zip
des releases GitHub.

Le paquet est signé par la clé de développeur (`%USERPROFILE%\.garmin\developer_key.der`). **Toutes
les versions suivantes devront être signées par la même clé** : le Store refuse une mise à jour signée
par une autre. Garder une copie de cette clé hors du PC (gestionnaire de mots de passe, comme les clés
de signature du firmware).

Deux apps, deux identifiants (**une app bêta ne peut pas devenir publique**, indiqué par Garmin sur la page
de l'app) :

| App | Identifiant | Paquet |
|---|---|---|
| Publique ([fiche](https://apps.garmin.com/apps/2610639f-d0fd-41ba-b3f6-ad2a8a9464b9), version 0.3.1 déposée le 2026-12-21, approuvée le 2026-12-22) | `2aacf5f8…`, dans `manifest.xml` : **ne plus le changer** | `-Store` |
| Bêta (déposée le 2026-12-17, version 0.3.1 ; visible du seul compte du développeur, reste « Pending ») | `4f1c2b8e…`, dans `champ_montres.ps1` | `-Store -Beta` |

Les `.prg` des releases GitHub portent l'identifiant de l'app publique (celui de la bêta jusqu'à la v0.3.1).

## 2. Déposer (compte développeur Garmin)

1. Tableau de bord développeur Connect IQ (apps.garmin.com, rubrique développeur), avec le compte
   Garmin du projet.
2. App publique : « Upload an app », le fichier `.iq` (sans « -beta »), **ne pas cocher « Beta App »**,
   puis la fiche (textes ci-dessous), l'icône et les captures. Garmin la relit (de quelques jours à plus
   d'une semaine).
3. Nouvelle version d'une app déjà déposée (publique ou bêta) : page de l'app, « Upload New Version »,
   avec le paquet de même identifiant.
4. Sur la montre, une fois l'app approuvée : **supprimer d'abord la bêta** (app Connect IQ) **et tout
   champ installé à la main** (`GARMIN\APPS`), puis installer l'app publique depuis l'app Connect IQ du
   téléphone, remettre le champ sur l'écran de l'activité Tapis de course et ressaisir le code montre.
   Le boîtier verra sans doute une nouvelle montre (l'`uniqueIdentifier` dépend de l'app, **à vérifier**) :
   nouveau profil, donc limite, bornes FC et vitesses apprises à refaire ; « Montre suivie » à remettre
   sur la première connectée avant, sinon le nouveau champ est refusé.
5. Paramètres : app Connect IQ (ou Garmin Connect) → Mes apps → Etape tapis → Paramètres → « Code
   montre » = le code choisi dans la page du boîtier (Réglages → Montre).

## 3. Fiche

- **Nom** : Trotalink – Etape tapis
- **Type** : champ de données (Data Field)
- **Catégorie** : Fitness / course
- **Site** : https://trotalink.com
- **Source** : https://github.com/SebastienBatteur/trotalink (AGPL-3.0-or-later)
- **Contact** : contact@trotalink.com

### Description (français)

Champ de données pour le boîtier Trotalink : votre tapis de course suit l'entraînement lancé sur la
montre.

Ajoutez « Etape tapis » à un écran de l'activité Tapis de course. Le champ lit l'étape en cours de
l'entraînement (cible d'allure ou de fréquence cardiaque, durée) et l'envoie en Bluetooth au boîtier
Trotalink, qui règle la vitesse du tapis (tapis Bluetooth FTMS ; essayé sur le Domyos T900D). Il affiche l'état de
la liaison, la cible convertie et le nombre d'envois. Textes en français, anglais, néerlandais ou allemand, selon la langue de la montre.

Nécessite le boîtier Trotalink (logiciel libre, à monter soi-même, voir trotalink.com). Sans boîtier, le champ affiche
seulement « recherche ».

Paramètre facultatif « Code montre » : le code choisi dans la page du boîtier. Avec un code, le
boîtier n'accepte les étapes que de cette montre.

Sécurité : gardez toujours la clé de sécurité du tapis accrochée. Le boîtier annonce 5 s à
l'avance chaque hausse de vitesse de 0,5 km/h ou plus, et cesse de commander le tapis dès un geste sur la console.

Essayé sur Epix Pro (Gen 2) 47 mm ; les autres modèles sont compilés mais pas encore essayés.

Projet libre et indépendant, non affilié à Garmin, Decathlon ou Domyos.

### Description (English)

Data field for the Trotalink box: your treadmill follows the workout started on your watch.

Add "Etape tapis" to a data screen of the Treadmill activity. The field reads the current workout
step (pace or heart-rate target, duration) and sends it over Bluetooth to the Trotalink box, which
sets the treadmill speed (Bluetooth FTMS treadmills; tested on the Domyos T900D). It shows the link state, the
converted target and a send counter. The on-watch text follows the watch language: English, French, Dutch or German.

Requires the Trotalink box (open-source software, build it yourself, see trotalink.com). Without it, the field only shows
"searching".

Optional "Watch code" setting ("Code montre" in French): the code chosen in the box's web page. With a code, the
box only accepts steps from this watch.

Safety: always keep the treadmill safety key clipped on. The box announces every speed increase of
0.5 km/h or more 5 s ahead, and stops controlling the treadmill as soon as you touch its console.

Tested on Epix Pro (Gen 2) 47 mm; other models are built but not yet tested.

Independent open-source project, not affiliated with Garmin, Decathlon or Domyos.

### Beschrijving (Nederlands)

Dataveld voor het Trotalink-kastje: je loopband volgt de training die je op je horloge start.

Zet "Etape tapis" op een gegevensscherm van de activiteit Loopband. Het veld leest de huidige stap van de training
(doel voor tempo of hartslag, duur) en stuurt die via Bluetooth naar het Trotalink-kastje, dat de snelheid van de
loopband instelt (Bluetooth FTMS-loopbanden; getest op de Domyos T900D). Het toont de status van de verbinding, het
omgerekende doel en een teller van verzonden berichten. De tekst op het horloge volgt de taal van het horloge: Engels,
Frans, Nederlands of Duits.

Vereist het Trotalink-kastje (opensourcesoftware, zelf te bouwen, zie trotalink.com). Zonder kastje toont het veld
alleen "zoeken".

Optionele instelling "Horlogecode": de code die je op de webpagina van het kastje kiest. Met een code aanvaardt het
kastje alleen stappen van dit horloge.

Veiligheid: houd de veiligheidssleutel van de loopband altijd vastgeklikt. Het kastje kondigt elke snelheidsverhoging
van 0,5 km/u of meer 5 s vooraf aan, en stopt met het aansturen van de loopband zodra je de console aanraakt.

Getest op Epix Pro (Gen 2) 47 mm; de andere modellen zijn gecompileerd, maar nog niet getest.

Onafhankelijk opensourceproject, niet verbonden met Garmin, Decathlon of Domyos.

### Beschreibung (Deutsch)

Datenfeld für die Trotalink-Box: Ihr Laufband folgt dem Training, das Sie auf der Uhr starten.

Fügen Sie "Etape tapis" einer Datenseite der Aktivität Laufband hinzu. Das Feld liest den aktuellen Trainingsschritt
(Ziel für Pace oder Herzfrequenz, Dauer) und sendet ihn per Bluetooth an die Trotalink-Box, die die Geschwindigkeit
des Laufbands einstellt (Bluetooth-FTMS-Laufbänder; getestet mit dem Domyos T900D). Es zeigt den Verbindungsstatus,
das umgerechnete Ziel und einen Zähler der Sendungen. Der Text auf der Uhr folgt der Sprache der Uhr: Englisch,
Französisch, Niederländisch oder Deutsch.

Erfordert die Trotalink-Box (Open-Source-Software, zum Selbstbauen, siehe trotalink.com). Ohne Box zeigt das Feld nur
"Suche".

Optionale Einstellung "Uhrencode": der Code, den Sie auf der Webseite der Box wählen. Mit einem Code nimmt die Box nur
Schritte von dieser Uhr an.

Sicherheit: Befestigen Sie den Sicherheitsschlüssel des Laufbands immer an Ihrer Kleidung. Die Box kündigt jede Erhöhung der
Geschwindigkeit um 0,5 km/h oder mehr 5 s im Voraus an und steuert das Laufband nicht mehr, sobald Sie die Konsole
berühren.

Getestet mit Epix Pro (Gen 2) 47 mm; die anderen Modelle sind kompiliert, aber noch nicht getestet.

Unabhängiges Open-Source-Projekt, nicht mit Garmin, Decathlon oder Domyos verbunden.
### Autorisations demandées (à justifier si Garmin le demande)

- **Bluetooth Low Energy** : liaison avec le boîtier Trotalink (service « étape »).
- **Profil de l'utilisateur** : zones de fréquence cardiaque de la montre, pour convertir une cible
  « zone de FC » en battements par minute.

Données : seules l'étape en cours et une empreinte de la montre (identifiant haché sur la montre,
voir `WatchIdent.mc`) partent vers le boîtier, en Bluetooth, jamais vers Internet.

### Images

- Icône du Store : `relay/src/web/icon.svg` exportée en PNG carré (même dessin que
  `resources/launcher_icon.png`).
- Image « hero » (1440 × 720, une par langue) : `pwsh -File tools\store_hero.ps1 [-Langues nl,de]`, d'après
  `tools/store_hero.html`, dans `garmin\stepfield\bin\release\trotalink-store-hero-<langue>.png`.
- Captures : le champ dans le simulateur (Epix Pro 47 mm) en état « connecte » avec une cible
  d'allure, et en « recherche ».

## 4. Après la publication

- Les releases GitHub gardent le `.prg` et le zip (installation à la main, sans compte Garmin).
- À chaque nouvelle version du champ : `champ_montres.ps1 -Store`, puis « Upload a new version » sur
  le tableau de bord, avec la même clé de développeur.
