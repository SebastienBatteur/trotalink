---
slug: glossar
titre: Glossar zu Laufband und Sportuhr
titre_seo: Glossar: Laufband, Sportuhr und Bluetooth
desc: Pace, Kadenz, FTMS, Laufsensor, Herzfrequenzzone, FI-Schutzschalter: die Begriffe rund um Laufband und Sportuhr, in ein oder zwei Sätzen erklärt.
clair: Die Begriffe, die Ihnen in den Menüs der Uhr, in der Anleitung des Laufbands und in den Apps begegnen, in ein oder zwei Sätzen erklärt, mit einem Link zum passenden Artikel.
publie: 2026-12-19
---
### allure | Pace
Die Zeit, die man für einen Kilometer braucht, in Minuten und Sekunden. Sie ist der Kehrwert der Geschwindigkeit: Je kleiner die Pace, desto schneller laufen Sie. Siehe [die Umrechnungstabelle](art:allure).

### vitesse | Geschwindigkeit
Die in einer Stunde zurückgelegte Distanz, in km/h. Das ist der Wert, den das Laufband anzeigt. 60 geteilt durch die Geschwindigkeit ergibt die [Pace](lex:allure).

### mph | mph (Meilen pro Stunde)
Amerikanische Einheit für die Geschwindigkeit. 1 mph sind etwa 1,6 km/h. Bei einem importierten Laufband in den Einstellungen zu prüfen.

### ant | ANT+
Drahtlose Verbindung mit geringer Leistung, die von Sportsensoren benutzt wird. Mehrere Geräte können denselben Sensor empfangen. Siehe [Bluetooth, ANT+ und FTMS](art:bluetooth).

### ble | Bluetooth Low Energy (BLE)
Die Form von Bluetooth, die Uhren, Sensoren und die meisten vernetzten Laufbänder benutzen. Sie sendet wenig Daten und verbraucht wenig Strom.

### appairage | Kopplung
Erste Kontaktaufnahme zwischen zwei drahtlosen Geräten: Sie erkennen einander und behalten meist Schlüssel, um sich später von selbst wiederzufinden. Eine einfache Verbindung kommt auch ohne aus.

### diffusion-fc | Herzfrequenz senden
Einstellung, mit der die Uhr Ihre Herzfrequenz an ein anderes Gerät sendet, etwa an ein Laufband oder einen Radcomputer.

### ftms | FTMS (Fitness Machine Service)
Gemeinsames Bluetooth-Protokoll für Fitnessgeräte. Es überträgt die Messwerte und, wenn der Hersteller es vorgesehen hat, die [Befehle](art:commander).

### control-point | Steuerpunkt (Control Point)
Teil von [FTMS](lex:ftms), der die Befehle empfängt: starten, anhalten, Geschwindigkeit oder Steigung ändern. Er hat die Nummer `0x2AD9`.

### fec | FE-C
Variante von [ANT+](lex:ant), mit der sich Fitnessgeräte steuern lassen, vor allem Rollentrainer fürs Rad.

### rsc | RSC (Running Speed and Cadence)
Bluetooth-Dienst der Laufsensoren. Er überträgt die Geschwindigkeit, die Kadenz und manchmal die Distanz. Seine Nummer ist `0x1814`.

### gatt | GATT
Die Art, wie ein [BLE](lex:ble)-Gerät seine Daten ordnet: in Diensten, die [Merkmale](lex:caracteristique) enthalten.

### caracteristique | Bluetooth-Merkmal (Characteristic)
Ein bestimmter Wert in einem Dienst: Man kann ihn lesen, empfangen oder manchmal schreiben. Die Geschwindigkeit des Laufbands ist ein solches Merkmal.

### uuid | UUID
Nummer, die bei Bluetooth einen Dienst oder einen Messwert kennzeichnet. `0x1826` steht zum Beispiel für [FTMS](lex:ftms).

### protocole-proprietaire | Proprietäres Protokoll
Sprache, die eine Marke für ihre eigenen Produkte erfunden hat. Eine andere App versteht sie nicht, es sei denn, jemand hat sie untersucht.

### passerelle | Brücke (Gateway)
Gerät, das zwischen zwei Systemen übersetzt, die sich nicht verstehen. [Trotalink](site:index.html) ist eine solche Brücke, zwischen einem Laufband und einer Uhr.

### esp32 | ESP32
Kleiner, günstiger Chip mit WLAN und Bluetooth, bei Projekten zum Selbstbauen sehr verbreitet. Trotalink läuft auf zwei ESP32-C3-Platinen.

### firmware | Firmware
Software, die in einem Gerät gespeichert ist: Uhr, Laufband-Konsole, Box. Sie wird aktualisiert, um Fehler zu beheben oder Funktionen zu ergänzen.

### ota | Drahtloses Update (OTA)
Ersetzen der [Firmware](lex:firmware) über WLAN oder Bluetooth, ohne ein Kabel anzuschließen.

