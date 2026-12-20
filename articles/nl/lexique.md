---
slug: woordenlijst
titre: Woordenlijst van de loopband en het sporthorloge
titre_seo: Woordenlijst: loopband, sporthorloge en bluetooth
desc: Tempo, cadans, FTMS, footpod, hartslagzone, verliesstroomschakelaar: de woorden van de loopband en het sporthorloge, uitgelegd in een of twee zinnen.
clair: De woorden die je tegenkomt in de menu's van het horloge, de handleiding van de loopband en de apps, uitgelegd in een of twee zinnen, met een link naar het artikel erover.
publie: 2026-12-20
---
### allure | Tempo
De tijd die je nodig hebt om een kilometer te lopen, in minuten en seconden. Het is het omgekeerde van de snelheid: hoe kleiner het tempo, hoe sneller je gaat. Zie [de omrekentabel](art:allure).

### vitesse | Snelheid
De afstand die je in een uur aflegt, in km/h. Dat toont de loopband. 60 gedeeld door de snelheid geeft het [tempo](lex:allure).

### mph | mph (mijl per uur)
Amerikaanse eenheid van snelheid. 1 mph is ongeveer 1,6 km/h. Controleer dit in de instellingen van een geïmporteerde loopband.

### ant | ANT+
Draadloze verbinding met laag vermogen, gebruikt door sportsensoren. Meerdere apparaten kunnen naar dezelfde sensor luisteren. Zie [Bluetooth, ANT+ en FTMS](art:bluetooth).

### ble | Bluetooth Low Energy (BLE)
De vorm van bluetooth die horloges, sensoren en de meeste slimme loopbanden gebruiken. Ze verstuurt weinig gegevens en verbruikt weinig.

### appairage | Koppeling
Eerste kennismaking tussen twee draadloze apparaten: ze herkennen elkaar en bewaren meestal sleutels om elkaar later vanzelf terug te vinden. Voor een gewone verbinding is ze niet altijd nodig.

### diffusion-fc | Delen van de hartslag
Instelling waarmee het horloge je hartslag naar een ander apparaat stuurt, zoals een loopband of een fietscomputer.

### ftms | FTMS (Fitness Machine Service)
Gemeenschappelijk bluetoothprotocol voor fitnesstoestellen. Het geeft de metingen door en, als de fabrikant dat heeft voorzien, de [opdrachten](art:commander).

### control-point | Bedieningspunt (Control Point)
Deel van [FTMS](lex:ftms) dat de opdrachten ontvangt: starten, stoppen, de snelheid of de helling wijzigen. Het heeft nummer `0x2AD9`.

### fec | FE-C
Variant van [ANT+](lex:ant) waarmee je fitnesstoestellen kunt aansturen, vooral fietstrainers.

### rsc | RSC (Running Speed and Cadence)
Bluetoothservice van voetsensoren. Hij geeft de snelheid, de cadans en soms de afstand door. Het nummer is `0x1814`.

### gatt | GATT
De manier waarop een [BLE](lex:ble)-apparaat zijn gegevens ordent: in services, die [kenmerken](lex:caracteristique) bevatten.

### caracteristique | Bluetoothkenmerk (characteristic)
Eén bepaald gegeven in een service: je kunt het lezen, ontvangen of soms schrijven. De snelheid van de loopband is er een.

### uuid | UUID
Nummer dat een service of een meting in bluetooth aanduidt. Zo staat `0x1826` voor [FTMS](lex:ftms).

### protocole-proprietaire | Eigen protocol van een merk
Taal die een merk voor zijn eigen producten heeft bedacht. Een andere app begrijpt ze niet, tenzij iemand ze heeft onderzocht.

### passerelle | Brug (gateway)
Apparaat dat vertaalt tussen twee systemen die elkaar niet begrijpen. [Trotalink](site:index.html) is er een, tussen een loopband en een horloge.

### esp32 | ESP32
Kleine, goedkope chip met wifi en bluetooth, veel gebruikt in doe-het-zelfprojecten. Trotalink werkt op twee ESP32-C3-kaarten.

### firmware | Firmware
Software die in een apparaat is opgeslagen: horloge, console van de loopband, kastje. Je werkt ze bij om functies te verbeteren of toe te voegen.

### ota | Draadloze update (OTA)
Vervanging van de [firmware](lex:firmware) via wifi of bluetooth, zonder een kabel aan te sluiten.

