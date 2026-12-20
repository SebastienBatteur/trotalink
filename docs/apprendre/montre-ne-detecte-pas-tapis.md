# Pourquoi ma montre Garmin ne détecte pas mon tapis ?

**En clair.** Le plus souvent, ce n'est **pas une panne**. La montre cherche un **capteur de foulée**, et la plupart des tapis ne se présentent pas ainsi : ils parlent FTMS, un autre langage Bluetooth. Vérifiez d'abord si votre tapis a un mode « capteur » ou « montre ». Sinon, étalonnez la montre, ou ajoutez un capteur ou un boîtier qui fait la traduction.

Par [Sébastien Batteur](https://github.com/SebastienBatteur) · Publié le 2026-12-20 · https://trotalink.com/apprendre/montre-ne-detecte-pas-tapis.html

## La raison la plus courante

La montre et le tapis ont tous les deux le Bluetooth, mais ils n'attendent pas la même chose :

| Appareil | Ce qu'il fait en Bluetooth |
|---|---|
| Montre Garmin | Elle cherche des capteurs : foulée, cardio, vélo |
| Tapis connecté | Il attend une application, en FTMS (`0x1826`) ou dans la langue de sa marque |
| Tapis qui se présente comme capteur | Il annonce aussi le service de foulée (`0x1814`) : la montre peut le trouver |

Une application comme Zwift trouve donc un tapis que la montre ne voit pas. Les détails sont dans [Bluetooth, ANT+ et FTMS](https://trotalink.com/apprendre/bluetooth-ant-ftms.html).

## Les vérifications, dans l'ordre

1. **La notice du tapis.** Cherchez « capteur de foulée », « footpod », « RSC » ou « montre ». Sur certains tapis, ce mode s'active dans les réglages.
2. **La montre.** Accepte-t-elle les capteurs Bluetooth ? Toutes ne le font pas. Voir la page [Compatibilité](https://trotalink.com/compatibilite.html#montres-garmin).
3. **Les autres applications.** Fermez celles qui sont reliées au tapis, sur tous les téléphones et tablettes. Beaucoup de tapis n'acceptent qu'une connexion et deviennent alors invisibles.
4. **La distance.** Pour l'ajout, Garmin demande d'approcher la montre à moins de 3 m du capteur et de rester à 10 m des autres capteurs sans fil.
5. **Le bon menu.** Passez par **Capteurs et accessoires**, **Ajouter**, **Foulée**. Le menu du téléphone sert à relier l'application Garmin Connect, pas un tapis.
6. **Un redémarrage.** Éteignez puis rallumez le tapis et la montre, et recommencez.

> Si le tapis n'a pas de mode capteur, les étapes 3 à 6 n'y changeront rien : la montre ne peut pas le lire toute seule.

## Savoir ce que le tapis annonce

Une application gratuite comme **nRF Connect** montre les services Bluetooth d'un appareil. Bande arrêtée et personne dessus, connectez-vous au tapis et regardez :

- `0x1814` présent : la montre devrait pouvoir le trouver comme capteur de foulée ;
- `0x1826` seulement : il faut un traducteur entre les deux ;
- ni l'un ni l'autre : le tapis utilise sans doute la langue de sa marque.

Regardez seulement, n'écrivez rien. La méthode complète est dans [l'article sur les tapis commandables](https://trotalink.com/apprendre/tapis-commandable.html).

## Les solutions

| Solution | Ce qu'on obtient | Ce qu'il faut |
|---|---|---|
| [Étalonner la montre](https://trotalink.com/apprendre/etalonner-montre-garmin.html) | Une distance plus juste | Rien |
| Capteur sur la chaussure ou sur la bande | Allure et distance | Un capteur à acheter |
| Boîtier de traduction | Allure et distance du tapis, parfois la commande | Un tapis FTMS et un boîtier |

Trotalink fait partie de la dernière famille. Il est essayé sur un seul tapis, le Domyos T900D, et une seule montre, l'Epix Pro. Pour comparer les solutions, voir [capteur de chaussure, capteur de bande ou Trotalink](https://trotalink.com/apprendre/stryd-runn-ou-trotalink.html).

## La montre trouvait le capteur, et plus maintenant

- **Le capteur dort.** Bougez la chaussure, ou allumez le tapis.
- **Il est relié ailleurs.** Un téléphone ou une tablette peut avoir pris la place.
- **La pile est faible.** Changez-la ou rechargez le capteur.
- **L'ancien enregistrement bloque.** Supprimez le capteur dans la montre, puis ajoutez-le de nouveau. Nous avons dû le faire après avoir changé le nom de notre boîtier.

## Questions fréquentes

### Peut-on ajouter le tapis dans l'application Garmin Connect ?

Pas comme capteur de foulée. L'ajout se fait sur la montre, dans ses capteurs.

### Existe-t-il une application de montre qui lit un tapis FTMS ?

Il en existe dans le Connect IQ Store. Nous ne les avons pas essayées. Sur un fēnix 8 Pro, un développeur a signalé que cette liaison se coupait après environ 96 secondes.

### La montre capte mon tapis, mais l'allure est fausse : que faire ?

La liaison fonctionne, c'est la mesure qui ne va pas. Regardez le [facteur d'étalonnage](https://trotalink.com/apprendre/etalonner-montre-garmin.html#avec-un-capteur-de-foulee), puis la [vraie vitesse de la bande](https://trotalink.com/apprendre/distance-montre-tapis.html#mesurer-la-vraie-vitesse-de-la-bande).

## Sources

- [Garmin Epix (Gen 2) et Epix Pro (en anglais) : ajouter un capteur sans fil](https://www8.garmin.com/manuals/webhelp/GUID-E5C62F3F-DCE3-4197-8CA5-E419B2A55D12/EN-US/GUID-0AA57B88-BA13-4983-ADAC-7EA7DABC735D.html)
- [Bluetooth SIG : Running Speed and Cadence Service 1.0](https://www.bluetooth.com/specifications/specs/running-speed-and-cadence-service-1-0/)
- [Bluetooth SIG : Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- [Forum Garmin : liaison avec un tapis FTMS coupée après 96 secondes](https://forums.garmin.com/developer/connect-iq/f/discussion/447513/fenix-8-pro-and-fenix-e-ble-link-to-ftms-treadmill-drops-at-96-s-every-time-connect-iq-treadmill-stops)
- Essais de Trotalink sur un Domyos T900D et une Garmin Epix Pro, décembre 2026
