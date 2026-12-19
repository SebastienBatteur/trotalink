---
slug: voetsensor
theme: mesurer
titre: De voetsensor (footpod): waarvoor dient hij?
titre_seo: Voetsensor (footpod) op de loopband: waarvoor dient hij?
desc: Wat een voetsensor meet, waarom hij vooral op de loopband helpt, welke Garmin-horloges hem via bluetooth aanvaarden en hoe je hem toevoegt.
clair: Een voetsensor, of **footpod**, stuurt je snelheid, je cadans en, afhankelijk van het model, je afstand naar het horloge. Hij is vooral nuttig waar je niets aan gps hebt: op een loopband. Het kan een kleine sensor op je schoen zijn, of een apparaat dat de **snelheid die de loopband meldt** doorstuurt en zich daarbij als voetsensor meldt.
publie: 2026-12-19
voir: choisir detecter etalonner
---
## Twee soorten sensoren

![Het horloge krijgt in beide gevallen dezelfde informatie; alleen de herkomst van de snelheid verschilt.](footpod)

| | Sensor op je schoen | Snelheid van de loopband |
|---|---|---|
| Herkomst van de snelheid | De beweging van je voet | Het cijfer dat de loopband meldt |
| Werkt buiten | Ja | Nee |
| Hangt af van je pas | Ja, een beetje | Nee |
| Kalibratie | Aanbevolen | Niet nodig als de loopband klopt |
| Cadans | Gemeten | Soms geschat |

Trotalink hoort bij de tweede soort. Tijdens het versnellen en vertragen schat het de snelheid van de band, want de loopband meldt meteen de gevraagde snelheid. De cadans die het verstuurt, is **geschat** op basis van de snelheid: ongeveer 104 passen per minuut bij 4 km/h en 180 bij 12 km/h. Je werkelijke cadans kan heel anders zijn. Om die te kennen, heb je een sensor nodig die je zelf draagt.

De afstand wordt niet altijd verstuurd: ze is optioneel in het bluetoothprotocol van voetsensoren. Trotalink verstuurt ze wel.

## Welke Garmin-horloges aanvaarden hem?

Afhankelijk van het model lezen Garmin-horloges **ANT+**-sensoren, **bluetooth**-sensoren of allebei. Voor een bluetoothsensor heb je een horloge nodig dat bluetoothsensoren aanvaardt, en dat doen ze niet allemaal.

- **Modellen die sinds 2018 zijn uitgekomen** aanvaarden hem meestal, volgens de handleidingen en de getuigenissen die we voor onze pagina Compatibiliteit hebben verzameld. We hebben het op één horloge gecontroleerd, de Epix Pro (Gen 2) 47 mm.
- **De Forerunner 165 zonder muziek** aanvaardt geen enkele bluetoothsensor: dat staat in de handleiding. De Music-versie aanvaardt ze wel.
- **Oudere modellen** aanvaarden vaak alleen ANT+.

De lijst per model staat op de pagina [Compatibiliteit](site:compatibilite.html#montres-garmin).

## Een sensor toevoegen aan het horloge

1. Maak de sensor wakker: beweeg je schoen, of zet het apparaat aan.
2. Op het horloge: **Instellingen**, **Sensors en accessoires**, **Voeg toe**, **Voetsensor**.
3. Kies de sensor in de lijst.
4. Open de activiteit **Loopband**: de volgende keren vindt het horloge hem vanzelf terug.

Aanvaardt het horloge meerdere voetsensoren, schakel dan de sensor uit die je niet gebruikt. Anders weet je niet welke het tempo geeft.

## Veelvoorkomende problemen

- **Het horloge vindt de sensor niet.** Een bluetoothsensor die al met een telefoon is verbonden, kan onzichtbaar worden. Sluit de andere apps.
- **De cadans is verdubbeld.** Sommige loopbanden sturen de passen van beide benen door, terwijl het horloge die van één been verwacht en de waarde verdubbelt. De correctie moet aan de kant van de loopband gebeuren, met een update van de fabrikant, of in een apparaat tussen de twee.
- **Het tempo wijkt af met een vast percentage.** Controleer de [kalibratiefactor](art:etalonner#avec-un-capteur-de-foulee).

## Veelgestelde vragen

### Heb je een voetsensor nodig om op een loopband te lopen?

Nee. Het horloge kan de afstand zelf schatten. Een sensor wordt interessant als je precieze tempo's volgt of als het verschil met de loopband je stoort.

### ANT+ of bluetooth?

Biedt de sensor beide, dan raadt Garmin ANT+ aan. Biedt hij alleen bluetooth, controleer dan eerst je horloge. Zie [Bluetooth, ANT+ en FTMS](art:bluetooth).

### Werkt de automatische pauze?

Op onze Epix Pro wel: de activiteit pauzeert als de sensor 0 km/h meldt. Maar niet tijdens een gestructureerde training: daar liep de timer door.

## Bronnen

- [Garmin Forerunner 165 (in het Engels): draadloze sensoren (bluetooth alleen op de Music-versie)](https://www8.garmin.com/manuals-apac/webhelp/forerunner165series/EN-SG/GUID-3FE02F8C-CD4E-4F31-8D01-A094DA444826-1551.html)
- [Garmin Forerunner 170 (in het Engels): de voetsensor vervangt gps binnen](https://www8.garmin.com/manuals-apac/webhelp/forerunner170/EN-SG/GUID-2C685779-9C25-4C29-A979-F4E2A880120F-7959.html)
- [Garmin fēnix E (in het Engels): ANT+ aanbevolen als een sensor beide biedt](https://www8.garmin.com/manuals-apac/webhelp/fenixe/EN-SG/GUID-F38743AC-EEB3-4651-A428-FC8749B1CAF3-6705.html)
- [Garmin-forum (in het Engels): verdubbelde cadans met een loopband als sensor](https://forums.garmin.com/outdoor-recreation/outdoor-recreation/f/fenix-6-series/274880/fenix-6-pro-and-technogym-myrun-treadmill-as-footpod---distance-ok-but-cadence-double)
- Tests van Trotalink op een Garmin Epix Pro, december 2026