### latence | Latentie
Vertraging tussen een gebeurtenis en het moment waarop ze wordt getoond of effect heeft.

### lissage | Afvlakking
Berekening die de kleine schommelingen van een meting dempt om ze leesbaar te maken. In ruil reageert de weergave iets later.

### rssi | RSSI
Sterkte van het ontvangen radiosignaal, uitgedrukt in [dBm](lex:dbm). Ze helpt om te weten of een apparaat te ver weg is.

### dbm | dBm
Eenheid voor de sterkte van een radiosignaal. Voor een ontvangen signaal is ze bijna altijd negatief: −60 dBm is een goed signaal, −90 dBm een heel zwak signaal.

### footpod | Voetsensor (footpod)
Sensor die het horloge de snelheid en de cadans geeft, en vaak ook de afstand, zonder gps. Zie [waarvoor hij dient](art:footpod).

### accelerometre | Versnellingsmeter
Klein onderdeel dat bewegingen meet. In het horloge dient het om passen te tellen en de afstand op een loopband te schatten.

### gps | Gps
Satellietsysteem dat de positie geeft. Het werkt binnen niet goed en ziet de snelheid van een band niet.

### etalonnage | Kalibratie
Correctie van een meting op basis van een bekende waarde. Op een horloge voer je de afstand van de loopband in. Zie [hoe je dat doet](art:etalonner).

### facteur-etalonnage | Kalibratiefactor
Percentage dat op de meting van een [voetsensor](lex:footpod) wordt toegepast. 100,0 betekent ‘geen correctie’.

### cadence | Cadans
Aantal passen per minuut. Veel sensoren tellen maar één been; het horloge verdubbelt dan de waarde.

### foulee | Pas
In het dagelijkse gebruik één looppas. Strikt genomen is het de volledige cyclus van één been, dus twee passen.

### frequence-cardiaque | Hartslag (HS)
Aantal slagen van het hart per minuut, genoteerd als bpm. Zie [met een constante hartslag lopen](art:cardio).

### bpm | bpm
Slagen per minuut (beats per minute): de eenheid van de [hartslag](lex:frequence-cardiaque).

### fc-max | Maximale hartslag
Het hoogste ritme dat je hart bij inspanning bereikt. Formules op basis van leeftijd geven een gemiddelde, niet jouw waarde.

### fc-reserve | Hartslagreserve
Verschil tussen de [maximale hartslag](lex:fc-max) en de hartslag in rust. Sommige methodes berekenen de zones ermee.

### zone-cardiaque | Hartslagzone
Bereik van hartslagen dat bij een inspanningsniveau hoort, van heel licht tot heel zwaar. Het horloge telt er vaak 5.

### derive-cardiaque | Cardiale drift
Langzame stijging van de hartslag terwijl de snelheid niet verandert. Ze is sterker als het warm is.

### ceinture-cardio | Hartslagband
Sensor op de borst die de elektrische activiteit van het hart meet. Hij reageert sneller dan een polssensor.

### endurance | Rustige duurloop
Rustig lopen dat je lang volhoudt, terwijl je nog vlot kunt praten.

### fractionne | Intervaltraining
Sessie die snelle inspanningen en herstel afwisselt. Zie [intervaltraining op de loopband](art:fractionne).

### recuperation | Herstel
Rustig deel tussen twee inspanningen. Je kunt wandelen of joggen.

### echauffement | Opwarming
Geleidelijk begin van een sessie, om je hart en spieren voor te bereiden op een snellere inspanning.

### retour-au-calme | Cooling-down
Rustig einde van een sessie, waarbij je hartslag geleidelijk weer daalt.

### seuil | Drempeltempo
Stevig tempo waarboven de vermoeidheid veel sneller toeneemt. Een getrainde loper houdt het ongeveer een uur vol. De precieze definitie verschilt per auteur.

### vma | MAS (maximale aerobe snelheid)
Laagste snelheid waarbij je lichaam zo veel mogelijk zuurstof verbruikt. Je gebruikt ze om intervaltraining in te stellen.

### vo2max | VO₂ max
Maximale hoeveelheid zuurstof die je lichaam bij inspanning kan gebruiken. Het horloge geeft een schatting, geen meting.