### latence | Latenz
Verzögerung zwischen einem Ereignis und dem Moment, in dem es angezeigt wird oder wirkt.

### lissage | Glättung
Berechnung, die kleine Schwankungen eines Messwerts abschwächt, damit er lesbar wird. Dafür reagiert die Anzeige etwas später.

### rssi | RSSI
Stärke des empfangenen Funksignals, angegeben in [dBm](lex:dbm). Daran lässt sich erkennen, ob ein Gerät zu weit weg ist.

### dbm | dBm
Einheit für die Stärke eines Funksignals. Bei einem empfangenen Signal ist der Wert fast immer negativ: −60 dBm ist ein gutes Signal, −90 dBm ein sehr schwaches.

### footpod | Laufsensor (Footpod)
Sensor, der der Uhr die Geschwindigkeit und die Kadenz und oft auch die Distanz liefert, ohne GPS. Siehe [wozu er gut ist](art:footpod).

### accelerometre | Beschleunigungssensor
Kleines Bauteil, das Bewegungen misst. In der Uhr dient es dazu, Schritte zu zählen und auf dem Laufband die Distanz zu schätzen.

### gps | GPS
Satellitensystem, das die Position liefert. In Innenräumen funktioniert es nicht richtig, und die Geschwindigkeit eines Bands erkennt es nicht.

### etalonnage | Kalibrierung
Korrektur einer Messung anhand eines bekannten Werts. Auf einer Uhr gibt man die Distanz des Laufbands ein. Siehe [wie es geht](art:etalonner).

### facteur-etalonnage | Kalibrierungsfaktor
Prozentsatz, der auf die Messung eines [Laufsensors](lex:footpod) angewendet wird. 100,0 bedeutet „keine Korrektur“.

### cadence | Kadenz (Schrittfrequenz)
Anzahl der Schritte pro Minute. Viele Sensoren zählen nur ein Bein; die Uhr verdoppelt dann den Wert.

### foulee | Laufschritt
Im Alltag ein einzelner Schritt beim Laufen. Streng genommen ist der ganze Zyklus eines Beins gemeint, also zwei Schritte.

### frequence-cardiaque | Herzfrequenz (HF)
Anzahl der Herzschläge pro Minute, angegeben in bpm. Siehe [mit konstanter Herzfrequenz laufen](art:cardio).

### bpm | bpm
Schläge pro Minute (beats per minute): die Einheit der [Herzfrequenz](lex:frequence-cardiaque).

### fc-max | Maximale Herzfrequenz
Der höchste Puls, den Ihr Herz unter Belastung erreicht. Formeln nach dem Alter liefern einen Durchschnitt, nicht Ihren eigenen Wert.

### fc-reserve | Herzfrequenzreserve
Abstand zwischen der [maximalen Herzfrequenz](lex:fc-max) und dem Ruhepuls. Manche Methoden berechnen damit die Zonen.

### zone-cardiaque | Herzfrequenzzone
Pulsbereich, der einer Belastungsstufe entspricht, von sehr locker bis sehr intensiv. Die Uhr hat oft 5 davon.

### derive-cardiaque | Kardiale Drift
Langsamer Anstieg der Herzfrequenz, obwohl sich die Geschwindigkeit nicht ändert. Bei Wärme ist er stärker.

### ceinture-cardio | Brustgurt
Sensor, der auf der Brust getragen wird und die elektrische Aktivität des Herzens misst. Er reagiert schneller als ein Sensor am Handgelenk.

### endurance | Lockerer Dauerlauf
Leichtes Laufen, das man lange durchhält und bei dem man sich noch mühelos unterhalten kann.

### fractionne | Intervalltraining
Einheit, bei der sich schnelle Belastungen und Erholungsphasen abwechseln. Siehe [Intervalltraining auf dem Laufband](art:fractionne).

### recuperation | Erholung
Leichter Teil zwischen zwei Belastungen. Dabei kann man gehen oder traben.

### echauffement | Aufwärmen
Allmählicher Beginn einer Einheit, der Herz und Muskeln auf eine schnellere Belastung vorbereitet.

### retour-au-calme | Auslaufen (Cool-down)
Langsames Ende einer Einheit, bei dem die Herzfrequenz nach und nach wieder sinkt.

### seuil | Schwellenpace
Zügige Pace, jenseits derer die Ermüdung viel schneller zunimmt. Trainierte halten sie etwa eine Stunde durch. Die genaue Definition ist je nach Autor verschieden.

### vma | MAS (maximale aerobe Geschwindigkeit)
Die niedrigste Geschwindigkeit, bei der der Körper so viel Sauerstoff verbraucht, wie er kann. Man nutzt sie, um das Intervalltraining einzustellen.

### vo2max | VO₂ max
Die größte Menge Sauerstoff, die der Körper unter Belastung nutzen kann. Die Uhr liefert eine Schätzung, keine Messung.

