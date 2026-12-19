# Participer à Trotalink

[English](CONTRIBUTING.md) · **Français**

Merci de votre intérêt ! Toute aide est bienvenue : essais sur d'autres tapis ou montres,
corrections, traductions, documentation.

Lisez d'abord le [code de conduite](CODE_OF_CONDUCT.fr.md). Le projet est maintenu bénévolement, au
mieux, quand le temps le permet : il n'y a pas de support garanti ni de délai de réponse.

## Licence de vos contributions

Trotalink est distribué sous **GNU Affero General Public License v3.0 ou ultérieure**
(`AGPL-3.0-or-later`, fichier [LICENSE](LICENSE)). En proposant une contribution, vous acceptez
qu'elle soit publiée sous cette même licence.

### Code et documentation : accord de contribution (CLA)

Toute contribution de code ou de documentation demande d'accepter l'**accord de contribution**
[CLA.md](CLA.md) (version 1.0, modèle Harmony Agreements, licence de brevet reprise de l'Apache
ICLA). En résumé :

- vous **restez propriétaire** de votre droit d'auteur ;
- vous accordez au mainteneur une licence large, qui lui permet de distribuer aussi le projet sous
  une autre licence, **y compris commerciale ou propriétaire** (par exemple dans un boîtier vendu) ;
- en échange, le code source de votre contribution reste toujours publié sous la licence libre du
  projet en vigueur au moment où vous l'avez proposée (AGPL-3.0-or-later aujourd'hui).

L'accord est régi par le droit belge (tribunaux de Bruxelles) ; le texte français fait foi, une
traduction anglaise est fournie pour information ([CLA.en.md](CLA.en.md)).

Pour l'accepter, dans la demande de fusion (pull request) :

- cochez la case « J'accepte l'accord de contribution (CLA) Trotalink v1.0 » du modèle **et**
  remplissez la ligne « Nom complet : … » ;
- ou, si le modèle n'apparaît pas, écrivez : « J'accepte l'accord de contribution (CLA)
  Trotalink v1.0. Nom complet : … ».

Une seule acceptation vaut pour toutes vos contributions suivantes. Du code proposé dans une issue
n'est repris que si son auteur a accepté le CLA. Le code écrit avec un assistant d'IA est accepté
si vous l'avez relu et pouvez en répondre comme du vôtre (article 5 d du CLA). Un contributeur
mineur a besoin de l'accord de son représentant légal (article 5 a). Si vous contribuez pour votre
employeur ou une entreprise, ouvrez d'abord une issue : il faut un **accord entreprise** signé par
elle (voir la fin de [CLA.md](CLA.md)).

La CI vérifie la case et le nom (`.github/workflows/cla.yml`, sans secret ni service externe :
elle lit seulement la description de la demande). À la fusion de votre première contribution, le
mainteneur vous inscrit dans le registre [CLA-signataires.md](CLA-signataires.md) (nom complet,
compte GitHub, version, date, lien), dont il garde aussi une copie hors de GitHub.

**Données personnelles.** Ces informations servent uniquement à prouver les droits accordés par
l'accord (intérêt légitime, RGPD), sont publiques dans le dépôt et conservées pendant la durée
des droits d'auteur. Pour y accéder ou les faire corriger : une issue ou un message au mainteneur
(article 8.5 de [CLA.md](CLA.md)).

Les outils de type CLA Assistant n'ont pas été retenus : la version en ligne (cla-assistant.io) est un service externe,
et la version « Lite » est une action tierce qui doit pouvoir écrire dans le dépôt
(`pull_request_target`) pour y enregistrer les signatures.

> Ces textes ne sont pas un avis juridique et doivent être relus par un juriste avant toute
> commercialisation.

### Rapports d'essai : domaine public (CC0), sans CLA

Les **rapports d'essai** du matériel (dossier `docs/essais/`, formulaire d'essai GitHub, et les
statuts et notes d'essai ajoutés à `docs/compat-data.js`) ne sont **pas concernés par le CLA**.
En les proposant, vous les versez au **domaine public** selon
[CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/deed.fr) : chacun peut les reprendre
sans condition. N'y mettez donc rien que vous ne voulez pas voir réutilisé (pas de données
personnelles). Les données reprises du dépôt Decathlon `domyos-developers` dans
`docs/compat-data.js` restent sous **CC-BY-4.0** (attribution à Decathlon).

### Signature des commits

