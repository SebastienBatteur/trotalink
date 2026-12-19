# Warum findet meine Garmin-Uhr mein Laufband nicht?

**Kurz gesagt.** Meistens ist das **kein Defekt**. Die Uhr sucht einen **Laufsensor**, und die meisten Laufbänder geben sich nicht als solcher aus: Sie sprechen FTMS, ein anderes Bluetooth-Protokoll. Prüfen Sie zuerst, ob Ihr Laufband einen Modus „Sensor“ oder „Uhr“ hat. Wenn nicht, kalibrieren Sie die Uhr, oder nehmen Sie einen Sensor oder eine Box dazu, die übersetzt.

Von [Sébastien Batteur](https://github.com/SebastienBatteur) · Veröffentlicht am 2026-12-19 · https://trotalink.com/de/ratgeber/uhr-findet-laufband-nicht.html

## Der häufigste Grund

Uhr und Laufband haben beide Bluetooth, erwarten aber nicht dasselbe:

| Gerät | Was es über Bluetooth macht |
|---|---|
| Garmin-Uhr | Sie sucht Sensoren: Laufsensor, Herzfrequenz, Rad |
| Vernetztes Laufband | Es wartet auf eine App, in FTMS (`0x1826`) oder in der Sprache seiner Marke |
| Laufband, das sich als Sensor ausgibt | Es meldet zusätzlich den Dienst für Laufsensoren (`0x1814`): Die Uhr kann es finden |

Eine App wie Zwift findet also ein Laufband, das die Uhr nicht sieht. Einzelheiten stehen in [Bluetooth, ANT+ und FTMS](https://trotalink.com/de/ratgeber/bluetooth-ant-ftms.html).

## Die Prüfungen der Reihe nach

1. **Die Anleitung des Laufbands.** Suchen Sie nach „Laufsensor“, „Footpod“, „RSC“ oder „Uhr“. Bei manchen Laufbändern wird dieser Modus in den Einstellungen aktiviert.
2. **Die Uhr.** Nimmt sie Bluetooth-Sensoren an? Das tun nicht alle. Siehe die Seite [Kompatibilität](https://trotalink.com/de/kompatibilitaet.html#montres-garmin).
3. **Die anderen Apps.** Schließen Sie alle, die mit dem Laufband verbunden sind, auf jedem Telefon und Tablet. Viele Laufbänder lassen nur eine Verbindung zu und werden dann unsichtbar.
4. **Der Abstand.** Zum Hinzufügen verlangt Garmin, die Uhr auf weniger als 3 m an den Sensor heranzubringen und 10 m Abstand zu anderen drahtlosen Sensoren zu halten.
5. **Das richtige Menü.** Gehen Sie über **Sensoren und Zubehör**, **Neu hinzufügen**, **Laufsensor**. Das Telefon-Menü dient dazu, die App Garmin Connect zu verbinden, nicht ein Laufband.
6. **Ein Neustart.** Schalten Sie Laufband und Uhr aus und wieder ein, und versuchen Sie es noch einmal.

> Hat das Laufband keinen Sensormodus, ändern die Schritte 3 bis 6 nichts: Die Uhr kann es nicht allein auslesen.

## Herausfinden, was das Laufband meldet

Eine kostenlose App wie **nRF Connect** zeigt die Bluetooth-Dienste eines Geräts an. Verbinden Sie sich bei stehendem Band, auf dem niemand steht, mit dem Laufband und sehen Sie nach:

- `0x1814` vorhanden: Die Uhr müsste es als Laufsensor finden können;
- nur `0x1826`: Zwischen beiden braucht es einen Übersetzer;
- weder das eine noch das andere: Das Laufband benutzt vermutlich die Sprache seiner Marke.

Schauen Sie nur nach, schreiben Sie nichts. Die vollständige Methode steht im [Artikel über steuerbare Laufbänder](https://trotalink.com/de/ratgeber/laufband-steuern.html).

## Die Lösungen

| Lösung | Was Sie bekommen | Was Sie brauchen |
|---|---|---|
| [Die Uhr kalibrieren](https://trotalink.com/de/ratgeber/garmin-uhr-kalibrieren.html) | Eine genauere Distanz | Nichts |
| Sensor am Schuh oder am Band | Pace und Distanz | Einen Sensor, den Sie kaufen müssen |
| Box als Übersetzer | Pace und Distanz des Laufbands, manchmal auch die Steuerung | Ein FTMS-Laufband und eine Box |

Trotalink gehört zur letzten Gruppe. Getestet ist es nur mit einem einzigen Laufband, dem Domyos T900D, und einer einzigen Uhr, der Epix Pro. Einen Vergleich der Lösungen finden Sie unter [Schuhsensor, Bandsensor oder Trotalink](https://trotalink.com/de/ratgeber/stryd-runn-oder-trotalink.html).

## Die Uhr hat den Sensor früher gefunden, jetzt nicht mehr

- **Der Sensor schläft.** Bewegen Sie den Schuh oder schalten Sie das Laufband ein.
- **Er ist anderswo verbunden.** Ein Telefon oder Tablet kann den Platz belegt haben.
- **Die Batterie ist schwach.** Wechseln Sie sie oder laden Sie den Sensor auf.
- **Der alte Eintrag blockiert.** Löschen Sie den Sensor auf der Uhr und fügen Sie ihn dann neu hinzu. Das mussten wir tun, nachdem wir den Namen unserer Box geändert hatten.

## Häufige Fragen

### Kann man das Laufband in der App Garmin Connect hinzufügen?

Nicht als Laufsensor. Hinzugefügt wird es auf der Uhr, bei ihren Sensoren.

### Gibt es eine Uhren-App, die ein FTMS-Laufband ausliest?

Im Connect IQ Store gibt es welche. Wir haben sie nicht ausprobiert. Bei einer fēnix 8 Pro hat ein Entwickler berichtet, dass diese Verbindung nach etwa 96 Sekunden abbrach.

### Die Uhr findet mein Laufband, aber die Pace stimmt nicht: Was tun?

Die Verbindung funktioniert, es liegt an der Messung. Prüfen Sie den [Kalibrierungsfaktor](https://trotalink.com/de/ratgeber/garmin-uhr-kalibrieren.html#mit-einem-laufsensor) und dann die [tatsächliche Geschwindigkeit des Bands](https://trotalink.com/de/ratgeber/distanz-uhr-laufband.html#die-tatsachliche-geschwindigkeit-des-bands-messen).

## Quellen

- [Garmin Epix (Gen 2) und Epix Pro (auf Englisch): einen drahtlosen Sensor hinzufügen](https://www8.garmin.com/manuals/webhelp/GUID-E5C62F3F-DCE3-4197-8CA5-E419B2A55D12/EN-US/GUID-0AA57B88-BA13-4983-ADAC-7EA7DABC735D.html)
- [Bluetooth SIG (auf Englisch): Running Speed and Cadence Service 1.0](https://www.bluetooth.com/specifications/specs/running-speed-and-cadence-service-1-0/)
- [Bluetooth SIG (auf Englisch): Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- [Garmin-Forum (auf Englisch): Verbindung mit einem FTMS-Laufband bricht nach 96 Sekunden ab](https://forums.garmin.com/developer/connect-iq/f/discussion/447513/fenix-8-pro-and-fenix-e-ble-link-to-ftms-treadmill-drops-at-96-s-every-time-connect-iq-treadmill-stops)
- Tests von Trotalink mit einem Domyos T900D und einer Garmin Epix Pro, Dezember 2026
