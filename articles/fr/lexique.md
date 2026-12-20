---
slug: lexique
titre: Lexique du tapis de course et de la montre connectée
titre_seo: Lexique : tapis de course, montre connectée et Bluetooth
desc: Allure, cadence, FTMS, footpod, zone cardiaque, différentiel : les mots du tapis de course et de la montre connectée, expliqués en une ou deux phrases.
clair: Les mots que l'on rencontre dans les menus de la montre, la notice du tapis et les applications, expliqués en une ou deux phrases, avec un lien vers l'article qui en parle.
publie: 2026-12-20
---
### allure | Allure
Le temps qu'il faut pour courir un kilomètre, en minutes et secondes. C'est l'inverse de la vitesse : plus l'allure est petite, plus on va vite. Voir [le tableau de conversion](art:allure).

### vitesse | Vitesse
La distance parcourue en une heure, en km/h. C'est ce qu'affiche le tapis. 60 divisé par la vitesse donne l'[allure](lex:allure).

### mph | mph (miles par heure)
Unité de vitesse américaine. 1 mph vaut environ 1,6 km/h. À vérifier dans les réglages d'un tapis importé.

### ant | ANT+
Liaison sans fil de faible puissance, utilisée par les capteurs de sport. Plusieurs appareils peuvent écouter le même capteur. Voir [Bluetooth, ANT+ et FTMS](art:bluetooth).

### ble | Bluetooth basse consommation (BLE)
La forme du Bluetooth qu'utilisent les montres, les capteurs et la plupart des tapis connectés. Elle envoie peu de données et consomme peu.

### appairage | Appairage
Première rencontre entre deux appareils sans fil : ils se reconnaissent et, le plus souvent, gardent des clés pour se retrouver seuls ensuite. Une simple connexion peut s'en passer.

### diffusion-fc | Diffusion de la fréquence cardiaque
Réglage qui permet à la montre d'envoyer votre fréquence cardiaque à un autre appareil, comme un tapis ou un compteur de vélo.

### ftms | FTMS (Fitness Machine Service)
Langue commune du Bluetooth pour les appareils de fitness. Elle transporte les mesures et, si le fabricant l'a prévu, les [commandes](art:commander).

### control-point | Point de commande (Control Point)
Partie du [FTMS](lex:ftms) qui reçoit les ordres : démarrer, arrêter, changer la vitesse ou l'inclinaison. Il porte le numéro `0x2AD9`.

### fec | FE-C
Variante de l'[ANT+](lex:ant) qui permet de commander des appareils de fitness, surtout des home-trainers pour vélo.

### rsc | RSC (Running Speed and Cadence)
Service Bluetooth des capteurs de foulée. Il transporte la vitesse, la cadence et parfois la distance. Son numéro est `0x1814`.

### gatt | GATT
Façon dont un appareil [BLE](lex:ble) range ses données : des services, qui contiennent des [caractéristiques](lex:caracteristique).

### caracteristique | Caractéristique Bluetooth
Une donnée précise dans un service : on peut la lire, la recevoir ou parfois l'écrire. La vitesse du tapis en est une.

### uuid | UUID
Numéro qui identifie un service ou une mesure en Bluetooth. Par exemple, `0x1826` désigne le [FTMS](lex:ftms).

### protocole-proprietaire | Protocole propriétaire
Langue inventée par une marque pour ses propres produits. Une autre application ne la comprend pas, sauf si quelqu'un l'a étudiée.

### passerelle | Passerelle
Appareil qui traduit entre deux systèmes qui ne se comprennent pas. [Trotalink](site:index.html) en est une, entre un tapis et une montre.

### esp32 | ESP32
Petite puce bon marché avec Wi-Fi et Bluetooth, très utilisée dans les projets faits à la maison. Trotalink fonctionne sur deux cartes ESP32-C3.

### firmware | Firmware
Logiciel enregistré dans un appareil : montre, console de tapis, boîtier. On le met à jour pour corriger ou ajouter des fonctions.

### ota | Mise à jour sans fil (OTA)
Remplacement du [firmware](lex:firmware) par Wi-Fi ou Bluetooth, sans brancher de câble.

