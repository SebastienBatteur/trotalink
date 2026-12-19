---
slug: coupure-bluetooth-tapis
theme: connecter
titre: Que se passe-t-il si le Bluetooth se coupe pendant une course ?
titre_seo: Bluetooth coupé pendant une course sur tapis : que se passe-t-il ?
desc: Si la liaison Bluetooth se coupe, le tapis peut continuer à sa dernière vitesse. Ce qui arrive à la bande et à la montre, quoi faire et comment l'éviter.
clair: **Ne comptez pas sur la coupure pour arrêter la bande.** Sur le tapis que nous avons mesuré, elle continue à sa dernière vitesse. Réglez alors la vitesse à la console, ou appuyez sur **Stop**. Gardez toujours la clé de sécurité accrochée : elle arrête la bande sans Bluetooth.
publie: 2026-12-19
voir: commander detecter cardio
---
> [!danger] La clé de sécurité et le bouton Stop de la console sont vos vrais arrêts d'urgence. Une application, une montre ou un boîtier ne les remplace jamais.

## Ce que fait la bande

Sur le **Domyos T900D**, nous avons coupé la liaison et éteint l'appareil qui commandait : **la bande garde sa dernière vitesse**. C'est désagréable, mais un arrêt brutal pourrait aussi faire tomber.

Un changement de vitesse demandé juste **avant** la coupure peut aussi aller jusqu'au bout : la bande continue alors d'accélérer ou de ralentir pendant quelques secondes.

D'autres tapis peuvent réagir autrement, par exemple s'arrêter. Pour connaître le vôtre :

1. Personne sur la bande, clé de sécurité en place.
2. Lancez la bande à la vitesse minimale avec l'application.
3. Coupez le Bluetooth du téléphone, ou éteignez l'appareil qui commande.
4. Regardez ce que fait la bande pendant une minute, puis arrêtez-la à la console.

## Ce que fait la montre

Cela dépend de la liaison qui s'est coupée :

| Liaison coupée | Effet |
|---|---|
| Tapis ↔ application ou boîtier | Plus de vitesse reçue, plus de commande possible |
| Capteur de foulée ↔ montre | La montre perd l'allure du capteur |
| Montre ↔ téléphone | Aucun effet sur la course : l'activité reste dans la montre |
| Capteur cardio ↔ montre | La fréquence cardiaque manque ou vient du poignet |

Quand un capteur de foulée disparaît, la montre reprend-elle sa propre estimation ? Les témoignages se contredisent : pour les uns, elle prend le relais ; pour un autre, la distance n'avançait plus pendant une coupure d'une ou deux secondes. Nous ne l'avons pas encore mesuré sur tapis. Vérifiez donc la distance à la fin de la course.

## Ce que fait Trotalink

| Ce qui se coupe | Réaction |
|---|---|
| Liaison avec le tapis | La séance est suspendue. Après 2 secondes sans nouvelles, la montre reçoit une vitesse de 0 |
| Retour du tapis | Aucun ordre n'est renvoyé tout seul : il faut appuyer sur **Reprendre** |
| Étapes de la montre, plus de 15 secondes | La vitesse est gardée, puis le suivi reprend quand les étapes reviennent |
| Fréquence cardiaque, plus de 5 secondes | La régulation n'augmente plus la vitesse |
| Boîtier éteint | La bande garde sa dernière vitesse |

Recevoir 0 ne veut pas dire que la bande est arrêtée. La montre peut alors se mettre en pause alors que vous courez encore. Dans notre essai, le boîtier a retrouvé le tapis en 6 secondes. Le détail est dans [le manuel](site:manuel.html#securite).

## Que faire sur le moment

1. Continuez à courir, ne cherchez pas votre téléphone.
2. Baissez la vitesse ou appuyez sur Stop **à la console**.
3. Une fois la bande arrêtée, regardez ce qui s'est coupé.
4. Avant de relancer une séance, vérifiez la vitesse de la bande.

## Éviter les coupures

- **Rapprochez l'appareil du tapis.** Avec notre boîtier, le signal était de −61 à −67 dBm posé sur la console, et de −85 à −115 dBm à environ 2 m, avec des coupures.
- **Évitez le métal** entre les deux appareils.
- **Fermez les autres applications** qui peuvent se connecter au tapis.
- **Chargez** le téléphone, la montre et les capteurs, et coupez l'économie d'énergie de l'application.

La force du signal se lit en [dBm](lex:dbm) : plus le chiffre est proche de 0, meilleur est le signal.

## Questions fréquentes

### Une coupure Bluetooth peut-elle faire accélérer la bande ?

Sans liaison, aucun nouvel ordre n'arrive. Mais une hausse déjà demandée peut se terminer. L'autre risque est au retour : un système qui renverrait la dernière consigne ferait changer la vitesse sans prévenir. Posez la question avant d'en choisir un.

### Vais-je perdre mon activité ?

Non, l'activité est enregistrée dans la montre. Il peut manquer une partie de l'allure ou de la distance.

### Le Wi-Fi peut-il couper le Bluetooth ?

Il peut le gêner : le Wi-Fi 2,4 GHz et le Bluetooth utilisent les mêmes fréquences. Éloignez la box du tapis si les coupures sont fréquentes.

## Sources

- [Forum Garmin : que se passe-t-il quand un capteur de foulée se déconnecte](https://forums.garmin.com/sports-fitness/sports-fitness/f/forerunner-935/143436/what-happens-when-a-footpod-disconnects-in-the-middle-of-a-run)
- [Trotalink : règles de sécurité](site:manuel.html#securite)
- Mesures de Trotalink sur un Domyos T900D et une Garmin Epix Pro, décembre 2026
