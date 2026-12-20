# Waarom vindt mijn Garmin-horloge mijn loopband niet?

**Kort gezegd.** Meestal is het **geen defect**. Het horloge zoekt een **voetsensor**, en de meeste loopbanden melden zich niet zo: ze spreken FTMS, een ander bluetoothprotocol. Kijk eerst of je loopband een modus ‘sensor’ of ‘horloge’ heeft. Zo niet, kalibreer dan het horloge, of voeg een sensor toe of een kastje dat de vertaling doet.

Door [Sébastien Batteur](https://github.com/SebastienBatteur) · Gepubliceerd op 2026-12-20 · https://trotalink.com/nl/leren/horloge-vindt-loopband-niet.html

## De meest voorkomende reden

Het horloge en de loopband hebben allebei bluetooth, maar ze verwachten niet hetzelfde:

| Apparaat | Wat het via bluetooth doet |
|---|---|
| Garmin-horloge | Het zoekt sensoren: voetsensor, hartslag, fiets |
| Slimme loopband | Hij wacht op een app, in FTMS (`0x1826`) of in de taal van zijn merk |
| Loopband die zich als sensor meldt | Hij kondigt ook de service voor voetsensoren aan (`0x1814`): het horloge kan hem vinden |

Een app zoals Zwift vindt dus een loopband die het horloge niet ziet. De details staan in [Bluetooth, ANT+ en FTMS](https://trotalink.com/nl/leren/bluetooth-ant-ftms.html).

## De controles, op volgorde

1. **De handleiding van de loopband.** Zoek ‘voetsensor’, ‘footpod’, ‘RSC’ of ‘horloge’. Op sommige loopbanden zet je deze modus aan in de instellingen.
2. **Het horloge.** Aanvaardt het bluetoothsensoren? Dat doen ze niet allemaal. Zie de pagina [Compatibiliteit](https://trotalink.com/nl/compatibiliteit.html#montres-garmin).
3. **De andere apps.** Sluit de apps die met de loopband verbonden zijn, op alle telefoons en tablets. Veel loopbanden aanvaarden maar één verbinding en worden dan onzichtbaar.
4. **De afstand.** Voor het toevoegen vraagt Garmin om het horloge op minder dan 3 m van de sensor te houden en 10 m van andere draadloze sensoren weg te blijven.
5. **Het juiste menu.** Ga via **Sensors en accessoires**, **Voeg toe**, **Voetsensor**. Het telefoonmenu dient om de app Garmin Connect te verbinden, niet een loopband.
6. **Een herstart.** Zet de loopband en het horloge uit en weer aan, en begin opnieuw.

> Als de loopband geen sensormodus heeft, veranderen stap 3 tot 6 daar niets aan: het horloge kan hem niet zelf uitlezen.

## Ontdekken wat de loopband aankondigt

Een gratis app zoals **nRF Connect** toont de bluetoothservices van een apparaat. Maak verbinding met de loopband, met stilstaande band en niemand erop, en kijk:

- `0x1814` aanwezig: het horloge zou hem als voetsensor moeten kunnen vinden;
- alleen `0x1826`: er is een vertaler tussen de twee nodig;
- geen van beide: de loopband gebruikt waarschijnlijk de taal van zijn merk.

Kijk alleen, schrijf niets. De volledige methode staat in [het artikel over loopbanden aansturen](https://trotalink.com/nl/leren/loopband-aansturen.html).

## De oplossingen

| Oplossing | Wat je krijgt | Wat je nodig hebt |
|---|---|---|
| [Het horloge kalibreren](https://trotalink.com/nl/leren/garmin-horloge-kalibreren.html) | Een juistere afstand | Niets |
| Sensor op je schoen of op de band | Tempo en afstand | Een sensor die je moet kopen |
| Vertaalkastje | Tempo en afstand van de loopband, soms ook de aansturing | Een FTMS-loopband en een kastje |

Trotalink hoort bij de laatste groep. Het is getest op één loopband, de Domyos T900D, en één horloge, de Epix Pro. Om de oplossingen te vergelijken, zie [schoensensor, bandsensor of Trotalink](https://trotalink.com/nl/leren/stryd-runn-of-trotalink.html).

## Het horloge vond de sensor eerst wel, maar nu niet meer

- **De sensor slaapt.** Beweeg je schoen, of zet de loopband aan.
- **Hij is met iets anders verbonden.** Een telefoon of tablet kan de plaats hebben ingenomen.
- **De batterij is bijna leeg.** Vervang ze of laad de sensor op.
- **De oude registratie zit in de weg.** Verwijder de sensor op het horloge en voeg hem opnieuw toe. Wij moesten dat doen nadat we ons kastje een andere naam hadden gegeven.

## Veelgestelde vragen

### Kan ik de loopband toevoegen in de app Garmin Connect?

Niet als voetsensor. Toevoegen doe je op het horloge, bij de sensoren.

### Bestaat er een horloge-app die een FTMS-loopband uitleest?

Er zijn er in de Connect IQ Store. We hebben ze niet getest. Op een fēnix 8 Pro meldde een ontwikkelaar dat deze verbinding na ongeveer 96 seconden wegviel.

### Het horloge vindt mijn loopband, maar het tempo klopt niet: wat nu?

De verbinding werkt, het is de meting die niet goed zit. Bekijk de [kalibratiefactor](https://trotalink.com/nl/leren/garmin-horloge-kalibreren.html#met-een-voetsensor) en daarna de [werkelijke snelheid van de band](https://trotalink.com/nl/leren/afstand-horloge-loopband.html#de-werkelijke-snelheid-van-de-band-meten).

## Bronnen

- [Garmin Epix (Gen 2) en Epix Pro (in het Engels): een draadloze sensor toevoegen](https://www8.garmin.com/manuals/webhelp/GUID-E5C62F3F-DCE3-4197-8CA5-E419B2A55D12/EN-US/GUID-0AA57B88-BA13-4983-ADAC-7EA7DABC735D.html)
- [Bluetooth SIG (in het Engels): Running Speed and Cadence Service 1.0](https://www.bluetooth.com/specifications/specs/running-speed-and-cadence-service-1-0/)
- [Bluetooth SIG (in het Engels): Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- [Garmin-forum (in het Engels): verbinding met een FTMS-loopband verbroken na 96 seconden](https://forums.garmin.com/developer/connect-iq/f/discussion/447513/fenix-8-pro-and-fenix-e-ble-link-to-ftms-treadmill-drops-at-96-s-every-time-connect-iq-treadmill-stops)
- Tests van Trotalink op een Domyos T900D en een Garmin Epix Pro, december 2026
