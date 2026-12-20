---
slug: foot-pod
theme: mesurer
titre: What is a foot pod for?
titre_seo: What is a foot pod, and do you need one on a treadmill?
desc: What a foot pod measures, why it helps most on a treadmill, which Garmin watches accept one over Bluetooth, and how to add it to your watch.
clair: A **foot pod** sends your speed, your cadence and, depending on the model, your distance to the watch. It is most useful where GPS is no help: on a treadmill. It can be a small sensor attached to the shoe, or a device that sends the **speed reported by the treadmill** by presenting itself as a foot pod.
publie: 2026-12-20
voir: choisir detecter etalonner
---
## Two families of sensors

![The watch receives the same information in both cases; only the origin of the speed changes.](footpod)

| | Sensor on the shoe | Treadmill speed |
|---|---|---|
| Where the speed comes from | The movement of the foot | The number reported by the treadmill |
| Works outdoors | Yes | No |
| Depends on your stride | Yes, a little | No |
| Calibration | Recommended | Not needed if the treadmill is right |
| Cadence | Measured | Sometimes estimated |

Trotalink belongs to the second family. While the belt speeds up or slows down, it estimates the belt speed, because the treadmill reports the requested speed straight away. The cadence it sends is **estimated** from the speed: about 104 steps per minute at 4 km/h and 180 at 12 km/h. Your real cadence can be very different. To know it, you need a sensor that you wear.

Distance is not always sent: it is optional in the Bluetooth language of foot pods. Trotalink sends it.

## Which Garmin watches accept one?

Depending on the model, Garmin watches read **ANT+** sensors, **Bluetooth** sensors, or both. A Bluetooth sensor needs a watch that accepts Bluetooth sensors, and not all of them do.

- **Models released since 2018** usually accept one, according to the manuals and user reports gathered for our Compatibility page. We have checked this on a single watch, the Epix Pro (Gen 2) 47 mm.
- **The Forerunner 165 without music** accepts no Bluetooth sensor: its manual says so. The Music version does accept them.
- **Older models** often accept ANT+ only.

The list by model is on the [Compatibility](site:compatibilite.html#montres-garmin) page.

## Adding a sensor to the watch

1. Wake the sensor: move the shoe, or switch the device on.
2. On the watch: **Settings**, **Sensors & Accessories**, **Add New**, **Foot Pod**.
3. Choose the sensor in the list.
4. Open the **Treadmill** activity: from then on the watch finds it by itself.

If the watch has several foot pods, turn off the one you are not using. Otherwise you will not know which one gives the pace.

## Common problems

- **The watch does not find the sensor.** A Bluetooth sensor already connected to a phone can become invisible. Close the other apps.
- **The cadence is doubled.** Some treadmills send the steps of both legs, while the watch expects those of one leg and doubles the value. The fix has to be made on the treadmill side, through an update from the maker, or in a device placed between the two.
- **The pace is off by a fixed percentage.** Check the [calibration factor](art:etalonner#avec-un-capteur-de-foulee).

## Frequently asked questions

### Do I need a foot pod to run on a treadmill?

No. The watch can estimate the distance on its own. A sensor becomes worthwhile if you follow precise paces or if the gap with the treadmill bothers you.

### ANT+ or Bluetooth?

If the sensor offers both, Garmin recommends ANT+. If it offers Bluetooth only, check your watch first. See [Bluetooth, ANT+ and FTMS](art:bluetooth).

### Does Auto Pause work?

On our Epix Pro, yes: the activity pauses when the sensor reports 0 km/h. But not during a structured workout, where the timer kept running.

## Sources

- [Garmin Forerunner 165: wireless sensors (Bluetooth reserved for the Music version)](https://www8.garmin.com/manuals-apac/webhelp/forerunner165series/EN-SG/GUID-3FE02F8C-CD4E-4F31-8D01-A094DA444826-1551.html)
- [Garmin Forerunner 170: the foot pod replaces GPS indoors](https://www8.garmin.com/manuals-apac/webhelp/forerunner170/EN-SG/GUID-2C685779-9C25-4C29-A979-F4E2A880120F-7959.html)
- [Garmin fēnix E: ANT+ recommended when a sensor offers both](https://www8.garmin.com/manuals-apac/webhelp/fenixe/EN-SG/GUID-F38743AC-EEB3-4651-A428-FC8749B1CAF3-6705.html)
- [Garmin forum: doubled cadence with a treadmill used as a sensor](https://forums.garmin.com/outdoor-recreation/outdoor-recreation/f/fenix-6-series/274880/fenix-6-pro-and-technogym-myrun-treadmill-as-footpod---distance-ok-but-cadence-double)
- Trotalink tests on a Garmin Epix Pro, December 2026
