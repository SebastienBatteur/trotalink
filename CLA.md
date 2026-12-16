# Accord de contribution individuel (CLA) — Trotalink

Version 1.0 du 15 décembre 2026.

> [!IMPORTANT]
> **Ce texte n'est pas un avis juridique.** Il a été rédigé pour le projet sans l'aide d'un
> juriste. Il doit être relu par un juriste (droit d'auteur et droit des contrats du pays du
> Mainteneur) **avant toute commercialisation** et avant d'être opposé à qui que ce soit.

## Pourquoi cet accord

Trotalink est publié sous **GNU Affero General Public License v3.0 ou ultérieure**
(`AGPL-3.0-or-later`, fichier [LICENSE](LICENSE)), et le restera. Le Mainteneur souhaite
toutefois garder la possibilité de distribuer aussi le projet sous d'autres conditions, par
exemple dans un boîtier vendu avec un logiciel sous une autre licence, y compris non libre. Sans
accord, il ne le pourrait pas pour le code écrit par d'autres : chaque contributeur reste seul
titulaire de ses droits et n'a accordé que l'AGPL.

Cet accord demande donc à chaque contributeur une **licence large**, et non une cession :

- **vous restez propriétaire** du droit d'auteur sur votre contribution et pouvez l'utiliser
  comme vous le voulez ailleurs ;
- vous permettez au Mainteneur de la distribuer aussi sous une autre licence, libre, commerciale
  ou propriétaire (article 2.3) ;
- en échange, le Mainteneur s'engage à **publier aussi son code source sous la licence libre** du
  projet en vigueur au moment de votre contribution (AGPL-3.0-or-later aujourd'hui).

**Modèle suivi.** La structure et l'esprit suivent les **Harmony Agreements** (version 1.0,
accord individuel « HA-CLA-I », variante *licence* et non cession, option de licence sortante
« toute licence », qui impose de garder aussi la licence du projet ; la liste des licences
sortantes est ici énumérée pour le droit belge). La licence de brevet et sa
clause de résiliation en cas de procès reprennent l'**Apache Individual Contributor License
Agreement** (ICLA v2.0). Le texte ci-dessous est une rédaction française originale inspirée de ces
modèles ; il n'en est pas une traduction officielle. Harmony Agreements : harmonyagreements.org,
textes sous licence Creative Commons Attribution 3.0 ; Apache ICLA : apache.org/licenses/icla.pdf.

## Ce qui est concerné, et ce qui ne l'est pas

| Contribution | Régime |
|---|---|
| Code (firmware, relais, champ de données Connect IQ, outils, tests, page web du boîtier), scripts de construction, documentation du projet, schémas et fichiers du boîtier | **Cet accord** + AGPL-3.0-or-later |
| **Rapports d'essai** du matériel : fichiers du dossier `docs/essais/`, formulaire d'essai GitHub, et les seuls statuts et notes d'essai ajoutés à `docs/compat-data.js` | **Hors accord** : versés au domaine public, **CC0 1.0** (voir [CONTRIBUTING.md](CONTRIBUTING.md)) |
| Données reprises du dépôt Decathlon `domyos-developers` dans `docs/compat-data.js` | Restent sous **CC-BY-4.0** (Decathlon) : ni cet accord ni CC0 ne s'y appliquent |
| Logiciels tiers (ESP-IDF, NimBLE, cJSON…) | Leurs propres licences (voir [NOTICE.md](NOTICE.md)) ; ne proposez pas de code tiers comme le vôtre (article 5) |

## Accord

### 1. Définitions

- **« Mainteneur »** : Sebastien Batteur, personne physique, contact : contact@trotalink.com, qui
  publie et gère le projet
  Trotalink, ainsi que toute personne à qui il transmet la gestion du projet et les droits
  issus de cet accord (article 7). Le Mainteneur est aussi le titulaire indiqué dans
  [NOTICE.md](NOTICE.md).
