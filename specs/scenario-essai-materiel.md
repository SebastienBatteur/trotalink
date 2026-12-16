# Spécification — Scénario d'essai du matériel et rapports de compatibilité

Statut : **validée par l'utilisateur** (2026-12-15). Licence des rapports : CC0 1.0.
Choix déjà faits par l'utilisateur : envoi par **formulaire GitHub** (option A, compte GitHub,
pas de serveur) ; Stop console et clé **détectés par le boîtier** (question seulement si rien n'est
capté) ; questions de lecture avec **la valeur attendue** ; **une fiche par machine et par version de
firmware** (même machine reconnue d'un essai à l'autre, nouvelle fiche après une mise à jour).

## 1. But

Un assistant, lancé depuis la page du boîtier, fait passer un tapis et une montre par tous les points
de la page Compatibilité. Le boîtier mesure ce qu'il peut, l'utilisateur confirme ce que seul un
humain voit. À la fin : un commentaire, un rapport JSON, et un envoi par formulaire GitHub. Une action
GitHub vérifie le rapport, le sépare en une fiche **tapis** et une fiche **montre**, et ouvre une pull
request. La page Compatibilité est ensuite construite à partir de ces fiches.

Le même assistant remplace la liste « Validation à refaire » de CLAUDE.md pour nos propres essais.

## 2. Répartition entre les cartes

| Où | Quoi |
|---|---|
| Carte principale | Moteur du scénario (composant pur `essai`, testé sur PC) : enchaînement des étapes, commandes au tapis, mesures automatiques, délais, règles de sécurité, résultats. Identification du tapis et de la montre (empreintes salées). |
| Relais | Page « Essai du matériel » : textes des consignes (le moteur n'envoie que des identifiants d'étape et des valeurs), boutons de réponse, saisie des valeurs lues, commentaire, assemblage et téléchargement du JSON, liens vers GitHub. Garde le dernier rapport (survit à un rechargement de la page). |
| Champ Connect IQ | Nouveau message d'identification de la montre (§ 5.2), une fois par connexion. |
| Site (GitHub Pages) | Page « Déposer un essai » : vérification du JSON, aperçu des deux fiches, ouverture du formulaire GitHub. Page Compatibilité alimentée par les fiches. |
| Dépôt GitHub | Formulaire d'issue `essai.yml`, action de vérification et de création de la pull request, outil d'agrégation. |

Échanges carte principale ⇄ relais : réutiliser `MSG_CALL` (`/api/essai` : `start`, `answer`,
`skip`, `abort`) et ajouter un objet `essai` à l'état JSON (étape en cours, phase, valeurs attendues,
délai restant, résultats déjà obtenus).

## 3. Sécurité (prime sur tout le reste)

Toutes les règles de CLAUDE.md « Sécurité » restent en vigueur. En plus, pendant l'assistant :

1. **Liste de départ obligatoire** (cases à cocher, toutes requises) : clé de sécurité accrochée ;
   personne sur la bande (les essais du tapis se font bande vide) ; je suis à portée de la touche Stop
   de la console ; applis Domyos / Kinomap / Zwift fermées.
2. **Vitesse d'essai plafonnée à 4 km/h**, et jamais au-dessus de min(limite utilisateur, max du
   tapis). Inclinaison d'essai : un seul pas au-dessus du minimum, au plus 2 %.
3. Chaque départ et chaque hausse ≥ 0,5 km/h garde ses **5 s d'alerte** (écran orange, bips, voyant).
4. Le **STOP** de la page reste visible et actif à chaque étape ; BOOT aussi.
5. **Geste à la console hors de l'étape qui le demande** (Status 0x02, 0x03, 0x05 inattendu, 0xFF) :
   le scénario s'interrompt, la commande est suspendue comme d'habitude, les résultats déjà obtenus sont
   gardés et le rapport est marqué « interrompu ».
6. **Personne ne répond** : si une question reste sans réponse 60 s alors que la bande tourne, le
   boîtier arrête la bande (Stop 0x08/1) et met le scénario en pause.