### entrainement-structure | Strukturiertes Training
In Schritte unterteilte Einheit, jeder mit einem Ende (Dauer, Distanz oder Lap-Taste) und auf Wunsch einem Ziel. Die Uhr kündigt die Schritte nacheinander an.

### cible | Ziel
Bereich, den man während eines Schritts einhalten soll: eine Pace, eine Herzfrequenz oder ein anderer Messwert.

### lap | Lap (Runde)
Taste der Uhr, die eine Runde markiert oder zum nächsten Schritt eines Trainings wechselt.

### pause-auto | Automatische Pause (Auto Pause)
Einstellung, die den Timer anhält, wenn Sie sich nicht mehr bewegen. Auf dem Laufband muss die Uhr dafür die Geschwindigkeit kennen.

### champ-de-donnees | Datenfeld
Kleines Feld auf einer Seite der Uhr, das während der Aktivität eine Information anzeigt. Weitere lassen sich aus dem [Connect IQ Store](lex:connect-iq) installieren.

### connect-iq | Connect IQ
System von Garmin, mit dem man einer Uhr Apps, Zifferblätter und [Datenfelder](lex:champ-de-donnees) hinzufügt.

### inclinaison | Steigung
Neigung des Laufbands, in Prozent. 5 % bedeuten 5 m Anstieg auf 100 m in der Horizontalen. Siehe [die Steigung einstellen](art:inclinaison).

### denivele | Höhenmeter im Anstieg (D+)
Summe aller Anstiege einer Strecke, in Metern. Das Gefälle wird nicht abgezogen.

### fit | FIT
Dateiformat der Garmin-Uhren. Es enthält alle Messwerte einer Aktivität oder ein Training, dem man folgt.

### gpx | GPX
Dateiformat, das eine Strecke beschreibt: eine Folge von Punkten mit ihrer Position und meistens ihrer Höhe.

### tcx | TCX
Dateiformat von Garmin für eine Aktivität oder eine Strecke. Es kann Distanz, Höhe und Herzfrequenz enthalten.

### bande | Band (Laufgurt)
Fläche, die unter den Füßen durchläuft. Spannung, Zentrierung und Schmierung beeinflussen Geräusch, Verschleiß und [Verbrauch](art:consommation).

### plateau | Lauffläche (Deck)
Platte unter dem [Band](lex:bande), auf der man läuft. Ein Motor hebt sie an, um die Steigung zu erzeugen.

### console | Konsole
Bedienfeld des Laufbands: Bildschirm, Tasten für Geschwindigkeit und Steigung, Stopp-Taste.

### cle-de-securite | Sicherheitsschlüssel
Schnur, die an der Kleidung befestigt wird. Löst sie sich von der [Konsole](lex:console), hält das Band an. Sie ist der wichtigste Schutz des Laufbands.

### rampe | Rampe
Zeit, die das Band braucht, um von einer Geschwindigkeit zu einer anderen zu kommen. Siehe [Intervalltraining auf dem Laufband](art:fractionne).

### consigne | Vorgabe (Sollwert)
Vom Laufband verlangte Geschwindigkeit oder Steigung. Das Band erreicht sie nach und nach: Während der [Rampe](lex:rampe) unterscheiden sich Vorgabe und tatsächliche Geschwindigkeit.

### watt | Watt (W)
Einheit der Leistung: was ein Gerät in einem bestimmten Moment aufnimmt. Siehe [den Verbrauch eines Laufbands](art:consommation).

### kwh | Kilowattstunde (kWh)
Einheit der Energie, die auf der Stromrechnung steht. Ein Gerät mit 1.000 W verbraucht in 1 Stunde 1 kWh.

### puissance-nominale | Nennleistung
Leistung, die auf dem Typenschild eines Geräts steht. Der tatsächliche Verbrauch ist oft niedriger.

### courant-appel | Einschaltstrom
Kurze Stromspitze in dem Moment, in dem ein Motor oder ein Netzteil startet.

### courant-fuite | Ableitstrom und Fehlerstrom
Strom, der zur Erde abfließt. Ein sehr kleiner Strom ist bei einem Filter normal; ein stärkerer weist auf einen Defekt hin und löst den [FI-Schutzschalter](lex:differentiel) aus.

### disjoncteur | Leitungsschutzschalter (Sicherungsautomat)
Schutz im Sicherungskasten, der einen Stromkreis abschaltet, wenn der Strom zu stark ist. Siehe [was tun, wenn er auslöst](art:disjoncte).

### differentiel | FI-Schutzschalter (FI)
Schutz, der abschaltet, wenn Strom zur Erde abfließt, zum Beispiel durch eine Person. Er wird niemals entfernt. Siehe [Beim Laufband fliegt die Sicherung heraus](art:disjoncte).

### autoconsommation | Eigenverbrauch
Anteil des Stroms Ihrer Solaranlage, den Sie selbst vor Ort nutzen. SBG Energy erklärt ihn in [diesem Artikel](https://sbg-energy.com/autoconsommation) (auf Französisch).
