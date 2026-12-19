---
slug: tapis-commandable
theme: connecter
titre: Comment savoir si son tapis peut être commandé par une application ?
titre_seo: Mon tapis de course peut-il être commandé en Bluetooth ?
desc: « Connecté » ne veut pas dire « commandable ». Trois vérifications, de la notice à l'essai en Bluetooth, pour savoir si une application peut régler la vitesse.
clair: Un tapis « connecté » peut envoyer sa vitesse **sans accepter d'ordres**. Certains n'envoient même rien aux autres applications que celle de la marque. Pour le savoir : lisez la notice à la recherche de « FTMS » et de « contrôle de la vitesse », regardez une liste de compatibilité, puis vérifiez en Bluetooth que le service `0x1826` contient le point de commande `0x2AD9`. Seul un essai prudent le confirme.
publie: 2026-12-19
voir: coupure bluetooth fractionne
---
## Trois niveaux de « connecté »

| Niveau | Ce que l'application peut faire | Exemple d'usage |
|---|---|---|
| Aucune donnée standard | Rien, sauf l'application de la marque | Musique, coaching de la marque |
| Données seulement | Lire la vitesse et la distance | Avancer dans Zwift |
| Données et commandes | Régler la vitesse, parfois l'inclinaison | Séance qui change de vitesse toute seule |

L'application Runna le dit clairement : tous les tapis FTMS ne permettent pas le contrôle complet, certains partagent seulement leurs données.

## Vérification 1 : la notice

Cherchez ces mots : **FTMS**, « contrôle automatique », « compatible Zwift, Kinomap ou Runna ». Attention, « compatible Zwift » signifie souvent que Zwift **lit** la vitesse, pas qu'il la règle.

## Vérification 2 : les listes

- Notre page [Compatibilité](site:compatibilite.html#tapis) : tapis essayés, annoncés ou à vérifier.
- La liste du projet QZ : la plus large, mais elle mélange FTMS et protocoles propriétaires.

Vérifiez le nom **exact** du modèle. Deux tapis d'une même gamme peuvent avoir des consoles différentes.

## Vérification 3 : regarder en Bluetooth

Avec une application gratuite de diagnostic comme **nRF Connect** :

1. Fermez toutes les applications reliées au tapis.
2. Allumez le tapis, bande arrêtée, personne dessus.
3. Cherchez l'appareil et connectez-vous.
4. Trouvez le service **Fitness Machine** (`0x1826`).
5. Regardez s'il contient **Fitness Machine Control Point** (`0x2AD9`).
6. Lisez **Fitness Machine Feature** (`0x2ACC`) : le tapis y annonce ce qu'il sait faire. Certaines applications traduisent cette valeur en clair.

| Élément | Numéro | S'il est absent |
|---|---|---|
| Treadmill Data | `0x2ACD` | Pas de vitesse en FTMS |
| Fitness Machine Feature | `0x2ACC` | Fonctions du tapis inconnues |
| Control Point | `0x2AD9` | Pas de commande |
| Supported Speed Range | `0x2AD4` | Plage de vitesse inconnue |
| Supported Inclination Range | `0x2AD5` | Inclinaison sans doute non commandable |

> [!warn] Regardez seulement. N'écrivez rien dans ces éléments avec une application de diagnostic : une commande pourrait lancer la bande.

## Pourquoi un essai reste nécessaire

Le point de commande ne garantit pas que la vitesse **et** l'inclinaison se règlent : un tapis peut n'en accepter qu'une, ou refuser les ordres. Ce qu'il annonce n'est pas toujours ce qu'il fait. Et chaque tapis a ses habitudes. Voici ce que nous avons mesuré sur le **Domyos T900D** :

- il accepte une vitesse de 1 à 18 km/h et une inclinaison de 0 à 10 % ;
- une consigne de vitesse envoyée bande arrêtée est acceptée, mais **la bande ne part pas** : il faut d'abord un ordre de départ ;
- il n'accepte qu'une connexion à la fois ;
- si l'appareil qui commande s'éteint ou si le Bluetooth se coupe, **la bande garde sa dernière vitesse**.

Ce dernier point est le plus important : la commande à distance ne remplace jamais la clé de sécurité.

## Les règles d'un essai prudent

- Clé de sécurité accrochée à vos vêtements, console à portée de main.
- Premier essai **sans personne** sur la bande, à la vitesse minimale.
- Une limite de vitesse basse dans l'application.
- Testez le bouton Stop de la console avant toute séance.

L'assistant d'essai de Trotalink suit cet ordre et produit un [rapport à partager](site:deposer.html).

## Questions fréquentes

### Pourquoi les fabricants limitent-ils la commande ?

Une bande qui accélère sans prévenir peut faire tomber. Certaines marques réservent donc la commande à leurs applications ou à des partenaires.

### Un tapis sans Bluetooth peut-il devenir commandable ?

Pas simplement. Il faudrait intervenir dans l'électronique de la console, ce que nous déconseillons : vous perdez la garantie et les sécurités d'origine.

### Zwift peut-il régler la vitesse de mon tapis ?

En règle générale, non. Zwift lit la vitesse du tapis et fait avancer votre personnage.

## Sources

- [Runna : tapis FTMS avec contrôle ou données seulement](https://support.runna.com/en/articles/18489877-how-to-record-a-treadmill-workout)
- [QZ : liste de compatibilité](https://github.com/cagnulein/qdomyos-zwift/wiki/Equipment-Compatibility)
- [Bluetooth SIG : Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- Mesures de Trotalink sur un Domyos T900D, décembre 2026