### entrainement-structure | Gestructureerde training
Sessie die in stappen is verdeeld, elk met een einde (duur, afstand of Lap-knop) en, als je wilt, een doel. Het horloge kondigt de stappen een voor een aan.

### cible | Doel
Bereik waarin je tijdens een stap moet blijven: een tempo, een hartslag of een andere meting.

### lap | Lap (ronde)
Knop van het horloge waarmee je een ronde markeert of naar de volgende stap van een training gaat.

### pause-auto | Automatische pauze (Auto Pause)
Instelling die de timer stopt als je niet meer beweegt. Op een loopband moet het horloge daarvoor de snelheid kennen.

### champ-de-donnees | Gegevensveld
Klein vak op een scherm van het horloge dat tijdens de activiteit informatie toont. Je kunt er andere installeren vanuit de [Connect IQ Store](lex:connect-iq).

### connect-iq | Connect IQ
Systeem van Garmin om apps, wijzerplaten en [gegevensvelden](lex:champ-de-donnees) aan een horloge toe te voegen.

### inclinaison | Helling
Stijging van de loopband, in procent. 5 % betekent 5 m stijgen per 100 m horizontaal. Zie [de helling instellen](art:inclinaison).

### denivele | Hoogtemeters (D+)
Totaal van alle klimmetjes op een route, in meter. Afdalingen worden er niet afgetrokken.

### fit | FIT
Bestandsformaat van Garmin-horloges. Het bewaart alle metingen van een activiteit, of een training om te volgen.

### gpx | GPX
Bestandsformaat dat een route beschrijft: een reeks punten met hun positie en meestal ook hun hoogte.

### tcx | TCX
Bestandsformaat van Garmin voor een activiteit of een route. Het kan de afstand, de hoogte en de hartslag bevatten.

### bande | Band
Oppervlak dat onder je voeten door beweegt. De spanning, centrering en smering beïnvloeden het geluid, de slijtage en het [verbruik](art:consommation).

### plateau | Loopvlak (dek)
Plaat onder de [band](lex:bande) waarop je loopt. Een motor tilt ze op om de helling te maken.

### console | Console
Bedieningspaneel van de loopband: scherm, knoppen voor snelheid en helling, Stop-knop.

### cle-de-securite | Veiligheidssleutel
Koord dat je aan je kleding vastmaakt. Komt het los van de [console](lex:console), dan stopt de band. Het is de belangrijkste beveiliging van de loopband.

### rampe | Versnellingstijd (ramp)
Tijd die de band nodig heeft om van de ene snelheid naar de andere te gaan. Zie [intervaltraining op de loopband](art:fractionne).

### consigne | Gevraagde waarde
Snelheid of helling die aan de loopband wordt gevraagd. De band bereikt ze geleidelijk: tijdens de [versnellingstijd](lex:rampe) verschillen de gevraagde en de werkelijke snelheid.

### watt | Watt (W)
Eenheid van vermogen: wat een toestel op een bepaald moment vraagt. Zie [het verbruik van een loopband](art:consommation).

### kwh | Kilowattuur (kWh)
Eenheid van energie, die van je factuur. Een toestel van 1.000 W dat 1 uur aanstaat, verbruikt 1 kWh.

### puissance-nominale | Nominaal vermogen
Vermogen dat op het etiket van een toestel staat. Het werkelijke verbruik is vaak lager.

### courant-appel | Inschakelstroom
Korte stroompiek op het moment dat een motor of een voeding start.

### courant-fuite | Lekstroom
Stroom die weglekt naar de aarde. Een heel kleine lekstroom is normaal bij een filter; een grotere wijst op een defect en doet de [verliesstroomschakelaar](lex:differentiel) uitvallen.

### disjoncteur | Automaat (automatische zekering)
Beveiliging in de verdeelkast die een stroomkring uitschakelt als de stroom te groot is. Zie [wat je doet als hij uitvalt](art:disjoncte).

### differentiel | Verliesstroomschakelaar (aardlekschakelaar)
Beveiliging die uitschakelt als er stroom weglekt naar de aarde, bijvoorbeeld door een persoon heen. Je verwijdert hem nooit. Zie [de loopband die de stroom doet uitvallen](art:disjoncte).

### autoconsommation | Zelfverbruik
Deel van de productie van je zonnepanelen dat je ter plaatse gebruikt. SBG Energy legt het uit in [dit artikel](https://sbg-energy.com/autoconsommation) (in het Frans).
