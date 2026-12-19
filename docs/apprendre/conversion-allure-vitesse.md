# Convertir km/h et min/km : tableau pour le tapis

**En clair.** Le tapis affiche des **km/h**, la montre des **minutes par kilomètre**. Pour passer de l'un à l'autre : **60 ÷ vitesse = allure** en minutes. À 10 km/h, 60 ÷ 10 = 6 minutes par kilomètre. À 12 km/h, 60 ÷ 12 = 5 minutes par kilomètre.

Par [Sébastien Batteur](https://github.com/SebastienBatteur) · Publié le 2026-12-19 · https://trotalink.com/apprendre/conversion-allure-vitesse.html

## Le tableau

| km/h | Allure (min/km) | mph | 5 km | 10 km | Semi (21,1 km) |
| --- | --- | --- | --- | --- | --- |
| 4,0 | 15:00 | 2,5 | 1:15:00 | 2:30:00 | 5:16:28 |
| 5,0 | 12:00 | 3,1 | 1:00:00 | 2:00:00 | 4:13:10 |
| 6,0 | 10:00 | 3,7 | 50:00 | 1:40:00 | 3:30:58 |
| 7,0 | 8:34 | 4,3 | 42:51 | 1:25:43 | 3:00:50 |
| 7,5 | 8:00 | 4,7 | 40:00 | 1:20:00 | 2:48:47 |
| 8,0 | 7:30 | 5,0 | 37:30 | 1:15:00 | 2:38:14 |
| 8,5 | 7:04 | 5,3 | 35:18 | 1:10:35 | 2:28:55 |
| 9,0 | 6:40 | 5,6 | 33:20 | 1:06:40 | 2:20:39 |
| 9,5 | 6:19 | 5,9 | 31:35 | 1:03:09 | 2:13:15 |
| 10,0 | 6:00 | 6,2 | 30:00 | 1:00:00 | 2:06:35 |
| 10,5 | 5:43 | 6,5 | 28:34 | 57:09 | 2:00:33 |
| 11,0 | 5:27 | 6,8 | 27:16 | 54:33 | 1:55:05 |
| 11,5 | 5:13 | 7,1 | 26:05 | 52:10 | 1:50:04 |
| 12,0 | 5:00 | 7,5 | 25:00 | 50:00 | 1:45:29 |
| 12,5 | 4:48 | 7,8 | 24:00 | 48:00 | 1:41:16 |
| 13,0 | 4:37 | 8,1 | 23:05 | 46:09 | 1:37:22 |
| 13,5 | 4:27 | 8,4 | 22:13 | 44:27 | 1:33:46 |
| 14,0 | 4:17 | 8,7 | 21:26 | 42:51 | 1:30:25 |
| 15,0 | 4:00 | 9,3 | 20:00 | 40:00 | 1:24:23 |
| 16,0 | 3:45 | 9,9 | 18:45 | 37:30 | 1:19:07 |
| 17,0 | 3:32 | 10,6 | 17:39 | 35:18 | 1:14:28 |
| 18,0 | 3:20 | 11,2 | 16:40 | 33:20 | 1:10:20 |

Les temps supposent une vitesse constante et un tapis à plat.

## Le piège des décimales

60 ÷ 11 donne 5,45. Ce n'est **pas** 5 minutes 45 : c'est 5 minutes et 0,45 minute. Multipliez la partie après la virgule par 60 : 0,45 × 60 = 27. L'allure est donc de **5 min 27 s** par kilomètre.

Dans l'autre sens, pour 5 min 30 s : 30 ÷ 60 = 0,5, donc 5,5 minutes. Puis 60 ÷ 5,5 = **10,9 km/h**.

## Un petit pas n'a pas toujours le même effet

Passer de 8 à 8,5 km/h fait gagner 26 secondes par kilomètre. Passer de 16 à 16,5 km/h n'en fait gagner que 7. C'est pour cela qu'une allure paraît très sensible quand on marche, et presque immobile quand on court vite.

La montre peut aussi arrondir ou lisser l'allure. À 4 km/h, la nôtre indique 15:10 au lieu de 15:00, alors qu'elle reçoit bien 4,0 km/h ; à 12 km/h, elle affiche exactement 5:00. Nous ne savons pas d'où vient cet écart, sans doute d'un calcul interne de la montre.

## Et les tapis en miles par heure ?

Certains tapis et certaines applications utilisent les **mph**. Un mile vaut 1,609 km : multipliez les mph par 1,6 pour un ordre de grandeur. 6 mph font environ 9,7 km/h. Vérifiez l'unité dans les réglages avant une séance rapide : 12 mph font plus de 19 km/h.

## Questions fréquentes

### Quelle vitesse pour courir 5 km en 30 minutes ?

10 km/h, soit 6 minutes par kilomètre, à condition de tenir cette vitesse du début à la fin.

### Quelle vitesse pour un 10 km en moins d'une heure ?

Un peu plus de 10 km/h. Sur un tapis, 10,1 km/h suffisent sur le papier, le temps que la bande accélère.

### Le temps au tapis vaut-il le temps sur route ?

Pas exactement. Sur un tapis, il n'y a ni vent ni virage. Voir [l'effet d'une pente de 1 %](https://trotalink.com/apprendre/inclinaison-parcours-reel.html#faut-il-toujours-mettre-1).

## Sources

- Calculs : allure = 60 ÷ vitesse ; 1 mile = 1,609 km ; semi-marathon = 21,1 km (21 097,5 m)
- Affichages relevés par Trotalink sur une Garmin Epix Pro, décembre 2026
