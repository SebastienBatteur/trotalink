---
slug: watch-treadmill-distance
theme: mesurer
titre: Why do your watch and your treadmill show different distances?
titre_seo: Why does my Garmin watch show a different treadmill distance?
desc: The watch estimates distance from your arm movements, the treadmill counts belt turns. How to tell which one is right, and how to make them match.
clair: On a treadmill, GPS cannot measure distance, because you stay in one place: the watch **estimates** it from the movement of your arm. The treadmill works out distance from the speed of its belt. A well-maintained treadmill is often closer to the truth, but it can also be a few per cent off. To make them agree, calibrate the watch or give it the treadmill's speed through a [foot pod](art:footpod).
publie: 2026-12-20
maj: 2026-12-29
voir: etalonner footpod allure
---
## Two devices, two methods

| Device | What it measures | What misleads it |
|---|---|---|
| Watch alone | The rhythm and size of your arm movements | Hands on the rails, a changing stride, an unusual speed |
| Watch with a foot pod | The movement of the foot, or the speed of the belt | Poor calibration, weak battery |
| Treadmill | The turns of the motor or roller, from which it works out speed and distance | Slipping belt, wrong roller diameter setting, wear |

Outdoors, the watch follows its position by satellite. Indoors, that reference disappears. It counts your steps and gives them an average length, learned from your runs or calibrations. If you run differently from usual, the estimate drifts away.

## The most common causes

- **You hold the rails.** Your arm no longer moves normally: the watch miscounts.
- **Your stride changes.** People often take shorter steps on a treadmill than outdoors.
- **Your pace varies a lot.** A calibration made at 8 km/h is not always right at 14 km/h.
- **The watch and the treadmill do not start together.** Thirty seconds of delay at 10 km/h already makes 83 m.
- **You look at the console.** The arm with the watch stays still for longer than you think.

## Is the treadmill always right?

No. One study measured the speed of four treadmills while people walked and ran: the average belt speed ranged from about **98 to 103%** of the requested speed. Over 10 km on the display, that can mean 200 to 300 m. The belt also slows slightly each time a foot lands, especially with a heavier runner.

At home, a loose or poorly maintained belt can slip and move more slowly than the display says.

So there are three different speeds:

| Speed | What it is |
|---|---|
| Requested | The setting that you or an app give the treadmill |
| Reported | The number the treadmill shows and sends over Bluetooth |
| Real | The movement of the belt under your feet |

A device that reads the treadmill over Bluetooth receives the **reported** speed. If it is wrong, the device passes the same error on to the watch.

## Measuring the real belt speed

> [!warn] Never touch the moving belt, do not put objects on it and keep children away. If someone runs on the belt, attach the safety clip to their clothing and have someone else film from a safe distance.

1. With the treadmill **switched off and unplugged**, measure the full length of the belt: make a mark, then move the belt by hand, carrying the tape measure along, until the mark comes back. This length is sometimes also given on the page of the replacement belt.
2. Stick a small coloured marker on the edge of the belt. A line or a seam that is already easy to see may be enough.
3. Start the treadmill again at a steady speed. Someone films the marker, without getting close to the belt.
4. Time 30 full revolutions on the video, from the first to the 31st time the mark passes the same point.
5. Work it out: speed (km/h) = length (m) × turns ÷ time (s) × 3.6.

Example: a 3 m belt makes 30 turns in 32.4 s. It has covered 90 m, or 2.78 m/s, so **10 km/h**. If the console shows 10.2 km/h, it reports 2% too much.

Real example: on our Domyos T900D set to 10 km/h, with no runner, a video shows 56 turns in 60.72 s. The replacement belt is listed as 2.95 m: that makes about **9.8 km/h**, or 2% less than the console. This result holds for this treadmill and this speed: yours may be different. A belt under tension is slightly longer than on the product page, and 1 cm more adds about 0.03 km/h.

Measure with nobody on the belt, then, if possible, with a runner: weight and footfalls slow the belt down slightly.

## Getting your watch and treadmill to match

- **Without extra equipment:** [calibrate the watch](art:etalonner) at the end of a run, using the treadmill's distance.
- **With a foot pod:** it measures the foot rather than the arm. The gap shrinks, especially at a steady pace.
- **With the treadmill's speed:** some treadmills send it to the watch, and a box like Trotalink does exactly that. The watch and the treadmill then use the same source.

On one run with Trotalink, the watch recorded 3,100 m. The speed recorded by the watch differed from the speed calculated by the box by an average of 0.02 km/h. The two readings agree, but both can share the same error. With the display showing 10 km/h, we [measured the belt speed without a runner](art:distance#mesurer-la-vraie-vitesse-de-la-bande) at about 9.8 km/h, roughly 2% lower.

## Frequently asked questions

### Which distance should I keep in my log?

The treadmill's, as a rule, unless you have noticed that its belt slips or its display is wrong. What matters is always using the same method, so you can compare your sessions.

### Why is the watch right at 10 km/h and wrong at 14?

Because the length of your steps changes with speed. A calibration mostly holds around the pace at which it was made.

### Should I leave GPS on when using a treadmill?

No. Choose the "Treadmill" activity: it turns off GPS, which would only add errors indoors.

## Sources

- [Willwacher et al., 2021, Scientific Reports: belt speed variations on four treadmills](https://pubmed.ncbi.nlm.nih.gov/33500528/)
- [Garmin: calibrating the treadmill distance](https://www8.garmin.com/manuals/webhelp/GUID-E5C62F3F-DCE3-4197-8CA5-E419B2A55D12/EN-US/GUID-86541696-B60E-44BC-9A46-4349C86A1CD8.html)
- [Decathlon: T900D treadmill support, in French (loose belt, speed dropping)](https://support.decathlon.fr/t900d)
- [Decathlon: replacement belt for T900 treadmills, 2,950 × 510 mm (in French)](https://www.decathlon.be/fr/p/bande-de-course/302572/m8505702)
- Trotalink measurements on a Domyos T900D and a Garmin Epix Pro, December 2026