- **« Vous »** : la personne physique qui accepte cet accord pour ses propres contributions.
  Une personne qui contribue dans le cadre de son emploi ou pour le compte d'une entreprise
  doit aussi faire signer l'accord entreprise (voir plus bas).
- **« Contribution »** : toute œuvre ou partie d'œuvre (code, documentation, image, fichier de
  conception…) que Vous soumettez au Mainteneur pour inclusion dans le projet, notamment par une
  demande de fusion (pull request) ou un correctif, après que Vous avez accepté cet accord. Du code
  proposé dans une issue ou un message n'est repris que si son auteur a accepté cet accord ;
  sinon, le Mainteneur l'écrit autrement. Ce que Vous marquez clairement « pas une contribution »
  et les rapports d'essai définis plus haut n'en sont pas.
- **« Projet »** : Trotalink et toute œuvre dérivée, version ou produit du Mainteneur qui inclut
  tout ou partie d'une Contribution.
- **« Date de soumission »** : date à laquelle Vous soumettez une Contribution.

### 2. Licence de droit d'auteur

2.1. Vous restez titulaire de tous vos droits sur vos Contributions. Rien dans cet accord n'est
une cession.

2.2. Vous accordez au Mainteneur, pour chaque Contribution, une licence **mondiale, non exclusive,
gratuite (sans rémunération), irrévocable, pour toute la durée des droits d'auteur**, avec le droit
d'accorder des sous-licences à plusieurs niveaux. Elle couvre les modes d'exploitation suivants,
par tout procédé **connu à la Date de soumission** :

a) **reproduction** de la Contribution, en tout ou en partie, sous forme de code source ou
   exécutable, sur tout support connu à cette date (mémoire d'un appareil, disque, serveur,
   téléchargement, papier) ;

b) **adaptation** : modification, correction, traduction, portage vers un autre matériel,
   combinaison avec d'autres œuvres et création d'œuvres dérivées ;

c) **distribution** d'exemplaires, vente, location et prêt, notamment comme micrologiciel intégré à
   un appareil vendu ou loué (boîtier Trotalink ou produit qui le remplace), comme application
   (téléphone, ordinateur, montre) ou comme fichier de mise à jour ;

d) **communication au public** et mise à disposition en ligne, y compris comme service en ligne
   ou page web servie par un appareil ;

e) **octroi de licences** sur la Contribution et le Projet à des tiers, aux conditions de
   l'article 2.3.

Chacun de ces modes peut être exercé à titre commercial ou non, pour la Contribution seule ou au
sein du Projet.

2.3. **Licence sortante.** Sur la base de la licence de l'article 2.2, le Mainteneur peut
distribuer la Contribution et le Projet sous l'une ou plusieurs des licences suivantes :

a) une licence libre, à copyleft (GPL, LGPL, AGPL…) ou permissive (MIT, BSD, Apache…) ;

b) une licence **commerciale ou propriétaire**, payante ou non, qui peut interdire l'accès au code
   source, sa modification ou sa redistribution par le licencié, par exemple la licence
   d'utilisation du logiciel d'un boîtier vendu.

En contrepartie, et aussi longtemps que le Mainteneur distribue une version du Projet qui contient la
Contribution, il s'engage à **publier gratuitement le code source correspondant** de cette
Contribution, telle qu'incluse dans le Projet, sous la ou les licences libres que le Projet utilise
à la Date de soumission (aujourd'hui AGPL-3.0-or-later), à un endroit accessible au public (par
exemple le dépôt du Projet).

2.4. Cette licence n'empêche en rien Vous ou des tiers d'utiliser la Contribution sous la licence
libre du Projet.

### 3. Licence de brevet

3.1. Vous accordez au Mainteneur et aux destinataires du Projet une licence de brevet
**mondiale, non exclusive, gratuite et irrévocable** (sauf article 3.2) pour fabriquer, faire
fabriquer, utiliser, vendre, offrir à la vente, importer et transférer de toute autre manière le
Projet, pour les seules revendications de brevet que Vous pouvez concéder et qui seraient
nécessairement contrefaites par votre Contribution seule ou par sa combinaison avec le Projet
auquel Vous l'avez soumise.

