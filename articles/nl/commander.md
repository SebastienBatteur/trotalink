---
slug: loopband-aansturen
theme: connecter
titre: Hoe weet je of een app je loopband kan aansturen?
titre_seo: Kan een app mijn loopband via bluetooth aansturen?
desc: ‘Verbonden’ betekent niet ‘aan te sturen’. Drie controles, van de handleiding tot een test via bluetooth, om te weten of een app de snelheid kan regelen.
clair: Een ‘slimme’ loopband kan zijn snelheid doorsturen **zonder opdrachten te aanvaarden**. Sommige sturen zelfs niets naar andere apps dan die van het merk. Zo kom je het te weten: zoek in de handleiding naar ‘FTMS’ en ‘snelheidsregeling’, bekijk een compatibiliteitslijst en controleer dan via bluetooth of de service `0x1826` het bedieningspunt `0x2AD9` bevat. Alleen een voorzichtige test geeft zekerheid.
publie: 2026-12-20
voir: coupure bluetooth fractionne
---
## Drie niveaus van ‘verbonden’

| Niveau | Wat de app kan doen | Voorbeeld van gebruik |
|---|---|---|
| Geen standaardgegevens | Niets, behalve de app van het merk | Muziek, coaching van het merk |
| Alleen gegevens | De snelheid en de afstand lezen | Vooruitgaan in Zwift |
| Gegevens en opdrachten | De snelheid regelen, soms ook de helling | Sessie die vanzelf van snelheid verandert |

De app Runna zegt het duidelijk: niet alle FTMS-loopbanden laten volledige besturing toe, sommige delen alleen hun gegevens.

## Controle 1: de handleiding

Zoek deze woorden: **FTMS**, ‘automatische besturing’, ‘compatibel met Zwift, Kinomap of Runna’. Let op: ‘compatibel met Zwift’ betekent vaak dat Zwift de snelheid **leest**, niet dat Zwift ze regelt.

## Controle 2: de lijsten

- Onze pagina [Compatibiliteit](site:compatibilite.html#tapis): loopbanden die getest, aangekondigd of nog te controleren zijn.
- De lijst van het QZ-project: de ruimste, maar ze haalt FTMS en eigen protocollen van merken door elkaar.

Controleer de **exacte** naam van het model. Twee loopbanden uit dezelfde reeks kunnen een andere console hebben.

## Controle 3: kijken via bluetooth

Met een gratis diagnose-app zoals **nRF Connect**:

1. Sluit alle apps die met de loopband verbonden zijn.
2. Zet de loopband aan, met stilstaande band en niemand erop.
3. Zoek het apparaat en maak verbinding.
4. Zoek de service **Fitness Machine** (`0x1826`).
5. Kijk of die **Fitness Machine Control Point** (`0x2AD9`) bevat.
6. Lees **Fitness Machine Feature** (`0x2ACC`): daar vermeldt de loopband wat hij kan. Sommige apps zetten die waarde om in gewone taal.

| Element | Nummer | Als het ontbreekt |
|---|---|---|
| Treadmill Data | `0x2ACD` | Geen snelheid via FTMS |
| Fitness Machine Feature | `0x2ACC` | Functies van de loopband onbekend |
| Control Point | `0x2AD9` | Geen aansturing |
| Supported Speed Range | `0x2AD4` | Snelheidsbereik onbekend |
| Supported Inclination Range | `0x2AD5` | Helling waarschijnlijk niet aan te sturen |

> [!warn] Gebruik de diagnose-app alleen om de waarden uit te lezen. Schrijf geen waarden naar de loopband: een opdracht kan de band doen starten.

## Waarom een test nodig blijft

Het bedieningspunt garandeert niet dat je de snelheid **en** de helling kunt regelen: een loopband kan er maar één van aanvaarden, of de opdrachten weigeren. Wat hij aankondigt, is niet altijd wat hij doet. En elke loopband heeft zijn eigenaardigheden. Dit hebben we gemeten op de **Domyos T900D**:

- hij aanvaardt een snelheid van 1 tot 18 km/h en een helling van 0 tot 10 %;
- een snelheidsopdracht terwijl de band stilstaat, wordt aanvaard, maar **de band start niet**: er is eerst een startopdracht nodig;
- hij aanvaardt maar één verbinding tegelijk;
- als het apparaat dat aanstuurt uitgaat of als de bluetoothverbinding wegvalt, **houdt de band de laatst ingestelde snelheid**.

Dat laatste punt is het belangrijkste: bediening op afstand vervangt nooit de veiligheidssleutel.

## De regels voor een voorzichtige test

- Veiligheidssleutel aan je kleding vastgemaakt, console binnen handbereik.
- Eerste test met **niemand** op de band, op de minimumsnelheid.
- Een lage snelheidslimiet in de app.
- Test de Stop-knop van de console voordat je een sessie start.

De testassistent van Trotalink volgt deze volgorde en maakt een [rapport om te delen](site:deposer.html).

## Veelgestelde vragen

### Waarom beperken fabrikanten de aansturing?

Door een band die zonder waarschuwing versnelt, kun je vallen. Sommige merken houden de aansturing daarom voor hun eigen apps of voor partners.

### Kun je ook een loopband zonder bluetooth aansturen?

Niet zomaar. Je zou aan de elektronica van de console moeten werken, en dat raden we af: je verliest de garantie en de oorspronkelijke beveiligingen.

### Kan Zwift de snelheid van mijn loopband regelen?

In de regel niet. Zwift leest de snelheid van de loopband en laat je personage vooruitgaan.

## Bronnen

- [Runna (in het Engels): FTMS-loopbanden met besturing of alleen gegevens](https://support.runna.com/en/articles/18489877-how-to-record-a-treadmill-workout)
- [QZ (in het Engels): compatibiliteitslijst](https://github.com/cagnulein/qdomyos-zwift/wiki/Equipment-Compatibility)
- [Bluetooth SIG (in het Engels): Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- Metingen van Trotalink op een Domyos T900D, december 2026