Signez aussi chaque commit (Developer Certificate of Origin, https://developercertificate.org) :

```
git commit -s -m "..."
```

Utilisez votre vrai nom (le même que dans l'acceptation du CLA). La ligne
`Signed-off-by: Nom <adresse>` atteste que vous avez le droit de proposer ce code sous
cette licence. Les nouveaux fichiers sources commencent par :

```c
// SPDX-License-Identifier: AGPL-3.0-or-later
```

## Règles du projet

- **Sécurité d'abord.** Les règles de la section « Sécurité » de [CLAUDE.md](CLAUDE.md) ne se
  négocient pas : plafond de vitesse, alerte 5 s avant toute hausse de 0,5 km/h ou plus, aucun
  démarrage de la bande sans action explicite, le firmware ne se bat jamais avec la console.
  Une contribution qui les affaiblit sera refusée.
- **Testé sur le matériel.** Indiquez dans la demande de fusion ce qui a été vérifié sur un vrai
  tapis (modèle) et une vraie montre, et ce qui ne l'a pas été.
- **Tests PC.** La logique pure va dans `components/` avec des tests dans `test/` ;
  `pio test -e native` doit passer (la CI le vérifie).
- **Pas de secret ni de donnée personnelle dans le dépôt** : mots de passe Wi-Fi
  (`wifi_config.h` est ignoré par git), `release_config.h`, clés de développeur Garmin (`.der`),
  QR codes (`qr/`), binaires (`.prg`, `bin/`), noms de réseaux, adresses, numéros de série.
- **Projet générique** : rien de propre à un seul foyer ou à une seule installation (réseau,
  adresse, réglages personnels) ; ce qui varie va dans les réglages de la page.
- **Documentation à jour** : si le comportement change, mettez à jour `README.md` et `README.fr.md`, le manuel
  (`docs/`, publié sur https://trotalink.com) et `CLAUDE.md` (conception et faits vérifiés). Nouvelle page du
  site : titre, description, adresse « canonical » et ligne dans `docs/sitemap.xml`.
- Commentaires et messages en français, comme le reste du code.

## Traductions

Le français est la seule source ; les autres langues sont fabriquées à partir de dictionnaires. Pour corriger une
traduction, modifiez `traductions/<langue>/page.json` (page du boîtier), `messages.json` (messages des cartes) ou
`site.json` (site) : chaque ligne est `"texte français": "traduction"`. Puis :

```
python tools/langues.py site
python tools/langues.py verifier
```

La seconde commande signale les textes manquants ou périmés et vérifie que les nombres et les balises sont les mêmes
qu'en français. Ne modifiez pas `docs/en/`, `docs/nl/` et `docs/de/` à la main : ils sont fabriqués. Les avertissements de
sécurité doivent rester aussi forts que l'original. Une relecture par des personnes de **langue maternelle néerlandaise ou
allemande** est la bienvenue.

## Proposer une modification

1. Ouvrez d'abord une *issue* pour un changement important, afin d'en discuter.
2. Créez une branche, faites des commits petits et signés.
3. Ouvrez une demande de fusion (pull request) en décrivant le but, les essais faits et les
   risques. Le modèle par défaut contient la case du CLA.

## Confirmer ou infirmer un nouveau matériel

Un autre tapis FTMS ou une autre montre Garmin a été essayé, que ça marche ou non ? Modifiez
`docs/compat-data.js` (statut `ok`, `ko` ou `tbc` pour chaque fonction, avec des notes) et ouvrez
une demande de fusion avec le modèle « Matériel » (ajoutez `?template=materiel.md` à l'adresse de
création de la demande). Si la demande ne contient que des résultats d'essai, cochez la case
« résultats d'essai seulement, sans code » (CC0, pas de CLA) ; si elle modifie aussi du code,
cochez en plus celle du CLA. La page `docs/compatibilite.html` liste toutes les fonctions du tapis et
de la montre que Trotalink utilise. La liste des montres et de leurs API Connect IQ est générée
depuis le SDK : `python tools\ciq_compat.py` (ne pas modifier `docs/compat-montres.js` à la main).

Avec l'assistant « Essai du matériel » du boîtier, le rapport JSON se dépose par la page
`docs/deposer.html` (formulaire d'issue « Essai du matériel ») : l'action `.github/workflows/essai.yml`
le vérifie avec `docs/essais/schema.json` et commente l'issue, sans rien écrire dans le dépôt. Un
mainteneur relit puis pose l'étiquette `essai-accepte` (droits d'écriture vérifiés par l'action) :
l'action vérifie à nouveau, écrit les fiches de `docs/essais/tapis/` et `docs/essais/montres/` et
ouvre la pull request. Modifier l'issue ensuite retire l'étiquette (nouvelle relecture). Après la
fusion, `compat.yml` régénère `docs/compat-essais.js`. Ces rapports sont dans le domaine public (CC0 1.0, `docs/essais/LICENSE`).
Tests sans matériel : `python tools/essai_rapport.py tester` et `python tools/build_compat.py --tester`
(et `docs/deposer.html?test` dans le navigateur, mêmes exemples).

## Signaler un problème

Ouvrez une *issue* avec : version du firmware (page Réglages → Entretien), modèle de tapis et de
montre, ce qui était attendu, ce qui s'est passé, et le journal de la page si possible. Retirez
d'abord les données personnelles du journal (noms de réseaux Wi-Fi, adresses).
Pour une faille de sécurité, voir [SECURITY.fr.md](SECURITY.fr.md) (pas d'issue publique).

## Comportement

Voir le [code de conduite](CODE_OF_CONDUCT.fr.md) (Contributor Covenant 2.1).