3.2. Si une personne engage une action en contrefaçon de brevet (y compris une demande
reconventionnelle) affirmant que votre Contribution, ou le Projet qui l'inclut, contrefait un
brevet, les licences de brevet accordées à cette personne pour cette Contribution prennent fin à
la date de l'action.

### 4. Droit moral

4.1. Votre droit moral (paternité, respect de l'œuvre) reste le vôtre. Cet article n'est pas une
renonciation globale : il ne porte que sur les points précis ci-dessous.

4.2. **Respect de l'œuvre.** Vous ne vous opposerez pas aux modifications, adaptations,
corrections et combinaisons de la Contribution décrites à l'article 2.2 b), sauf si elles portent
atteinte à votre honneur ou à votre réputation.

4.3. **Paternité.** Vous acceptez que votre nom figure dans l'historique du dépôt du Projet et dans
ses fichiers d'auteurs ou de mentions légales, et non sur chaque exemplaire, écran ou produit qui
contient la Contribution. Vous pouvez demander à tout moment que votre nom soit retiré de ces
fichiers (contribution anonyme ou sous pseudonyme).

### 5. Vos déclarations

Vous déclarez que :

a) Vous êtes majeur et capable de conclure cet accord, ou que votre représentant légal l'accepte
pour Vous ;

b) chaque Contribution est votre création originale, ou que Vous avez le droit de la soumettre
sous cet accord ;

c) si votre employeur ou un client a des droits sur ce que Vous créez (contrat de travail, de
prestation), il Vous a autorisé à soumettre la Contribution sous cet accord, ou il a signé
l'accord entreprise ;

d) toute partie qui n'est pas de Vous est signalée dans la Contribution, avec son origine, son
auteur et sa licence, et que Vous n'en présentez aucune comme la vôtre ; le code écrit avec un
outil de génération (assistant d'IA par exemple) est permis, à condition que Vous l'ayez relu et
que Vous puissiez faire les déclarations du présent article à son sujet ;

e) à votre connaissance, la Contribution ne porte pas atteinte aux droits d'un tiers.

Vous informerez le Mainteneur si l'une de ces déclarations cesse d'être exacte.

### 6. Absence de garantie et obligation

6.1. Sauf l'article 5, Vous fournissez vos Contributions **« en l'état », sans garantie** d'aucune
sorte, expresse ou implicite, notamment de qualité, d'adéquation à un usage ou de sécurité.

6.2. Le Mainteneur n'a aucune obligation d'utiliser une Contribution. Il reste libre de la
refuser, de la modifier ou de la retirer.

6.3. Dans la mesure permise par la loi, aucune des parties n'est responsable envers l'autre des
dommages indirects résultant de cet accord.

### 7. Transmission

Le Mainteneur peut transmettre cet accord et les droits qui en découlent à une personne ou une
société qui reprend la gestion du Projet (par exemple une société créée pour le commercialiser),
à condition qu'elle reprenne aussi l'engagement de l'article 2.3. Il en informe les
contributeurs dans le dépôt du Projet.

### 8. Acceptation, durée, preuve

8.1. Vous acceptez cet accord par écrit, dans la description de la demande de fusion (pull
request), en cochant la case « J'accepte l'accord de contribution (CLA) Trotalink v1.0 » **et** en
indiquant votre **nom complet** sur la ligne prévue (« Nom complet : … »). Si le modèle n'apparaît
pas, écrivez : « J'accepte l'accord de contribution (CLA) Trotalink v1.0. Nom complet : … ».
Votre compte GitHub et la date de la demande complètent cette acceptation. Elle vaut pour cette
Contribution et pour toutes vos Contributions suivantes au Projet, tant que Vous ne la retirez pas.

8.2. Vous pouvez la retirer pour l'avenir à tout moment, par écrit (issue ou message au
Mainteneur). Le retrait ne touche pas les Contributions déjà soumises.

