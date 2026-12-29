# Trotalink — passerelle Garmin Epix Pro ⇄ tapis Domyos T900D

Conception finale du projet. Ce fichier remplace le cadrage du 2026-12-10 et l'historique de
développement (perdus avec la première machine) : il ne garde que la conception retenue et les
faits **vérifiés sur le matériel**. Le code a été régénéré le 2026-12-13 à partir de ce
document : tout le code doit être revalidé sur le matériel (voir « Validation »).

**Nom** : Trotalink, anciennement TapisBridge (renommé le 2026-12-16, avant toute publication ;
nom choisi après recherche TMview / WIPO, domaines et GitHub libres). Restent volontairement :
le dossier `tapis-bridge` du dépôt local, les espaces NVS `tapis` et `ident` (réglages et sel
gardés), les UUID Bluetooth `7a1b…` et l'identifiant de l'app Connect IQ, le nom du champ
« Etape tapis », et l'hôte `tapisbridge` encore accepté par le relais (adresses déjà configurées).
Passage d'une carte TapisBridge à Trotalink : un ancien relais refuse le nouveau paquet (nom de
projet et en-tête changés), donc flasher d'abord la carte principale par USB, puis le relais par
`tools/flash_relais.py`, et installer le champ recompilé (l'authentification du code montre passe
de « TBAUTH1 » à « TLAUTH1 »). **La montre ne retrouve pas l'ancien footpod** (vérifié le
2026-12-16 sur l'Epix Pro, malgré la même adresse et les clés gardées en NVS) : supprimer le
capteur « TapisBridge » et ajouter « Trotalink ». Le champ recompilé se reconnecte et s'authentifie
avec le code montre déjà saisi. La page ressaisit le code d'accès une fois (appareils et commandes
signées depuis le 2026-12-16, voir Réglages et accès).

## But

Un boîtier qu'on alimente et qu'on oublie, entre la montre et le tapis :

1. il lit la vitesse du tapis et la présente à la montre comme un **footpod** Bluetooth, pour que
   les activités « Tapis de course » aient une allure et une distance justes ;
2. il **fait suivre au tapis l'entraînement lancé sur la montre** (cibles d'allure ou de FC),
   ou une séance saisie sur la page web ;
3. il sert une **page web** : tableau de bord (vitesse, FC, cadence, distance, graphiques),
   gros bouton STOP, alertes avant accélération, réglages, mises à jour.

Usage visé : on allume le tapis, on lance un entraînement sur la montre, le tapis suit. Pause,
STOP ou clé retirée au tapis → la bande s'arrête, le footpod envoie 0, la pause automatique de la
montre met l'activité en pause (vérifié le 2026-12-16 sur l'Epix Pro, Auto Pause « Si arrêté »), **sauf pendant un
entraînement structuré** (voir Montre Epix Pro) : le chrono continue, l'arrêter à la main.
Relance à la console → l'entraînement reprend. Aucune interaction obligatoire avec le boîtier.

## Matériel

| Élément | Détail |
|---|---|
| Montre | Garmin Epix Pro Gen 2, 47 mm (`epix2pro47mm` dans Connect IQ) |
| Tapis | Decathlon Domyos T900D, Bluetooth FTMS |
| Carte principale | **ESP32-C3 Super Mini** (GERUI, 4 Mo, USB-C) — seule cible du code régénéré |
| Relais | 2e ESP32-C3 Super Mini, relié en UART : champ de données montre, Wi-Fi, page web, mises à jour |
| Anciennes cartes | 2 XIAO ESP32-C3 avec la version « liaison Wi-Fi » d'origine (code perdu), non ciblées |
| Version finale | Waveshare ESP32-S3-Touch-LCD-4 + un C3 relais dans le même boîtier (pas commencé) |
| Alimentation | port USB de la console du tapis : vérifié le 2026-12-16 (31 min tapis au repos sans coupure ; tapis éteint → boîtier éteint, rallumé → tapis prêt et page de retour en ~70 s, réglages gardés). Posé sur la console : signal du tapis −61 à −67 dBm (contre −85 à −115 à ~2 m, coupures et 15 essais de connexion) |

**Pourquoi deux puces** (mesuré) : la montre n'accepte **qu'une seule liaison Bluetooth avec une
même puce**. Le footpod + la FC occupent cette liaison avec la carte principale ; le champ de
données Connect IQ doit donc parler à une autre puce, le relais. Une autre adresse sur la même
puce ne suffit pas.

Câblage entre les cartes (UART, **460 800 bauds** depuis la répartition du 2026-12-14, 8N1) :

| Relais | Carte principale |
|---|---|
| TX GPIO1 (broche « 1 ») | RX GPIO0 (broche « 0 ») |
| RX GPIO0 | TX GPIO1 |
| GND | GND |
| 5V | 5V (une seule alimentation USB) |

Les quatre fils sont du même côté de la Super Mini (5V, G, …, 1, 0). Le firmware utilise
l'UART1 sur GPIO0/1 (ni broches de démarrage, ni sortie de la ROM ; GPIO20/21 marquées RX/TX
recevaient la sortie de la ROM au démarrage). GPIO2 évitée : broche de démarrage. La console
passe par l'USB intégré (USB-Serial-JTAG). Bouton BOOT = GPIO9.

Voyant bleu (GPIO8, allumé à l'état bas ; la LED rouge est le témoin d'alimentation) :
- carte principale : éteint = tapis non trouvé ; 1 éclat/s = tapis connecté ; fixe = la carte
  commande la bande ; 10 Hz = mise à jour ou alerte avant accélération/départ ;
- relais : éclat de 150 ms à chaque étape reçue de la montre ; 10 Hz pendant une mise à jour ;
  fixe 3 s = code d'accès effacé (bouton BOOT du relais tenu 10 s : efface le code et remet le
  mot de passe d'origine du point d'accès) ; 2 Hz = configuration Wi-Fi par Bluetooth (appui court).

