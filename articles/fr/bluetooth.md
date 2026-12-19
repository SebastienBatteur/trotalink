---
slug: bluetooth-ant-ftms
theme: connecter
titre: Bluetooth, ANT+ et FTMS expliqués simplement
titre_seo: Bluetooth, ANT+ et FTMS : comprendre son tapis connecté
desc: Bluetooth et ANT+ transportent les données, FTMS est la langue des appareils de fitness. Qui parle à qui entre le tapis, la montre et le téléphone.
clair: **Bluetooth** et **ANT+** sont deux façons de transporter des données sans fil. **FTMS** est une langue commune, parlée par-dessus le Bluetooth, qui permet à un tapis de donner sa vitesse et parfois de recevoir des ordres. Une montre Garmin lit un capteur de foulée, mais une activité de course ne commande pas un tapis FTMS : il faut un intermédiaire.
publie: 2026-12-19
voir: detecter commander footpod
---
## Le transport : Bluetooth ou ANT+

| | Bluetooth basse consommation | ANT+ |
|---|---|---|
| Présent sur les téléphones | Oui, presque tous | Rarement |
| Présent sur les montres Garmin | Oui | Oui, sur la plupart |
| Nombre de récepteurs | Limité par l'appareil, souvent un seul | Plusieurs en même temps |
| Usage courant | Tapis, montres, ceintures cardio | Capteurs de sport |

La différence la plus gênante est le **nombre de connexions**. Beaucoup de tapis n'acceptent qu'une seule application Bluetooth à la fois. Si l'application du fabricant est ouverte, une autre ne trouvera pas le tapis.

Trois choses à ne pas confondre :

- **Bluetooth classique et basse consommation.** Le premier sert surtout au son. Les capteurs de sport utilisent le second. Un tapis qui joue votre musique n'envoie donc pas forcément sa vitesse.
- **Connexion et appairage.** La connexion est le lien du moment. Pendant l'appairage, les appareils échangent des clés. Ils peuvent ensuite les garder pour se reconnecter plus facilement. Tous les appareils ne le demandent pas.
- **Relier la montre au téléphone et lui ajouter un capteur.** Une montre peut faire le premier en Bluetooth sans accepter le second.

## La langue : les profils Bluetooth

Être connecté ne suffit pas : les deux appareils doivent se comprendre. Le Bluetooth définit pour cela des **services**, chacun avec un numéro.

| Service | Numéro | Ce qu'il transporte |
|---|---|---|
| FTMS (Fitness Machine) | `0x1826` | Vitesse, distance, inclinaison du tapis, et les commandes |
| RSC (Running Speed and Cadence) | `0x1814` | Vitesse et cadence d'un capteur de foulée, parfois la distance |
| Heart Rate | `0x180D` | Fréquence cardiaque |

![Le tapis parle FTMS, la montre attend un capteur de foulée (RSC) : il faut un traducteur entre les deux.](roles)

## Ce que FTMS permet

- **Lire :** vitesse, distance, inclinaison, parfois la fréquence cardiaque.
- **Commander :** démarrer, arrêter, changer la vitesse ou l'inclinaison.

Le deuxième point est **facultatif**. Un tapis peut annoncer « compatible FTMS » et refuser toutes les commandes. Voir [comment savoir si son tapis peut être commandé](art:commander).

## Pourquoi la montre ne voit pas le tapis

Une montre Garmin cherche des capteurs : cardio, foulée, vélo. Un tapis FTMS ne se présente pas comme un capteur de foulée, donc il n'apparaît pas dans la liste. Quelques tapis savent faire les deux. Pour les autres, il faut un appareil qui lit le FTMS d'un côté et se présente comme un capteur de l'autre. C'est le rôle de [Trotalink](site:index.html).

## Les protocoles propriétaires

Avant FTMS, chaque marque avait sa propre langue, et certaines la gardent : anciens Domyos, iFit (NordicTrack, ProForm), WalkingPad, Echelon. Ces tapis fonctionnent avec l'application de la marque. Le projet libre **QZ (qdomyos-zwift)** en fait parler beaucoup à d'autres applications.

## Questions fréquentes

### Mon tapis a le Bluetooth : est-il FTMS ?

Pas forcément. Le Bluetooth peut servir seulement à la musique ou à l'application du fabricant. Cherchez le mot « FTMS » dans la notice, ou le service `0x1826` avec une application de diagnostic.

### L'ANT+ peut-il commander un tapis ?

Nous n'avons trouvé aucun tapis dont la vitesse se commande ainsi. La variante FE-C sert surtout aux home-trainers.

### Le Bluetooth est-il dangereux pour la sécurité du tapis ?

Une commande à distance reste une commande : il faut la clé de sécurité accrochée et la console à portée de main. Préférez un système protégé par un code.

## Sources

- [Bluetooth SIG : Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- [Bluetooth SIG : Running Speed and Cadence Service 1.0](https://www.bluetooth.com/specifications/specs/running-speed-and-cadence-service-1-0/)
- [Decathlon : informations pour les développeurs Domyos](https://github.com/Decathlon/domyos-developers)
- [QZ (qdomyos-zwift) : projet libre et liste d'appareils](https://github.com/cagnulein/qdomyos-zwift)