8.3. Une nouvelle version de cet accord ne s'applique qu'aux Contributions soumises après que Vous
l'avez acceptée. Chaque version porte un numéro et une date (en tête de ce texte), et toutes les
versions restent lisibles dans l'historique du dépôt.

8.4. **Preuve.** Le Mainteneur inscrit chaque acceptation dans le registre
[CLA-signataires.md](CLA-signataires.md) du dépôt (nom complet, compte GitHub, version de l'accord,
date, lien vers la demande de fusion) et en garde une copie hors de GitHub. Ce registre, la demande
de fusion, son historique et les commits signés (`Signed-off-by` avec votre nom) servent de preuve
écrite de l'acceptation et de la Date de soumission.

8.5. **Données personnelles.** Les données de l'article 8.4 sont traitées par le Mainteneur pour
prouver les droits accordés par cet accord (intérêt légitime, RGPD art. 6.1 f), conservées pendant
la durée des droits d'auteur sur vos Contributions, et publiées dans le dépôt. Vous pouvez y accéder
et demander leur rectification par une issue ou un message au Mainteneur ; leur effacement n'est
possible que si vos Contributions sont retirées du Projet. Responsable du traitement : le
Mainteneur.

### 9. Droit applicable

Cet accord est régi par le droit belge. Litiges : tribunaux de l'arrondissement judiciaire de
Bruxelles. Si une clause est déclarée nulle ou inapplicable, le reste de l'accord s'applique, et la
clause est remplacée par celle qui s'en rapproche le plus en restant valable.

### 10. Langue

Une traduction anglaise est fournie pour information ([CLA.en.md](CLA.en.md)). **En cas de
différence, le texte français fait foi.**

## Accord entreprise (CCLA)

Si vous contribuez dans le cadre de votre emploi ou pour une entreprise, celle-ci est en général
titulaire des droits sur votre travail : votre acceptation seule ne suffit pas. Demandez au
Mainteneur l'accord entreprise par une issue, avant la demande de fusion. Il reprendra les mêmes
conditions, sur le modèle de l'accord entreprise des Harmony Agreements (HA-CLA-E) et de l'Apache CCLA, signé par une personne habilitée et listant les
employés autorisés à contribuer. **Il n'est pas encore rédigé** : il le sera à la première
demande, avec l'aide d'un juriste.

## Points à faire vérifier par un juriste

- Les articles 2.2 et 2.3 au regard du Code de droit économique, livre XI (contrats d'auteur
  d'interprétation stricte ; modes d'exploitation, rémunération, étendue et durée à déterminer
  expressément ; nullité pour les formes d'exploitation encore inconnues) et des règles propres
  aux programmes d'ordinateur. Les modes d'exploitation et les licences sortantes sont désormais
  énumérés et limités aux procédés connus à la Date de soumission : le juriste dira si c'est assez
  précis, et si le titre sur les programmes d'ordinateur permet d'aller plus loin.
- L'article 4 (droit moral) : renonciation limitée à des points précis (une renonciation globale
  est nulle en droit belge) ; réserve de l'atteinte à l'honneur ou à la réputation.
- Le mode d'acceptation (case cochée + nom complet dans la demande de fusion, registre) comme
  preuve écrite suffisante au sens du livre XI et du livre 8 du Code civil (preuve), en particulier
  pour des contributeurs d'autres pays ; validité de la clause d'élection de for pour eux.
- L'article 8.5 (RGPD) et la mention de l'article 7 (transmission à une société).
- La protection par le droit d'auteur des parties du code générées avec une IA (création
  intellectuelle humaine requise), à évaluer avant de compter sur une licence propriétaire, et la
  déclaration de l'article 5 d) à leur sujet.
- L'article 5 a) (contributeurs mineurs) : forme de l'accord du représentant légal.
- La rédaction de l'accord entreprise, et le cas des contributions déjà reçues avant cet accord
  (à faire accepter rétroactivement ou à réécrire avant toute distribution sous une autre licence).
