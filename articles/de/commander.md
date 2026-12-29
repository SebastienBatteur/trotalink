---
slug: laufband-steuern
theme: connecter
titre: Lässt sich mein Laufband mit einer App steuern?
titre_seo: Lässt sich mein Laufband per Bluetooth mit einer App steuern?
desc: „Vernetzt“ heißt nicht „steuerbar“. Drei Prüfungen, von der Anleitung bis zum Bluetooth-Test, zeigen, ob eine App die Geschwindigkeit einstellen kann.
clair: Ein „vernetztes“ Laufband kann seine Geschwindigkeit senden, **ohne Befehle anzunehmen**. Manche senden an andere Apps als die der Marke sogar überhaupt nichts. So finden Sie es heraus: Suchen Sie in der Anleitung nach „FTMS“ und „Geschwindigkeitssteuerung“, sehen Sie in einer Kompatibilitätsliste nach, und prüfen Sie dann per Bluetooth, ob der Dienst `0x1826` den Steuerpunkt `0x2AD9` enthält. Sicherheit gibt nur ein vorsichtiger Test.
publie: 2026-12-20
voir: coupure bluetooth fractionne
---
## Drei Stufen von „vernetzt“

| Stufe | Was die App tun kann | Anwendungsbeispiel |
|---|---|---|
| Keine Standarddaten | Nichts, außer der App der Marke | Musik, Coaching der Marke |
| Nur Daten | Geschwindigkeit und Distanz lesen | In Zwift vorankommen |
| Daten und Befehle | Die Geschwindigkeit einstellen, manchmal auch die Steigung | Einheit, bei der sich die Geschwindigkeit von selbst ändert |

Die App Runna sagt es deutlich: Nicht alle FTMS-Laufbänder erlauben die volle Steuerung, manche geben nur ihre Daten weiter.

## Prüfung 1: die Anleitung

Suchen Sie nach diesen Begriffen: **FTMS**, „automatische Steuerung“, „kompatibel mit Zwift, Kinomap oder Runna“. Achtung, „Zwift-kompatibel“ bedeutet oft, dass Zwift die Geschwindigkeit **liest**, nicht dass es sie einstellt.

## Prüfung 2: die Listen

- Unsere Seite [Kompatibilität](site:compatibilite.html#tapis): getestete, angekündigte und noch zu prüfende Laufbänder.
- Die Liste des Projekts QZ: Sie ist die umfangreichste, vermischt aber FTMS und proprietäre Protokolle.

Prüfen Sie den **genauen** Modellnamen. Zwei Laufbänder derselben Reihe können unterschiedliche Konsolen haben.

## Prüfung 3: per Bluetooth nachsehen

Mit einer kostenlosen Diagnose-App wie **nRF Connect**:

1. Schließen Sie alle Apps, die mit dem Laufband verbunden sind.
2. Schalten Sie das Laufband ein. Lassen Sie das Band stillstehen und achten Sie darauf, dass niemand darauf steht.
3. Suchen Sie das Gerät und verbinden Sie sich.
4. Suchen Sie den Dienst **Fitness Machine** (`0x1826`).
5. Sehen Sie nach, ob er **Fitness Machine Control Point** (`0x2AD9`) enthält.
6. Lesen Sie **Fitness Machine Feature** (`0x2ACC`): Dort meldet das Laufband, was es kann. Manche Apps übersetzen diesen Wert in Klartext.

| Element | Nummer | Wenn es fehlt |
|---|---|---|
| Treadmill Data | `0x2ACD` | Keine Geschwindigkeit über FTMS |
| Fitness Machine Feature | `0x2ACC` | Funktionen des Laufbands unbekannt |
| Control Point | `0x2AD9` | Keine Steuerung |
| Supported Speed Range | `0x2AD4` | Geschwindigkeitsbereich unbekannt |
| Supported Inclination Range | `0x2AD5` | Steigung vermutlich nicht steuerbar |

> [!warn] Lesen Sie die Werte in der Diagnose-App nur aus. Ändern Sie keine Werte: Ein Befehl könnte das Band in Gang setzen.

## Warum ein Test trotzdem nötig ist

Der Steuerpunkt garantiert nicht, dass sich Geschwindigkeit **und** Steigung einstellen lassen: Ein Laufband nimmt vielleicht nur eines davon an oder lehnt Befehle ab. Was es meldet, ist nicht immer das, was es tut. Und jedes Laufband hat seine Eigenheiten. Das haben wir am **Domyos T900D** gemessen:

- Es nimmt eine Geschwindigkeit von 1 bis 18 km/h und eine Steigung von 0 bis 10 % an;
- eine Sollgeschwindigkeit, die bei stehendem Band gesendet wird, nimmt es an, aber **das Band läuft nicht an**: Zuerst ist ein Startbefehl nötig;
- es lässt nur eine Verbindung gleichzeitig zu;
- wenn das steuernde Gerät ausgeht oder Bluetooth abbricht, **behält das Band seine letzte Geschwindigkeit**.

Dieser letzte Punkt ist der wichtigste: Die Fernsteuerung ersetzt niemals den Sicherheitsschlüssel.

## Die Regeln für einen vorsichtigen Test

- Sicherheitsschlüssel an Ihrer Kleidung befestigt, Konsole in Reichweite.
- Erster Test **ohne Person** auf dem Band, mit der kleinsten Geschwindigkeit.
- Ein niedriges Geschwindigkeitslimit in der App.
- Testen Sie die Stopp-Taste der Konsole vor jeder Einheit.

Der Testassistent von Trotalink hält sich an diese Reihenfolge und erstellt einen [Bericht zum Teilen](site:deposer.html).

## Häufige Fragen

### Warum schränken Hersteller die Steuerung ein?

Ein Band, das ohne Vorwarnung schneller wird, kann zu einem Sturz führen. Manche Marken behalten die Steuerung deshalb ihren eigenen Apps oder Partnern vor.

### Kann man ein Laufband ohne Bluetooth steuerbar machen?

Nicht auf einfache Weise. Man müsste in die Elektronik der Konsole eingreifen, und davon raten wir ab: Sie verlieren die Garantie und die ursprünglichen Sicherheitsfunktionen.

### Kann Zwift die Geschwindigkeit meines Laufbands einstellen?

In der Regel nicht. Zwift liest die Geschwindigkeit des Laufbands und lässt Ihre Figur vorankommen.

## Quellen

- [Runna: FTMS-Laufbänder mit Steuerung oder nur mit Daten (auf Englisch)](https://support.runna.com/en/articles/18489877-how-to-record-a-treadmill-workout)
- [QZ: Kompatibilitätsliste (auf Englisch)](https://github.com/cagnulein/qdomyos-zwift/wiki/Equipment-Compatibility)
- [Bluetooth SIG (auf Englisch): Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- Messungen von Trotalink mit einem Domyos T900D, Dezember 2026
