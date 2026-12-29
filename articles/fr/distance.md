---
slug: distance-montre-tapis
theme: mesurer
titre: Pourquoi la montre et le tapis n'affichent pas la même distance ?
titre_seo: Distance différente entre montre et tapis de course : pourquoi ?
desc: La montre devine la distance d'après vos bras, le tapis compte les tours de bande. Comment savoir lequel a raison, et comment les mettre d'accord.
clair: Sur un tapis, le GPS ne peut pas mesurer la distance, car vous restez sur place : la montre l'**estime** d'après les mouvements du bras. Le tapis, lui, calcule la distance avec la vitesse de sa bande. Un tapis bien entretenu est souvent plus proche de la réalité, mais il peut aussi se tromper de quelques pour cent. Pour les mettre d'accord, étalonnez la montre ou donnez-lui la vitesse du tapis avec un [capteur de foulée](art:footpod).
publie: 2026-12-20
maj: 2026-12-29
voir: etalonner footpod allure
---
## Deux appareils, deux méthodes

| Appareil | Ce qu'il mesure | Ce qui le trompe |
|---|---|---|
| Montre seule | Le rythme et l'ampleur des mouvements du bras | Mains sur les barres, foulée qui change, vitesse inhabituelle |
| Montre avec capteur de foulée | Le mouvement du pied, ou la vitesse de la bande | Mauvais étalonnage, pile faible |
| Tapis | Les tours du moteur ou du rouleau, d'où il tire la vitesse et la distance | Bande qui patine, diamètre de rouleau mal réglé, usure |

Dehors, la montre suit sa position par satellite. En salle, ce repère disparaît. Elle compte vos pas et leur donne une longueur moyenne, apprise pendant vos sorties ou vos étalonnages. Si vous courez autrement que d'habitude, l'estimation s'écarte.

## Les causes les plus fréquentes

- **Vous tenez les barres.** Le bras ne bouge plus normalement : la montre compte mal.
- **Votre foulée change.** On fait souvent des pas plus courts sur un tapis que dehors.
- **L'allure varie beaucoup.** Un étalonnage fait à 8 km/h n'est pas forcément juste à 14 km/h.
- **La montre et le tapis ne partent pas en même temps.** Trente secondes de décalage à 10 km/h font déjà 83 m.
- **Vous regardez la console.** Le bras qui porte la montre reste immobile plus longtemps qu'on ne le croit.

## Le tapis a-t-il toujours raison ?

Non. Une étude a mesuré la vitesse de quatre tapis pendant que des personnes marchaient et couraient : la vitesse moyenne de la bande allait d'environ **98 à 103 %** de la vitesse demandée. Sur 10 km affichés, cela peut représenter 200 à 300 m. La bande ralentit aussi un peu à chaque appui du pied, surtout avec un coureur plus lourd.

Chez soi, une bande détendue ou mal entretenue peut patiner et avancer moins vite que l'affichage.

Il faut donc distinguer trois vitesses :

| Vitesse | Ce que c'est |
|---|---|
| Demandée | La consigne que vous ou une application donnez au tapis |
| Annoncée | Le chiffre que le tapis affiche et envoie en Bluetooth |
| Réelle | Le déplacement de la bande sous vos pieds |

Un appareil qui lit le tapis en Bluetooth reçoit la vitesse **annoncée**. Si elle est fausse, il transmet la même erreur à la montre.

## Mesurer la vraie vitesse de la bande

> [!warn] Ne touchez jamais la bande en marche, ne posez pas d'objet dessus et tenez les enfants à l'écart. Si quelqu'un court, fixez la pince de la clé de sécurité à ses vêtements et demandez à une autre personne de filmer à distance.

1. Tapis **éteint et débranché**, mesurez la longueur totale de la bande : faites une marque, puis avancez la bande à la main en reportant le mètre, jusqu'au retour de la marque. Cette longueur figure parfois aussi sur la fiche de la bande de rechange.
2. Collez un petit repère de couleur au bord de la bande. Un trait ou une jonction déjà bien visible peut suffire.
3. Remettez le tapis en marche à une vitesse stable. Quelqu'un filme le repère, sans s'approcher de la bande.
4. Sur la vidéo, chronométrez 30 tours complets, du premier au 31e passage du repère au même endroit.
5. Calculez : vitesse (km/h) = longueur (m) × tours ÷ durée (s) × 3,6.

Exemple : une bande de 3 m fait 30 tours en 32,4 s. Elle a parcouru 90 m, soit 2,78 m/s, donc **10 km/h**. Si la console affiche 10,2 km/h, elle annonce 2 % de trop.

Exemple réel : sur notre Domyos T900D réglé à 10 km/h, sans coureur, une vidéo montre 56 tours en 60,72 s. La bande de rechange est donnée pour 2,95 m : cela fait environ **9,8 km/h**, soit 2 % de moins que la console. Ce résultat vaut pour ce tapis et cette vitesse : le vôtre peut être différent. Une bande tendue est un peu plus longue que sur la fiche, et 1 cm de plus ajoute environ 0,03 km/h.

Faites la mesure à vide, puis, si possible, avec un coureur : le poids et les appuis ralentissent un peu la bande.

## Comment mettre les deux d'accord

- **Sans matériel :** [étalonnez la montre](art:etalonner) à la fin d'une course, avec la distance du tapis.
- **Avec un capteur de foulée :** il mesure le pied plutôt que le bras. L'écart diminue, surtout à allure régulière.
- **Avec la vitesse du tapis :** certains tapis l'envoient à la montre, et un boîtier comme Trotalink sert à cela. La montre et le tapis utilisent alors la même source.

Lors d'une séance avec Trotalink, la montre a enregistré 3 100 m. L'écart moyen entre la vitesse enregistrée par la montre et celle calculée par le boîtier était de 0,02 km/h. Les deux valeurs concordent, mais elles peuvent partager la même erreur. À 10 km/h affichés, nous avons [mesuré à vide](art:distance#mesurer-la-vraie-vitesse-de-la-bande) environ 9,8 km/h, soit 2 % de moins.

## Questions fréquentes

### Quelle distance faut-il garder dans son journal ?

Celle du tapis, en général, sauf si vous avez constaté que sa bande patine ou que son affichage est faux. L'important est de garder toujours la même méthode, pour comparer vos séances entre elles.

### Pourquoi la montre est-elle juste à 10 km/h et fausse à 14 ?

Parce que la longueur de vos pas change avec la vitesse. Un étalonnage est surtout bon autour de l'allure à laquelle il a été fait.

### Faut-il laisser le GPS allumé sur un tapis ?

Non. Choisissez l'activité « Tapis de course » : elle coupe le GPS, qui ne ferait qu'ajouter des erreurs en intérieur.

## Sources

- [Willwacher et al., 2021, Scientific Reports : variations de vitesse de la bande sur quatre tapis](https://pubmed.ncbi.nlm.nih.gov/33500528/)
- [Garmin : étalonnage de la distance sur tapis de course](https://www8.garmin.com/manuals/webhelp/GUID-E5C62F3F-DCE3-4197-8CA5-E419B2A55D12/FR-FR/GUID-86541696-B60E-44BC-9A46-4349C86A1CD8.html)
- [Decathlon : support du tapis T900D (bande détendue, vitesse qui ralentit)](https://support.decathlon.fr/t900d)
- [Decathlon : bande de rechange des tapis T900, 2 950 × 510 mm](https://www.decathlon.be/fr/p/bande-de-course/302572/m8505702)
- Mesures de Trotalink sur un Domyos T900D et une Garmin Epix Pro, décembre 2026
