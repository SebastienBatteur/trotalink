---
slug: inclinaison-parcours-reel
theme: courir
titre: Régler l'inclinaison et refaire un parcours réel sur tapis
titre_seo: Inclinaison du tapis de course : 1 %, dénivelé et parcours GPX
desc: Faut-il toujours mettre 1 % ? Comment calculer le dénivelé sur un tapis, et comment suivre le relief d'une vraie course à partir d'un fichier GPX.
clair: La règle du **1 %** est un repère, pas une loi : elle vient d'une petite étude de 1996, et les études suivantes se contredisent. À allure tranquille, 0 % convient aussi. Le dénivelé se calcule facilement : 1 km à 5 % fait environ **50 m** de montée. Pour refaire une vraie course, on part de son fichier GPX et on transforme l'altitude en pentes.
publie: 2026-12-20
maj: 2026-12-29
voir: allure fractionne commander
---
## Faut-il toujours mettre 1 % ?

Cette règle vient d'une étude de 1996. Neuf coureurs entraînés ont couru de 10,5 à 18 km/h, sur tapis à plusieurs pentes et sur route plate. L'idée : sur un tapis, l'air ne freine pas le coureur, donc l'effort est un peu plus faible.

| Vitesse | Pente la plus proche de la route |
|---|---|
| 10,5 et 12 km/h | 0 % ou 1 % : pas de différence nette |
| 13,5 km/h | 1 % |
| 15 et 16,5 km/h | 1 à 2 % |
| 18 km/h | Consommation d'oxygène sur route entre les valeurs à 1 et 2 %. Aucune différence statistiquement significative avec les pentes testées. |

L'étude porte sur neuf hommes entraînés et des efforts de 6 minutes. Depuis, d'autres ont comparé le tapis et l'extérieur, sans tomber d'accord :

| Étude | Comparaison | Résultat |
|---|---|---|
| 2015, 13 coureurs | piste et tapis à 1 %, 16 km/h | tapis plus dur : sur piste, les coureurs consomment environ 9 % d'oxygène en moins |
| 2019, synthèse de 34 études | extérieur et tapis à 0 % ou 1 % | pas de différence nette de consommation d'oxygène à effort modéré |
| 2024, 14 coureurs | piste et tapis, 14 km/h | tapis plus dur |
| 2026, 12 coureurs | piste et tapis à 1 %, 8 à 15 km/h | tapis plus facile : sur piste, les coureurs consomment environ 3,6 % d'oxygène en plus |

Ces groupes sont petits et souvent très entraînés. Le tapis, le sol, le vent et le coureur changent le résultat.

En pratique : à allure tranquille, courez à plat si vous préférez. Pour une séance rapide qui doit ressembler à la route, 1 % reste un choix raisonnable, sans garantie que l'effort soit le même. Si vous suivez votre fréquence cardiaque, elle règle déjà l'effort, avec ou sans pente.

## Calculer le dénivelé

Dénivelé (m) = distance (m) × pente (%) ÷ 100

| Distance | 2 % | 5 % | 8 % |
|---|---|---|---|
| 500 m | 10 m | 25 m | 40 m |
| 1 km | 20 m | 50 m | 80 m |
| 5 km | 100 m | 250 m | 400 m |

Le tapis ne vous élève pas vraiment : c'est le dénivelé qu'aurait une route de même pente. Garmin ne l'ajoute pas toujours à l'activité.

En toute rigueur, la pente se calcule avec la distance horizontale, pas avec celle de la bande. À 10 %, la différence n'est que d'environ 0,5 % : la formule suffit.

## Refaire un parcours réel

Un fichier **GPX** contient les points du parcours et, le plus souvent, leur altitude. Sans altitude, il ne permet pas de retrouver les pentes. Il faut ensuite :

1. mesurer la distance entre les points ;
2. lisser l'altitude, car elle saute d'un point à l'autre ;
3. calculer la pente de chaque tronçon ;
4. limiter les pentes à ce que le tapis sait faire ;
5. changer l'inclinaison au bon moment.

Exemple : les **20 km de Bruxelles** font 20,4 km et 160 m de montée, avec des pentes de −6 à +4,8 % une fois l'altitude lissée.

Trotalink fait ce travail à partir d'un GPX ou d'un TCX. Voir [le manuel](site:manuel.html#parcours). Lors de notre essai, chaque palier a été atteint à une vingtaine de mètres près.

## Les limites du tapis

- **Les descentes.** Beaucoup de tapis ne descendent pas sous 0 %. Les descentes restent alors à plat.
- **Les pas.** Le T900D que nous avons mesuré va de 0 à 10 %, par pas de 0,5 %.
- **La lenteur.** Le plateau met plusieurs secondes à bouger. Les petites bosses disparaissent.
- **Le total.** Après lissage et limitation des pentes, la montée faite sur le tapis est en général plus petite que celle du parcours.

> [!warn] L'inclinaison augmente fortement l'effort. Montez par petits pas, gardez la clé de sécurité accrochée et ne vous suspendez pas aux barres.

## Questions fréquentes

### Marcher en pente, est-ce utile ?

C'est une façon de travailler plus sans courir. L'effort monte vite : commencez par une pente faible et surveillez votre [fréquence cardiaque](art:cardio).

### 10 % d'inclinaison, est-ce 10 degrés ?

Non. 10 % signifie 10 m de montée pour 100 m à l'horizontale. Cela fait environ 5,7 degrés.

### Pourquoi ma montre affiche-t-elle une autre altitude ?

En salle, la montre ne connaît pas la pente. Certaines utilisent un baromètre, qui ne voit pas la pente d'un tapis.

## Sources

- [Jones et Doust, 1996 : pente de 1 % et coût énergétique de la course](https://pubmed.ncbi.nlm.nih.gov/8887211/)
- [Miller et al., 2019 : synthèse de 34 études, tapis et extérieur (en anglais)](https://pubmed.ncbi.nlm.nih.gov/30847825/)
- [Mooses et al., 2015 : course sur piste et sur tapis à 1 % (en anglais)](https://pmc.ncbi.nlm.nih.gov/articles/PMC4447762)
- [Nole et al., 2024 : faut-il une pente de 1 % ? (en anglais)](https://ciss-journal.org/article/view/10904)
- [Shahidi et al., 2026 : coût énergétique sur piste et sur tapis à 1 % (en anglais)](https://journals.plos.org/plosone/article?id=10.1371%2Fjournal.pone.0355988)
- [Decathlon : tapis T900D, inclinaison jusqu'à 10 %](https://support.decathlon.fr/t900d)
- Profil des 20 km de Bruxelles et essai d'inclinaison : calculs et mesures de Trotalink, décembre 2026
