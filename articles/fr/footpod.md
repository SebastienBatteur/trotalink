---
slug: capteur-de-foulee
theme: mesurer
titre: Le capteur de foulée (footpod) : à quoi ça sert ?
titre_seo: Capteur de foulée (footpod) sur tapis : à quoi ça sert ?
desc: Ce que mesure un capteur de foulée, pourquoi il aide surtout sur tapis de course, quelles montres Garmin l'acceptent en Bluetooth et comment l'ajouter.
clair: Un capteur de foulée, ou **footpod**, envoie à la montre votre vitesse, votre cadence et, selon le modèle, votre distance. Il est surtout utile là où le GPS ne sert à rien : sur un tapis. Il peut être un petit capteur fixé à la chaussure, ou un appareil qui transmet la **vitesse annoncée par le tapis** en se présentant comme un capteur de foulée.
publie: 2026-12-20
voir: choisir detecter etalonner
---
## Deux familles de capteurs

![La montre reçoit les mêmes informations dans les deux cas ; seule l'origine de la vitesse change.](footpod)

| | Capteur sur la chaussure | Vitesse du tapis |
|---|---|---|
| Origine de la vitesse | Le mouvement du pied | Le chiffre annoncé par le tapis |
| Marche dehors | Oui | Non |
| Dépend de votre foulée | Oui, un peu | Non |
| Étalonnage | Conseillé | Inutile si le tapis est juste |
| Cadence | Mesurée | Parfois estimée |

Trotalink fait partie de la deuxième famille. Pendant les accélérations et les ralentissements, il estime la vitesse de la bande, car le tapis annonce tout de suite la vitesse demandée. La cadence qu'il envoie est **estimée** d'après la vitesse : environ 104 pas par minute à 4 km/h et 180 à 12 km/h. Votre cadence réelle peut être très différente. Pour la connaître, il faut un capteur porté sur vous.

La distance n'est pas toujours envoyée : elle est facultative dans le langage Bluetooth des capteurs de foulée. Trotalink l'envoie.

## Quelles montres Garmin l'acceptent ?

Selon les modèles, les montres Garmin lisent des capteurs **ANT+**, **Bluetooth**, ou les deux. Un capteur Bluetooth demande une montre qui accepte les capteurs Bluetooth, ce qui n'est pas le cas de toutes.

- **Les modèles sortis depuis 2018** l'acceptent le plus souvent, d'après les manuels et les témoignages réunis pour notre page Compatibilité. Nous l'avons vérifié sur une seule montre, l'Epix Pro (Gen 2) 47 mm.
- **Le Forerunner 165 sans musique** n'accepte aucun capteur Bluetooth : c'est écrit dans son manuel. La version Music les accepte.
- **Les modèles plus anciens** n'acceptent souvent que l'ANT+.

La liste par modèle est sur la page [Compatibilité](site:compatibilite.html#montres-garmin).

## Ajouter un capteur à la montre

1. Réveillez le capteur : mettez la chaussure en mouvement, ou allumez l'appareil.
2. Sur la montre : **Paramètres**, **Capteurs et accessoires**, **Ajouter**, **Foulée**.
3. Choisissez le capteur dans la liste.
4. Ouvrez l'activité **Tapis de course** : la montre le retrouve seule les fois suivantes.

Si la montre accepte plusieurs capteurs de foulée, désactivez celui que vous n'utilisez pas. Sinon, vous ne saurez pas lequel donne l'allure.

## Les problèmes courants

- **La montre ne trouve pas le capteur.** Un capteur Bluetooth déjà relié à un téléphone peut devenir invisible. Fermez les autres applications.
- **La cadence est doublée.** Certains tapis envoient les pas des deux jambes, alors que la montre attend ceux d'une seule et double la valeur. La correction doit se faire du côté du tapis, par une mise à jour du fabricant, ou dans un appareil placé entre les deux.
- **L'allure est fausse d'un pourcentage fixe.** Vérifiez le [facteur d'étalonnage](art:etalonner#avec-un-capteur-de-foulee).

## Questions fréquentes

### Faut-il un capteur de foulée pour courir sur tapis ?

Non. La montre peut estimer la distance toute seule. Le capteur devient intéressant si vous suivez des allures précises ou si l'écart avec le tapis vous gêne.

### ANT+ ou Bluetooth ?

Si le capteur propose les deux, Garmin conseille l'ANT+. S'il ne propose que le Bluetooth, vérifiez d'abord votre montre. Voir [Bluetooth, ANT+ et FTMS](art:bluetooth).

### La pause automatique fonctionne-t-elle ?

Sur notre Epix Pro, oui : l'activité se met en pause quand le capteur annonce 0 km/h. Mais pas pendant un entraînement structuré, où le chrono a continué.

## Sources

- [Garmin Forerunner 165 : capteurs sans fil (Bluetooth réservé à la version Music)](https://www8.garmin.com/manuals-apac/webhelp/forerunner165series/EN-SG/GUID-3FE02F8C-CD4E-4F31-8D01-A094DA444826-1551.html)
- [Garmin Forerunner 170 : le capteur de foulée remplace le GPS en salle](https://www8.garmin.com/manuals-apac/webhelp/forerunner170/EN-SG/GUID-2C685779-9C25-4C29-A979-F4E2A880120F-7959.html)
- [Garmin fēnix E : ANT+ conseillé quand un capteur propose les deux](https://www8.garmin.com/manuals-apac/webhelp/fenixe/EN-SG/GUID-F38743AC-EEB3-4651-A428-FC8749B1CAF3-6705.html)
- [Forum Garmin : cadence doublée avec un tapis utilisé comme capteur](https://forums.garmin.com/outdoor-recreation/outdoor-recreation/f/fenix-6-series/274880/fenix-6-pro-and-technogym-myrun-treadmill-as-footpod---distance-ok-but-cadence-double)
- Essais de Trotalink sur une Garmin Epix Pro, décembre 2026
