---
slug: bluetooth-ant-ftms
theme: connecter
titre: Bluetooth, ANT+ en FTMS eenvoudig uitgelegd
titre_seo: Bluetooth, ANT+ en FTMS: begrijp je slimme loopband
desc: Bluetooth en ANT+ vervoeren de gegevens, FTMS is de taal van fitnesstoestellen. Wie praat met wie tussen de loopband, het horloge en de telefoon.
clair: **Bluetooth** en **ANT+** zijn twee manieren om gegevens draadloos te versturen. **FTMS** is een gemeenschappelijke taal die via bluetooth wordt gesproken. Daarmee kan een loopband zijn snelheid doorgeven en soms opdrachten ontvangen. Een Garmin-horloge leest een voetsensor uit, maar een loopactiviteit stuurt geen FTMS-loopband aan: daar moet iets tussen.
publie: 2026-12-19
voir: detecter commander footpod
---
## Het transport: bluetooth of ANT+

| | Bluetooth Low Energy | ANT+ |
|---|---|---|
| Aanwezig op telefoons | Ja, bijna allemaal | Zelden |
| Aanwezig op Garmin-horloges | Ja | Ja, op de meeste |
| Aantal ontvangers | Beperkt door het apparaat, vaak maar één | Meerdere tegelijk |
| Gebruikelijk voor | Loopbanden, horloges, hartslagbanden | Sportsensoren |

Het vervelendste verschil is het **aantal verbindingen**. Veel loopbanden aanvaarden maar één bluetooth-app tegelijk. Als de app van de fabrikant open is, vindt een andere app de loopband niet.

Drie dingen die je niet mag verwarren:

- **Klassieke bluetooth en Bluetooth Low Energy.** De eerste dient vooral voor geluid. Sportsensoren gebruiken de tweede. Een loopband die je muziek afspeelt, verstuurt dus niet per se zijn snelheid.
- **Verbinden en koppelen.** Een verbinding is het contact van dat moment. Tijdens het koppelen wisselen de apparaten sleutels uit. Die kunnen ze daarna bewaren om makkelijker opnieuw te verbinden. Niet elk apparaat vraagt erom.
- **Het horloge met de telefoon verbinden en er een sensor aan toevoegen.** Een horloge kan het eerste via bluetooth doen zonder het tweede te aanvaarden.

## De taal: de bluetoothprofielen

Verbonden zijn is niet genoeg: de twee apparaten moeten elkaar begrijpen. Daarvoor definieert bluetooth **services**, elk met een nummer.

| Service | Nummer | Wat hij doorgeeft |
|---|---|---|
| FTMS (Fitness Machine) | `0x1826` | Snelheid, afstand en helling van de loopband, en de opdrachten |
| RSC (Running Speed and Cadence) | `0x1814` | Snelheid en cadans van een voetsensor, soms de afstand |
| Heart Rate | `0x180D` | Hartslag |

![De loopband spreekt FTMS, het horloge verwacht een voetsensor (RSC): er is een vertaler tussen de twee nodig.](roles)

## Wat FTMS mogelijk maakt

- **Lezen:** snelheid, afstand, helling, soms de hartslag.
- **Aansturen:** starten, stoppen, de snelheid of de helling wijzigen.

Het tweede punt is **optioneel**. Een loopband kan ‘compatibel met FTMS’ vermelden en toch elke opdracht weigeren. Zie [hoe je weet of je loopband aangestuurd kan worden](art:commander).

## Waarom het horloge de loopband niet ziet

Een Garmin-horloge zoekt sensoren: hartslag, voetsensor, fiets. Een FTMS-loopband meldt zich niet als een voetsensor en staat dus niet in de lijst. Enkele loopbanden kunnen beide. Voor de andere heb je een apparaat nodig dat aan de ene kant FTMS leest en zich aan de andere kant als een sensor meldt. Dat is de rol van [Trotalink](site:index.html).

## Eigen protocollen van merken

Voor FTMS had elk merk zijn eigen taal, en sommige houden die: oudere Domyos, iFit (NordicTrack, ProForm), WalkingPad, Echelon. Deze loopbanden werken met de app van het merk. Het open project **QZ (qdomyos-zwift)** laat er veel met andere apps praten.

## Veelgestelde vragen

### Mijn loopband heeft bluetooth: is hij FTMS?

Niet per se. Bluetooth kan er alleen zijn voor muziek of voor de app van de fabrikant. Zoek het woord ‘FTMS’ in de handleiding, of de service `0x1826` met een diagnose-app.

### Kan ANT+ een loopband aansturen?

We hebben geen enkele loopband gevonden waarvan je de snelheid zo kunt aansturen. De variant FE-C dient vooral voor fietstrainers.

### Is bluetooth gevaarlijk voor de veiligheid van de loopband?

Een opdracht op afstand blijft een opdracht: de veiligheidssleutel moet aan je kleding vastzitten en de console moet binnen handbereik zijn. Kies liever een systeem dat met een code is beveiligd.

## Bronnen

- [Bluetooth SIG (in het Engels): Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- [Bluetooth SIG (in het Engels): Running Speed and Cadence Service 1.0](https://www.bluetooth.com/specifications/specs/running-speed-and-cadence-service-1-0/)
- [Decathlon (in het Engels): informatie voor Domyos-ontwikkelaars](https://github.com/Decathlon/domyos-developers)
- [QZ (qdomyos-zwift, in het Engels): open project en lijst met apparaten](https://github.com/cagnulein/qdomyos-zwift)