Développement — relais sans le brancher : `python tools\flash_relais.py COM5 relay\.pio\build\c3mini\firmware.bin`
(python de `penv`), par l'USB de la carte principale puis l'UART. Refusée si la bande tourne ou si
l'image n'est pas signée (clé de `tools/signer.py`, la même que celle de l'image du relais en marche).
Les deux cartes doivent avoir la même vitesse d'UART (`LINK_BAUD`) : en changeant cette vitesse,
flasher d'abord le relais par cet outil (ancienne carte principale), puis la carte principale par USB.

## Architecture

```
 Tapis T900D ◄──FTMS 0x1826 (central)── CARTE PRINCIPALE ──RSC 0x1814 (périphérique)──► Montre
                                         │  ▲                                           │
                                         │  └── FC 0x180D lue sur la même liaison ◄──────┘
                                         │      (diffusion FC de la montre)
                     UART 460 800 bauds : étapes ↑, état/journal/historique ↓, actions de la page ↑,
                                         │          mise à jour de la carte principale ↑
                                       RELAIS ◄── service « étape » (périphérique) ── champ de
                                         │                                           données CIQ
                     Wi-Fi « Trotalink » / maison → page web (téléphone, tablette)
```

**Répartition** (2026-12-14) : la carte principale garde tout ce qui touche à la bande et à la
sécurité (tapis, footpod, FC, calculs) ; le relais prend le Wi-Fi, la page, le code d'accès,
l'historique, le journal et les mises à jour. Raison : avec Wi-Fi + 3 liaisons Bluetooth + TLS,
la carte principale n'avait plus que 3 Ko de RAM libre et se figeait. La sécurité ne dépend
jamais du relais : sans lui, la page est muette mais la console, la clé et BOOT arrêtent la bande.

### Carte principale (`src/`)

- `ble_core` : NimBLE, scan partagé (une seule recherche à la fois), scan à 30 % du temps
  (fenêtre 30 ms / intervalle 100 ms), réglé quand le Wi-Fi était sur cette carte (un scan
  continu l'empêchait de finir ses connexions) ; pourrait être augmenté. Adresse publique fixe
  (une adresse aléatoire fait perdre l'appairage de la montre).
- `ble_treadmill` : client FTMS. Cherche le service 0x1826 (le T900D n'annonce pas de nom),
  lit Feature et Supported Speed Range, s'abonne à Treadmill Data, Status et Control Point.
  Commandes Control Point une par une (on attend l'indication de réponse, 3 s max).
  À la déconnexion : oubli de toute consigne, commande suspendue, nouvelle recherche.
- `ble_footpod` : serveur RSC + Device Information + Battery, nom « Trotalink »,
  annonce toutes les 100 ms (une Garmin rate une annonce à 1 s), appairage chiffré avec
  bonding stocké en NVS. Mesure 1 fois par seconde. **Envoie dès la connexion** et ne remet
  jamais l'abonnement à zéro à la reconnexion (bug d'origine : la montre coupait au bout de 40 s).
- `ble_hr` : lit la FC 0x2A37 **sur la liaison ouverte par la montre** (GATT client sur une
  connexion où l'ESP32 est périphérique). Se réabonne si plus de mesure depuis 10 s (nouvel
  essai toutes les 60 s). Ceinture cardio : pas encore codée (voir À faire).
- `control` : le chef d'orchestre, tick 100 ms. Combine séance web (`workout`) ou suivi montre
  (`watchfollow`), `pacer`, `hrreg` et `safety`, et envoie les commandes au tapis.
- `essai` (composant pur, `components/essai`) : assistant « Essai du matériel »
  (`specs/scenario-essai-materiel.md`), parcours Tapis (T1–T17) et Montre (préparation, M1–M8),
  lancé depuis l'onglet « Essai » de la page (`/api/essai` : start `parcours=tapis|montre|deux`,
  answer, skip, resume, abort, ping). Mode `MODE_ESSAI` dans `control` : séances, suivi et mises à
  jour refusés pendant l'essai. Résultats vers le relais en `MSG_ESSAI` (9), servis par
  `GET /api/essai` ; la page construit le rapport `trotalink-essai/1`, déposé par
  `docs/deposer.html` (formulaire GitHub, action qui ouvre la PR après l'étiquette `essai-accepte`).
- Identification (spec § 5) : sel de 16 octets en NVS (`ident`/`salt`) ; tapis = `t-` + HMAC(sel,
  adresse + numéro de série lu en 0x180A) ; montre = `m-` + HMAC(sel, empreinte du message 'I' du
  champ), à défaut adresse d'identité de la montre si publique ou statique, sinon aucun. Ni adresse
  ni numéro de série ne sortent de la carte.
- `relay_link` : UART (`uartlink`), étapes, présence du relais, PING (empreinte + version de
  l'image). Une nouvelle image est validée après 30 s de marche.
- `remote` : état JSON vers le relais 2 fois par seconde, événements du journal, points
  d'historique, actions de la page (`MSG_CALL` : stop, séance, reprise, suivi, réglages,
  `can_update`), commandes de console pour le relais.
- `settings` : réglages en NVS. `console` : commandes série. `led` : voyant.

### Relais (`relay/`)

Projet PlatformIO séparé, qui partage `components/`.
- `main.c` : périphérique BLE « TrotalinkStep » (service « étape » vérifié puis transmis par
  l'UART), voyant, bouton BOOT (10 s : code et mot de passe du point d'accès d'origine).
- `mainlink` : UART, cache de l'état de la carte principale, appels de la page vers elle,
  validation d'une nouvelle image (PING reçu dans les 30 s, sinon retour arrière).
- `web` + `web/` : page, API JSON, garde (hôte, en-tête anti-CSRF, code). `net` : Wi-Fi maison
  + point d'accès, mDNS. `auth` : code d'accès. `applog` / `history` : journal et historique.
- `bundle` : installe le paquet unique (relais puis carte principale par l'UART, chaque partie
  sautée si identique à ce qui tourne). `ghupdate` : vérification et installation depuis les
  releases GitHub (Wi-Fi maison).
- « Garder l'écran allumé » (page, onglet Course, **vérifié sur iPhone le 2026-12-26**, écran resté allumé et musique non coupée) : `navigator.wakeLock`
  n'existe qu'en https, donc lecture d'une vidéo (`wakeSync`). Chromium : flux d'un canvas, sans son. Safari : vidéo de 20 s avec son
  silencieux non coupé et sans `loop` (règles lues dans WebKit, `shouldDisableSleep`), fabriquée par `tools/veille_video.py` (constante
  `VEILLE`), `audioSession` « ambient » pour ne pas couper la musique ; un toucher de l'écran est nécessaire après chaque ouverture.
  Choix par appareil (`tl_veille`, décoché d'origine). Actif bande en marche, en séance, ou suivi avec la montre connectée.
- Objectif de FC sur le graphique (2026-12-27, demandé par l'utilisateur ; vérifié sur PC avec une vraie course, **à vérifier en
  course**) : `hist_goal` (carte principale) joint la fourchette de l'étape à chaque point (montre : bas et haut ; séance web : cible
  seule, bas = haut ; 0 : pas de cible FC). Le relais ne garde que les changements (`history_goals`, 92 au plus, 552 octets),
  servis par `/api/hist` (`c` : [début, bas, haut], absent d'une réponse pleine de points). Page : zone verte et cible en pointillés, étape par étape.
- `quiet` + composant pur `netfilter` (v0.3.3 ; **vérifié le 2026-12-25** : 3 envois par la page réussis sur 3, dont un montre connectée et page ouverte sur le téléphone ; page quittée en plein envoi : redémarrage, ancienne version gardée, liaisons revenues seules ; v0.3.3 publiée et **installée depuis GitHub** dans ce mode le même jour, les deux cartes validées ; transfert de `flash_relais.py` abandonné par le PC : Bluetooth revenu seul après 16 s, tapis prêt 4 s plus tard) : silence pendant
  une mise à jour par la page ou GitHub. Cause : le relais devenait sourd, ses 8 tampons de réception Wi-Fi pris par les
  demandes en attente (mesuré le 2026-12-25 ; 4 envois sur 5 échoués, le 5e réussi page muette). `bundle_prepare` : accord
  de la carte principale (`/api/update_begin`), puis Bluetooth arrêté, paquets des autres appareils jetés à l'entrée de lwIP
  (`LWIP_HOOK_IP4_INPUT`, `quiet_hook.h` ; envoi : la seule connexion d'envoi ; GitHub : l'appareil qui l'a lancée, HTTPS et
  DNS), point d'accès ou Wi-Fi maison inutile coupé, économie d'énergie Wi-Fi arrêtée. On n'en sort que par un redémarrage,
  échec compris (cause gardée en NVS `maj`/`err`, redite au journal). Toute commande sauf `/api/stop` : 409 « mise a jour en
  cours » ; bouton BOOT du relais sans effet. La page n'envoie aucune demande pendant l'envoi (`upLocal`, vérifié dans le
  navigateur). Serveur web : 3 connexions en attente au lieu de 5.
- RAM du relais (2026-12-25) : recherche GitHub descendue à 344 octets libres. Tampons rares pris à l'usage (copie d'une
  mise à jour 4 Ko, calcul de l'empreinte, résultats d'essai 3 Ko, liste des réseaux 1,8 Ko : ~13 Ko rendus), recherche
  automatique seulement au-dessus de 42 Ko libres (10 min au plus). **Mesuré le 2026-12-25**
  (v0.3.2-3-g466ab23) : 11 428 octets au plus bas, 7 recherches réussies sur 7, dont 6 montre et champ connectés et page
  ouverte (téléphone et PC).
- `captive` : portail captif (DNS du point d'accès : tout nom → 192.168.4.1 ; `web` renvoie
  toute adresse étrangère ou chemin inconnu vers la page) : la page s'ouvre seule sur le téléphone.
- `provision` : configuration du Wi-Fi maison par Bluetooth (composant
  `espressif/network_provisioning`, app « ESP BLE Provisioning », appareil `PROV_Trotalink`,
  sécurité 1, code de possession = mot de passe du point d'accès). **Démarrage à part** : le
  gestionnaire prend le Wi-Fi et NimBLE, donc pas de page ni de service « étape » ; il enregistre le
  réseau dans nos clés NVS puis redémarre. **Puissance Wi-Fi bridée à 8,5 dBm comme dans `net`**
  (antenne de la Super Mini) : à pleine puissance, la box ne répondait jamais à l'authentification
  (motif 2, app « Authentication error », vérifié le 2026-12-16). 5 essais de connexion puis échec
  rapporté à l'app ; résultat et motif Wi-Fi écrits au journal au démarrage suivant. Au 1er démarrage sans Wi-Fi maison (3 min, une fois),
  appui court sur BOOT du relais ou bouton de la page (5 min), refusé si la bande tourne.
- `watchauth` : « code montre » facultatif (voir Messages).
- `jlog` + composant `journal` : journal des séances (événements, points vitesse / consigne / FC toutes les 2 s en
  course) dans les 128 Ko libres en fin de flash (0x3E0000, après `ota_1`, hors table des partitions :
  `esp_partition_register_external`), secteurs de 4 Ko en anneau, ~16 h. Une séance par départ de course (HIST_RESET)
  s'il y a eu des points, une au démarrage du relais. Secteur suivant effacé d'avance, bande arrêtée depuis 1 min
  (un effacement bloque la puce ~50 ms). Effacé par la remise à zéro. `GET /api/journal` (liste, G_AUTH) et
  `?seg=3,5` (texte). Heure : `?now=` de la page sur `/api/state` (prise à plus de 30 s d'écart), ou SNTP
  (`pool.ntp.org`) sur le Wi-Fi maison, 1 min après la connexion et bande arrêtée, puis une fois par jour ; enregistrée
  dans le journal. Page, onglet Journal → « Séances enregistrées » : choix des séances, explication, texte masqué
  (réseau, IP sauf 192.168.4.1, appareils, profils ; FC toutes les 10 s, moins souvent au-delà de 60 000 caractères),
  fichier, ou issue GitHub (`.github/ISSUE_TEMPLATE/probleme.yml`, champs `explication` et `journal` préremplis par
  l'adresse jusqu'à 7 000 caractères, sinon journal copié pour être collé).
### Champ de données Connect IQ (`garmin/stepfield/`)

Champ « Etape tapis » à ajouter sur un écran de l'activité Tapis de course. Lit l'étape en cours
et la suivante (`Activity.getCurrentWorkoutStep()` / `getNextWorkoutStep()`), les convertit,
et les écrit au relais à chaque changement et toutes les 5 s (après l'authentification si un
« code montre » est saisi dans ses paramètres, app Garmin Connect). Affiche l'état de la liaison,
la cible convertie et un compteur d'envois. Journal sur la montre : `GARMIN\APPS\LOGS\STEPFIELD.TXT`
(le fichier doit exister pour que la montre y écrive ; la montre le renomme en `.BAK` quand il est plein).
Lignes précédées de l'heure de la montre ; une ligne à chaque démarrage du champ (« profil enregistré »,
donc à chaque entrée dans l'activité), connexion, changement d'étape, envoi impossible ou sans réponse.

### Composants purs (`components/`, testés sur PC, sans Bluetooth ni écran)

`ftms`, `footpod`, `safety`, `pacer`, `hrreg`, `workout`, `watchstep`, `watchfollow`, `course`, `essai`, `link`, `sha256`, `pageauth`, `journal`, `fwsign` (partie pure : blocs de signature, versions ; la
vérification RSA est sur la carte).
Code ESP-IDF partagé par les deux cartes : `uartlink` (sources dans `src/`, hors tests PC).

## Faits vérifiés sur le matériel

### Tapis T900D (FTMS)

- Plage de vitesse lue : **1,00 à 18,00 km/h, pas 0,10**. Le firmware utilise la valeur lue.
- Treadmill Data 4 fois par seconde. La vitesse envoyée est la **consigne**, pas la vitesse réelle
  de la bande : la bande la rejoint ensuite.
- **Rampe mesurée** : ~2 s puis ~0,5 km/h/s dans les deux sens (8→12 : 10 s ; 4→18 : 30 s ;
  18→4 : 30 s). Modèle retenu : **0,45 km/h par seconde**, sans délai.
- **Distance par tranches de 100 m** : inutilisable, la carte calcule la distance elle-même.
- FC à 0 quand le tapis n'a pas de capteur (0 = pas de mesure). Le tapis capte aussi la
  diffusion FC de la montre.
- Request Control accepté sans manipulation.
- **Une consigne de vitesse sur tapis arrêté est acceptée mais la bande ne part pas** : il faut
  Start/Resume (0x07), la bande part à 1 km/h, puis Set Target Speed.
- Stop (0x08 param 1) : arrêt, réponse en ~30 ms.
- **Le T900D renvoie nos propres consignes en Status 0x05** (contrairement à la spécification).
  `safety` reconnaît cet écho (même valeur, moins de 3 s) ; sinon c'est un geste à la console.
- « + » / « − » / Stop à la console et clé retirée arrivent en Status : la commande est suspendue.
- Si l'ESP32 s'éteint, **la bande garde sa dernière vitesse**. Seuls la console et la clé de
  sécurité arrêtent alors la bande : la clé doit toujours être accrochée.
- Le tapis n'accepte qu'une connexion : l'app Domyos / Kinomap doivent être fermées.

### Formats (spécification FTMS 1.0 + GATT Specification Supplement)

- Treadmill Data 0x2ACD, flags uint16 : bit 0 à **0** = vitesse présente (uint16, 0,01 km/h) ;
  b1 vitesse moyenne uint16 ; b2 distance **uint24 en m** ; b3 inclinaison sint16 0,1 % + angle
  sint16 ; b4 dénivelé + / − uint16 ×2 ; b5 allure instantanée ; b6 allure moyenne ; b7 énergie
  uint16 + uint16 + uint8 ; b8 FC uint8 ; b9 MET uint8 ; b10 temps écoulé uint16 ; b11 temps
  restant uint16 ; b12 force sint16 + puissance sint16. Allures : uint16 dans le GSS
  (**À VÉRIFIER** si un message est rejeté : la FTMS 1.0 les décrivait en uint8). Un message
  dont la longueur ne correspond pas aux flags est rejeté en entier (et affiché en hexa).
- Control Point 0x2AD9 : 0x00 Request Control, 0x02 vitesse uint16, 0x03 inclinaison sint16
  0,1 %, 0x07 Start/Resume, 0x08 Stop/Pause (1 = stop, 2 = pause). Réponse 0x80, opcode,
  résultat (1 = OK).
- Status 0x2ADA : 0x02 arrêt/pause par l'utilisateur, 0x03 clé de sécurité, 0x04 démarré par
  l'utilisateur, 0x05 consigne de vitesse, 0x06 consigne d'inclinaison, 0xFF contrôle perdu.
- RSC Measurement 0x2A53 : flags (b1 distance, b2 course), vitesse uint16 1/256 m/s, cadence
  uint8, distance uint32 0,1 m. RSC Feature **0x0006**. Recette reprise de QZ (qdomyos-zwift) :
  **cadence envoyée par jambe** (la montre la double), statut « course » au-dessus de 7 km/h.

### Montre Epix Pro Gen 2

- Appairage footpod : Paramètres → Capteurs et accessoires → Ajouter → Foulée → « Trotalink ».
  Liaison stable ; reconnexion seule après redémarrage de l'ESP32.
- Allure juste en vitesse stable (12 km/h → 5:00 /km, 8 km/h → 7:30, mesuré le 2026-12-16) et
  pendant les changements grâce au modèle de rampe. À 4 km/h la montre affiche **15:10** au lieu de
  15:00 (facteur d'étalonnage 100,0) : affichage de la montre aux allures très lentes, le boîtier
  envoie bien 4,00 km/h ; rien à corriger.
- Auto Pause pendant un **entraînement structuré : ne se déclenche pas** (2026-12-18, étape « retour au calme » :
  footpod à 0 vu par la montre 28 s puis 30 s, alerte d'allure lente mais pas de pause). Cohérent avec plusieurs
  messages du forum Garmin (Forerunner, fēnix : coupée dans les entraînements) ; étape active non essayée. Un champ
  de données ne peut pas mettre l'activité en pause.
- Auto Pause en activité Tapis de course : **fonctionne** (essai du 2026-12-16) quand le footpod
  tombe à 0 (8,8 s après l'arrêt de la bande depuis 4 km/h).
- **FC pendant l'activité** : Paramètres Course tapis → Diffusion de la FC → Activé. La FC arrive
  alors sur la liaison du footpod pendant toute l'activité. Une diffusion lancée hors activité
  s'arrête seule au bout de ~3 min.
- Champ de données : la lecture de l'étape **fonctionne dans un champ de données** (contrairement
  à la documentation). Il faut accepter une fois la demande « connexion ouverte » (✓).
- Unités lues par le champ :

| Cible Garmin Connect | Valeurs lues | Conversion |
|---|---|---|
| Allure 5:30–6:00 /km | 2,778 / 3,030 | m/s × 3,6 = km/h (type 0, vitesse) |
| FC personnalisée 120–130 | 220 / 230 | − 100 = bpm (type 1) |
| Zone de FC 2 | 2 / 0 | n° de zone → bpm avec les zones de la montre |
| Cadence 120–130 pas/min | 60 / 65 (type 3) | ignorée |
| Zone de puissance 1 | 1 / 0 (type 4) | ignorée |
| Aucune | 0 / 0 | — |

  Durées : secondes ou mètres. `getNextWorkoutStep()` renvoie parfois « rien » pendant ~1 s.
  En pause, le chrono est rapporté « arrêté » et non « en pause » (traités pareil).

## Messages

### Étape montre → relais → carte principale (`components/watchstep`, 20 octets, LE)

**20 octets au plus** : la montre refuse les écritures BLE plus longues (« long writes are not
supported », vérifié avec la v2 de 24 octets).

| Octet | Contenu |
|---|---|
| 0 | `0x54` ('T') |
| 1 | version = 3 |
| 2 | numéro de séquence |
| 3 | b0 entraînement actif, b1 étape suivante valide, b2–3 réservés (0), b4–7 chrono : 0 absent, 1 arrêté, 2 en pause, 3 en marche |
| 4 | index de l'étape en cours |
| 5 / 12 | étape en cours / suivante : b0–3 type de cible (0 aucune, 1 vitesse, 2 FC), b4–7 type de durée (0 ouverte/Lap, 1 temps s, 2 distance m) |
| 6–7 / 13–14 | cible basse (vitesse 0,01 km/h ou FC bpm) |
| 8–9 / 15–16 | cible haute |
| 10–11 / 17–18 | durée (s ou m) |
| 19 | CRC-8 (poly 0x07, init 0) des octets 0 à 18 |

### Authentification champ de données → relais (`watchauth`, facultative)

Caractéristique 7a1b0003-… du service « étape » : lecture = défi de 8 octets (aléatoire, nouveau à
chaque connexion et après chaque échec) ; écriture = 8 premiers octets de
HMAC-SHA256(code montre, "TLAUTH1" + défi). Code montre choisi dans la page (Réglages → Montre,
NVS du relais) et saisi dans les paramètres du champ (propriété `watchCode`). Avec un code, les
étapes d'une connexion non authentifiée sont refusées (erreur ATT 0x08) ; 5 échecs = déconnexion et
attente de 30 s, 1, 2… 16 min pour toutes les connexions. Un changement de code oblige la connexion en
cours à se réauthentifier ; le champ réessaie seul (3 s après une erreur, 15 s après un code faux,
3 essais).
Sans code, tout est accepté (comportement d'avant). Le message d'étape ne change pas. Vecteur de
test commun : code « tapis42 », défi 01…08 → `015ea5953c39df1c` (test PC `test_sha256` et test
Connect IQ `AuthTest.mc` dans le simulateur).

### État du boîtier → champ de données (`ws_status_encode`, 4 octets, depuis le 2026-12-22)

Caractéristique 7a1b0005-… du service « étape », lue par le champ toutes les 3 s quand il n'a rien à envoyer :
`0x53` 'S', version 1, drapeaux (b0 état de la carte principale de moins de 3 s, b1 tapis prêt, b2 départ refusé
faute de tapis : `wf.notm`, b3 suivi de la montre), CRC-8. Le relais les tire de l'état JSON (`mainlink_watch_status`).
Le champ affiche « Tapis non connecté » en rouge (b0 et pas b1), puis « Relancez le chrono » (b2). Profil refusé à 4
caractéristiques : le champ se réenregistre avec 3 (sans cet état). Vecteur commun : drapeaux 0x0B → `53010bbd`
(`test_link` et `AuthTest.mc`).

### Identification montre → relais → carte principale (`ws_ident_*`, 20 octets)

Caractéristique 7a1b0004-… du service « étape », écrite une fois par connexion après
l'authentification (`WatchIdent.mc`) : `0x49` 'I', version 1, partie centrale du numéro de pièce
(5 car., « 00000 » si inconnue), firmware u16 LE (majeur × 100 + mineur), 8 premiers octets de
SHA-256(uniqueIdentifier) calculés sur la montre, 2 octets à 0, CRC-8. Trame UART `0x03 IDENT`
(relais → principale), renvoyée toutes les 10 s tant que la montre est connectée. Vecteur commun :
pièce B4313, firmware 19.15, uid « tapis-uid-test » → `490142343331337b073402ccec92f5035200000f`
(test PC `test_watch_ident` et test Connect IQ dans le simulateur).

### UART (`components/link`)

Trame : `A5 5A type len payload… crc16` (CRC-16/CCITT-FALSE sur type, len et payload, LE).
Un octet abîmé ne fait perdre qu'une trame.

| Type | Sens | Contenu |
|---|---|---|
| 0x01 STEP | relais → principale | message d'étape (20 octets) |
| 0x02 HELLO | relais → principale, 1/s et avant le 1er message d'une nouvelle connexion du champ | version u16, état BLE u8, messages reçus u16, empreinte 8 octets, n° de connexion du champ u8, mise à jour en cours u8 (15 octets, 14 avant la v0.3.3 ; une nouvelle connexion efface l'identification de la montre) |
| 0x03 IDENT | relais → principale, 1/10 s | message d'identification de la montre (20 octets), tant qu'elle est connectée |
| 0x10 PING | principale → relais, 1/s | empreinte 8 octets + version texte (valide une nouvelle image du relais) |
| 0x20 OTA_BEGIN | l'une → l'autre | taille u32 (le récepteur refuse si la bande tourne : statut 6) |
| 0x21 OTA_DATA | | offset u32 + ≤ 240 octets |
| 0x22 OTA_END | | — (le récepteur vérifie, puis redémarre sur la nouvelle image) |
| 0x2F OTA_ACK | récepteur → émetteur | statut u8 (0 OK), offset u32, puis la raison d'un refus en texte (≤ 95 car. ; signature, version, bande en marche…), affichée par la page et la console |
| 0x30 MSG | les deux | message long découpé : genre, id, n° de part, b0 dernière part, puis ≤ 246 octets |

Messages longs (`link_msg_*`) : 1 STATE (JSON de l'état, principale → relais, 2/s), 2 EVENT (ligne
du journal), 3 HIST (point d'historique, 11 octets : temps, bande, consigne, FC, fourchette de FC ; 9 avant la v0.3.4), 4 HIST_RESET, 5 CALL (action de la page :
chemin\0corps, relais → principale), 6 RESULT (`{"ok":..,"msg":..}`), 7 CMD / 8 CMD_RESULT
(commandes de console de la carte principale exécutées par le relais : `code_efface`, `wifi`…),
9 ESSAI (résultats de l'essai du matériel, principale → relais, à chaque changement et toutes les 10 s),
10 PROF (profils par montre en JSON, principale → relais, à chaque changement et toutes les 10 s, servis par
`GET /api/profiles`). Commande 7 `champ_refuse <n° de connexion>` (ignorée si ce champ est déjà parti ; principale → relais, sans attente) : le relais déconnecte
le champ et refuse son adresse 60 s.

Paquet de mise à jour `trotalink-vX.Y.Z.bin` (`tools/make_bundle.py`) : « TLBUNDL1 », taille
du relais u32, taille de la carte principale u32, puis les deux images. Le relais le lit au fil
de l'eau (envoi depuis la page ou téléchargement GitHub), vérifie le nom de projet de chaque
image et saute celle qui est identique à ce qui tourne (`app_elf_sha256`).

**Images signées** (2026-12-16) : RSA-3072 PSS, bloc Secure Boot V2 d'espsecure, **sans secure boot
matériel ni eFuse**. Vérification **maison** (`components/fwsign`, appelée après `esp_ota_end` et
avant `esp_ota_set_boot_partition`, dans `uartlink` et `bundle`), pas l'option
`CONFIG_SECURE_SIGNED_ON_UPDATE_NO_SECURE_BOOT` d'ESP-IDF (vérifié dans ses sources : elle ne compare
que le 1er bloc à la clé de l'image en marche, donc ni clé de secours ni changement de clé ; ne pas
l'activer). Une image est acceptée si un de ses blocs (jusqu'à 3) est signé par une clé de
`components/fwsign/trusted_keys.inc` (écrit par `tools/cles.py confiance` d'après `keys/*_pub.pem` :
clé du projet + clé de secours hors ligne) ou par la clé du 1er bloc de l'image en marche. Aussi
refusée : version publiée (`vX.Y.Z`) plus ancienne que celle en marche (versions sans numéro non
comparées). Chaque carte vérifie elle-même (le relais son image, la carte principale celle que le
relais lui transmet). Le bootloader ne vérifie rien : le flash USB reste libre. Format vérifié le
2026-12-16 sur une image signée : n et signature en petit-boutiste, sel PSS de 32 octets, empreinte
de clé = SHA-256 des 776 octets de la clé du bloc (= `espsecure digest-sbv2-public-key`), test PC
`test_fwsign` (bloc réel). PlatformIO ne signe pas sans secure boot : `tools/signer.py` (script post)
ajoute `--secure-pad-v2` et signe `firmware.bin` avec `TROTALINK_SIGNING_KEY` ou
`keys/trotalink_signing_key.pem` (ignoré par git). CI : la compilation ne voit pas la clé ; le job
`signature` (tags `v*`, environnement GitHub protégé `release`, secret `TROTALINK_SIGNING_KEY` de
cet environnement) signe les images, fait le paquet et les images USB. Actions fixées par SHA, paquets Python
par version et empreinte (`requirements/` ; esptool n'existe qu'en source, donc `build.txt` d'abord).
`make_bundle.py` refuse une image non signée et vérifie la clé si `keys/trotalink_signing_pub.pem`
existe. Les cartes d'avant la signature acceptent n'importe quelle image.
## Comportement

### Sécurité (non négociable)

- Vitesse plafonnée par la limite utilisateur, elle-même plafonnée par le max lu sur le tapis.
  6 km/h par défaut ; la limite est **mémorisée en flash** (changement par rapport à la 1re
  version, où elle revenait à 6 au redémarrage) pour permettre l'usage sans la page.
- Toute hausse de **0,5 km/h ou plus** est annoncée **5 s avant** (écran orange, bips) ;
  le départ de la bande aussi. Les baisses partent tout de suite.
- FC absente, à 0, incohérente ou vieille de plus de 5 s : la vitesse ne bouge plus.
- Perte de liaison avec le tapis : séance suspendue, aucune consigne renvoyée à la
  reconnexion. Perte des étapes de la montre > 15 s : vitesse gardée, suivi en attente,
  reprise automatique quand les étapes reviennent.
- Geste à la console (vitesse, stop, clé) : la commande est **suspendue**, le firmware ne se
  bat jamais avec l'utilisateur.
- STOP : gros bouton de la page, bouton BOOT de la carte, commande `stop`, console et clé (pendant une mise à jour : console et clé seulement, le tapis est déconnecté). Un arrêt ou une pause
  sans réponse du tapis est renvoyé toutes les 3,5 s (3 fois, 20 s au plus ; `stopcheck_t`), sauf si un départ est
  demandé (boîtier ou console) ; puis le journal dit d'utiliser la console. La page répète aussi son STOP (3 × 3,5 s).
- Départ impossible au moment de l'envoi (tapis pas prêt, mise à jour en cours) : séance ou suivi remis en
  attente, jamais « en marche » sur une bande arrêtée. Un départ ou une vitesse encore dans la file est jeté si la commande
  est suspendue entre-temps, et la file est vidée à la reconnexion. Juste avant l'envoi, la vitesse est ramenée à la
  limite du moment, et une hausse due à la FC (FC de plus de 5 s) ou à la montre précédente est remplacée par la
  vitesse d'avant. `vitesse` et `demarrer` à la console série : 5 s
  d'alerte comme le reste.
- Tapis non connecté (ou pas prêt) : aucun départ ni reprise par la montre, ni de compte à rebours, ni de bouton
  Reprendre ; journal « Depart refuse : tapis non connecte », `wf.notm` → bandeau rouge sur la page et message sur la
  montre. Il faut ensuite voir le chrono arrêté (avant ou après le retour du tapis) puis relancé, tapis prêt (même règle que l'armement).
  **Vérifié le 2026-12-22** (v0.3.1-2-gd2485b7, Epix Pro, deux fois) : chrono lancé tapis éteint → refus, bandeau rouge
  sur la page et « Tapis non connecté » en rouge sur la montre ; tapis prêt → arrêt puis relance du chrono → 5 s
  d'alerte, départ à 4 km/h ; pause au chrono → pause de la bande. Journal des séances lu par la page (heure par
  Internet et par la page, masquage). Texte d'un événement : 87 caractères au plus (`applog`, `text[88]`).
- Pas de démarrage de la bande sans action explicite : bouton de la page, ou chrono de la
  montre **lancé après l'armement** (un chrono qui tournait déjà ne lance rien, même si le 1er
  message de la montre arrive après l'armement : il faut le voir arrêté puis relancé), ou démarrage
  à la console.
- Mise à jour refusée si l'image n'est pas signée par une clé de confiance, si elle est plus
  ancienne que la version en marche, si la bande
  tourne ou si une séance est en cours ; pendant la réception de
  sa nouvelle image, la carte principale refuse séance, reprise et suivi (le STOP reste accepté).
  Depuis la v0.3.3, dès le début (`control_update_begin`) : ses liaisons avec le tapis et la montre sont coupées, étapes,
  réglages, profils et commandes de console (sauf `etat`, `stop`, `journal`) refusés ; elles reviennent quand le relais
  annonce la fin (HELLO, octet 14) ou après 15 s sans nouvelles (reprises s'il annonce ensuite que ça continue ; PC muet
  15 s pendant `flash_relais.py` : transfert abandonné). **Limite acceptée** : la bande n'est plus vue pendant ce
  temps ; lancée à la console, elle n'arrête pas la mise à jour (console et clé restent les seuls arrêts).
- Essai du matériel : liste de départ obligatoire (clé, bande vide, Stop à portée, applis
  fermées), vitesse d'essai ≤ 4 km/h (et ≤ limite effective), inclinaison ≤ 2 %, alerte de 5 s
  avant chaque départ ou hausse, STOP et BOOT toujours actifs. Geste à la console **non demandé**
  par l'étape en cours → essai interrompu. Question sans réponse 60 s ou page muette 15 s, bande
  en marche → arrêt et pause. **Exception voulue** à la règle de suspension : après un geste
  console **demandé** par une étape (« + », Stop, Start, clé), la consigne suivante du moteur lève
  la suspension de `safety` (toujours ≤ 4 km/h, alerte de 5 s avant une hausse) ; un STOP de la
  page hors de l'étape T14, ou BOOT, termine l'essai.

### Séance web (`workout`)

Paliers en durée avec une vitesse (« 10.3 »), une allure (« 5:50 ») ou une cible FC
(« fc 135 », départ, min, max). Préréglages : Test court, Seuil, Base (38:00 fc 135, départ
9,5, 8 à 11,5 km/h), Test FC, Test répétitions, Anaérobie (générateur de répétitions).
Le temps s'arrête pendant une suspension ; « Reprendre » relance après 5 s d'alerte.

### Suivi de la montre (`watchfollow`)

- Armement : bouton « Suivre la montre », ou automatiquement si « démarrage par la montre » est
  coché (réglage mémorisé ; réarmement après chaque course).
- Chrono lancé : 5 s d'alerte puis départ de la bande. Au passage armé → départ (`control_on_step`, à la réception
  de l'étape) : nouvelle séance du journal et de l'historique, distance du footpod à 0, parcours recalé au « départ
  au km » (`on_watch_start`). Avant le 2026-12-22, ce code était dans le tick, qui ne voit jamais ce passage : rien
  n'était remis à zéro. **À vérifier sur la montre** : distance du footpod qui repart de 0 en début d'activité.
- Cible vitesse : milieu de la plage. Cible FC : régulation sur le milieu de la plage, bornes
  « FC min / max » de la page. Sans cible : vitesse gardée (1re étape : vitesse « étape
  ouverte », 4 km/h par défaut).
- Chrono arrêté/en pause → bande en pause ; relancé → 5 s d'alerte puis reprise.
  Fin de l'entraînement ou chrono remis à zéro → arrêt de la bande.
- Course libre (chrono sans entraînement) : départ à la vitesse « étape ouverte », puis la
  console règle tout ; le firmware ne gère plus que pause/arrêt.
- Reprise après une suspension console : bouton Reprendre, pause puis marche sur la montre, ou
  démarrage à la console (Status 0x04, ou vitesse qui quitte 0 : `beltstop_t`). Le 2026-12-21, après pause puis
  marche à la console, le tapis est revenu seul à 10,1 km/h et le suivi est resté suspendu : retour annoncé en
  Status 0x05, pris pour un « + » (cause déduite des courbes). Ce retour à la vitesse d'avant l'arrêt est
  attendu 10 s (`safety_note_restart`) ; le temps de l'étape compte pendant la suspension. **Vérifié sur le tapis le 2026-12-22** (relance à la console après un Stop, puis clé retirée et remise).

### Anticipation (`pacer`, séances web et montre)

La hausse vers l'étape suivante part en avance : avance = 2 s + 1 s par 0,45 km/h d'écart,
au plus la moitié de l'étape en cours ; l'alerte de 5 s passe avant l'envoi (5 s complètes).
Temps restant : étape au temps → chrono local (figé en pause) ; étape à la distance → distance
de la bande ; étape terminée par Lap → pas d'anticipation. Les baisses partent au changement
d'étape. Suivi de la montre : étape suivante à cible FC anticipée aussi quand sa vitesse est apprise
(`learned_start`, depuis le 2026-12-18) ; sans vitesse apprise, rien à anticiper (vitesse du moment).

### Régulation FC (`hrreg`)

Vitesse de départ tenue 90 s, puis une correction toutes les 30 s sur la FC moyenne de la
période : rien si l'écart ≤ 3 bpm (zone morte gardée à 3, choix de l'utilisateur), sinon
0,1 km/h par tranche de 3 bpm, au plus 0,4 km/h (sous le seuil d'alerte de 0,5). Bornes min/max
jamais dépassées. La limite de vitesse du moment est donnée à la régulation (`hrreg_set_limit`) : elle ne prend pas
d'avance au-dessus, et une baisse part de la vitesse réelle. Validé : Base 38:00 à 135 bpm, FC moyenne 137 (132–142), sans aller-retour.

### Parcours (`course`, inclinaison d'après un GPX / TCX)

- La page lit le fichier (GPX : `trkpt`/`rtept` + `ele` ; TCX : `Trackpoint` + `AltitudeMeters` et
  `DistanceMeters`), rééchantillonne l'altitude tous les 10 m, la lisse sur ±50 m et calcule une pente
  par tronçon de `step` m (≥ 10 m, au plus 1000 tronçons ; 30 m pour les 20 km de Bruxelles), en
  0,1 % sur un octet signé (±12,7 %). Envoi `name=…&step=…&g=<hex>` (`/api/course`) : la carte
  principale garde le profil en NVS, le relais garde le texte pour redessiner le profil.
- Position = distance de la bande + décalage. Remise à zéro avec la distance (départ d'une séance ou
  de la montre) au « départ au km » choisi ; « Recaler » corrige en cours de route. Exigence : le
  parcours de la montre vient du même fichier (Garmin Connect), et la distance de la bande est celle
  du footpod, donc les deux restent alignés.
- Cible = pente du tronçon 4 s devant (au moins 10 m) × intensité, bornée par la plage du tapis
  (0x2AD5 ; 0 % au plus bas si inconnue) et l'inclinaison max (6 % par défaut), arrondie au pas
  (≥ 0,5 %). Une consigne au plus toutes les 5 s, hystérésis de ¾ de pas. Seulement bande en marche,
  tapis prêt, inclinaison annoncée (plage lue ou Feature cible bit 1) et pas de STOP/pause.
- Écho de notre consigne en Status 0x06 (< 3 s) ignoré ; autre valeur = geste à la console →
  inclinaison suspendue (la vitesse n'est pas touchée) jusqu'à « Reprendre ». Suivi coupé ou parcours
  retiré en montée → retour à 0 %. Fin du parcours → 0 %. Refus 0x03 par le tapis (non supporté /
  paramètre) → plus d'essai jusqu'à la reconnexion.
- **Vitesse réelle du T900D** (vidéo du 2026-12-29, 10 km/h affichés, personne dessus) : 56 tours de bande en 60,72 s, soit
  1,084 s par tour. Vitesse = longueur de la boucle (m) × 3,3205 km/h. Bande d'origine : 2 950 × 510 mm (pièce Decathlon
  8505702), donc **9,80 km/h réels pour 10 affichés (−2 %)**, à vide et à cette seule vitesse ; +0,03 km/h par cm de bande en
  plus (bande tendue : un peu plus longue). Pas mesuré avec un coureur ; aucune correction dans le code.
- **À VÉRIFIER** sur le T900D : inclinaison commandable, plage, pas, vitesse du plateau, écho 0x06.

### Profils par montre (`components/profiles`, 2026-12-17)

- Clé : identifiant salé de la montre venu du champ (`m-…`, source 1 ; pas l'adresse Bluetooth). Profil
  créé seul à la 1re identification (« Montre B4313 », réglages du boîtier), 4 au plus (le moins
  récemment utilisé laisse sa place), NVS `prof` (`tab`, `lock`). Contenu : nom, limite personnelle
  (`prof_limit` : jamais au-dessus de la limite du boîtier), étape ouverte, FC min/max, vitesses apprises.
  Le démarrage par la montre reste un réglage du boîtier.
- Profil actif : celui de la dernière montre identifiée (gardé quand le champ se déconnecte) ; réglages
  du boîtier avant toute identification. Activation : limite, réglages du suivi et vitesses apprises
  appliqués (`apply_profile`). Affiché dans la barre d'état de l'onglet Course (`prof.pn`, `prof.plim` :
  « Anne · max 10,0 »), car il vaut aussi pour une séance web lancée ensuite par une autre personne.
- Sauvegarde (2026-12-17) : `prof` = sel d'identification (`op=salt` → 32 hexa dans `msg`, code d'accès) +
  profils de `/api/profiles` et montre suivie (`lock`, remise après les profils). Restauration, avant `/api/restore` (clé de l'appareil
  encore valable) : `op=salt&set=` (sel identique : `op=keep&ids=` retire, sur la carte principale, les profils absents de la sauvegarde ; sel différent → profils du boîtier effacés, identifiant recalculé,
  refusé si la bande suit une montre), puis un `op=put` par profil (`k` = « bpm:cs,… », `hrl_parse`).
  Le sel remis change aussi l'identifiant `t-` du tapis (rapports d'essai).
- Montre suivie (page, `op=lock`) : vide = la première connectée ; sinon étapes d'un champ non identifié
  ou d'une autre montre ignorées (étapes perdues pour le suivi) et `champ_refuse` au relais. Refusé
  pendant que la bande suit une autre montre. Pas de choix automatique (essayé puis retiré le 2026-12-17 :
  cas rare, seuils de signal incertains, difficile à expliquer).
- Copie des profils du relais parfois en retard : une sauvegarde n'est faite que si sa révision (`rev`, tirée au hasard
  au démarrage de la carte principale) est celle de `/api/state`.
- Cohérence FC (alerte seulement) : bande ≥ 6 km/h depuis 3 min et FC < 75 bpm → journal (FC d'une autre
  montre ?), une fois par course.
- Vitesse de départ apprise (`hrreg` : `hrl_*`, `hrs_*`, `hrreg_learnable`), **droite FC–vitesse** depuis le
  2026-12-18 : 6 mesures (FC, vitesse) par profil (format en flash et de la sauvegarde inchangé), moindres
  carrés avec une pente a priori de 10 bpm par km/h (poids `HRL_SLOPE_W` ; bornée à 5–20 cs/bpm). Sources :
  étape FC d'au moins 5 min finie avec la dernière période dans la zone morte (FC moyenne mesurée, pas la
  cible ; à plat depuis 3 min), et étape d'allure ≥ 7 km/h, vitesse constante 3 min 30 et FC stable à 2 bpm
  entre les deux dernières minutes (une mesure par palier, prise tout de suite : la dérive vient après).
  À plat = 1 % au plus. Nouvelle mesure : même FC à ±2 bpm → moyenne 3/4–1/4 ; voisines à moins de 15 bpm
  rapprochées du quart de l'écart (dégressif). Marche (< 7 km/h) et course : une droite chacune. Pas
  de limite de FC : au-delà de 15 bpm des mesures, la droite de course est prolongée (depuis le 2026-12-21,
  avec au plus 10 cs/bpm vers le haut, rien sous 7 km/h) ; avant, un Seuil à 159 bpm restait à la vitesse du
  moment avec des mesures jusqu'à 135. **À vérifier sur le tapis.** Nouvelle étape FC : vitesse de la droite au lieu de celle du
  moment, y compris au départ si l'entraînement commence par elle ; pas à la reprise. Hausse ≥ 0,5 km/h : alerte de 5 s (`pacer`). Seulement le
  suivi de la montre (pas les séances web) et avec un profil actif. Réglage du boîtier `learn` (NVS `tapis`,
  coché par défaut, dans la sauvegarde) : décoché, ni lecture ni enregistrement (`wf_settings_t.no_learn`).
  Étape partie d'une vitesse apprise : état `prof.lrn` / `prof.lcs`, affiché dans « En cours ».
- Correction en fin d'étape et attente avant hausse (2026-12-18, `hrreg_settled`, `HRL_RISE_MS`) : étape FC
  ≥ 3 min 45 partie d'une vitesse apprise, à plat → mesure à sa fin même hors zone morte : vitesse de la
  dernière minute − 0,1 km/h par bpm d'écart à la cible. Rien n'est appris si la limite, ou une borne FC min / max, bloque la vitesse voulue
  (`capped`). Partie d'une vitesse apprise, la régulation ne monte pas avant 3 min ; baisses dès 90 s ; séances
  web et étapes sans vitesse apprise inchangées.
- Règles ajoutées le 2026-12-18 après relecture (tests PC, pas encore sur le tapis) : la bande ne va vers une vitesse
  apprise (anticipation, changement d'étape, départ) qu'avec une **FC reçue depuis 5 s au plus**, revérifiée
  jusqu'à l'envoi ; sinon vitesse du moment (au départ : « étape ouverte »), puis hausse annoncée quand la FC
  revient (`lrn_wait`). Vitesse annoncée relevée pendant l'alerte de départ → 5 s complètes à nouveau. Le temps en
  pause ou suspendu ne compte pas pour apprendre ; Start à la console relance la régulation comme une reprise.
  Rien n'est appris dès que la vitesse voulue dépasse la limite, même de 0,1 km/h. Cible changée avant l'index :
  l'étape finie est mesurée avec sa propre cible, et l'index qui suit (6 s au plus) ne recommence pas l'étape.
  Reprise : l'attente avant hausse garde ce qui en restait. Autre montre identifiée (`wf_change_watch`) : étape,
  anticipation, FC et mesures de la précédente oubliées, vitesse gardée jusqu'à la 1re étape de la nouvelle, dont un
  chrono déjà en marche ne fait ni partir ni repartir la bande. Cible relevée de 0,5 km/h ou plus pendant une alerte :
  5 s complètes à nouveau (`pacer`). Étapes perdues : alerte en cours annulée, mesure à allure stable recommencée. Limite abaissée pendant une hausse anticipée : appliquée tout de suite
  (`pacer_in_t.max_cs`), comme
  à une vitesse gardée (étape sans cible, étapes perdues). Étape FC sans FC récente : jamais au-dessus de la dernière
  vitesse envoyée, même si la limite est relevée ; une hausse seulement annoncée est annulée. Bornes FC min/max changées
  en cours d'étape : appliquées tout de suite, hausse anticipée comprise. Profil supprimé : recréé à la prochaine connexion de la montre
  seulement, pas au renvoi périodique de son identification. Profils non écrits en flash : la page le dit, nouvel essai toutes les minutes.
- Essai de la correction en fin d'étape et de l'attente : **vérifié le 2026-12-18** (v0.1.9-35, 8 km/h 5 min puis
  120–130 bpm 5 min) : départ à 9,2 km/h sans aucune correction (FC moyenne par période 121 à 126, pas de
  dépassement). Dans une répétition, la montre change d'abord la cible puis l'index une seconde après (deux
  changements d'étape de suite) : sans effet visible.
  Un compteur de confirmations (« 1 sur 3 », attente de 5 min une fois confirmée) a été essayé en v0.1.9-35 puis
  retiré le même jour : il ne changeait pas la vitesse et 5 min n'apportaient rien (simulation). Reste de lui :
  lecture de sa table NVS (format 2, `prof_from_v2`, réécrite en format 1) et de sa sauvegarde (`bpm:cs:n`).
- Hausses douces et mesure avant la fatigue (2026-12-26 ; **vérifié sur le tapis le 2026-12-27**, v0.3.3-3-ga7b1bf2, Base 30 min à
  135 bpm : départ 9,9 km/h, 10,5 au plus, FC max 141, 8 s au-dessus de 140 bpm contre 160 s la veille sur les 30 premières
  minutes, 132 bpm atteints en 6 min 11 au lieu de 4 min 32, mesure 10–20 min retenue : 137 bpm à 10,4 km/h). Constat,
  course de 70 min à 135 bpm en v0.3.3 (FC moyenne 134, max 146, 98 % du temps dans 122–147, 10,93 km) : après l'attente de
  3 min, hausse de 10,2 à 11,2 km/h en 2 min, FC encore en montée, d'où 146 bpm à la 9e minute ; vitesse retenue à la fin
  8,9 km/h, contre 9,8 vers 15 min à la même FC. Étape partie d'une vitesse apprise : de 3 à 10 min (`HRL_GENTLE_MS`), 0,1 km/h
  au plus par période, rien si la FC a pris 2 bpm ou plus depuis la période d'avant. Baisses inchangées. Étape FC de plus de
  20 min de marche : mesure = moyennes entre la 10e et la 20e minute (`note_mid`, `long_measure` ; au moins 10 périodes,
  FC moyenne à 6 bpm au plus de la cible, pas dans les 3 min d'une reprise), sinon la fin de l'étape comme avant.
  Simulation (vrai code, FC ajustée sur cette course) : vitesse max 10,5 au lieu de 11,2, temps au-dessus de 140 bpm
  79 s au lieu de 139 ; après cinq courses semblables, départ à 9,8 au lieu de 9,4. Coût : vitesse apprise bien trop basse
  (12 bpm sous la prévision) → cible atteinte en ~11 min au lieu de ~6 min 30.
- Page : `GET /api/profiles`, `POST /api/profile` (`op=edit|unlearn|del|lock`, code d'accès), carte
  « Montres et profils » : une ligne et « Modifier » tant qu'il n'y a qu'un profil ; « Montre suivie »
  visible dès 2 profils ou une montre choisie.

### Footpod

Vitesse envoyée = estimation de la bande (rampe 0,45 km/h/s vers la consigne lue). Distance
intégrée sur cette estimation. Cadence estimée : 66 + 9,5 × km/h pas/min (≈ 104 à 4 km/h,
180 à 12), envoyée par jambe. Tapis muet depuis 2 s → vitesse 0.

## Charte graphique (2026-12-16)

Une seule icône (`relay/src/web/icon.svg`, reprise par `docs/` et, en 60 × 60, par le champ montre :
`garmin/stepfield/resources/launcher_icon.png`) : carré dégradé #3b82f6 → #1e3a8a, tapis blanc,
ondes, point orange #fb923c. Accent bleu #2563eb (sombre : #60a5fa sur le site), gris « slate »
(clair : fond #f1f5f9 / #f8fafc, texte #0f172a, secondaire #475569, filets #e2e8f0 ; sombre : fond
#0b1120, cartes #111a2e, texte #e2e8f0, secondaire #94a3b8, filets #233150), barre du navigateur
#2563eb (site) / #0f172a (page du boîtier). Orange pour les alertes, rouge pour STOP et erreurs.
Polices système. Champ montre : texte de la couleur de la montre, 1re ligne bleue une fois connecté,
orange en cas d'erreur.

## Langues (2026-12-19)

- **Le français est la seule source.** Page du boîtier, champ de la montre et site en français, anglais, néerlandais et
  allemand, manuel, « À propos » et articles compris ; « Déposer un essai » en français et anglais seulement (les pages nl / de
  y renvoient, libellé « (EN) »).
- `tools/langues.py` : `site` écrit `docs/en|nl|de/` et `docs/sitemap.xml` (générés, dans git, ne pas modifier à la main) ;
  `verifier` (CI) : textes manquants ou périmés, mêmes nombres, balises et `<code>`, libellés cités par le site identiques à
  ceux de la page ; `manquants <langue> page|site`. Dictionnaires `traductions/<langue>/{page,messages,site}.json`
  (« texte français » → traduction) ; `traductions/ignorer.json` : textes gardés tels quels. `/*x*/'…'` dans le JavaScript :
  texte jamais traduit (valeur comparée ou envoyée). Après tout changement d'un texte français : traduire, `site`, `verifier`.
- Page du boîtier : `tools/page_langues.py` (avant la compilation du relais) écrit `relay/src/web/gen/index_<langue>.html.gz`
  (ignoré par git) ; `h_index` choisit : cookie `tl_lang` (Réglages → Langue), sinon `Accept-Language`, sinon anglais ; sans
  en-tête, français. Un texte non traduit reste en français.
- Les cartes ne parlent que français (ASCII) : la page traduit à l'affichage (`srv()`, `messages.json`, `{1}` = partie
  variable ; `fr/messages.json` : accents des états les plus affichés). Les comparaisons se font toujours sur le texte français. Journal et console : français.
- Champ de la montre : `resources*/strings.xml` (anglais par défaut, `-fre`, `-dut`, `-deu`) ; `state` et le journal restent
  en français, traduits à l'affichage (`stateText`). Nom « Etape tapis » identique partout.
- Messages de `docs/essai-verif.js` : français, identiques à `tools/essai_rapport.py` ; traduits à l'affichage par `MESSAGES` dans
  `docs/deposer.html` (un nouveau message doit y être ajouté). `?test` les vérifie avec les exemples.
- `README`, `SECURITY`, `CONTRIBUTING`, `NOTICE`, `CODE_OF_CONDUCT` : anglais, version française en `.fr.md` ; tenir les deux à jour.
- Vérifié : sur PC (page servie par un faux boîtier, 4 langues, 320 px ; site ; champ lancé dans le simulateur). Le
  2026-12-20 sur le matériel : champ sur l'Epix Pro (fr, en, nl) et page du relais sur iPhone (fr, en, nl). Relecture par un
  néerlandophone et un germanophone souhaitée. Version 0.3.0 publiée et installée le 2026-12-20, site en ligne.
- Choix de la langue sur le site (2026-12-20) : liste déroulante `menu_langues` de `tools/articles.py` (`<details>`, s'ouvre sans
  JavaScript), la même pour les pages et les articles.

## Articles « Apprendre » (2026-12-19)

- Sources `articles/fr|en|nl|de/<clé>.md` (même clé dans chaque langue) et `articles/figures/*.svg` (textes `{fr|en|nl|de}`).
  `tools/articles.py`, appelé par `tools/langues.py site`, écrit `docs/apprendre/`, `docs/en/learn/`, `docs/nl/leren/`, `docs/de/ratgeber/` (page HTML + copie `.md`,
  sommaire, lexique), `docs/[en|nl|de/]llms.txt`, `llms-full.txt` et le sitemap (générés, dans git, ne pas modifier à la main).
- Ajouter un article : les quatre fichiers, la clé dans `THEMES` de `tools/articles.py`, puis `site` et `verifier` (mêmes blocs,
  nombres et liens que le français, sources obligatoires). Liens : `art:clé#ancre` (ancre du titre français),
  `lex:clé`, `site:page.html#ancre`. Textes nl / de écrits le 2026-12-19, sans relecture par un natif
  (à faire d'abord pour `disjoncte`, `coupure`, `commander` et la partie sécurité du manuel).
- Contenu : réponse courte « En clair » d'abord, chiffres sourcés ou mesurés, ni plan d'entraînement ni conseil médical,
  jamais « retirer le différentiel ». SBG Energy et Ampliplan : liens seulement dans les articles qui les citent. `publie` / `maj` : à mettre à la date réelle de publication.

## Réglages et accès

- Wi-Fi : point d'accès « Trotalink », WPA2, http://192.168.4.1. Mot de passe dans
  `relay/src/wifi_config.h` (ignoré par git, modèle dans `relay/src/wifi_config.example.h` ; la CI
  copie le modèle : mot de passe d'origine public « changez-moi »), modifiable depuis la page. QR codes dans
  `qr/` (ignoré par git).
- Portail captif : en rejoignant « Trotalink », le téléphone ouvre la page tout seul.
- Wi-Fi maison : depuis la page (code d'accès obligatoire d'abord) ou par Bluetooth (`provision`).
  Sans code d'accès, les commandes ne sont acceptées que depuis le point d'accès (adresse locale
  192.168.4.1 exactement) ; sur le Wi-Fi maison, la page exige d'abord un code (STOP toujours libre), et
  le premier code ne se choisit que depuis le point d'accès. Le point d'accès s'éteint quand le Wi-Fi
  maison marche, **sauf tant qu'aucun code n'existe** (2026-12-16 : après une configuration par
  Bluetooth sans code, plus rien n'était commandable). La configuration Bluetooth est refusée
  si la bande tourne, une séance ou une mise à jour est en cours, ou si la carte principale ne répond pas.
- Mot de passe d'origine du point d'accès des versions publiées : public, « changez-moi » (décidé le
  2026-12-15 : il serait de toute façon lisible dans le fichier) ; `net` le signale (`apdef`).
  **Depuis le 2026-12-16, tant qu'il est en place, la page refuse toute commande** (réponse
  `apdef`, garde de `web.c`) sauf STOP, la connexion et son propre changement (`G_APPASS` : sans
  code, depuis le point d'accès seulement), y compris le premier code. Ordre imposé : mot de passe
  du point d'accès, puis code. Les versions de développement (mot de passe privé dans
  `wifi_config.h`) ne sont pas concernées.
- Code d'accès par **défi-réponse** (`components/pageauth`, `relay/src/web/tlauth.js`) : GET
  `/api/challenge` (nonce de 16 octets à usage unique, 2 min, 4 en attente ; sel ; sel neuf) ;
  connexion `nonce` + `resp` = HMAC(H, "TLLOGIN1" ‖ nonce) ; changement : H' (sel neuf) en clair
  pour le 1er code (point d'accès, mot de passe changé), sinon `enc` = H' XOR HMAC(H, "TLNEW1" ‖
  nonce) et `mac` = HMAC(H, "TLCHG1" ‖ nonce ‖ enc). H = dérivation d'avant (codes existants
  gardés). Le relais ne voit plus le code : la page vérifie 8 à 32 caractères (code montre : le
  relais vérifie 8 à 32 ; les codes plus courts choisis avant restent valables). SHA-256 en JS
  (pas de `crypto.subtle` en HTTP). Vecteur commun : tests PC `test_page_auth`,
  `test_page_requests` et `tools/test_tlauth.html` (à ouvrir dans un navigateur, ou servi par un
  petit serveur local).
- **Appareils et commandes signées** (2026-12-16, remplace les jetons `tl_token` : chaque appareil
  ressaisit le code une fois) : connexion ou changement de code → le relais crée un appareil (id de
  8 octets, nom tiré du navigateur) et répond `dev` ; clé K = HMAC(H, "TLDEV1" ‖ nonce ‖ id), calculée
  par la page et le relais, jamais envoyée (localStorage `tl_dev` : id, K, compteur). Commande
  protégée : en-têtes `X-Dev`, `X-Ctr` (millisecondes de l'appareil, strictement croissant),
  `X-Body` (SHA-256 du corps ou `-` ; vérifié par `read_body`, pas pour `/api/ota`, image signée de
  toute façon) et `X-Mac` = HMAC(K, "TLREQ1\n" méthode "\n" chemin?requête "\n" compteur "\n"
  X-Body). Compteur déjà vu → 401 `{"auth":1,"ctr":"<dernier>"}`, la page repart au-dessus et
  renvoie une fois. Compteur en flash au plus 1 fois par minute (au redémarrage : dernier écrit +
  60 s). Champs secrets (`pass` du Wi-Fi et du point d'accès, `code` montre) envoyés en `x_<champ>`
  = XOR du flot HMAC(K, "TLENC1\n" compteur "\n" champ "\n" n° de bloc) ; en clair seulement sans
  code. 6 appareils au plus (le moins récemment servi laisse sa place), oubli après 90 jours sans
  servir (par rapport au compteur le plus récent de tous les appareils : le relais n'a pas d'heure).
  `GET /api/devices`, `POST /api/devices/forget` (`id=`), bouton « Appareils autorisés ». L'état
  (`/api/state`, `auth`) n'envoie que `X-Dev`.
- Hôte HTTP accepté (`pa_host_ok`, depuis le 2026-12-18) : adresse IPv4, `trotalink` ou `tapisbridge`, seuls ou dans un
  domaine privé (.local, .lan, .home, .home.arpa, .internal, .localdomain). Un nom public est refusé (« DNS rebinding ») :
  un mandataire doit envoyer l'un de ces noms dans l'en-tête `Host`.
- Le serveur web n'a qu'une tâche : 5 s au plus par attente de réception, 8 s par commande. Défi inconnu ou périmé : pas
  compté comme un code faux. Une seule mise à jour à la fois (`bundle_reserve`, page et GitHub) ; GitHub demande à
  la carte principale si c'est permis **avant** d'arrêter le Bluetooth. Appareil Bluetooth muet 30 s (sans bon code
  montre 2 min, ou plus d'étape valide depuis 60 s) : déconnecté, pour laisser la place à la montre. Avec une montre
  suivie imposée, champ non identifié en 40 s : déconnecté (il essaie 5 fois de s'identifier).
- En-têtes de sécurité sur toutes les réponses (`X-Frame-Options: DENY`, `nosniff`,
  `Referrer-Policy: no-referrer`) et politique de contenu de la page (`'self'` seulement, scripts et
  styles en ligne permis). `CONFIG_HTTPD_MAX_REQ_HDR_LEN=2048` pour les en-têtes signés.
  Étiquette QR (point d'accès + configuration Bluetooth) : `tools/qr.html`, dans le navigateur.
- **Une seule adresse** (2026-12-17) : le code d'accès est gardé par adresse (192.168.4.1, IP maison et
  trotalink.local ont chacune leur stockage). Ouverte par une adresse IP, la page charge
  `http://trotalink.local/icon.svg` (2,5 s au plus, permis par sa politique de contenu) et passe sur
  `trotalink.local` si le nom répond (mDNS du relais sur le point d'accès et le Wi-Fi maison, DNS du
  portail captif) ; sinon elle reste sur l'IP pour la session. Le portail captif redirige toujours vers
  192.168.4.1 (sûr), la page bascule ensuite. Avant de rejoindre un Wi-Fi maison, la page prévient
  (coupure du point d'accès au changement de canal, extinction 1 min après le départ du dernier
  appareil, nouvelle adresse).
- Partitions : `partitions.csv` (nvs, otadata, phy, ota_0, ota_1) identique pour les deux cartes.
- Remise à zéro complète (avant de donner ou jeter un boîtier) : page (Entretien, taper EFFACER,
  `/api/factory`) ou console `usine` de la carte principale. Efface toute la NVS des deux cartes
  (carte principale d'abord, refusée comme une mise à jour), puis redémarrage : codes, Wi-Fi,
  mot de passe du point d'accès, réglages, parcours, sel d'identification, appairage de la montre
  (à refaire), journal des séances du relais (secteur rebelle mis à zéro ; le journal n'est relu que si la NVS porte `jlog`/`clean`, écrit après un effacement complet : sans elle, effacé au démarrage avant toute lecture, fermé tant que ça échoue ; ordre `jr_factory` : marque retirée (sinon NVS effacée d'abord, sinon arrêt sans rien effacer), journal, NVS ; NVS qui ne s'efface pas : pas de redémarrage, la page le dit). Le firmware reste. Physique : `esptool erase-region 0x9000 0x6000` sur les deux cartes, plus `esptool erase-region 0x3E0000 0x20000` sur le relais (journal des séances, hors partitions). La NVS n'est pas
  chiffrée (choix, voir `SECURITY.md`). Après une remise à zéro, le relais passe d'abord 3 min en
  configuration Bluetooth : ni page ni point d'accès pendant ce temps.
- **Sauvegarde / restauration** (2026-12-16, Entretien) : fichier `trotalink-config-AAAA-MM-JJ.json`,
  format `trotalink-config/1` : réglages (`limit`, `open`, `hrmin`, `hrmax`, `wstart`, `learn`), parcours,
  Wi-Fi maison (nom + mot de passe), mot de passe du point d'accès, code montre, sel et clé H du code
  d'accès, profils des montres et sel d'identification (`prof`, depuis le 2026-12-17). Chiffré **dans la page** par une phrase de passe (8 caractères au moins, jamais envoyée) :
  clé = `derive(sel 16 octets, phrase, 20000)`, kc = HMAC(clé, "TLBAKENC"), km = HMAC(clé, "TLBAKMAC"),
  flot HMAC(kc, "TLBAK1\n" n° de bloc), `mac` = HMAC(km, chiffré). `GET /api/config_export` (pas `/api/backup` : demande jetée sans réponse entre le PC et le relais le 2026-12-18, alors que `/api/backup?a=1` passait ; filtre de sécurité probable) (code obligatoire :
  `G_NEED_CODE`) rend les secrets chiffrés par la clé de l'appareil (`x_<champ>`, flot TLENC1, compteur
  `c`). `POST /api/restore` (`G_RESTORE` : permis au mot de passe d'origine, sans code depuis le
  point d'accès seulement) : boîtier au mot de passe d'origine → 1re étape, seul le mot de passe du
  point d'accès est remis (`again`), puis, reconnecté, tout le reste (tous les secrets lus avant de
  remettre le code ; Wi-Fi et point d'accès changés après la réponse ; `relogin` : la page oublie sa
  clé). Le parcours passe par `/api/course` avant. Pas l'appairage de la montre. Vérifié le 2026-12-16 :
  export, remise à zéro par la page, restauration en deux étapes (code, réglages, Wi-Fi revenus).
- Mise à jour par la page : la page lit le paquet avant l'envoi (versions et noms de projet), refuse
  sans rien envoyer si la bande tourne, si une séance est en cours ou si une version `vX.Y.Z` est plus
  ancienne (les cartes vérifient de toute façon), demande confirmation, montre une barre de
  progression (envoi, puis vérification ; installation GitHub : état du relais, `ubusy`), bloque les
  boutons et se recharge quand le relais revient.

## Commandes

Outils sur ce PC : PlatformIO dans `%USERPROFILE%\.platformio\penv` (plateforme espressif32
9.0, ESP-IDF 6.1), gcc WinLibs (winget) pour les tests PC.

```powershell
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
$env:PATH = "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;$env:PATH"
& $pio test -e native                                         # tests PC
& $pio run -e c3mini -t upload --upload-port COMx             # carte principale
& $pio run -d relay -e c3mini -t upload --upload-port COMy    # relais
& $pio device monitor -p COMx -b 115200
```

Environnements : `c3mini` (carte `esp32-c3-devkitm-1`, 4 Mo) et `native` ; `relay/` a son
propre `c3mini`. Clés de signature : `python tools\cles.py creer` crée
`keys/trotalink_signing_key.pem` (clé du projet = secret `TROTALINK_SIGNING_KEY` de l'environnement
`release`) et `keys/trotalink_backup_key.pem` (secours : à copier hors du PC puis effacer), leurs
`_pub.pem` (dans git) et `components/fwsign/trusted_keys.inc` ; `cles.py liste` montre les clés de
confiance. Un `sdkconfig.c3mini` qui contient encore `CONFIG_SECURE_SIGNED_ON_UPDATE_NO_SECURE_BOOT=y`
(ou d'avant un changement de `sdkconfig.defaults`) le masque : le supprimer (racine et `relay/`),
`signer.py` le signale. Paquet pour la mise à jour par la page :
`python tools\make_bundle.py relay\.pio\build\c3mini\firmware.bin .pio\build\c3mini\firmware.bin trotalink-dev.bin`
Version de l'image : `tools/git_version.py` (« git describe »). Dans un dépôt ou worktree dont le
propriétaire Windows diffère, git refuse tout (« dubious ownership ») : le script autorise ce dépôt
seul (`GIT_CONFIG_COUNT` / `KEY_n` / `VALUE_n`, pour lui et la configuration CMake, rien d'écrit dans la configuration
de git).
(vérifie le nom de projet, `trotalink_relay` puis `trotalink_main`, pour éviter d'inverser les deux).

Console série de la carte principale : `etat`, `stop`, `armer`, `demarrer`, `vitesse 3`,
`limite 6`, `reprendre`, `suivre`, `nonsuivre`, `seance 30 3;30 4.5;30 3`, `coupe` (test :
coupe la liaison avec le tapis), `usine` (remise à zéro complète des deux cartes) ; transmises au relais : `code_efface`, `wifi`, `wifi_oublie`.

Champ de données : `garmin/stepfield/` (Monkey C). À compiler avec le SDK Connect IQ (à
installer sur ce PC, compte Garmin) et une clé de développeur neuve (l'ancienne est restée sur
l'autre machine) ; copier le `.prg` dans `GARMIN\APPS` et créer `GARMIN\APPS\LOGS\STEPFIELD.TXT`.
SDK 9.3.1 et clé installés sur ce PC (`%APPDATA%\Garmin\ConnectIQ\Sdks\…`, `%USERPROFILE%\.garmin\developer_key.der`) :

```powershell
$sdk = (Get-ChildItem "$env:APPDATA\Garmin\ConnectIQ\Sdks" | Select -Last 1).FullName
cd garmin\stepfield
& "$sdk\bin\monkeyc.bat" -f monkey.jungle -d epix2pro47mm -o bin\StepField.prg -y "$env:USERPROFILE\.garmin\developer_key.der"
# test (simulateur) : compiler avec --unit-test vers bin\test.prg, lancer "$sdk\bin\simulator.exe", puis
& "$sdk\bin\monkeydo.bat" bin\test.prg epix2pro47mm /t
```

**Champ de données dans les releases** (hors CI : le SDK Connect IQ est derrière un compte Garmin et
la clé de développeur reste sur le PC) : après le job `release` d'un tag, compiler le champ depuis ce
tag, puis `gh release upload vX.Y.Z trotalink-champ-vX.Y.Z-epix2pro47mm.prg` et remplacer
`SHA256SUMS.txt` (`--clobber`) par la version qui contient aussi son empreinte. Depuis v0.1.1 :
`tools\champ_montres.ps1 -Version vX.Y.Z` compile le champ pour toutes les montres Connect IQ API 5.2
ou plus du SDK (62 modèles, copie temporaire du manifeste ; compteurs et GPS exclus) et produit le
`.prg` Epix Pro et `trotalink-champ-vX.Y.Z-toutes-montres.zip` (un `.prg` par modèle + `LISEZMOI.txt`)
dans `garmin\stepfield\bin\release` ; seule l'Epix Pro 47 mm est essayée. Les notes de version
(`tools/release_notes.py`) l'annoncent déjà ; la page Téléchargement le reconnaît (`.prg`).

**Site** (`docs/`, GitHub Pages, branche `main`, https://trotalink.com) : chaque page a son titre, sa description,
son adresse `canonical` et ses balises de partage ; `sitemap.xml` (mettre `lastmod` à jour), `robots.txt`, `404.html`
(adresses depuis la racine). Page « À propos » (`a-propos.html`, 4 langues, lien en pied de page, auteur des articles) : matériel, méthode, ce qui
n’est pas vérifié ; à tenir à jour. Ne pas écrire « allure juste » : la montre reçoit la vitesse **annoncée** par le tapis. `deposer.html` et `404.html` ne sont pas indexées. Image de partage
(une par langue, `docs/img/partage*.png`) et aperçu du dépôt GitHub (`.github/social-preview.png`, en anglais, à envoyer à la main dans
les réglages du dépôt) : captures de `tools/partage.html` par `tools\partage.ps1` (Chrome ; Edge sans fenêtre se bloque sur ce PC).

## Validation à refaire (code régénéré)

Fait le 2026-12-13 sur Super Mini : **1, 2 (sauf allure en marche), 3, 4, 5, 6**. Constats :
- Champ de données ↔ relais ↔ carte principale : étapes reçues (message v3 de 20 octets ; la v2 de
  24 octets était refusée par la montre). Relais mis à jour par la carte principale (PC, 4 min 30).
  Reste à vérifier la mise à jour du relais par la page (même chemin UART).
- Régulation FC (Test FC 100 bpm, départ 4 km/h) : FC de 72 à 100 en ~6 min par paliers de
  +0,4 km/h, pic à 105, puis stable à 100 ± 1 à 7,2 km/h. Les bornes min/max d'une séance
  sont celles de la ligne (`fc 100 4 3 6` = max 6), pas les réglages FC de la page (montre).
- Portée : à quelques mètres (−86 à −92 dBm) la connexion au tapis échoue en boucle (0x3E) et
  le tapis bipe à chaque essai ; contre le tapis (≈ −80 dBm) elle tient. La carte doit rester
  près de la console.
- Ouvrir COM5 depuis .NET (`System.IO.Ports.SerialPort`) **redémarre la carte** (cause USB) :
  pour lire la console pendant un essai, utiliser pyserial avec `dtr = rts = False` avant
  `open()` (python de `penv`), et garder le port ouvert. Un redémarrage laisse la bande tourner.
- 1er Test court : une baisse 4,5 → 3 envoyée n'a pas été appliquée (cause inconnue, pas
  reproduite). D'où la vérification des consignes (renvoi ×2 puis suspension) et le journal
  de la page.
- Clé remise : le tapis envoie ensuite un Status « arrêt » ; rien n'est renvoyé.
- Essai du matériel (2026-12-15/16, parcours Tapis) : inclinaison **commandable**, plage 0 à 10 %,
  pas 0,5, écho 0x06 de notre consigne ; Device Information : fabricant DECATHLON, modèle 8754269,
  firmware « Console: 1.8.0 » + « Bluetooth: V2.7.x » sur deux lignes ; Feature 0x0000160C, cibles
  0x00000003 ; reconnexion en 6 s. **Clé retirée bande arrêtée : aucun Status** (ni la console ni
  le boîtier ne réagissent) : T11 se fait donc bande en marche à la vitesse minimale ; bande en
  marche, la clé arrive en Status 0x03. Réponses parfois lentes : écho de notre Stop jusqu'à 4,9 s
  (fenêtre d'écho du Stop portée à 8 s), Request Control sans réponse en 3 s juste après une
  reconnexion (la bande est partie ~9 s après la demande ; délai de départ de l'essai : 20 s).

1. Lecture du tapis (plage 1–18, vitesse, Status console).
2. Footpod : appairage, allure, reconnexion après redémarrage.
3. Commande : contrôle, démarrage, vitesse, stop, écho 0x05, suspension console, BOOT, coupure
   de liaison, clé.
4. Séance web, alertes, STOP de la page.
5. FC depuis la montre et régulation.
6. Relais UART + champ de données ; mise à jour du relais par la page.
7. Suivi montre : départ par le chrono, pause, fin, Test anticipation (3 / 6 / 3 km/h en allure).
   **Fait le 2026-12-16** : départ 5 s après le chrono (un Start refusé « contrôle non autorisé » est
   renvoyé après une nouvelle demande de contrôle), 3 → 6 → 3 km/h, arrêt à la fin. Pause au chrono
   → pause de la bande tout de suite ; relance → 5 s d'alerte puis reprise. La hausse partait 4 s
   avant la fin de l'étape : le temps de l'étape ne comptait pas pendant l'alerte de départ ; corrigé
   et revérifié (hausse 9 s avant, bande à 6 km/h ~2 s avant le changement d'étape, étape coupée par
   une pause de 4 min). Journal horodaté du champ à la seconde près du boîtier ; le champ met ~14 s
   entre son démarrage et « connecté ». Armement : le chrono doit être vu arrêté après l'appui sur
   « Suivre la montre » ; attendre que le champ affiche « connecté ».
8. Auto Pause de la montre quand la bande s'arrête.
9. Ajouts du 2026-12-14 (relais) : page servie par le relais, journal et graphiques, paquet de
   mise à jour, portail captif, configuration Wi-Fi par Bluetooth (vu : annonce
   `PROV_Trotalink` au 1er démarrage puis retour normal après 3 min), code montre (champ
   recompilé à installer), avertissement du mot de passe d'origine, mise à jour GitHub.
   Point d'accès « Trotalink » et portail captif **vérifiés le 2026-12-16** sur iPhone : rejoint
   dans la minute après un redémarrage, page ouverte seule (après « Oublier ce réseau » : iOS ne
   l'ouvrait pas pour l'ancien réseau enregistré), code demandé à la 1re commande, point d'accès
   resté allumé tant que le téléphone y était, éteint après son départ. Configuration Wi-Fi par
   Bluetooth **réussie le 2026-12-16** sur iPhone (app « ESP BLE Provisioning ») après correction de
   la puissance d'émission : connecté en 6 s, réseau enregistré, retour normal. Étiquette QR
   (`tools/qr.html`) imprimée et vérifiée : QR « Page Trotalink » (rejoint le point d'accès) et QR
   « Wi-Fi de la maison » (l'app trouve `PROV_Trotalink` sans demander le code, configuration réussie).
10. Parcours (2026-12-15) : plage d'inclinaison lue sur le T900D, consignes appliquées, écho 0x06,
   geste console, retour à plat ; profil des 20 km de Bruxelles (GPX et TCX identiques : 20,4 km,
   D+ 160 m, −6 à +4,8 %). Déjà vu sur le bureau : profil chargé, relu, réglages, recalage, refus d'un
   profil illisible, conservé après la mise à jour de la carte principale par le paquet (page, 1 min 40,
   relais identique sauté). **En marche le 2026-12-16** avec `docs/exemples/parcours-essai.gpx`
   (paliers 0 / 2 / 5 / 8 / 0 / −4 / 3 % sur 1,7 km, séance `18:00 6`) : chaque palier atteint à la
   distance attendue (à ~20 m près), 8 % plafonné à 6 %, −4 % gardé à 0 %, montées et descentes par
   pas de 0,5 % toutes les 6 à 18 s, toutes les consignes acceptées, retour à plat à 1 713 m, arrêt à
   la fin de la séance. Attention : « 6:00 » est une allure (10 km/h), « 6 » une vitesse.
11. Essai du matériel (2026-12-15, code non essayé sur le matériel) : parcours Tapis complet sur le
   T900D (lecture 0x180A, écho 0x05, durées de rampe T4/T5, T12 coupure et reconnexion, T13
   inclinaison, T14 STOP de la page) ; parcours Montre sur l'Epix Pro (message 'I' reçu et
   identifiant `m-`, adresse de la montre publique / statique / privée, allure 15:00 /km et
   ~104 pas/min à 4 km/h, distance après 2 min, Auto Pause, champ) ; rapport déposé par
   `docs/deposer.html`. Non fait : M10 (suivi complet de l'entraînement par l'assistant).
12-13. Signature, remise à zéro et sécurité de la page : **fait le 2026-12-16** (iPhone Safari et
   Chrome, PC). Remise à zéro par `usine` puis par la page (limite 6 km/h, mot de passe d'origine,
   `apdef`) ; commandes refusées au mot de passe d'origine puis acceptées ; code de 7 caractères
   refusé ; code demandé une fois par appareil **et par adresse** (192.168.4.1, IP maison et
   trotalink.local ont chacune leur stockage) ; deux appareils listés, « Oublier » ; code montre ;
   Wi-Fi maison chiffré ; redémarrage sans ressaisir le code. Paquets : carte principale signée par une
   autre clé ou non signée refusée (transfert 1 min 57, vérification ~0,5 s), relais autre clé ou non
   signé refusé, paquet signé par la clé du projet accepté (les deux cartes) ; mise à jour et `usine`
   refusés bande en marche ; v0.0.1 refusée après v0.0.2 par la page et par le relais
   (`flash_relais.py`). **Non expliqué** : un premier envoi du paquet signé a été refusé par le relais
   (« signature invalide ») puis accepté ; le motif est maintenant détaillé (empreinte, mémoire, RSA).
   Pas reproduit le 2026-12-16 : 4 paquets signés envoyés de suite par la page en alternant deux
   versions (les deux images transférées et vérifiées à chaque fois), 4 acceptés.
   Pas fait : clé de secours seule. Job `signature` de la CI **fait le 2026-12-16** : dépôt public
   SebastienBatteur/trotalink (un commit initial, historique local dans `archive-historique`),
   release v0.1.0 signée après approbation de l'environnement `release` (blocs vérifiés avec
   `keys/trotalink_signing_pub.pem`), paquet installé par la page (les deux cartes en v0.1.0,
   validées). Vérification GitHub (2026-12-16) : en v0.1.0/v0.1.1 le relais restait sur « verification... »
   (24 Ko + arbre cJSON refusés, état jamais mis à jour) ; corrigé en v0.1.2 (seul `tag_name` lu dans
   4 Ko, cause et mémoire libre affichées), installée par la page : « a jour (dernière : v0.1.2) ».
   Installation depuis GitHub v0.1.2 → v0.1.3 échouée (« reception interrompue » pendant l'effacement
   de 1,6 Mo de la flash du relais, puis début de fichier illisible) ; corrigé en v0.1.4 (reprise par
   Range, effacement progressif `OTA_WITH_SEQUENTIAL_WRITES`, redirections suivies à la main, échec
   détaillé), installée par la page. v0.1.4 → v0.1.5 : « GitHub injoignable » ; `esp_http_client_get_url()`
   perd la partie « ?… » de l'adresse redirigée (signature du serveur des fichiers) : adresse lue dans
   l'en-tête Location (v0.1.6, installée par la page), échec détaillé par étape. v0.1.6 → v0.1.7 :
   ~15 Ko par connexion (le TLS alloue 16 Ko d'un tenant par enregistrement, ~30 Ko libres avec le
   Bluetooth) ; v0.1.8 arrête le Bluetooth du relais avant le téléchargement (mémoire notée au journal)
   et redémarre aussi après un échec (cause gardée en NVS). **Installation depuis GitHub réussie le
   2026-12-16** : v0.1.8 → v0.1.9 par « Installer v0.1.9 » (les deux cartes, validées). Les images
   locales n'ont pas `TL_GITHUB_REPO` : ce chemin ne se teste qu'avec des images de la CI.
   Vérification GitHub en échec sur le boîtier en v0.3.0 (2026-12-20) : mémoire du relais, il restait 112 octets pendant la
   vérification du certificat, point d'accès allumé (30 Ko libres avant). Corrigé pour la 0.3.1 : tampon de réponse pris après la
   connexion, envoi TLS de 2 Ko, pas de vérification automatique champ connecté ou sous 34 Ko libres (10 min au plus), 3 essais puis
   10 min, 8 tampons Wi-Fi dynamiques au lieu de 16 (52 à 172 octets restants page ouverte avec 16). Mesuré sur le boîtier
   (v0.3.0-2-g6f913f8) : « a jour » au 1er essai automatique (5,2 Ko au plus bas), puis 7 appuis sur le bouton page ouverte, tous
   réussis (1,6 Ko au plus bas). La mémoire la plus basse est notée au journal après chaque vérification réussie.
   **Blocage non expliqué** (2026-12-20 vers 20 h, v0.3.0) : carte principale figée à ~75 % d'un transfert de l'image du relais par
   `flash_relais.py` (UART et USB muets, COM5 en erreur 31) jusqu'à une coupure d'alimentation ; bande arrêtée. Les 3 autres
   transferts du jour ont réussi ; pas reproduit, trace perdue.
   v0.3.1 publiée le 2026-12-20 et **installée depuis GitHub** par la page (les deux cartes, validées, réglages et code gardés) ;
   1re recherche automatique ensuite « a jour », mais 148 octets restants au plus bas : marge encore faible.
14. Sauvegarde / restauration (2026-12-16) : faite (voir Réglages et accès).

## À faire

- Code montre : l'app Garmin Connect n'affiche pas les paramètres d'un champ installé à la main
  (`.prg` dans `GARMIN\APPS`). Choix du 2026-12-17 : **publication sur le Connect IQ Store**
  (`garmin/stepfield/STORE.md`, paquet `.iq` par `tools\champ_montres.ps1 -Store`). App bêta déposée le
  2026-12-17 ; une bêta ne peut pas devenir publique : nouvel identifiant (`2aacf5f8…`) dans `manifest.xml` depuis le
  2026-12-21, app publique déposée ce jour-là, **approuvée le 2026-12-22** (fiche publique : https://apps.garmin.com/apps/2610639f-d0fd-41ba-b3f6-ad2a8a9464b9) ; la bêta garde `4f1c2b8e…` (`champ_montres.ps1 -Beta`).
- Raison d'un refus d'image affichée par la page : **vérifiée le 2026-12-18** (paquet à signature
  abîmée refusé par la carte principale, motif affiché ; version plus ancienne refusée par la page avant
  l'envoi). Page sur iPhone : champs à 16 px (Safari zoomait en touchant un champ), plus de défilement
  horizontal, vérifié le 2026-12-18.
- Avertissement avant la connexion à un autre Wi-Fi maison : **vérifié le 2026-12-18** (Edge, PC ; annulé, réseau
  inchangé). Bascule de la page
  sur `trotalink.local` (point d'accès et Wi-Fi maison, iPhone et PC) : **vérifiée le 2026-12-18**
  (v0.1.9-17-g9ce3adf).

- Ceinture cardio Bluetooth (quand la montre ne diffuse pas la FC).
- Profils par montre (2026-12-17) : création du profil « Montre B4313 » à la 1re identification
  **vérifiée le 2026-12-18** sur l'Epix Pro, ainsi que l'activation à la connexion du champ, la limite
  plafonnée par celle du boîtier (barre d'état, avertissement de la page) et les libellés. **Vitesse
  apprise vérifiée le 2026-12-18** (3 min à 7,1 km/h, 10 min à 130–140 bpm, 2 min à 6 km/h, 5 min à
  130–140 bpm) : 135 bpm atteints en ~6 min, 10,2 km/h retenus à la fin de l'étape ; 2e étape FC partie
  droit à 10,2 km/h (consigne 5 s après le changement d'étape, bande à la vitesse en 16 s), FC à 133 bpm
  ~2 min après, puis jusqu'à 142 (bande ramenée à 10,1) ; rien de réappris, dernière période hors zone
  morte. Depuis, la hausse vers une étape FC à vitesse apprise est anticipée (tests PC ; à vérifier sur
  le tapis : pour 6 → 10,2 km/h, alerte ~16 s et consigne ~11 s avant la fin de la récupération).
  Droite FC–vitesse et anticipation vers une étape FC **vérifiées le 2026-12-18** (v0.1.9-32 ; 5 min à
  8 km/h puis 5 min à 120–130 bpm) : mesure 117 bpm → 8,0 km/h après 4 min 20 de palier (FC encore en
  hausse avant), 9,0 km/h estimés pour 125 bpm avec 135 → 10,2 déjà connu, consigne 4 s avant le
  changement d'étape (2 s + 1 km/h / 0,45), bande à 9,0 avant le changement. La 1re correction de `hrreg` (90 s, FC
  encore en montée : +0,3) fait ensuite dépasser la cible (133 bpm pour 125), comme à la séance du matin ;
  vitesse revenue à 8,8.
  Séance du 2026-12-18 à 14 h 52 (v0.1.9-37 ; 5 min à 8 km/h, 5 min à 120–130 bpm, 3 min à 8 km/h, 5 min à
  120–130 bpm, retour au calme à 6 km/h) : les deux étapes FC parties à 9,3 km/h, consigne 5 s avant le
  changement ; FC moyenne 120 (max 126) puis 125 (max 131), corrections de 0,1 km/h seulement. Baisse
  9,3 → 6 au changement d'étape. Stop puis Start à la console : suivi suspendu puis repris ; « + » : vitesse
  gardée jusqu'à « Reprendre » ; STOP de la page : bande arrêtée, rien n'est reparti (chrono en marche
  encore 23 s). Montre : 3 100 m, écart de vitesse 0,02 km/h, FC à 0,5 bpm près. Séance de 17 h 48 (relais v0.1.9-44) :
  pause au chrono → pause de la bande, relance → 5 s d'alerte puis reprise ; « + » puis gros bouton Reprendre ; Stop
  à la console (bande arrêtée 28 s) puis Start : suivi repris. Non fait : remontée depuis une étape à 6 km/h vers une
  étape FC (échauffement resté à 8 km/h).
  Séance de 23 h 27 (v0.1.9-67, limite 8 km/h ; 3 min à 4 km/h, puis étape FC) : pause au chrono → bande arrêtée,
  relance → 5 s d'alerte puis reprise ; Stop à la console 20 s puis Start : suivi repris (**la bande remonte seule à son
  ancienne vitesse**, 8 km/h annoncés par le tapis 1 s après le Start, avant notre consigne) ; STOP de la page bande en
  marche : rien n'est reparti. **Défaut trouvé** : hausse vers l'étape FC 90 s avant la fin de l'étape au lieu de 11. Le
  temps de l'étape d'une activité arrêtée pendant la même étape s'ajoutait à celui de la nouvelle. Corrigé : remis
  à zéro quand le chrono de la montre est à zéro, ou après des étapes perdues avant le départ ; il avance aussi pendant un arrêt
  à la console. **Vérifié sur le tapis à 23 h 45** (v0.1.9-68, activité arrêtée après 57 s puis relancée, avec une
  pause de 14 s) : consigne de 8 km/h 10 s avant la fin de l'étape. Essai de 23 h 18 : un « arrêt console » 18 s après notre pause a
  annulé la reprise ; appui ou signal du tapis, non établi, pas reproduit à 23 h 27.
  v0.2.0 publiée le 2026-12-19 (PR n° 2 fusionnée en un seul commit, seule méthode permise par le dépôt) ; même code que
  v0.1.9-70, essayé sur le tapis le même jour : départ, pause et reprise, Stop puis Start à la console, STOP de la page.
  Essai pour la 0.3.0 **fait le 2026-12-20 à 18 h 07** (relais v0.2.0-13, carte principale v0.1.9-70, nouveau champ, limite 8 km/h ;
  3 min à 4 km/h puis étape FC) : départ 5 s après le chrono, hausse 4 → 8 km/h annoncée 5 s et envoyée 10,7 s avant la fin de
  l'étape (bande à 8 km/h au changement), pause → arrêt demandé tout de suite, relance → 5 s d'alerte, STOP de la page confirmé
  par le tapis en 0,2 s et rien n'est reparti (chrono encore en marche 5 s).
  Après un Start à la console, la bande est remontée seule à son ancienne vitesse deux fois, et repartie à 1 km/h une
  fois (cause inconnue).
  Sauvegarde et restauration des profils **vérifiées le 2026-12-18** (Chrome, PC ; profil renommé et vitesses
  oubliées, puis restaurés à l'identique, réglages et code compris). Le fichier s'enregistre par un appui direct
  (« Enregistrer le fichier ») : lancé par la page seule, le téléchargement ne donnait rien dans Chrome.
  Reste à vérifier : montre suivie et refus du champ d'une autre montre (deux montres).
- Chiffrer la liaison champ de données ↔ relais (elle est authentifiée par le code montre, pas
  chiffrée ; Connect IQ ne permet pas l'appairage chiffré).
- Portage sur le Waveshare S3 avec écran.

## Licence

AGPL-3.0-or-later (`LICENSE`) ; participation : `CONTRIBUTING.md` ; sécurité : `SECURITY.md` (versions françaises `.fr.md`) ;
avertissement et marques : `NOTICE.md`.

## Références

- https://github.com/Decathlon/domyos-developers
- https://github.com/janposselt/treadmill-monitor
- https://github.com/cagnulein/qdomyos-zwift
- https://github.com/mobilars/RSC
- https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/
- https://developer.garmin.com/connect-iq/api-docs/Toybox/Activity/WorkoutStep.html