7. **Page perdue** : si le relais ne transmet plus d'action ni de signe de vie de la page pendant 15 s
   alors que la bande tourne, la carte principale arrête la bande. (Exception voulue à « la sécurité
   ne dépend pas du relais » : ici on *ajoute* un arrêt, on n'en retire aucun.)
8. Refus de démarrer l'assistant si : bande en marche, séance ou suivi de la montre en cours, mise à
   jour en cours, tapis non connecté. Pendant l'assistant : séances, suivi et mises à jour refusés.
9. Perte de liaison avec le tapis : scénario interrompu, rien n'est renvoyé à la reconnexion (sauf
   l'étape T12 qui provoque elle-même la coupure, bande arrêtée).

## 4. Déroulement

Deux parcours, lançables séparément ou ensemble : **Tapis** puis **Montre**. Chaque étape a un
identifiant égal à celui de la fonction dans `docs/compat-data.js` quand il existe.

Légende : **A** = mesuré par le boîtier, sans question ; **A→Q** = mesuré, question seulement si rien
n'est capté dans le délai ; **Q** = question à l'utilisateur, avec la valeur attendue.

Réponses aux questions de lecture : « Oui, exactement » / « Proche » / « Non » ; avec « Proche » ou
« Non », saisie obligatoire de la valeur lue (gardée dans le rapport, avec la valeur attendue).
Réponses oui/non : « Oui » / « Non » / « Je ne sais pas » (→ `tbc`).

### 4.1 Tapis (bande vide)

| # | Id | Consigne / action du boîtier | Mesure | Type |
|---|---|---|---|---|
| T1 | `svc`, `feature`, `range`, `incFeat`, `incRange` | Lecture : service 0x1826, Feature, plage de vitesse, plage d'inclinaison, service Device Information 0x180A s'il existe (fabricant 0x2A29, modèle 0x2A24, firmware 0x2A26, matériel 0x2A27). | valeurs lues | A |
| T2 | `ctrl` | Request Control 0x00. | code de réponse, délai | A |
| T3 | `start` | Alerte 5 s, Start/Resume 0x07. Puis : « La bande doit avancer lentement (environ 1 km/h). Avance-t-elle ? » | réponse 0x80, Status 0x04 éventuel | A + Q |
| T4 | `setspd`, `stSpeed`, `speed` | Alerte 5 s, consigne **4,0 km/h**. Attente de la fin de rampe (≈ 10 s). « La console doit afficher **4,0 km/h**. » | réponse, écho 0x05 (< 3 s), Treadmill Data = 4,00 | A + Q (valeur) |
| T5 | `setspd` | Baisse immédiate à **2,0 km/h**, attente ≈ 6 s. « La console doit afficher **2,0 km/h**. » | réponse, écho | A + Q (valeur) |
| T6 | `pause` | Pause 0x08/2. « La bande doit s'arrêter. S'est-elle arrêtée ? » Puis alerte 5 s et reprise 0x07 (2 km/h). | réponse, Status | A + Q |
| T7 | `stSpeed` (geste) | « Appuie **une fois sur +** à la console. » | Status 0x05 d'une valeur ≠ notre consigne → geste reconnu, commande suspendue | A→Q (15 s) |
| T8 | `stUser` | « Appuie sur **Stop** à la console. » | Status 0x02 | A→Q (15 s) |
| T9 | `stStart` | « Appuie sur **Start** à la console. » (la bande repart à la vitesse de la console) | Status 0x04 | A→Q (15 s) |
| T10 | `stop` | Stop 0x08/1 par le boîtier. « La bande doit s'arrêter. S'est-elle arrêtée ? » | réponse | A + Q |
| T11 | `stKey` | Bande en marche à la vitesse minimale du tapis (alerte de 5 s) : « **Retire la clé** de sécurité. » puis « Remets la clé. » (le T900D n'envoie rien si la bande est arrêtée, relevé du 2026-12-16) | Status 0x03, ou arrêt 0x02 selon le tapis | A→Q (15 s) |
| T12 | `reco` | Bande arrêtée : coupure volontaire de la liaison (comme `coupe`), attente de la reconnexion (≤ 60 s). | reconnecté, aucune consigne renvoyée | A |
| T13 | `setinc`, `stIncl` | Seulement si `incFeat`/`incRange` le permettent. Alerte 5 s, départ 2 km/h, consigne inclinaison = un pas au-dessus du minimum (≤ 2 %). « La console doit afficher **X,X %**. » Puis retour au minimum, puis Stop. | réponse (refus 0x03 → `ko`), écho 0x06 | A + Q (valeur) |
| T14 | STOP page | Départ 2 km/h (alerte 5 s), puis « Appuie sur le **gros bouton STOP** de la page. » | commande Stop envoyée, réponse | A + Q (« la bande s'est arrêtée ? ») |
| T15 | `stLost` | Rien à provoquer : noté `ok` si un Status 0xFF a été reçu et traité pendant l'essai, sinon `tbc`. | — | A |
| T16 | `hr` | FC dans Treadmill Data pendant l'essai (≠ 0) : `ok` si vue, sinon `tbc` (« pas de capteur »). | — | A |
| T17 | `usb` | « Le boîtier est-il alimenté par le port USB de la console ? » Si oui : « Après la mise en veille du tapis, le voyant rouge du boîtier reste-t-il allumé ? » | — | Q (facultatif) |

Si le tapis refuse une commande (code ≠ 1), l'étape est `ko` avec le code, et les étapes qui en
dépendent passent en `tbc` (« non testable ») sans être exécutées.

### 4.2 Montre

Préparation affichée : footpod « Trotalink » appairé, activité **Tapis de course** démarrée sur la
montre, diffusion de la FC activée dans les paramètres de l'activité, champ « Etape tapis » sur un
écran (facultatif). Bande vide, l'utilisateur tient la montre et regarde son écran.

| # | Id | Consigne / action du boîtier | Mesure | Type |
|---|---|---|---|---|
| M1 | identification | Message d'identification du champ (§ 5.2) s'il est installé ; sinon, choix du modèle dans une liste ou saisie libre. | numéro de pièce, firmware, empreinte | A ou saisie |
| M2 | `footpod` | — | liaison footpod établie, abonnement RSC actif | A |
| M3 | `hrbcast` | « Active la diffusion de la FC si ce n'est pas fait. » | mesures FC reçues sur la liaison (< 30 s) | A→Q |
| M4 | allure | Alerte 5 s, départ, **4,0 km/h** stabilisé. « La montre doit afficher **15:00 /km**. » | — | Q (valeur) |
| M5 | cadence | « La montre doit afficher environ **104 pas/min**. » (66 + 9,5 × 4 ; vérifie que la cadence par jambe est bien doublée) | — | Q (valeur) |
| M6 | distance | Après 2 min à 4 km/h : « Le boîtier a compté **X,XX km** depuis le départ. Quelle distance affiche la montre ? » (lue sur l'activité) | distance du footpod | Q (valeur) |
| M7 | `autopause` | Arrêt de la bande par le boîtier. « L'activité de la montre doit se mettre **en pause d'elle-même** dans les 10 s. Est-ce le cas ? » | footpod à 0 | Q |
| M8 | `field` | Si le champ est installé : connexion au relais, authentification (si code montre), étapes reçues. | messages reçus, CRC, version | A |
| M9 | `api` | Pas mesuré : repris de la liste du SDK (`compat-montres.js`) d'après le numéro de pièce. | — | — |
| M10 | `follow` | **Facultatif** (« essai complet du suivi ») : entraînement de test chargé sur la montre (allure 15:00 → 12:00 /km), armement, départ par le chrono, pause, reprise, fin. Toujours ≤ 5 km/h. | étapes, départ, pause, arrêt | A + Q |

### 4.3 Fin

Récapitulatif (tableau des étapes, statut, attendu / lu), **champ commentaire** (avertissement : « Ce
texte sera public sur GitHub : pas de nom, d'adresse, de mot de passe »), puis :
« Télécharger le rapport » et « Envoyer sur GitHub » (§ 7). Le rapport reste disponible sur le relais
jusqu'au prochain essai.

## 5. Identification du matériel

### 5.1 Principe

- **Sel du boîtier** : 16 octets aléatoires tirés au premier démarrage de la carte principale
  (`esp_fill_random`), gardés en NVS (`ident`/`salt`), conservés par les mises à jour. Jamais publié,
  jamais affiché, effacé seulement par un effacement complet de la flash.
- **Identifiant de machine** = 8 premiers octets de HMAC-SHA256(sel, donnée) en hexadécimal, préfixé
  `t-` (tapis) ou `m-` (montre).
  - Tapis : donnée = adresse Bluetooth du tapis (+ numéro de série 0x2A25 s'il existe, jamais publié).
  - Montre : donnée = empreinte envoyée par le champ (§ 5.2) ; sans champ : adresse Bluetooth de la
    montre sur la liaison footpod si elle est publique ou statique, sinon pas d'identifiant (`null`).
- Même boîtier + même machine ⇒ même identifiant. Personne ne peut retrouver l'adresse sans le sel.
  Limite assumée : la même machine essayée avec un autre boîtier aura un autre identifiant.
- **Clé de fiche** = modèle + identifiant + firmware, ex. `domyos-t900d--t-3fa9c1d2e4b5a697--fw-1.2.3`.
  Une nouvelle version de firmware ⇒ nouvelle fiche ; les anciennes restent.
  Firmware illisible (pas de 0x2A26) ⇒ `fw-inconnu` (une mise à jour ne pourra pas être détectée).

### 5.2 Message d'identification de la montre (champ → relais → carte principale)

Nouvelle écriture sur le service « étape » (caractéristique 7a1b0004-…, même authentification que
les étapes), **une fois par connexion**, ≤ 20 octets :

| Octet | Contenu |
|---|---|
| 0 | `0x49` ('I') |
| 1 | version = 1 |
| 2–6 | partie centrale du numéro de pièce, ASCII (`006-B4313-00` → `B4313`) |
| 7–8 | firmware de la montre, u16 LE = majeur × 100 + mineur (`System.getDeviceSettings().firmwareVersion`) |
| 9–16 | 8 premiers octets de SHA-256(`uniqueIdentifier`), calculés sur la montre |
| 17–18 | réservé (0) |
| 19 | CRC-8 (poly 0x07, init 0) des octets 0 à 18 |

L'`uniqueIdentifier` brut ne quitte jamais la montre. Le relais transmet le message tel quel
(nouveau type UART ou message long) ; la carte principale le sale (§ 5.1).
Vérifié dans le SDK 9.3.1 pour `epix2pro47mm` : `partNumber`, `firmwareVersion` et
`uniqueIdentifier` existent (numéro de pièce `006-B4313-00`). **À vérifier** : niveau d'API minimal de
`partNumber` (le champ vise 3.2.0) — utiliser `has :partNumber` et envoyer `00000` sinon.

## 6. Rapport JSON (schéma `trotalink-essai/1`)

```json
{
  "schema": "trotalink-essai/1",
  "date": "2026-12-15",
  "etat": "complet",
  "trotalink": { "principale": "575752c", "relais": "575752c" },
  "tapis": {
    "id": "t-3fa9c1d2e4b5a697",
    "fabricant": "Decathlon", "modele": "T900D", "firmware": "1.2.3", "materiel": null,
    "vitesse": { "min": 1.0, "max": 18.0, "pas": 0.1 },
    "inclinaison": null,
    "feature": "0x0000xxxx", "cibles": "0x0000xxxx"
  },
  "montre": {
    "id": "m-8c2e7a10b9f4d563",
    "piece": "006-B4313-00", "ciq": "epix2pro47mm", "firmware": "19.15", "saisi": null
  },
  "tests": [
    { "id": "setspd", "statut": "ok", "source": "mesure", "detail": "réponse 1 en 38 ms, écho 0x05" },
    { "id": "setspd-console", "statut": "ok", "source": "utilisateur", "attendu": "4.0", "lu": "4.0" },
    { "id": "allure", "statut": "ko", "source": "utilisateur", "attendu": "15:00", "lu": "15:40" }
  ],
  "commentaire": "…"
}
```

Règles :
- `date` : jour seulement (fourni par le téléphone ; le boîtier n'a pas d'horloge). Pas d'heure.
- `etat` : `complet`, `partiel` (étapes sautées) ou `interrompu` (§ 3.5).
- `statut` : `ok`, `ko` ou `tbc` ; `source` : `mesure`, `utilisateur` ou `non-fait`.
- `id` de test : liste fermée, alignée sur `tapisFonctions` et `montreFonctions` de
  `docs/compat-data.js`, plus les détails (`setspd-console`, `allure`, `cadence`, `distance`,
  `stop-page`).
- Interdit dans le rapport : adresse Bluetooth, numéro de série, `uniqueIdentifier` brut, sel, nom du
  réseau Wi-Fi, code d'accès, code montre.
- `ciq` est retrouvé par la page depuis le numéro de pièce, avec la liste du SDK (même source que
  `tools/ciq_compat.py`, qui exportera aussi les numéros de pièce).
- Taille maximale : 16 Ko ; commentaire ≤ 2000 caractères ; chaînes du tapis ≤ 64 caractères.
- Le schéma est publié dans `docs/essais/schema.json` et sert aux deux vérifications (page et action).

## 7. Envoi par formulaire GitHub (option A)

### 7.1 Depuis la page du boîtier

Le téléphone n'a pas Internet sur le point d'accès « Trotalink ». La page propose :
1. **Télécharger le rapport** (`essai-<tapis>-<montre>-<date>.json`).
2. **Envoyer sur GitHub** : ouvre la page « Déposer un essai » du site avec le rapport (copié dans le
   presse-papiers, ou transmis dans l'adresse s'il est assez court). Fonctionne dès que le téléphone
   retrouve Internet (Wi-Fi maison ou données mobiles).

### 7.2 Page « Déposer un essai » du site (`docs/deposer.html`)

- On colle ou on glisse le JSON. La page le vérifie avec `schema.json` (structure, valeurs permises,
  tailles, absence des données interdites) et refuse un fichier mal formé avec la liste des erreurs.
- Aperçu des **deux fiches** qui seront créées (tapis, montre), avec leur clé, pour que l'auteur voie
  ce qui sera publié.
- Bouton « Envoyer » : ouvre le formulaire d'issue GitHub `essai.yml`, rapport pré-rempli si l'adresse
  reste sous ~7000 caractères, sinon rapport copié dans le presse-papiers avec la consigne de le coller.
- Mêmes règles graphiques que le reste du site (`style.css`, classes `.badge`, pas de `<style>` local).

### 7.3 Formulaire d'issue `.github/ISSUE_TEMPLATE/essai.yml`

Champs : rapport (zone de texte, bloc JSON, obligatoire) ; case **obligatoire** « Je place ce
rapport dans le domaine public (CC0 1.0) » ; case « La clé de sécurité était accrochée pendant les
essais » (obligatoire). Étiquette automatique `essai`.
Pas de captcha : le compte GitHub sert de filtre, et l'auteur peut être recontacté.

### 7.4 Action GitHub `.github/workflows/essai.yml`

Deux temps (modifié le 2026-12-15 : un compte GitHub quelconque ne doit pas pouvoir faire créer une
branche ni une pull request).

**Vérification** — à l'ouverture ou à la modification d'une issue étiquetée `essai` :
1. Lit le corps de l'issue **depuis le fichier d'événement** (`$GITHUB_EVENT_PATH`), jamais par
   `${{ github.event.issue.body }}` dans une commande (injection de script).
2. Extrait le bloc JSON, le vérifie avec `docs/essais/schema.json` (même schéma que la page), plus les
   règles du § 6 et les deux cases du formulaire.
3. Commente l'issue : rapport valide avec l'aperçu des deux clés de fiche, ou liste des erreurs et
   étiquette `invalide`. **Aucune branche, aucune pull request** ; permissions `contents: read`,
   `issues: write`.
4. Issue modifiée alors qu'elle porte `essai-accepte` : l'étiquette est retirée (le mainteneur la
   remet après relecture) ; la pull request n'est pas mise à jour.

**Acceptation** — quand l'étiquette **`essai-accepte`** est ajoutée :
1. Vérifie que la personne qui l'a posée (`github.event.sender`) a les droits d'écriture sur le
   dépôt, par l'API `GET /repos/{owner}/{repo}/collaborators/{sender}/permission` (rôle `admin`,
   `maintain` ou `write`) ; `author_association` ne sert pas. Sinon : étiquette retirée, commentaire.
2. Revérifie le rapport (refus : étiquette retirée, `invalide`, commentaire).
3. Sépare le rapport en deux fiches :
   - `docs/essais/tapis/<clé-tapis>.json` : identité du tapis + liste `essais[]` (date, version de
     Trotalink, clé de la montre utilisée, tests du tapis, commentaire, numéro de l'issue) ;
   - `docs/essais/montres/<clé-montre>.json` : identité de la montre + liste `essais[]` (date,
     version, clé du tapis utilisé, tests de la montre, commentaire, numéro de l'issue).
   Fiche existante (même machine, même firmware) : l'essai est **ajouté** à `essais[]` (un essai de
   la même issue est remplacé).
4. Crée ou met à jour la branche `essai/<numéro>` et ouvre la pull request « Essai : <tapis> +
   <montre> » (« Closes #<numéro> »), puis commente l'issue avec le lien. Le mainteneur relit et
   fusionne.
5. Permissions de ce temps seulement : `contents: write`, `pull-requests: write`, `issues: write`,
   jeton `GITHUB_TOKEN` seulement. Note : une pull request créée avec `GITHUB_TOKEN` ne relance pas
   les autres actions ; la vérification est donc faite ici.

### 7.5 Agrégation pour la page Compatibilité

Un outil (`tools/build_compat.py`), lancé par une action à chaque fusion sur `main`, lit
`docs/essais/**` et écrit `docs/compat-essais.js`. La page Compatibilité l'affiche à côté des données
actuelles de `compat-data.js` (qui garde les fonctions, les tapis annoncés et les sources de la
recherche). Règles d'affichage :
- par modèle : `Confirmé` si au moins un essai `ok` sur le firmware le plus récent connu et aucun
  `ko` sur ce firmware ; `Infirmé` si `ko` sans `ok` ; **`Contradictoire`** si les deux ;
- détail par fiche (machine + firmware), nombre d'essais, date du dernier ;
- valeurs « attendu / lu » visibles au survol (ex. allure 15:00 attendue, 15:40 lue).
Les statuts saisis à la main pour le T900D et l'Epix Pro sont remplacés par leurs fiches dès le premier
essai fait avec l'assistant.

## 8. Tests et validation

- Tests PC du moteur `essai` : enchaînement complet, refus d'une commande, geste console inattendu
  (interruption), absence de réponse 60 s (arrêt), perte de la page 15 s (arrêt), plafond 4 km/h,
  alertes 5 s avant chaque hausse, étapes A→Q (événement reçu / délai dépassé).
- Tests PC du HMAC d'identification (vecteur fixe) et du message 'I' (CRC, encodage).
- Test du schéma : rapports valides et invalides (données interdites, ids inconnus, tailles), avec les
  mêmes fichiers pour la page et pour l'action.
- Essai réel sur T900D + Epix Pro, avec la confirmation de sécurité habituelle avant tout essai de
  bande.

## 9. Points à vérifier avant de coder

1. Le T900D expose-t-il le service Device Information (0x180A) et un firmware lisible ?
2. `partNumber` est-il disponible au niveau d'API du champ (3.2.0) ? Sinon, relever `minApiLevel` ou
   accepter `00000`.
3. Adresse Bluetooth de l'Epix Pro sur la liaison footpod : publique, statique ou privée résoluble ?
4. *(Décidé le 2026-12-15)* Licence des rapports : **CC0 1.0** (domaine public, couvre aussi le droit
   sui generis des bases de données ; aucun frein à une commercialisation). Le dossier `docs/essais/`
   reçoit un `LICENSE` CC0 et la page Compatibilité le mentionne. Les données Decathlon reprises dans
   `compat-data.js` restent sous CC-BY-4.0 et doivent être citées.
5. Coût mémoire du moteur sur la carte principale (RAM libre actuelle à mesurer).

## 10. Découpage proposé

1. Schéma JSON, page « Déposer un essai », formulaire d'issue, action et agrégation (testables sans
   matériel, avec des rapports d'exemple).
2. Moteur `essai` (PC), puis parcours **Tapis** sur la carte principale et la page du relais.
3. Identification : sel, HMAC, message 'I' du champ Connect IQ, parcours **Montre**.
4. Essai complet T900D + Epix Pro, premier rapport publié, statuts manuels remplacés par les fiches.