### latence | Latence
Retard entre un événement et le moment où il s'affiche ou agit.

### lissage | Lissage
Calcul qui atténue les petites variations d'une mesure pour la rendre lisible. En échange, l'affichage réagit un peu plus tard.

### rssi | RSSI
Force du signal radio reçu, donnée en [dBm](lex:dbm). Elle aide à savoir si un appareil est trop loin.

### dbm | dBm
Unité qui mesure la force d'un signal radio. Pour un signal reçu, elle est presque toujours négative : −60 dBm est un bon signal, −90 dBm un signal très faible.

### footpod | Capteur de foulée (footpod)
Capteur qui donne à la montre la vitesse et la cadence, et souvent la distance, sans GPS. Voir [à quoi il sert](art:footpod).

### accelerometre | Accéléromètre
Petit composant qui mesure les mouvements. Dans la montre, il sert à compter les pas et à estimer la distance sur un tapis.

### gps | GPS
Système de satellites qui donne la position. Il ne fonctionne pas correctement en intérieur et ne voit pas la vitesse d'une bande.

### etalonnage | Étalonnage
Correction d'une mesure à partir d'une valeur connue. Sur une montre, on saisit la distance du tapis. Voir [comment faire](art:etalonner).

### facteur-etalonnage | Facteur d'étalonnage
Pourcentage appliqué à la mesure d'un [capteur de foulée](lex:footpod). 100,0 signifie « aucune correction ».

### cadence | Cadence
Nombre de pas par minute. Beaucoup de capteurs comptent une seule jambe ; la montre double alors la valeur.

### foulee | Foulée
Dans l'usage courant, un pas de course. En toute rigueur, c'est le cycle complet d'une jambe, donc deux pas.

### frequence-cardiaque | Fréquence cardiaque (FC)
Nombre de battements du cœur par minute, noté bpm. Voir [courir à fréquence constante](art:cardio).

### bpm | bpm
Battements par minute : l'unité de la [fréquence cardiaque](lex:frequence-cardiaque).

### fc-max | Fréquence cardiaque maximale
Le rythme le plus élevé que votre cœur atteint à l'effort. Les formules d'après l'âge donnent une moyenne, pas votre valeur.

### fc-reserve | Fréquence cardiaque de réserve
Écart entre la [fréquence maximale](lex:fc-max) et la fréquence au repos. Certaines méthodes calculent les zones avec elle.

### zone-cardiaque | Zone de fréquence cardiaque
Plage de battements qui correspond à un niveau d'effort, de très facile à très intense. La montre en compte souvent 5.

### derive-cardiaque | Dérive cardiaque
Montée lente de la fréquence cardiaque alors que la vitesse ne change pas. Elle est plus forte quand il fait chaud.

### ceinture-cardio | Ceinture cardio
Capteur porté sur la poitrine, qui mesure l'activité électrique du cœur. Elle réagit plus vite qu'un capteur au poignet.

### endurance | Endurance
Course facile que l'on peut tenir longtemps, en parlant encore sans peine.

### fractionne | Fractionné
Séance qui alterne des efforts rapides et des récupérations. Voir [le fractionné sur tapis](art:fractionne).

### recuperation | Récupération
Partie facile entre deux efforts. Elle peut se faire en marchant ou en trottinant.

### echauffement | Échauffement
Début progressif d'une séance, pour préparer le cœur et les muscles avant un effort plus rapide.

### retour-au-calme | Retour au calme
Fin de séance lente, qui laisse la fréquence cardiaque redescendre peu à peu.

### seuil | Allure au seuil
Allure soutenue au-delà de laquelle la fatigue monte beaucoup plus vite. Un coureur entraîné la tient environ une heure. La définition exacte varie selon les auteurs.

### vma | VMA (vitesse maximale aérobie)
Vitesse la plus basse à laquelle le corps consomme le plus d'oxygène possible. On s'en sert pour régler le fractionné.

### vo2max | VO₂ max
Quantité maximale d'oxygène que le corps peut utiliser à l'effort. La montre en donne une estimation, pas une mesure.

