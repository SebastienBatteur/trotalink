# Why can't my Garmin watch find my treadmill?

**In short.** Most of the time, this is **not a fault**. The watch looks for a **foot pod**, and most treadmills do not present themselves that way: they speak FTMS, another Bluetooth language. First check whether your treadmill has a "sensor" or "watch" mode. If not, calibrate the watch, or add a sensor or a box that does the translation.

By [Sébastien Batteur](https://github.com/SebastienBatteur) · Published 2026-12-19 · https://trotalink.com/en/learn/watch-cannot-find-treadmill.html

## The most common reason

The watch and the treadmill both have Bluetooth, but they do not expect the same thing:

| Device | What it does over Bluetooth |
|---|---|
| Garmin watch | It looks for sensors: foot pod, heart rate, bike |
| Connected treadmill | It waits for an app, in FTMS (`0x1826`) or in its brand's own language |
| Treadmill that presents itself as a sensor | It also advertises the foot pod service (`0x1814`): the watch can find it |

An app such as Zwift can therefore find a treadmill that the watch does not see. The details are in [Bluetooth, ANT+ and FTMS](https://trotalink.com/en/learn/bluetooth-ant-ftms.html).

## Step-by-step checks

1. **The treadmill's manual.** Look for "foot pod", "footpod", "RSC" or "watch". On some treadmills, this mode is turned on in the settings.
2. **The watch.** Does it accept Bluetooth sensors? Not all of them do. See the [Compatibility](https://trotalink.com/en/compatibility.html#montres-garmin) page.
3. **Other apps.** Close those connected to the treadmill, on every phone and tablet. Many treadmills accept only one connection and then become invisible.
4. **Distance.** To add a sensor, Garmin asks you to bring the watch within 3 m of it and to stay 10 m away from other wireless sensors.
5. **The right menu.** Go through **Sensors & Accessories**, **Add New**, **Foot Pod**. The phone menu is for linking the Garmin Connect app, not a treadmill.
6. **A restart.** Switch the treadmill and the watch off and on again, then retry.

> If the treadmill has no sensor mode, steps 3 to 6 will change nothing: the watch cannot read it on its own.

## Finding out what the treadmill advertises

A free app such as **nRF Connect** shows a device's Bluetooth services. With the belt stopped and nobody on it, connect to the treadmill and look:

- `0x1814` present: the watch should be able to find it as a foot pod;
- `0x1826` only: a translator is needed between the two;
- neither: the treadmill probably uses its brand's own language.

Only look at the data; do not send any command. The full method is in [the article on controllable treadmills](https://trotalink.com/en/learn/controllable-treadmill.html).

## The solutions

| Solution | What you get | What you need |
|---|---|---|
| [Calibrate the watch](https://trotalink.com/en/learn/calibrate-garmin-watch.html) | A more accurate distance | Nothing |
| Sensor on the shoe or on the belt | Pace and distance | A sensor to buy |
| Translation box | The treadmill's pace and distance, sometimes control | An FTMS treadmill and a box |

Trotalink belongs to the last family. It has been tested on a single treadmill, the Domyos T900D, and a single watch, the Epix Pro. To compare the solutions, see [shoe sensor, belt sensor or Trotalink](https://trotalink.com/en/learn/stryd-runn-or-trotalink.html).

## The watch used to find the sensor, but not any more

- **The sensor is asleep.** Move the shoe, or switch the treadmill on.
- **It is connected elsewhere.** A phone or tablet may have taken its place.
- **The battery is low.** Replace it or recharge the sensor.
- **The old entry is in the way.** Delete the sensor from the watch, then add it again. We had to do this after changing the name of our box.

## Frequently asked questions

### Can I add the treadmill in the Garmin Connect app?

Not as a foot pod. You add it on the watch, among its sensors.

### Is there a watch app that reads an FTMS treadmill?

There are some in the Connect IQ Store. We have not tried them. On a fēnix 8 Pro, a developer reported that this connection dropped after about 96 seconds.

### The watch finds my treadmill, but the pace is wrong: what should I do?

The connection works, it is the measurement that is off. Look at the [calibration factor](https://trotalink.com/en/learn/calibrate-garmin-watch.html#with-a-foot-pod), then at the [real belt speed](https://trotalink.com/en/learn/watch-treadmill-distance.html#measuring-the-real-belt-speed).

## Sources

- [Garmin Epix (Gen 2) and Epix Pro: pairing your wireless sensors](https://www8.garmin.com/manuals/webhelp/GUID-E5C62F3F-DCE3-4197-8CA5-E419B2A55D12/EN-US/GUID-0AA57B88-BA13-4983-ADAC-7EA7DABC735D.html)
- [Bluetooth SIG: Running Speed and Cadence Service 1.0](https://www.bluetooth.com/specifications/specs/running-speed-and-cadence-service-1-0/)
- [Bluetooth SIG: Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- [Garmin forum: link to an FTMS treadmill dropping after 96 seconds](https://forums.garmin.com/developer/connect-iq/f/discussion/447513/fenix-8-pro-and-fenix-e-ble-link-to-ftms-treadmill-drops-at-96-s-every-time-connect-iq-treadmill-stops)
- Trotalink tests on a Domyos T900D and a Garmin Epix Pro, December 2026
