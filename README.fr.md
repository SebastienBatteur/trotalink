# Trotalink

[English](README.md) · **Français**

**Votre montre Garmin pilote votre tapis Domyos.**

Trotalink est un petit boîtier libre qui se place entre une montre **Garmin Epix Pro** et un
tapis **Domyos T900D**. On l'alimente et on l'oublie : la montre reçoit la vitesse et la
distance du tapis, et le tapis suit l'entraînement lancé sur la montre.

![Le boîtier Trotalink (modèle 3D)](docs/img/boitier.png)

**Site et documentation : [trotalink.com](https://trotalink.com/)** (sources dans [`docs/`](docs/)) :
[Guide de démarrage](https://trotalink.com/guide.html) · [Manuel](https://trotalink.com/manuel.html) ·
[Compatibilité](https://trotalink.com/compatibilite.html) ·
[Téléchargement](https://trotalink.com/telechargement.html)

**Soutenir le projet** (facultatif) : [GitHub Sponsors](https://github.com/sponsors/SebastienBatteur).

> [!WARNING]
> **Un tapis de course peut blesser.** Trotalink commande la vitesse de la bande : une erreur
> de logiciel, de câblage ou de réglage peut provoquer une accélération ou un départ inattendu.
> - Gardez **toujours la clé de sécurité accrochée** à vous : si le boîtier s'éteint, la bande
>   garde sa dernière vitesse et seules la console et la clé l'arrêtent.
> - Réglez une vitesse maximale adaptée à votre niveau et restez à portée du Stop de la console.
> - Pas d'enfants ni d'animaux près du tapis.
>
> Trotalink n'est **pas un appareil médical**. Il est fourni **sans aucune garantie**, usage à
> vos risques (voir [NOTICE.fr.md](NOTICE.fr.md)).

## Fonctions

- **Capteur de foulée** : l'activité « Tapis de course » de la montre enregistre la vraie vitesse
  de la bande (allure, distance, cadence estimée), même pendant les accélérations.
- **Le tapis suit la montre** : cibles d'allure ou de fréquence cardiaque des entraînements
  Garmin Connect, pause et arrêt avec le chrono, hausses anticipées pour être à la bonne vitesse à
  temps.
- **Régulation cardio** : avec une cible de FC, la vitesse est corrigée doucement toutes les
  30 s, dans des bornes fixées ; la relation entre FC et vitesse est apprise au fil des séances et
  donne la vitesse de départ.
- **Plusieurs montres** : un profil par montre (limite personnelle, bornes FC, vitesses apprises),
  créé à la première connexion de son champ ; choix de la montre suivie dans la page.
- **Parcours réels** : chargez le GPX ou le TCX d'un parcours (le même que sur la montre) ;
  l'inclinaison du tapis suit son relief d'après la distance de la bande.
- **Page web** sur le téléphone : tableau de bord (vitesse, FC, distance, graphiques), gros bouton
  STOP, séances sans la montre (« 10.3 », « 5:50 », « fc 135 … »), réglages, journal. En français, anglais,
  néerlandais et allemand.
- **Sécurité** : vitesse plafonnée, toute hausse de 0,5 km/h ou plus annoncée 5 s avant, aucun
  départ sans action explicite, le boîtier laisse la main dès qu'on touche la console.
- **Connexion simple** : point d'accès Wi-Fi « Trotalink » avec ouverture automatique de la
  page, Wi-Fi de la maison (2,4 GHz) réglable par Bluetooth avec l'app gratuite « ESP BLE
  Provisioning », code d'accès.
- **Mises à jour** depuis la page : un seul fichier pour les deux cartes, ou directement depuis
  les releases GitHub.

## Matériel

| Élément | Détail |
|---|---|
| Tapis | Decathlon Domyos T900D (Bluetooth FTMS) |
| Montre | Garmin Epix Pro (Gen 2), 47 mm |
| Cartes | 2 × ESP32-C3 Super Mini (4 Mo, USB-C) : carte principale et relais |
| Câblage | 4 fils entre les cartes : 5V, GND, et GPIO0/GPIO1 croisés (UART) |
| Alimentation | 1 câble USB-C : port USB de la console ou chargeur 5 V |

Deux cartes sont nécessaires : la montre n'accepte qu'une seule liaison Bluetooth avec une même
puce. La carte principale gère le tapis, le capteur de foulée, la FC et la sécurité ; le relais
gère le Wi-Fi, la page web, les étapes du champ de données et les mises à jour.

D'autres tapis FTMS ou d'autres montres pourraient fonctionner mais n'ont pas été essayés : voir la page
[Compatibilité](https://trotalink.com/compatibilite.html).

## Démarrage rapide

1. Téléchargez `principale-vX.Y.Z-usb.bin` et `relais-vX.Y.Z-usb.bin` depuis la dernière
   [release](../../releases/latest), et programmez chaque carte à l'adresse `0x0` avec
   [esptool-js](https://espressif.github.io/esptool-js/) (Chrome ou Edge).
2. Reliez les deux cartes par leurs quatre fils et posez le boîtier **sur la console du tapis**
   (à deux mètres, la liaison avec le tapis tombe). Sur la page, la pastille « Tapis » doit afficher
   un signal au-dessus de −80 dBm.
3. Fermez l'app Domyos ou Kinomap, branchez le boîtier sur le port USB de la console et allumez le
   tapis : le voyant bleu de la carte principale clignote une fois par seconde.
4. Sur la montre : Paramètres → Capteurs et accessoires → Ajouter → Foulée → « Trotalink ».
   Dans l'activité Course tapis : Diffusion de la FC → Activé.
5. Installez le champ de données « Etape tapis » : copiez le fichier `.prg` de la release dans
   `GARMIN\APPS` sur la montre (Epix Pro 47 mm ; 62 modèles dans le zip « toutes-montres »), puis
   ajoutez-le à un écran de l'activité Tapis de course.
6. Rejoignez le Wi-Fi « Trotalink » avec le téléphone (il apparaît après 3 min au tout premier
   démarrage ; mot de passe d'origine : `changez-moi`) : la page s'ouvre (sinon
   `http://192.168.4.1`). Dans Réglages, changez d'abord ce mot de passe, sinon toute commande est
   refusée, puis choisissez un code d'accès (8 caractères ou plus) et une vitesse maximale.
7. Séances → **Suivre la montre**, puis lancez un entraînement sur la montre, attendez que le champ
   affiche « connecte » (une quinzaine de secondes) et lancez le chrono : 5 s d'alerte, et la bande part.
8. Pour arrêter : pause ou fin sur la montre, STOP de la page, Stop de la console ou la clé.

Le détail, illustré, est dans le [guide](https://trotalink.com/guide.html).

## Compiler depuis les sources

Outils : [PlatformIO](https://platformio.org/) (plateforme espressif32, ESP-IDF) ; un `gcc` pour
les tests PC. Sous Windows / PowerShell :

```powershell
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
& $pio test -e native                                         # tests PC des composants purs
& $pio run -e c3mini -t upload --upload-port COMx             # carte principale
& $pio run -d relay -e c3mini -t upload --upload-port COMy    # relais
& $pio device monitor -p COMx -b 115200                       # console série
```

Avant la première compilation du relais, copiez `relay/src/wifi_config.example.h` en
`relay/src/wifi_config.h` et choisissez le mot de passe du point d'accès (8 caractères ou plus).
Ce fichier est ignoré par git : ne le publiez pas.

Images produites :

- `.pio/build/c3mini/firmware.bin` (carte principale) et
  `relay/.pio/build/c3mini/firmware.bin` (relais) ;
- les releases sont construites par la CI ([`.github/workflows/ci.yml`](.github/workflows/ci.yml))
  à chaque tag `vX.Y.Z` : `trotalink-vX.Y.Z.bin` (mise à jour des deux cartes),
  `principale-vX.Y.Z-usb.bin` et `relais-vX.Y.Z-usb.bin` (première installation à `0x0`),
  `SHA256SUMS.txt` ; le champ de la montre, compilé hors CI, y est ajouté ensuite
  (`trotalink-champ-vX.Y.Z-….prg` et `.zip`).

Les deux cartes doivent utiliser la même vitesse de liaison UART. Pour reprogrammer le relais
sans le débrancher, en passant par la carte principale :
`python tools/flash_relais.py COMx relay/.pio/build/c3mini/firmware.bin` (refusé si la bande
tourne).

Champ de données Connect IQ (`garmin/stepfield/`) : SDK Connect IQ et clé de développeur
personnelle, par exemple
`monkeyc -f garmin/stepfield/monkey.jungle -d epix2pro47mm -o StepField.prg -y developer_key.der`,
puis copie de `StepField.prg` dans `GARMIN\APPS` sur la montre.

Organisation : `src/` (carte principale), `relay/` (relais), `components/` (logique pure testée
sur PC), `garmin/stepfield/` (champ de données), `tools/` (outils), `traductions/`, `docs/` (le site).

## Licence

Trotalink est un logiciel libre sous licence
**GNU Affero General Public License v3.0 ou ultérieure** (`AGPL-3.0-or-later`) : voir
[LICENSE](LICENSE) et [NOTICE.fr.md](NOTICE.fr.md) (avertissements, logiciels tiers).

Garmin, Connect IQ et Epix sont des marques de Garmin Ltd. ; Decathlon et Domyos sont des marques
de Decathlon SE ; Bluetooth est une marque de Bluetooth SIG, Inc. Ces noms indiquent seulement la
compatibilité : **Trotalink n'est ni affilié à, ni approuvé par ces sociétés.**

## Support

Trotalink est un projet personnel partagé tel quel : **pas de support garanti ni de délai**. Les
issues et demandes de fusion sont traitées bénévolement, quand le temps le permet. Auteurs et
contributeurs : [AUTHORS](AUTHORS) et [CLA-signataires.md](CLA-signataires.md).

## Soutenir Trotalink

Trotalink est et restera **entièrement gratuit**, sans fonction réservée. Un don est **facultatif**
et ne débloque rien : il aide à couvrir le temps de développement, d'essais sur le matériel et de
maintenance. [Devenir sponsor sur GitHub](https://github.com/sponsors/SebastienBatteur).

## Participer

Les contributions sont bienvenues : voir [CONTRIBUTING.fr.md](CONTRIBUTING.fr.md) et le
[code de conduite](CODE_OF_CONDUCT.fr.md). Le code et la
documentation proposés demandent d'accepter l'accord de contribution [CLA.md](CLA.md) (vous restez
propriétaire de votre droit d'auteur) ; les rapports d'essai du matériel sont versés au domaine
public (CC0 1.0), sans accord. Les règles de
sécurité ne se négocient pas. Pour signaler une faille, voir [SECURITY.fr.md](SECURITY.fr.md) (pas
d'issue publique).
