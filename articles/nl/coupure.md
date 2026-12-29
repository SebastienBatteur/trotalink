---
slug: bluetooth-valt-weg
theme: connecter
titre: Wat gebeurt er als bluetooth wegvalt terwijl je loopt?
titre_seo: Bluetooth valt weg op de loopband: wat gebeurt er?
desc: Als de bluetoothverbinding wegvalt, kan de loopband op de laatst ingestelde snelheid doorlopen. Wat de band en het horloge doen, wat jij doet en hoe je het vermijdt.
clair: **Reken er niet op dat de band stopt als de verbinding wegvalt.** Bij de loopband die we hebben getest, loopt de band door op de laatst ingestelde snelheid. Regel dan de snelheid op de console, of druk op **Stop**. Maak de veiligheidssleutel altijd vast aan je kleding: die stopt de band zonder bluetooth.
publie: 2026-12-20
voir: commander detecter cardio
---
> [!danger] De veiligheidssleutel en de Stop-knop van de console zijn je echte noodstops. Een app, een horloge of een kastje vervangt ze nooit.

## Wat de band doet

Op de **Domyos T900D** hebben we de verbinding verbroken en het apparaat dat aanstuurde uitgezet: **de band houdt de laatst ingestelde snelheid**. Dat is onaangenaam, maar door een bruuske stop kun je ook vallen.

Een snelheidswijziging die net **voor** de onderbreking is gevraagd, kan ook nog helemaal worden uitgevoerd: de band blijft dan enkele seconden versnellen of vertragen.

Andere loopbanden kunnen anders reageren, bijvoorbeeld door te stoppen. Zo kom je te weten wat de jouwe doet:

1. Niemand op de band, veiligheidssleutel op zijn plaats.
2. Start de band op de minimumsnelheid met de app.
3. Zet de bluetooth van de telefoon uit, of zet het apparaat uit dat aanstuurt.
4. Kijk een minuut lang wat de band doet en stop hem dan op de console.

## Wat het horloge doet

Dat hangt af van welke verbinding is weggevallen:

| Verbroken verbinding | Gevolg |
|---|---|
| Loopband ↔ app of kastje | Geen snelheid meer ontvangen, geen aansturing meer mogelijk |
| Voetsensor ↔ horloge | Het horloge verliest het tempo van de sensor |
| Horloge ↔ telefoon | Geen gevolg voor het lopen: de activiteit blijft in het horloge |
| Hartslagsensor ↔ horloge | De hartslag ontbreekt of komt van de pols |

Als een voetsensor wegvalt, gebruikt het horloge dan weer zijn eigen schatting? De getuigenissen spreken elkaar tegen: volgens sommigen neemt het horloge het over; volgens een ander liep de afstand niet meer op tijdens een onderbreking van een of twee seconden. We hebben het nog niet gemeten op een loopband. Controleer dus de afstand aan het einde van je loopsessie.

## Wat Trotalink doet

| Wat wegvalt | Reactie |
|---|---|
| Verbinding met de loopband | De sessie wordt onderbroken. Na 2 seconden zonder nieuws krijgt het horloge een snelheid van 0 |
| Loopband weer verbonden | Er wordt geen enkele opdracht vanzelf opnieuw verstuurd: je moet op **Hervatten** drukken |
| Stappen van het horloge, langer dan 15 seconden | De snelheid blijft gelijk, daarna gaat het volgen verder zodra de stappen terug zijn |
| Hartslag, langer dan 5 seconden | De regeling verhoogt de snelheid niet meer |
| Kastje uit | De band houdt de laatst ingestelde snelheid |

Een 0 ontvangen betekent niet dat de band stilstaat. Het horloge kan dan pauzeren terwijl jij nog loopt. In onze test vond het kastje de loopband na 6 seconden terug. De details staan in [de handleiding](site:manuel.html#securite).

## Wat je op dat moment doet

1. Blijf lopen, ga niet op zoek naar je telefoon.
2. Verlaag de snelheid of druk op Stop **op de console**.
3. Kijk pas als de band stilstaat wat er is weggevallen.
4. Controleer de snelheid van de band voordat je een sessie opnieuw start.

## Onderbrekingen vermijden

- **Zet het apparaat dichter bij de loopband.** Met ons kastje was het signaal −61 tot −67 dBm op de console, en −85 tot −115 dBm op ongeveer 2 m, met onderbrekingen.
- **Vermijd metaal** tussen de twee apparaten.
- **Sluit de andere apps** die met de loopband verbinding kunnen maken.
- **Laad** de telefoon, het horloge en de sensoren op, en schakel de energiebesparing voor de app uit.

De signaalsterkte lees je af in [dBm](lex:dbm): hoe dichter het cijfer bij 0 ligt, hoe beter het signaal.

## Veelgestelde vragen

### Kan de band versnellen door een bluetoothonderbreking?

Zonder verbinding komt er geen nieuwe opdracht aan. Maar een verhoging die al gevraagd was, kan nog worden afgewerkt. Het andere risico ontstaat als de verbinding terugkomt: een systeem dat de laatste opdracht opnieuw verstuurt, zou de snelheid zonder waarschuwing veranderen. Vraag dit na voordat je een systeem kiest.

### Raak ik mijn activiteit kwijt?

Nee, de activiteit wordt in het horloge opgeslagen. Een deel van het tempo of van de afstand kan ontbreken.

### Kan wifi de bluetoothverbinding verbreken?

Wifi kan ze storen: wifi op 2,4 GHz en bluetooth gebruiken dezelfde frequenties. Zet de router verder van de loopband als de verbinding vaak wegvalt.

## Bronnen

- [Garmin-forum (in het Engels): wat er gebeurt als een voetsensor de verbinding verliest](https://forums.garmin.com/sports-fitness/sports-fitness/f/forerunner-935/143436/what-happens-when-a-footpod-disconnects-in-the-middle-of-a-run)
- [Trotalink: veiligheidsregels](site:manuel.html#securite)
- Metingen van Trotalink op een Domyos T900D en een Garmin Epix Pro, december 2026