### entrainement-structure | Entraînement structuré
Séance découpée en étapes, chacune avec une fin (durée, distance ou bouton Lap) et, si on veut, une cible. La montre annonce les étapes une par une.

### cible | Cible
Plage à respecter pendant une étape : une allure, une fréquence cardiaque ou une autre mesure.

### lap | Lap (tour)
Bouton de la montre qui marque un tour ou passe à l'étape suivante d'un entraînement.

### pause-auto | Pause automatique (Auto Pause)
Réglage qui arrête le chrono quand vous ne bougez plus. Sur tapis, il faut que la montre connaisse la vitesse.

### champ-de-donnees | Champ de données
Petite case d'un écran de la montre, qui affiche une information pendant l'activité. On peut en installer d'autres depuis le [Connect IQ Store](lex:connect-iq).

### connect-iq | Connect IQ
Système de Garmin pour ajouter des applications, des cadrans et des [champs de données](lex:champ-de-donnees) à une montre.

### inclinaison | Inclinaison
Pente du tapis, en pour cent. 5 % signifie 5 m de montée pour 100 m à l'horizontale. Voir [régler l'inclinaison](art:inclinaison).

### denivele | Dénivelé positif (D+)
Total des montées d'un parcours, en mètres. Les descentes ne sont pas retirées.

### fit | FIT
Format de fichier des montres Garmin. Il garde toutes les mesures d'une activité, ou un entraînement à suivre.

### gpx | GPX
Format de fichier qui décrit un parcours : une suite de points avec leur position et, le plus souvent, leur altitude.

### tcx | TCX
Format de fichier de Garmin pour une activité ou un parcours. Il peut contenir la distance, l'altitude et la fréquence cardiaque.

### bande | Bande de course
Surface qui défile sous les pieds. Sa tension, son centrage et sa lubrification changent le bruit, l'usure et la [consommation](art:consommation).

### plateau | Plateau
Planche placée sous la [bande](lex:bande), sur laquelle on court. Un moteur le relève pour créer la pente.

### console | Console
Tableau de commande du tapis : écran, boutons de vitesse et d'inclinaison, bouton Stop.

### cle-de-securite | Clé de sécurité
Cordon accroché aux vêtements. S'il se détache de la [console](lex:console), la bande s'arrête. C'est la protection la plus importante du tapis.

### rampe | Rampe
Temps que met la bande pour passer d'une vitesse à une autre. Voir [le fractionné sur tapis](art:fractionne).

### consigne | Consigne
Vitesse ou pente demandée au tapis. La bande la rejoint peu à peu : la consigne et la vitesse réelle diffèrent pendant la [rampe](lex:rampe).

### watt | Watt (W)
Unité de puissance : ce qu'un appareil demande à un instant donné. Voir [la consommation d'un tapis](art:consommation).

### kwh | Kilowattheure (kWh)
Unité d'énergie, celle de la facture. Un appareil de 1 000 W utilisé pendant 1 heure consomme 1 kWh.

### puissance-nominale | Puissance nominale
Puissance inscrite sur l'étiquette d'un appareil. La consommation réelle est souvent plus basse.

### courant-appel | Courant d'appel
Bref pic de courant au moment où un moteur ou une alimentation démarre.

### courant-fuite | Courant de fuite
Courant qui s'échappe vers la terre. Un très petit courant est normal avec un filtre ; un courant plus fort signale un défaut et fait sauter le [différentiel](lex:differentiel).

### disjoncteur | Disjoncteur
Protection du tableau électrique qui coupe un circuit quand le courant est trop fort. Voir [que faire s'il saute](art:disjoncte).

### differentiel | Différentiel
Protection qui coupe quand du courant s'échappe vers la terre, par exemple à travers une personne. On ne le retire jamais. Voir [le tapis qui fait sauter le courant](art:disjoncte).

### autoconsommation | Autoconsommation
Part de la production de vos panneaux solaires que vous utilisez sur place. SBG Energy l'explique dans [cet article](https://sbg-energy.com/autoconsommation).
