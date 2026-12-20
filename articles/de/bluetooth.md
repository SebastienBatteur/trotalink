---
slug: bluetooth-ant-ftms
theme: connecter
titre: Bluetooth, ANT+ und FTMS einfach erklärt
titre_seo: Bluetooth, ANT+ und FTMS: das vernetzte Laufband verstehen
desc: Bluetooth und ANT+ übertragen die Daten, FTMS ist die Sprache der Fitnessgeräte. Wer spricht mit wem zwischen Laufband, Uhr und Telefon?
clair: **Bluetooth** und **ANT+** sind zwei Wege, Daten drahtlos zu übertragen. **FTMS** ist eine gemeinsame Sprache, die über Bluetooth gesprochen wird: Mit ihr kann ein Laufband seine Geschwindigkeit mitteilen und manchmal auch Befehle empfangen. Eine Garmin-Uhr liest einen Laufsensor aus, aber eine Laufaktivität steuert kein FTMS-Laufband: Dafür braucht es einen Vermittler.
publie: 2026-12-20
voir: detecter commander footpod
---
## Die Übertragung: Bluetooth oder ANT+

| | Bluetooth Low Energy | ANT+ |
|---|---|---|
| In Telefonen vorhanden | Ja, in fast allen | Selten |
| In Garmin-Uhren vorhanden | Ja | Ja, in den meisten |
| Anzahl der Empfänger | Vom Gerät begrenzt, oft nur einer | Mehrere gleichzeitig |
| Übliche Verwendung | Laufbänder, Uhren, Brustgurte | Sportsensoren |

Der störendste Unterschied ist die **Anzahl der Verbindungen**. Viele Laufbänder lassen nur eine Bluetooth-App gleichzeitig zu. Ist die App des Herstellers geöffnet, findet eine andere das Laufband nicht.

Drei Dinge, die man nicht verwechseln sollte:

- **Klassisches Bluetooth und Bluetooth Low Energy.** Das erste dient vor allem dem Ton. Sportsensoren benutzen das zweite. Ein Laufband, das Ihre Musik abspielt, sendet also nicht unbedingt seine Geschwindigkeit.
- **Verbindung und Kopplung.** Die Verbindung besteht nur für den Moment. Bei der Kopplung tauschen die Geräte Schlüssel aus. Diese können sie behalten, um sich später leichter wieder zu verbinden. Nicht alle Geräte verlangen das.
- **Die Uhr mit dem Telefon verbinden und ihr einen Sensor hinzufügen.** Eine Uhr kann das erste über Bluetooth beherrschen, ohne das zweite zuzulassen.

## Die Sprache: die Bluetooth-Profile

Verbunden zu sein genügt nicht: Die beiden Geräte müssen sich auch verstehen. Dafür legt Bluetooth **Dienste** fest, jeweils mit einer Nummer.

| Dienst | Nummer | Was er überträgt |
|---|---|---|
| FTMS (Fitness Machine) | `0x1826` | Geschwindigkeit, Distanz und Steigung des Laufbands sowie die Befehle |
| RSC (Running Speed and Cadence) | `0x1814` | Geschwindigkeit und Kadenz eines Laufsensors, manchmal die Distanz |
| Heart Rate | `0x180D` | Herzfrequenz |

![Das Laufband spricht FTMS, die Uhr erwartet einen Laufsensor (RSC): Zwischen beiden braucht es einen Übersetzer.](roles)

## Was FTMS ermöglicht

- **Lesen:** Geschwindigkeit, Distanz, Steigung, manchmal die Herzfrequenz.
- **Steuern:** starten, anhalten, Geschwindigkeit oder Steigung ändern.

Der zweite Punkt ist **freiwillig**. Ein Laufband kann „FTMS-kompatibel“ melden und trotzdem alle Befehle ablehnen. Siehe [wie Sie herausfinden, ob sich Ihr Laufband steuern lässt](art:commander).

## Warum die Uhr das Laufband nicht sieht

Eine Garmin-Uhr sucht Sensoren: Herzfrequenz, Laufsensor, Rad. Ein FTMS-Laufband gibt sich nicht als Laufsensor aus und erscheint deshalb nicht in der Liste. Einige wenige Laufbänder können beides. Für die anderen braucht es ein Gerät, das auf der einen Seite FTMS liest und sich auf der anderen als Sensor ausgibt. Das ist die Aufgabe von [Trotalink](site:index.html).

## Die proprietären Protokolle

Vor FTMS hatte jede Marke ihre eigene Sprache, und manche behalten sie bei: ältere Domyos, iFit (NordicTrack, ProForm), WalkingPad, Echelon. Diese Laufbänder funktionieren mit der App der Marke. Das freie Projekt **QZ (qdomyos-zwift)** bringt viele davon dazu, mit anderen Apps zu sprechen.

## Häufige Fragen

### Mein Laufband hat Bluetooth: Ist es FTMS-fähig?

Nicht unbedingt. Vielleicht ist Bluetooth nur für die Musik oder die App des Herstellers da. Suchen Sie das Wort „FTMS“ in der Anleitung oder den Dienst `0x1826` mit einer Diagnose-App.

### Kann ANT+ ein Laufband steuern?

Wir haben kein Laufband gefunden, dessen Geschwindigkeit sich so steuern lässt. Die Variante FE-C ist vor allem für Rollentrainer gedacht.

### Ist Bluetooth ein Risiko für die Sicherheit des Laufbands?

Ein Befehl aus der Ferne bleibt ein Befehl: Der Sicherheitsschlüssel muss an der Kleidung befestigt und die Konsole in Reichweite sein. Wählen Sie am besten ein System, das durch einen Code geschützt ist.

## Quellen

- [Bluetooth SIG (auf Englisch): Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- [Bluetooth SIG (auf Englisch): Running Speed and Cadence Service 1.0](https://www.bluetooth.com/specifications/specs/running-speed-and-cadence-service-1-0/)
- [Decathlon: Informationen für Domyos-Entwickler (auf Englisch)](https://github.com/Decathlon/domyos-developers)
- [QZ (qdomyos-zwift): freies Projekt und Geräteliste (auf Englisch)](https://github.com/cagnulein/qdomyos-zwift)
