# Avis

[English](NOTICE.md) · **Français**

Trotalink — Copyright © 2026 Sebastien Batteur (contact@trotalink.com, Mainteneur au sens de
[CLA.md](CLA.md)) et les
contributeurs de Trotalink (voir l'historique du dépôt et [CLA-signataires.md](CLA-signataires.md)).

Ce programme est un logiciel libre : vous pouvez le redistribuer et le modifier selon les termes
de la GNU Affero General Public License publiée par la Free Software Foundation, version 3 ou
(à votre choix) toute version ultérieure. Voir [LICENSE](LICENSE).

Les contributions de code et de documentation sont reçues selon l'accord de contribution
[CLA.md](CLA.md) : leurs auteurs en restent titulaires et accordent au mainteneur une licence qui
lui permet de distribuer aussi le projet sous d'autres conditions ; elles restent toujours
disponibles sous la licence ci-dessus.

Autres contenus du dépôt :

- **Rapports d'essai** du matériel (`docs/essais/`, et statuts et notes d'essai de
  `docs/compat-data.js`) : domaine public,
  [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/deed.fr).
- **Données Decathlon** reprises de https://github.com/Decathlon/domyos-developers dans
  `docs/compat-data.js` : © Decathlon, licence CC-BY-4.0.

## Aucune garantie — usage à vos risques

Ce programme est distribué **sans aucune garantie**, pas même de qualité marchande ou
d'adéquation à un usage particulier (sections 15 et 16 de la licence).

**Un tapis de course est une machine qui peut blesser.** Trotalink commande la vitesse de la
bande : une erreur de logiciel, de câblage ou de réglage peut provoquer une accélération ou un
départ inattendu. Avant de l'utiliser :

- gardez **toujours la clé de sécurité accrochée** à vous : si le boîtier s'éteint, la bande
  garde sa dernière vitesse et seuls la console et la clé l'arrêtent ;
- réglez une vitesse maximale adaptée à votre niveau ;
- restez à portée du bouton STOP de la console ;
- n'utilisez pas le boîtier avec des enfants ou des animaux près du tapis.

L'utilisation est sous votre seule responsabilité. Les auteurs ne sont pas responsables des
dommages, blessures ou pertes de garantie du fabricant.

## Marques

Garmin, Connect IQ et Epix sont des marques de Garmin Ltd. ; Decathlon et Domyos sont des marques
de Decathlon SE ; Bluetooth est une marque de Bluetooth SIG, Inc. Ces noms ne servent qu'à
indiquer la compatibilité. **Trotalink n'est ni affilié à, ni approuvé par ces sociétés.**

## Logiciels tiers

| Composant | Licence |
|---|---|
| ESP-IDF (Espressif), dont NimBLE (Apache Mynewt), lwIP, mbed TLS | Apache-2.0, BSD-3-Clause et autres (voir ESP-IDF) |
| espressif/mdns | Apache-2.0 |
| espressif/cjson (cJSON, Dave Gamble) | MIT |
| espressif/network_provisioning, espressif/json_generator | Apache-2.0 |
| Unity (tests PC, ThrowTheSwitch) | MIT |
| Connect IQ SDK (Garmin) — compilation du champ de données | Contrat de licence du SDK Connect IQ |

Les binaires publiés contiennent ces composants ; leurs licences s'appliquent à leurs parties.
