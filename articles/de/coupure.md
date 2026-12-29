---
slug: bluetooth-verbindung-bricht-ab
theme: connecter
titre: Was passiert, wenn Bluetooth während eines Laufs abbricht?
titre_seo: Bluetooth bricht beim Lauf auf dem Laufband ab: Was passiert?
desc: Bricht die Bluetooth-Verbindung ab, kann das Laufband mit der letzten Geschwindigkeit weiterlaufen. Was Band und Uhr tun und wie Sie richtig reagieren.
clair: **Verlassen Sie sich nicht darauf, dass ein Verbindungsabbruch das Band anhält.** Bei dem von uns getesteten Laufband läuft es mit der zuletzt eingestellten Geschwindigkeit weiter. Stellen Sie die Geschwindigkeit dann an der Konsole ein oder drücken Sie **Stopp**. Befestigen Sie den Sicherheitsschlüssel immer an Ihrer Kleidung: Er hält das Band auch ohne Bluetooth an.
publie: 2026-12-20
voir: commander detecter cardio
---
> [!danger] Der Sicherheitsschlüssel und die Stopp-Taste der Konsole sind Ihr wirklicher Not-Halt. Eine App, eine Uhr oder eine Box ersetzt sie niemals.

## Was das Band macht

Am **Domyos T900D** haben wir die Verbindung getrennt und das steuernde Gerät ausgeschaltet: **Das Band behält seine letzte Geschwindigkeit**. Das ist unangenehm, aber auch ein plötzlicher Halt könnte zu einem Sturz führen.

Eine Geschwindigkeitsänderung, die kurz **vor** dem Abbruch angefordert wurde, kann außerdem noch zu Ende laufen: Das Band wird dann einige Sekunden lang weiter schneller oder langsamer.

Andere Laufbänder können anders reagieren, zum Beispiel anhalten. So finden Sie heraus, was Ihres tut:

1. Niemand auf dem Band, Sicherheitsschlüssel eingesteckt.
2. Starten Sie das Band mit der App bei der kleinsten Geschwindigkeit.
3. Schalten Sie Bluetooth am Telefon aus, oder schalten Sie das steuernde Gerät aus.
4. Beobachten Sie eine Minute lang, was das Band macht, und halten Sie es dann an der Konsole an.

## Was die Uhr macht

Das hängt davon ab, welche Verbindung abgebrochen ist:

| Abgebrochene Verbindung | Wirkung |
|---|---|
| Laufband ↔ App oder Box | Keine Geschwindigkeit mehr, keine Steuerung mehr möglich |
| Laufsensor ↔ Uhr | Die Uhr verliert die Pace des Sensors |
| Uhr ↔ Telefon | Keine Wirkung auf den Lauf: Die Aktivität bleibt in der Uhr |
| Herzfrequenzsensor ↔ Uhr | Die Herzfrequenz fehlt oder kommt vom Handgelenk |

Wenn ein Laufsensor wegfällt, kehrt die Uhr dann zu ihrer eigenen Schätzung zurück? Die Erfahrungsberichte widersprechen sich: Bei den einen übernimmt die Uhr; bei einem anderen lief die Distanz während eines Abbruchs von ein oder zwei Sekunden nicht weiter. Auf dem Laufband haben wir das noch nicht gemessen. Prüfen Sie deshalb die Distanz am Ende des Laufs.

## Was Trotalink macht

| Was abbricht | Reaktion |
|---|---|
| Verbindung zum Laufband | Die Einheit wird ausgesetzt. Nach 2 Sekunden ohne Daten erhält die Uhr die Geschwindigkeit 0 |
| Laufband wieder da | Kein Befehl wird von selbst erneut gesendet: Sie müssen **Fortsetzen** drücken |
| Trainingsschritte der Uhr, mehr als 15 Sekunden | Die Geschwindigkeit bleibt gleich; kommen die Schritte zurück, folgt das Laufband wieder der Uhr |
| Herzfrequenz, mehr als 5 Sekunden | Die Regelung erhöht die Geschwindigkeit nicht mehr |
| Box ausgeschaltet | Das Band behält seine letzte Geschwindigkeit |

Die Geschwindigkeit 0 zu empfangen heißt nicht, dass das Band steht. Die Uhr kann dann in Pause gehen, obwohl Sie noch laufen. In unserem Test hat die Box das Laufband nach 6 Sekunden wiedergefunden. Einzelheiten stehen im [Handbuch](site:manuel.html#securite).

## Was im Moment des Abbruchs zu tun ist

1. Laufen Sie weiter, greifen Sie nicht nach Ihrem Telefon.
2. Verringern Sie die Geschwindigkeit oder drücken Sie Stopp, **an der Konsole**.
3. Sehen Sie erst nach, was abgebrochen ist, wenn das Band steht.
4. Prüfen Sie die Geschwindigkeit des Bands, bevor Sie eine Einheit neu starten.

## Abbrüche vermeiden

- **Bringen Sie das Gerät näher ans Laufband.** Bei unserer Box lag das Signal auf der Konsole bei −61 bis −67 dBm und in etwa 2 m Entfernung bei −85 bis −115 dBm, mit Abbrüchen.
- **Vermeiden Sie Metall** zwischen den beiden Geräten.
- **Schließen Sie die anderen Apps**, die sich mit dem Laufband verbinden können.
- **Laden** Sie Telefon, Uhr und Sensoren auf, und schalten Sie den Energiesparmodus für die App aus.

Die Signalstärke wird in [dBm](lex:dbm) angegeben: Je näher die Zahl an 0 liegt, desto besser ist das Signal.

## Häufige Fragen

### Kann das Band durch einen Bluetooth-Abbruch schneller werden?

Ohne Verbindung kommt kein neuer Befehl an. Eine bereits angeforderte Erhöhung kann aber noch zu Ende laufen. Das andere Risiko besteht bei der Rückkehr der Verbindung: Ein System, das die letzte Vorgabe erneut sendet, würde die Geschwindigkeit ohne Vorwarnung ändern. Fragen Sie danach, bevor Sie sich für eines entscheiden.

### Geht meine Aktivität verloren?

Nein, die Aktivität wird in der Uhr aufgezeichnet. Bei den Tempo- oder Distanzdaten kann es Lücken geben.

### Kann WLAN die Bluetooth-Verbindung unterbrechen?

Es kann sie stören: WLAN mit 2,4 GHz und Bluetooth nutzen dieselben Frequenzen. Stellen Sie den Router weiter vom Laufband weg, wenn es häufig Abbrüche gibt.

## Quellen

- [Garmin-Forum (auf Englisch): Was passiert, wenn ein Laufsensor die Verbindung verliert](https://forums.garmin.com/sports-fitness/sports-fitness/f/forerunner-935/143436/what-happens-when-a-footpod-disconnects-in-the-middle-of-a-run)
- [Trotalink: Sicherheitsregeln](site:manuel.html#securite)
- Messungen von Trotalink mit einem Domyos T900D und einer Garmin Epix Pro, Dezember 2026
