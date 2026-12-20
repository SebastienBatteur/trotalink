---
slug: laufsensor
theme: mesurer
titre: Laufsensor (Footpod): Wozu ist er gut?
titre_seo: Laufsensor (Footpod) auf dem Laufband: Wozu ist er gut?
desc: Was ein Laufsensor misst, warum er vor allem auf dem Laufband hilft, welche Garmin-Uhren ihn per Bluetooth annehmen und wie Sie ihn hinzufügen.
clair: Ein Laufsensor, auch **Footpod** genannt, sendet Ihre Geschwindigkeit, Ihre Kadenz und je nach Modell Ihre Distanz an die Uhr. Am nützlichsten ist er dort, wo GPS nichts bringt: auf dem Laufband. Es kann ein kleiner Sensor am Schuh sein oder ein Gerät, das die **vom Laufband gemeldete Geschwindigkeit** überträgt und sich dabei als Laufsensor ausgibt.
publie: 2026-12-20
voir: choisir detecter etalonner
---
## Zwei Arten von Sensoren

![Die Uhr erhält in beiden Fällen dieselben Informationen; nur die Herkunft der Geschwindigkeit ist anders.](footpod)

| | Sensor am Schuh | Geschwindigkeit des Laufbands |
|---|---|---|
| Herkunft der Geschwindigkeit | Die Bewegung des Fußes | Die vom Laufband gemeldete Zahl |
| Funktioniert draußen | Ja | Nein |
| Hängt von Ihrem Laufschritt ab | Ja, ein wenig | Nein |
| Kalibrierung | Empfohlen | Unnötig, wenn das Laufband stimmt |
| Kadenz | Gemessen | Manchmal geschätzt |

Trotalink gehört zur zweiten Art. Beim Beschleunigen und Abbremsen schätzt es die Geschwindigkeit des Bands, denn das Laufband meldet sofort die angeforderte Geschwindigkeit. Die gesendete Kadenz wird aus der Geschwindigkeit **geschätzt**: etwa 104 Schritte pro Minute bei 4 km/h und 180 bei 12 km/h. Ihre tatsächliche Kadenz kann stark davon abweichen. Um sie zu kennen, brauchen Sie einen Sensor, den Sie am Körper tragen.

Die Distanz wird nicht immer gesendet: Im Bluetooth-Protokoll der Laufsensoren ist sie optional. Trotalink sendet sie.

## Welche Garmin-Uhren nehmen ihn an?

Je nach Modell lesen Garmin-Uhren **ANT+**-Sensoren, **Bluetooth**-Sensoren oder beides. Für einen Bluetooth-Sensor brauchen Sie eine Uhr, die Bluetooth-Sensoren annimmt, und das tun nicht alle.

- **Modelle, die seit 2018 erschienen sind,** nehmen ihn meistens an, so die Handbücher und die Erfahrungsberichte, die wir für unsere Seite Kompatibilität gesammelt haben. Geprüft haben wir das nur an einer einzigen Uhr, der Epix Pro (Gen 2) 47 mm.
- **Der Forerunner 165 ohne Musik** nimmt keinen Bluetooth-Sensor an: So steht es in seinem Handbuch. Die Version Music nimmt sie an.
- **Ältere Modelle** nehmen oft nur ANT+ an.

Die Liste der Modelle finden Sie auf der Seite [Kompatibilität](site:compatibilite.html#montres-garmin).

## Einen Sensor zur Uhr hinzufügen

1. Wecken Sie den Sensor auf: Bewegen Sie den Schuh oder schalten Sie das Gerät ein.
2. Auf der Uhr: **Einstellungen**, **Sensoren und Zubehör**, **Neu hinzufügen**, **Laufsensor**.
3. Wählen Sie den Sensor in der Liste aus.
4. Öffnen Sie die Aktivität **Laufband**: Von da an findet die Uhr ihn von selbst wieder.

Sind auf der Uhr mehrere Laufsensoren eingerichtet, deaktivieren Sie den, den Sie nicht benutzen. Sonst wissen Sie nicht, welcher die Pace liefert.

## Häufige Probleme

- **Die Uhr findet den Sensor nicht.** Ein Bluetooth-Sensor, der schon mit einem Telefon verbunden ist, kann unsichtbar werden. Schließen Sie die anderen Apps.
- **Die Kadenz ist verdoppelt.** Manche Laufbänder senden die Schritte beider Beine, während die Uhr nur die eines Beins erwartet und den Wert verdoppelt. Beheben lässt sich das nur auf der Seite des Laufbands, durch ein Update des Herstellers, oder in einem Gerät zwischen beiden.
- **Die Pace weicht um einen festen Prozentsatz ab.** Prüfen Sie den [Kalibrierungsfaktor](art:etalonner#avec-un-capteur-de-foulee).

## Häufige Fragen

### Braucht man auf dem Laufband einen Laufsensor?

Nein. Die Uhr kann die Distanz auch allein schätzen. Der Sensor lohnt sich, wenn Sie nach einer genauen Pace laufen oder wenn Sie die Abweichung zum Laufband stört.

### ANT+ oder Bluetooth?

Bietet der Sensor beides, empfiehlt Garmin ANT+. Bietet er nur Bluetooth, prüfen Sie zuerst Ihre Uhr. Siehe [Bluetooth, ANT+ und FTMS](art:bluetooth).

### Funktioniert die automatische Pause?

Auf unserer Epix Pro ja: Die Aktivität geht in Pause, wenn der Sensor 0 km/h meldet. Nicht jedoch während eines strukturierten Trainings: Dort lief der Timer weiter.

## Quellen

- [Garmin Forerunner 165: drahtlose Sensoren, Bluetooth nur bei der Version Music (auf Englisch)](https://www8.garmin.com/manuals-apac/webhelp/forerunner165series/EN-SG/GUID-3FE02F8C-CD4E-4F31-8D01-A094DA444826-1551.html)
- [Garmin Forerunner 170: Der Laufsensor ersetzt GPS in Innenräumen (auf Englisch)](https://www8.garmin.com/manuals-apac/webhelp/forerunner170/EN-SG/GUID-2C685779-9C25-4C29-A979-F4E2A880120F-7959.html)
- [Garmin fēnix E: ANT+ empfohlen, wenn ein Sensor beides bietet (auf Englisch)](https://www8.garmin.com/manuals-apac/webhelp/fenixe/EN-SG/GUID-F38743AC-EEB3-4651-A428-FC8749B1CAF3-6705.html)
- [Garmin-Forum: verdoppelte Kadenz mit einem Laufband als Sensor (auf Englisch)](https://forums.garmin.com/outdoor-recreation/outdoor-recreation/f/fenix-6-series/274880/fenix-6-pro-and-technogym-myrun-treadmill-as-footpod---distance-ok-but-cadence-double)
- Tests von Trotalink mit einer Garmin Epix Pro, Dezember 2026
